// Software version of the GBA's picture processor, drawing at twice the GBA's
// resolution or more. Works through the GBA's scanlines one at a time so that
// the game's per-scanline register tricks work, and draws the frame lines that
// belong to each.
//
// Battles and full-screen pages are centered in the frame at "pageScale" times
// their size. Around small pages the frame continues the page's background. In
// the wide map view, the frame is filled using a different scale for each part:
// - The map and the sprites on it keep their original size, so more map fits.
// - Text and menus have the map's scale too, and each box moves to the edge of the
//   frame it belongs to. Small windows, or the player's choice, instead use the
//   normal view's doubled and centered interface.
// - Weather, windows and full-screen effects are stretched to cover the frame.
// The middle of the GBA's screen is always in the middle of the frame.

#include "global.h"
#include "host.h"
#include "pc_internal.h"
#include "fieldmap.h"
#include "global.fieldmap.h"
#include "sprite.h"
#include "field_view.h"

#define TRANSPARENT 0x8000

enum { LAYER_BG0, LAYER_BG1, LAYER_BG2, LAYER_BG3, LAYER_OBJ, LAYER_BACKDROP };

// Bit 5 of a window mask enables color effects, bits 0-4 the layers.
#define WIN_EFFECTS 0x20

static u16 sBgLine[4][MAX_FRAME_W];
static u16 sObjLine[MAX_FRAME_W];
static u8 sObjPriority[MAX_FRAME_W];
static u8 sObjBlend[MAX_FRAME_W];
static u8 sObjWindow[MAX_FRAME_W];
static u8 sWindowMask[MAX_FRAME_W];
static bool32 sWideView; // for the current frame

#define PAGE_W (SCREEN_W * gPcFrameLayout.pageScale)
#define PAGE_H (SCREEN_H * gPcFrameLayout.pageScale)

// The colors that continue the page's background on each side of a GBA line. They
// repeat every 16 GBA pixels.
#define FILL_W 16
struct LineFill
{
    u32 colors[FILL_W];
    bool32 isClean; // nothing touches this edge of the page
};
static struct LineFill sLineFill[SCREEN_H][2]; // left and right, from the rearmost layer
static struct LineFill sFrontFill[SCREEN_H][2]; // from the frontmost layer
static int sBackVisibleLines[2]; // where the rearmost layer shows at each edge of the page

enum { MAP_INTERFACE, MAP_WORLD, MAP_COVER, NUM_MAPPINGS };

// For each column and line of the frame, the position on the GBA's screen in
// half pixels.
static s16 sHalfX[NUM_MAPPINGS][MAX_FRAME_W];
static s16 sHalfY[NUM_MAPPINGS][MAX_FRAME_H];
static int sMappedW, sMappedH, sMappedPageScale;

// The boxes on the interface's layer, for drawing them at the map's scale.
#define MAX_PANELS 32
#define NO_PANEL 0xFF
#define PANEL_ROWS (SCREEN_H / 8)
#define PANEL_COLS (SCREEN_W / 8)

struct Panel
{
    int left, top, right, bottom; // in tiles, including the last ones
    int x, y; // where the GBA's screen would start in the frame
};

static bool32 sSmallInterface; // for the current frame
static struct Panel sPanels[MAX_PANELS];
static int sNumPanels;
static struct Panel *sMessagePanel;
static u8 sPanelAt[PANEL_ROWS][PANEL_COLS];

// Affine backgrounds keep internal position counters that advance every line
// and reload when the registers are written.
static struct
{
    s32 x, y;
    s32 lastRegX, lastRegY;
} sAffine[2];

#define BG_PALETTE  ((const u16 *)gPcPltt)
#define OBJ_PALETTE ((const u16 *)(gPcPltt + BG_PLTT_SIZE))

static s32 SignExtend28(u32 value)
{
    return (s32)(value << 4) >> 4;
}

static s32 FloorDiv(s32 a, s32 b)
{
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

static void UpdateMappings(void)
{
    // The cover scale is coverNum / coverDen frame pixels per GBA pixel.
    s32 coverNum = gPcFrameW, coverDen = SCREEN_W;
    int pageScale = gPcFrameLayout.pageScale;
    int i;

    if (gPcFrameH * SCREEN_W > gPcFrameW * SCREEN_H)
    {
        coverNum = gPcFrameH;
        coverDen = SCREEN_H;
    }

    for (i = 0; i < gPcFrameW; i++)
    {
        int fromCenter = i * 2 - gPcFrameW; // in half frame pixels

        sHalfX[MAP_INTERFACE][i] = fromCenter / pageScale + SCREEN_W;
        sHalfX[MAP_WORLD][i] = fromCenter + SCREEN_W;
        sHalfX[MAP_COVER][i] = FloorDiv(fromCenter * coverDen, coverNum) + SCREEN_W;
    }
    for (i = 0; i < gPcFrameH; i++)
    {
        int fromCenter = i * 2 - gPcFrameH;

        sHalfY[MAP_INTERFACE][i] = fromCenter / pageScale + SCREEN_H;
        sHalfY[MAP_WORLD][i] = fromCenter + SCREEN_H;
        sHalfY[MAP_COVER][i] = FloorDiv(fromCenter * coverDen, coverNum) + SCREEN_H;
    }
    sMappedW = gPcFrameW;
    sMappedH = gPcFrameH;
    sMappedPageScale = pageScale;
}

static void FindPanels(void);

void PpuStartFrame(u32 *frame)
{
    int i;

    sWideView = gPcFieldView.active;
    if (sMappedW != gPcFrameW || sMappedH != gPcFrameH || sMappedPageScale != gPcFrameLayout.pageScale)
        UpdateMappings();
    sSmallInterface = sWideView && !gPcFieldView.fillInterface && HostSmallInterface();
    if (sSmallInterface)
        FindPanels();

    // The normal view leaves a border.
    if (!sWideView && !gPcFieldView.smallPage && (gPcFrameW != PAGE_W || gPcFrameH != PAGE_H))
        memset(frame, 0, gPcFrameW * gPcFrameH * sizeof(*frame));

    for (i = 0; i < 2; i++)
    {
        sAffine[i].lastRegX = IO32(REG_OFFSET_BG2X + i * 0x10);
        sAffine[i].lastRegY = IO32(REG_OFFSET_BG2Y + i * 0x10);
        sAffine[i].x = SignExtend28(sAffine[i].lastRegX);
        sAffine[i].y = SignExtend28(sAffine[i].lastRegY);
    }
}

// Whether a tile of a 16-color background shows anything.
static bool32 IsTileVisible(u16 cnt, u16 entry)
{
    u32 addr = ((cnt >> 2) & 3) * BG_CHAR_SIZE + (entry & 0x3FF) * 32;
    const u32 *tile = (const u32 *)&gPcVram[addr];
    int i;

    if (addr >= BG_VRAM_SIZE)
        return FALSE;
    for (i = 0; i < 8; i++)
        if (tile[i] != 0)
            return TRUE;
    return FALSE;
}

static void AddToPanel(u16 cnt, const u16 *tilemap, struct Panel *panel, int col, int row)
{
    int x, y;

    if (col < 0 || row < 0 || col >= PANEL_COLS || row >= PANEL_ROWS
     || sPanelAt[row][col] != NO_PANEL || !IsTileVisible(cnt, tilemap[row * 32 + col]))
        return;

    sPanelAt[row][col] = panel - sPanels;
    panel->left = min(panel->left, col);
    panel->right = max(panel->right, col);
    panel->top = min(panel->top, row);
    panel->bottom = max(panel->bottom, row);
    for (y = -1; y <= 1; y++)
        for (x = -1; x <= 1; x++)
            AddToPanel(cnt, tilemap, panel, col + x, row + y);
}

// Finds the groups of touching tiles on BG0 and places each by the edges of the
// GBA's screen that it is next to.
static void FindPanels(void)
{
    u16 cnt = IO16(REG_OFFSET_BG0CNT);
    const u16 *tilemap = (const u16 *)&gPcVram[((cnt >> 8) & 0x1F) * BG_SCREEN_SIZE];
    int col, row, i;

    sNumPanels = 0;
    sMessagePanel = NULL;
    memset(sPanelAt, NO_PANEL, sizeof(sPanelAt));
    if (!(IO16(REG_OFFSET_DISPCNT) & DISPCNT_BG0_ON))
        return;

    for (row = 0; row < PANEL_ROWS; row++)
    {
        for (col = 0; col < PANEL_COLS; col++)
        {
            struct Panel *panel = &sPanels[sNumPanels];
            bool32 atLeft, atRight, atTop, atBottom;

            if (sNumPanels == MAX_PANELS)
                return;
            panel->left = panel->top = 32;
            panel->right = panel->bottom = -1;
            AddToPanel(cnt, tilemap, panel, col, row);
            if (panel->right < 0)
                continue;
            sNumPanels++;

            atLeft = panel->left <= 1;
            atRight = panel->right >= PANEL_COLS - 2;
            atTop = panel->top <= 1;
            atBottom = panel->bottom >= PANEL_ROWS - 2;
            panel->x = VIEW_EXTRA_X;
            panel->y = VIEW_EXTRA_Y;
            if (atLeft != atRight)
                panel->x = atLeft ? 0 : VIEW_EXTRA_X * 2;
            if (atTop)
                panel->y = 0; // tall menus too
            else if (atBottom)
                panel->y = VIEW_EXTRA_Y * 2;
            if (atLeft && atRight && atBottom)
            {
                panel->y = VIEW_EXTRA_Y * 2;
                sMessagePanel = panel;
            }
        }
    }

    // Boxes shown with a message, such as its choices, stay together with it.
    if (sMessagePanel != NULL)
    {
        for (i = 0; i < sNumPanels; i++)
        {
            sPanels[i].x = sMessagePanel->x;
            sPanels[i].y = sMessagePanel->y;
        }
    }
}

// Finds where the GBA's screen would start in the frame for a sprite that is part
// of the interface.
static void GetInterfaceSpriteOrigin(int centerX, int centerY, int *x, int *y)
{
    int i;

    *x = VIEW_EXTRA_X;
    *y = VIEW_EXTRA_Y;
    if (sMessagePanel != NULL)
    {
        *x = sMessagePanel->x;
        *y = sMessagePanel->y;
        return;
    }
    for (i = 0; i < sNumPanels; i++)
    {
        const struct Panel *panel = &sPanels[i];

        if (centerX >= (panel->left - 1) * 8 && centerX < (panel->right + 2) * 8
         && centerY >= (panel->top - 1) * 8 && centerY < (panel->bottom + 2) * 8)
        {
            *x = panel->x;
            *y = panel->y;
            return;
        }
    }
}

// Reads the given GBA line of a background.
static void FetchTextBgLine(int bg, int line, u16 *out)
{
    u16 cnt = IO16(REG_OFFSET_BG0CNT + bg * 2);
    u32 hofs = IO16(REG_OFFSET_BG0HOFS + bg * 4) & 0x1FF;
    u32 vofs = IO16(REG_OFFSET_BG0VOFS + bg * 4) & 0x1FF;
    u32 charBase = ((cnt >> 2) & 3) * BG_CHAR_SIZE;
    u32 mapBase = ((cnt >> 8) & 0x1F) * BG_SCREEN_SIZE;
    u32 size = cnt >> 14;
    u16 mosaic = IO16(REG_OFFSET_MOSAIC);
    int mosaicH = (cnt & 0x40) ? (mosaic & 0xF) + 1 : 1;
    int mosaicV = (cnt & 0x40) ? ((mosaic >> 4) & 0xF) + 1 : 1;
    u32 y = (line - line % mosaicV + vofs) & ((size & 2) ? 0x1FF : 0xFF);
    u32 lastTile = 0xFFFFFFFF;
    const u8 *row = NULL;
    u16 entry = 0;
    int i;

    if (y & 0x100)
        mapBase += BG_SCREEN_SIZE * ((size & 1) ? 2 : 1);

    for (i = 0; i < SCREEN_W; i++)
    {
        u32 x = (i + hofs) & ((size & 1) ? 0x1FF : 0xFF);
        u32 fx = x & 7;
        u32 pixel;

        if ((x >> 3) != lastTile)
        {
            u32 addr = mapBase + ((x & 0x100) ? BG_SCREEN_SIZE : 0);
            u32 fy = y & 7;

            lastTile = x >> 3;
            addr += (((y & 0xFF) >> 3) * 32 + ((x & 0xFF) >> 3)) * 2;
            entry = *(const u16 *)&gPcVram[addr & 0xFFFE];
            if (entry & 0x800)
                fy = 7 - fy;
            if (cnt & 0x80)
                addr = charBase + (entry & 0x3FF) * 64 + fy * 8;
            else
                addr = charBase + (entry & 0x3FF) * 32 + fy * 4;
            row = addr < BG_VRAM_SIZE ? &gPcVram[addr] : NULL;
        }

        if (row == NULL)
        {
            out[i] = TRANSPARENT;
            continue;
        }

        if (entry & 0x400)
            fx = 7 - fx;

        if (cnt & 0x80)
        {
            pixel = row[fx];
            out[i] = pixel ? BG_PALETTE[pixel] & 0x7FFF : TRANSPARENT;
        }
        else
        {
            pixel = (row[fx >> 1] >> ((fx & 1) * 4)) & 0xF;
            out[i] = pixel ? BG_PALETTE[(entry >> 12) * 16 + pixel] & 0x7FFF : TRANSPARENT;
        }
    }

    if (mosaicH > 1)
        for (i = 0; i < SCREEN_W; i++)
            out[i] = out[i - i % mosaicH];
}

static void ClearBgLine(int bg)
{
    int i;

    for (i = 0; i < gPcFrameW; i++)
        sBgLine[bg][i] = TRANSPARENT;
}

// Draws the given GBA line of a background, stretched across the frame.
static void DrawTextBg(int bg, int line, int mapping)
{
    u16 out[SCREEN_W];
    int i;

    if (line < 0 || line >= SCREEN_H)
    {
        ClearBgLine(bg);
        return;
    }
    FetchTextBgLine(bg, line, out);
    for (i = 0; i < gPcFrameW; i++)
    {
        int column = sHalfX[mapping][i] >> 1;

        sBgLine[bg][i] = (column >= 0 && column < SCREEN_W) ? out[column] : TRANSPARENT;
    }
}

// Draws the interface's layer at the map's scale.
static void DrawPanels(int frameLine)
{
    u32 hofs = IO16(REG_OFFSET_BG0HOFS);
    u32 vofs = IO16(REG_OFFSET_BG0VOFS);
    u16 out[SCREEN_W];
    int fetchedLine = -1;
    int n, i;

    ClearBgLine(0);
    for (n = 0; n < sNumPanels; n++)
    {
        const struct Panel *panel = &sPanels[n];
        int line = frameLine - panel->y;
        u32 row = ((line + vofs) & 0xFF) / 8;

        if (line < 0 || line >= SCREEN_H || row < panel->top || row > panel->bottom)
            continue;
        if (line != fetchedLine)
            FetchTextBgLine(0, line, out);
        fetchedLine = line;
        for (i = 0; i < SCREEN_W; i++)
        {
            u32 col = ((i + hofs) & 0xFF) / 8;

            if (col < PANEL_COLS && sPanelAt[row][col] == n && out[i] != TRANSPARENT)
                sBgLine[0][panel->x + i] = out[i];
        }
    }
}

// Returns the signed distance in pixels from the camera's corner of the tilemap
// to the corner of the GBA's screen.
static s32 GetFieldScroll(u16 scroll, u8 tileOffset)
{
    s32 distance = (scroll - tileOffset * 8) & 0xFF;

    return distance >= 192 ? distance - 256 : distance;
}

// Draws one of the map's layers for the wide view.
static void DrawFieldBg(int bg, int frameLine)
{
    u16 cnt = IO16(REG_OFFSET_BG0CNT + bg * 2);
    u32 charBase = ((cnt >> 2) & 3) * BG_CHAR_SIZE;
    u32 mapBase = ((cnt >> 8) & 0x1F) * BG_SCREEN_SIZE;
    s32 x = GetFieldScroll(IO16(REG_OFFSET_BG0HOFS + bg * 4), gPcFieldView.tileOffsetX) - VIEW_EXTRA_X + FIELD_COLS_LEFT * 16;
    s32 y = GetFieldScroll(IO16(REG_OFFSET_BG0VOFS + bg * 4), gPcFieldView.tileOffsetY) - VIEW_EXTRA_Y + FIELD_ROWS_ABOVE * 16 + frameLine;
    u16 *out = sBgLine[bg];
    const struct FieldTile *tiles;
    int i;

    if (y < 0 || y >= FIELD_ROWS * 16)
    {
        for (i = 0; i < gPcFrameW; i++)
            out[i] = TRANSPARENT;
        return;
    }
    tiles = gPcFieldView.tiles[bg - 1][y >> 3];

    for (i = 0; i < gPcFrameW;)
    {
        s32 col = (x + i) >> 3;
        const u8 *row = NULL;
        const u16 *palette = NULL;
        u16 entry = 0;

        if (col >= 0 && col < FIELD_COLS * 2)
        {
            const struct FieldTile *tile = &tiles[col];
            const u8 *graphics = &gPcVram[charBase];
            u32 id, fy = y & 7;

            entry = tile->entry;
            if (tile->source == FIELD_SOURCE_TILEMAP)
            {
                u32 mapX = (col - FIELD_COLS_LEFT * 2 + gPcFieldView.tileOffsetX) & 31;
                u32 mapY = ((y >> 3) - FIELD_ROWS_ABOVE * 2 + gPcFieldView.tileOffsetY) & 31;

                entry = *(const u16 *)&gPcVram[mapBase + (mapY * 32 + mapX) * 2];
            }
            id = entry & 0x3FF;
            palette = &BG_PALETTE[(entry >> 12) * 16];
            if (tile->source >= FIELD_SOURCE_OTHER)
            {
                const struct FieldLayoutGfx *layout = &gPcFieldLayouts[tile->source - FIELD_SOURCE_OTHER];
                bool32 isSecondary = (id >= NUM_TILES_IN_PRIMARY);

                if (layout->tiles[isSecondary] != NULL)
                {
                    graphics = layout->tiles[isSecondary];
                    id -= isSecondary * NUM_TILES_IN_PRIMARY;
                }
                if ((entry >> 12) < NUM_PALS_TOTAL && layout->ownPalette[entry >> 12])
                    palette = layout->palettes[entry >> 12];
            }
            if (entry & 0x800)
                fy = 7 - fy;
            row = &graphics[id * 32 + fy * 4];
        }

        for (; i < gPcFrameW && ((x + i) >> 3) == col; i++)
        {
            u32 fx = (x + i) & 7;
            u32 pixel = 0;

            if (entry & 0x400)
                fx = 7 - fx;
            if (row != NULL)
                pixel = (row[fx >> 1] >> ((fx & 1) * 4)) & 0xF;
            out[i] = pixel ? palette[pixel] & 0x7FFF : TRANSPARENT;
        }
    }
}

// "half" is 1 for the second frame line of a GBA line.
static void DrawAffineBg(int bg, int line, int half)
{
    int n = bg - 2;
    u16 cnt = IO16(REG_OFFSET_BG0CNT + bg * 2);
    s32 pa = (s16)IO16(REG_OFFSET_BG2PA + n * 0x10);
    s32 pb = (s16)IO16(REG_OFFSET_BG2PB + n * 0x10);
    s32 pc = (s16)IO16(REG_OFFSET_BG2PC + n * 0x10);
    s32 pd = (s16)IO16(REG_OFFSET_BG2PD + n * 0x10);
    u32 charBase = ((cnt >> 2) & 3) * BG_CHAR_SIZE;
    u32 mapBase = ((cnt >> 8) & 0x1F) * BG_SCREEN_SIZE;
    s32 size = 128 << (cnt >> 14);
    u16 mosaic = IO16(REG_OFFSET_MOSAIC);
    int mosaicH = (cnt & 0x40) ? (mosaic & 0xF) + 1 : 1;
    int mosaicV = (cnt & 0x40) ? ((mosaic >> 4) & 0xF) + 1 : 1;
    int step = 2 / gPcFrameLayout.pageScale;
    // In 1/512ths of a pixel, to step by half pixels.
    s32 x = (sAffine[n].x - pb * (line % mosaicV)) * 2 + (mosaicV > 1 ? 0 : pb * half);
    s32 y = (sAffine[n].y - pd * (line % mosaicV)) * 2 + (mosaicV > 1 ? 0 : pd * half);
    u16 *out = &sBgLine[bg][(gPcFrameW - PAGE_W) / 2];
    int i;

    for (i = 0; i < gPcFrameW; i++)
        sBgLine[bg][i] = TRANSPARENT;

    for (i = 0; i < PAGE_W; i++, x += pa * step, y += pc * step)
    {
        s32 px = x >> 9;
        s32 py = y >> 9;
        u32 tile, addr, pixel;

        out[i] = TRANSPARENT;
        if (cnt & 0x2000)
        {
            px &= size - 1;
            py &= size - 1;
        }
        else if (px < 0 || py < 0 || px >= size || py >= size)
        {
            continue;
        }

        tile = gPcVram[(mapBase + (py >> 3) * (size >> 3) + (px >> 3)) & 0xFFFF];
        addr = charBase + tile * 64 + (py & 7) * 8 + (px & 7);
        pixel = addr < BG_VRAM_SIZE ? gPcVram[addr] : 0;
        if (pixel)
            out[i] = BG_PALETTE[pixel] & 0x7FFF;
    }

    if (mosaicH > 1)
        for (i = 0; i < PAGE_W; i++)
            out[i] = out[i - i % (mosaicH * gPcFrameLayout.pageScale)];
}

static void UpdateAffineCounters(void)
{
    int i;

    for (i = 0; i < 2; i++)
    {
        s32 regX = IO32(REG_OFFSET_BG2X + i * 0x10);
        s32 regY = IO32(REG_OFFSET_BG2Y + i * 0x10);

        if (regX != sAffine[i].lastRegX)
        {
            sAffine[i].lastRegX = regX;
            sAffine[i].x = SignExtend28(regX);
        }
        if (regY != sAffine[i].lastRegY)
        {
            sAffine[i].lastRegY = regY;
            sAffine[i].y = SignExtend28(regY);
        }
    }
}

static void AdvanceAffineCounters(void)
{
    int i;

    for (i = 0; i < 2; i++)
    {
        sAffine[i].x += (s16)IO16(REG_OFFSET_BG2PB + i * 0x10);
        sAffine[i].y += (s16)IO16(REG_OFFSET_BG2PD + i * 0x10);
    }
}

// Returns the first column of the frame at or past a position.
static int FindColumn(const s16 *halfX, s32 position)
{
    int low = 0, high = gPcFrameW;

    while (low < high)
    {
        int middle = (low + high) / 2;

        if (halfX[middle] < position)
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

static void DrawObjs(int frameLine, u16 dispcnt)
{
    static const u8 sWidths[4][4]  = {{8, 16, 32, 64}, {16, 32, 32, 64}, {8, 8, 16, 32}, {8, 8, 8, 8}};
    static const u8 sHeights[4][4] = {{8, 16, 32, 64}, {8, 8, 16, 32}, {16, 32, 32, 64}, {8, 8, 8, 8}};
    const u16 *oam = (const u16 *)gPcOam;
    u16 mosaic = IO16(REG_OFFSET_MOSAIC);
    int n;

    for (n = 0; n < 128; n++, oam += 4)
    {
        u16 attr0 = oam[0], attr1 = oam[1], attr2 = oam[2];
        bool32 affine = (attr0 & 0x100) != 0;
        int mode = (attr0 >> 10) & 3;
        int width, height, boxW, boxH, x, row, halfRow, sx, end;
        int mosaicH = 1, mosaicV = 1;
        s32 pa = 0x100, pb = 0, pc = 0, pd = 0x100;
        u32 tile = attr2 & 0x3FF;
        u32 priority = (attr2 >> 10) & 3;
        bool32 bpp8 = (attr0 & 0x2000) != 0;
        const struct PcOamView *view = &gPcOamView[n];
        int mapping = MAP_INTERFACE;
        const s16 *halfX;
        int halfY;
        int originX = 0, originY = 0;
        bool32 inPanel = FALSE;

        if (!affine && (attr0 & 0x200))
            continue; // hidden

        if (sWideView)
        {
            if (view->isWorld)
                mapping = MAP_WORLD;
            else if (view->isWeather || gPcFieldView.fillInterface)
                mapping = MAP_COVER;
            else if (sSmallInterface)
                inPanel = TRUE;
        }
        if (inPanel)
            mapping = MAP_WORLD; // moved to its place below
        halfX = sHalfX[mapping];
        halfY = sHalfY[mapping][frameLine];
        // Sprites waiting past the edges of the GBA's screen must not show.
        if (mapping == MAP_INTERFACE && (halfY < 0 || halfY >= SCREEN_H * 2))
            continue;

        width = sWidths[attr0 >> 14][attr1 >> 14];
        height = sHeights[attr0 >> 14][attr1 >> 14];
        boxW = width;
        boxH = height;
        if (affine && (attr0 & 0x200))
        {
            boxW *= 2;
            boxH *= 2;
        }

        // Positions inside the object are in half pixels, to use the finer grid
        // when it is enlarged.
        if (view->isWorld)
        {
            x = view->x;
            halfRow = halfY - view->y * 2;
        }
        else
        {
            x = attr1 & 0x1FF;
            if (x >= SCREEN_W)
                x -= 512;
            if (inPanel)
            {
                int y = attr0 & 0xFF;

                if (y >= SCREEN_H)
                    y -= 256;
                GetInterfaceSpriteOrigin(x + boxW / 2, y + boxH / 2, &originX, &originY);
                if (frameLine < originY || frameLine >= originY + SCREEN_H)
                    continue;
                x += originX - VIEW_EXTRA_X;
                halfY -= (originY - VIEW_EXTRA_Y) * 2;
            }
            // Objects wrap around the bottom of the 256-line space.
            halfRow = (halfY - (attr0 & 0xFF) * 2) & 0x1FF;
        }
        if (halfRow < 0 || halfRow >= boxH * 2)
            continue;
        sx = FindColumn(halfX, x * 2);
        end = FindColumn(halfX, (x + boxW) * 2);
        if (mapping == MAP_INTERFACE)
        {
            sx = max(sx, (gPcFrameW - PAGE_W) / 2);
            end = min(end, (gPcFrameW + PAGE_W) / 2);
        }
        else if (inPanel)
        {
            sx = max(sx, originX);
            end = min(end, originX + SCREEN_W);
        }
        if (sx >= end)
            continue;

        if (attr0 & 0x1000)
        {
            mosaicH = ((mosaic >> 8) & 0xF) + 1;
            mosaicV = (mosaic >> 12) + 1;
            halfRow = max((halfRow >> 1) - (halfY >> 1) % mosaicV, 0) * 2;
        }
        row = halfRow >> 1;

        if (affine)
        {
            const u16 *params = (const u16 *)gPcOam + ((attr1 >> 9) & 0x1F) * 16;

            pa = (s16)params[3];
            pb = (s16)params[7];
            pc = (s16)params[11];
            pd = (s16)params[15];
        }

        for (; sx < end; sx++)
        {
            int halfCol = halfX[sx] - x * 2;
            int tx, ty;
            u32 addr, pixel;

            if (attr0 & 0x1000)
                halfCol = max((halfCol >> 1) - (halfX[sx] >> 1) % mosaicH, 0) * 2;

            if (affine)
            {
                int dx = halfCol - boxW;
                int dy = halfRow - boxH;

                tx = ((pa * dx + pb * dy) >> 9) + width / 2;
                ty = ((pc * dx + pd * dy) >> 9) + height / 2;
                if (tx < 0 || ty < 0 || tx >= width || ty >= height)
                    continue;
            }
            else
            {
                tx = halfCol >> 1;
                ty = row;
                if (attr1 & 0x1000)
                    tx = width - 1 - tx;
                if (attr1 & 0x2000)
                    ty = height - 1 - ty;
            }

            if (dispcnt & DISPCNT_OBJ_1D_MAP)
                addr = tile + (ty >> 3) * ((width >> 3) << bpp8);
            else
                addr = (bpp8 ? (tile & ~1) : tile) + (ty >> 3) * 32;
            addr = (addr + ((tx >> 3) << bpp8)) & 0x3FF;
            addr = 0x10000 + addr * 32;

            if (bpp8)
                pixel = gPcVram[addr + (ty & 7) * 8 + (tx & 7)];
            else
                pixel = (gPcVram[addr + (ty & 7) * 4 + ((tx & 7) >> 1)] >> ((tx & 1) * 4)) & 0xF;

            if (mode == ST_OAM_OBJ_WINDOW)
            {
                if (pixel)
                    sObjWindow[sx] = 1;
                continue;
            }

            // Lower priority numbers win. Ties go to the earlier OAM entry.
            if (!pixel || priority >= sObjPriority[sx])
                continue;
            sObjPriority[sx] = priority;
            sObjBlend[sx] = (mode == ST_OAM_OBJ_BLEND);
            sObjLine[sx] = OBJ_PALETTE[bpp8 ? pixel : (attr2 >> 12) * 16 + pixel] & 0x7FFF;
        }
    }
}

static bool32 IsInWindowV(u16 v, int line)
{
    int top = v >> 8;
    int bottom = v & 0xFF;

    if (top <= bottom)
        return line >= top && line < bottom;
    else
        return line >= top || line < bottom;
}

static void FillWindowH(u8 *line, u16 h, u8 mask)
{
    int left = h >> 8;
    int right = h & 0xFF;
    int i;

    if (left <= right)
    {
        for (i = left; i < right && i < SCREEN_W; i++)
            line[i] = mask;
    }
    else
    {
        for (i = 0; i < right && i < SCREEN_W; i++)
            line[i] = mask;
        for (i = left; i < SCREEN_W; i++)
            line[i] = mask;
    }
}

static void BuildWindowMask(int line, u16 dispcnt)
{
    #define NO_WINDOW 0xFF
    const s16 *halfX = sHalfX[sWideView ? MAP_COVER : MAP_INTERFACE];
    u16 winIn = IO16(REG_OFFSET_WININ);
    u16 winOut = IO16(REG_OFFSET_WINOUT);
    u8 windows[SCREEN_W];
    int i;

    if (!(dispcnt & (DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON)))
    {
        memset(sWindowMask, 0x3F, sizeof(sWindowMask));
        return;
    }

    memset(windows, NO_WINDOW, sizeof(windows));
    if ((dispcnt & DISPCNT_WIN1_ON) && IsInWindowV(IO16(REG_OFFSET_WIN1V), line))
        FillWindowH(windows, IO16(REG_OFFSET_WIN1H), (winIn >> 8) & 0x3F);
    if ((dispcnt & DISPCNT_WIN0_ON) && IsInWindowV(IO16(REG_OFFSET_WIN0V), line))
        FillWindowH(windows, IO16(REG_OFFSET_WIN0H), winIn & 0x3F);

    for (i = 0; i < gPcFrameW; i++)
    {
        int column = halfX[i] >> 1;

        if (column >= 0 && column < SCREEN_W && windows[column] != NO_WINDOW)
            sWindowMask[i] = windows[column];
        else if ((dispcnt & DISPCNT_OBJWIN_ON) && sObjWindow[i])
            sWindowMask[i] = (winOut >> 8) & 0x3F;
        else
            sWindowMask[i] = winOut & 0x3F;
    }
    #undef NO_WINDOW
}

static u16 BlendAlpha(u16 a, u16 b, u32 eva, u32 evb)
{
    u32 r = ((a & 0x1F) * eva + (b & 0x1F) * evb) >> 4;
    u32 g = (((a >> 5) & 0x1F) * eva + ((b >> 5) & 0x1F) * evb) >> 4;
    u32 bl = (((a >> 10) & 0x1F) * eva + ((b >> 10) & 0x1F) * evb) >> 4;

    if (r > 31)
        r = 31;
    if (g > 31)
        g = 31;
    if (bl > 31)
        bl = 31;
    return r | (g << 5) | (bl << 10);
}

static u16 BlendBrighten(u16 c, u32 evy)
{
    u32 r = c & 0x1F, g = (c >> 5) & 0x1F, b = (c >> 10) & 0x1F;

    r += ((31 - r) * evy) >> 4;
    g += ((31 - g) * evy) >> 4;
    b += ((31 - b) * evy) >> 4;
    return r | (g << 5) | (b << 10);
}

static u16 BlendDarken(u16 c, u32 evy)
{
    u32 r = c & 0x1F, g = (c >> 5) & 0x1F, b = (c >> 10) & 0x1F;

    r -= (r * evy) >> 4;
    g -= (g * evy) >> 4;
    b -= (b * evy) >> 4;
    return r | (g << 5) | (b << 10);
}

static u32 ToRgb888(u16 c)
{
    u32 r = c & 0x1F, g = (c >> 5) & 0x1F, b = (c >> 10) & 0x1F;

    r = (r << 3) | (r >> 2);
    g = (g << 3) | (g >> 2);
    b = (b << 3) | (b >> 2);
    return (r << 16) | (g << 8) | b;
}

// Returns the color of the rearmost or frontmost background at a column of the frame.
static u32 GetBgColor(const int *order, int numBgs, int column, bool32 rearmost)
{
    u16 bldcnt = IO16(REG_OFFSET_BLDCNT);
    u32 effect = (bldcnt >> 6) & 3;
    u32 evy = min(IO16(REG_OFFSET_BLDY) & 0x1F, 16);
    u32 mask = sWindowMask[column];
    u16 color = BG_PALETTE[0] & 0x7FFF;
    int layer = LAYER_BACKDROP;
    int n;

    for (n = 0; n < numBgs; n++)
    {
        int k = rearmost ? numBgs - 1 - n : n;

        if ((mask & (1 << order[k])) && sBgLine[order[k]][column] != TRANSPARENT)
        {
            layer = order[k];
            color = sBgLine[layer][column];
            break;
        }
    }
    if ((mask & WIN_EFFECTS) && (bldcnt & (1 << layer)))
    {
        if (effect == 2)
            color = BlendBrighten(color, evy);
        else if (effect == 3)
            color = BlendDarken(color, evy);
    }
    return ToRgb888(color);
}

// Finds colors that continue a line. "outer" is the outermost column of the line,
// and "step" leads inward from it. A pattern along the edge is repeated.
static void FindFill(const u32 *line, int outer, int step, struct LineFill *fill)
{
    int period, i;

    fill->isClean = TRUE;
    for (period = 8; period <= FILL_W; period *= 2)
    {
        for (i = 0; i < period; i++)
            if (line[outer + i * step] != line[outer + (i + period) * step])
                break;
        if (i == period)
        {
            for (i = 0; i < FILL_W; i++)
            {
                int column = outer + (i % period) * step;

                fill->colors[column % FILL_W] = line[column];
                fill->colors[(column + period) % FILL_W] = line[column];
            }
            return;
        }
    }

    // Many boxes start 8 pixels from the edge.
    for (i = 1; i < 8; i++)
        if (line[outer + i * step] != line[outer])
            fill->isClean = FALSE;
    for (i = 0; i < FILL_W; i++)
        fill->colors[i] = line[outer];
}

static bool32 IsSameFill(const struct LineFill *a, const struct LineFill *b)
{
    return memcmp(a->colors, b->colors, sizeof(a->colors)) == 0;
}

// Where the sides of a line differ, a box or picture touches one of them. Uses
// the other side for both: the clean one, or else the more common one.
static void MatchSides(void)
{
    bool32 useRight[SCREEN_H], differs[SCREEN_H];
    int line, other, side;

    for (line = 0; line < SCREEN_H; line++)
    {
        const struct LineFill *fill = sLineFill[line];
        int counts[2] = {0, 0};

        differs[line] = !IsSameFill(&fill[0], &fill[1]);
        if (!differs[line])
            continue;
        if (fill[0].isClean != fill[1].isClean)
        {
            useRight[line] = fill[1].isClean;
            continue;
        }
        for (other = 0; other < SCREEN_H; other++)
            for (side = 0; side < 2; side++)
                if (IsSameFill(&fill[side], &sLineFill[other][0]) || IsSameFill(&fill[side], &sLineFill[other][1]))
                    counts[side]++;
        useRight[line] = counts[1] > counts[0];
    }
    for (line = 0; line < SCREEN_H; line++)
        if (differs[line])
            sLineFill[line][!useRight[line]] = sLineFill[line][useRight[line]];
}

static void FillFrameLine(int line, int start, int end, u32 *out)
{
    int scale = gPcFrameLayout.pageScale;
    int left = (gPcFrameW - PAGE_W) / 2;
    int i;

    for (i = start; i < end; i++)
        out[i] = sLineFill[line][0].colors[((i - left + FILL_W * scale * 64) / scale) % FILL_W];
}

// Continues the page's background around it. Above and below, a pattern of 8 lines
// is repeated if there is one, and the outermost line otherwise.
static void FillAroundPage(u32 *frame)
{
    int scale = gPcFrameLayout.pageScale;
    int left = (gPcFrameW - PAGE_W) / 2;
    int top = (gPcFrameH - PAGE_H) / 2;
    bool32 repeatTop = TRUE, repeatBottom = TRUE;
    int y, side;

    // The rearmost layer leaves out boxes and pictures, but some pages hide it.
    for (side = 0; side < 2; side++)
        if (sBackVisibleLines[side] < SCREEN_H / 4)
            for (y = 0; y < SCREEN_H; y++)
                sLineFill[y][side] = sFrontFill[y][side];
    MatchSides();
    for (y = 0; y < 8; y++)
    {
        repeatTop &= IsSameFill(sLineFill[y], sLineFill[y + 8]);
        repeatBottom &= IsSameFill(sLineFill[SCREEN_H - 1 - y], sLineFill[SCREEN_H - 9 - y]);
    }

    for (y = 0; y < gPcFrameH; y++)
    {
        u32 *out = &frame[y * gPcFrameW];
        int line = (y - top + 8 * scale * 64) / scale - 8 * 64;

        if (line < 0)
            FillFrameLine(repeatTop ? (line + 8 * 64) % 8 : 0, 0, gPcFrameW, out);
        else if (line >= SCREEN_H)
            FillFrameLine(SCREEN_H - 8 + (repeatBottom ? line % 8 : 7), 0, gPcFrameW, out);
        else
        {
            FillFrameLine(line, 0, left, out);
            FillFrameLine(line, left + PAGE_W, gPcFrameW, out);
        }
    }
}

// Draws one line of the frame using the registers as they are on a GBA line.
// "half" is 1 for the second frame line of a GBA line in the normal view.
static void DrawFrameLine(int line, int half, int frameLine, u32 *out)
{
    u16 dispcnt = IO16(REG_OFFSET_DISPCNT);
    int mode = dispcnt & 7;
    u16 bldcnt = IO16(REG_OFFSET_BLDCNT);
    u16 bldalpha = IO16(REG_OFFSET_BLDALPHA);
    u32 effect = (bldcnt >> 6) & 3;
    u32 eva = min(bldalpha & 0x1F, 16);
    u32 evb = min((bldalpha >> 8) & 0x1F, 16);
    u32 evy = min(IO16(REG_OFFSET_BLDY) & 0x1F, 16);
    u16 backdrop = BG_PALETTE[0] & 0x7FFF;
    int order[4], numBgs = 0;
    int priority, bg, i;

    if (dispcnt & DISPCNT_FORCED_BLANK)
    {
        for (i = 0; i < gPcFrameW; i++)
            out[i] = 0xF8F8F8;
        for (i = 0; i < FILL_W; i++)
            sLineFill[line][0].colors[i] = sLineFill[line][1].colors[i] = 0xF8F8F8;
        return;
    }

    // Collect the visible backgrounds, frontmost first.
    for (priority = 0; priority < 4; priority++)
    {
        for (bg = 0; bg < 4; bg++)
        {
            if (!(dispcnt & (DISPCNT_BG0_ON << bg)))
                continue;
            if ((IO16(REG_OFFSET_BG0CNT + bg * 2) & 3) != priority)
                continue;
            if ((mode == 1 && bg == 3) || (mode == 2 && bg < 2) || mode > 2)
                continue;
            if (mode != 0 && bg >= 2)
                DrawAffineBg(bg, line, half);
            else if (!sWideView)
                DrawTextBg(bg, line, MAP_INTERFACE);
            else if (bg != 0)
                DrawFieldBg(bg, frameLine);
            else if (gPcFieldView.fillInterface)
                DrawTextBg(bg, line, MAP_COVER);
            else if (sSmallInterface && priority < 2)
                DrawPanels(frameLine);
            else if (priority >= 2)
                DrawTextBg(bg, sHalfY[MAP_WORLD][frameLine] >> 1, MAP_WORLD); // scenery on the interface's layer
            else
                DrawTextBg(bg, sHalfY[MAP_INTERFACE][frameLine] >> 1, MAP_INTERFACE);
            order[numBgs++] = bg;
        }
    }

    memset(sObjPriority, 4, sizeof(sObjPriority));
    memset(sObjBlend, 0, sizeof(sObjBlend));
    memset(sObjWindow, 0, sizeof(sObjWindow));
    if (dispcnt & DISPCNT_OBJ_ON)
        DrawObjs(frameLine, dispcnt);
    BuildWindowMask(line, dispcnt);

    if (gPcFieldView.smallPage && half == 0)
    {
        u32 back[SCREEN_W], front[SCREEN_W];

        for (i = 0; i < SCREEN_W; i++)
        {
            int column = (gPcFrameW - PAGE_W) / 2 + i * gPcFrameLayout.pageScale;

            back[i] = GetBgColor(order, numBgs, column, TRUE);
            front[i] = GetBgColor(order, numBgs, column, FALSE);
        }
        FindFill(back, 0, 1, &sLineFill[line][0]);
        FindFill(back, SCREEN_W - 1, -1, &sLineFill[line][1]);
        FindFill(front, 0, 1, &sFrontFill[line][0]);
        FindFill(front, SCREEN_W - 1, -1, &sFrontFill[line][1]);
        if (line == 0)
            sBackVisibleLines[0] = sBackVisibleLines[1] = 0;
        sBackVisibleLines[0] += (back[0] == front[0]);
        sBackVisibleLines[1] += (back[SCREEN_W - 1] == front[SCREEN_W - 1]);
    }

    for (i = 0; i < gPcFrameW; i++)
    {
        u32 mask = sWindowMask[i];
        u32 objPriority = (mask & (1 << LAYER_OBJ)) ? sObjPriority[i] : 4;
        u16 color[2];
        int layer[2];
        int found = 0;
        int k;

        for (k = 0; k < numBgs && found < 2; k++)
        {
            bg = order[k];
            if (objPriority <= (IO16(REG_OFFSET_BG0CNT + bg * 2) & 3))
            {
                color[found] = sObjLine[i];
                layer[found++] = LAYER_OBJ;
                objPriority = 5;
                if (found == 2)
                    break;
            }
            if ((mask & (1 << bg)) && sBgLine[bg][i] != TRANSPARENT)
            {
                color[found] = sBgLine[bg][i];
                layer[found++] = bg;
            }
        }
        if (found < 2 && objPriority < 4)
        {
            color[found] = sObjLine[i];
            layer[found++] = LAYER_OBJ;
        }
        while (found < 2)
        {
            color[found] = backdrop;
            layer[found++] = LAYER_BACKDROP;
        }

        // Semi-transparent objects always blend if there is a valid layer below.
        if (layer[0] == LAYER_OBJ && sObjBlend[i] && (bldcnt & (0x100 << layer[1])))
        {
            color[0] = BlendAlpha(color[0], color[1], eva, evb);
        }
        else if ((mask & WIN_EFFECTS) && (bldcnt & (1 << layer[0])))
        {
            if (effect == 1)
            {
                if (layer[0] != layer[1] && (bldcnt & (0x100 << layer[1])))
                    color[0] = BlendAlpha(color[0], color[1], eva, evb);
            }
            else if (effect == 2)
            {
                color[0] = BlendBrighten(color[0], evy);
            }
            else if (effect == 3)
            {
                color[0] = BlendDarken(color[0], evy);
            }
        }

        out[i] = ToRgb888(color[0]);
    }
}

void PpuDrawLine(int line, u32 *frame)
{
    int y;

    UpdateAffineCounters();
    if (sWideView)
    {
        const s16 *halfY = sHalfY[MAP_COVER];

        for (y = 0; y < gPcFrameH; y++)
            if (halfY[y] >> 1 == line)
                DrawFrameLine(line, 0, y, &frame[y * gPcFrameW]);
    }
    else
    {
        int left = (gPcFrameW - PAGE_W) / 2;

        for (y = 0; y < gPcFrameLayout.pageScale; y++)
        {
            int frameLine = (gPcFrameH - PAGE_H) / 2 + line * gPcFrameLayout.pageScale + y;
            u32 *out = &frame[frameLine * gPcFrameW];

            DrawFrameLine(line, y, frameLine, out);
            if (!gPcFieldView.smallPage)
            {
                memset(out, 0, left * sizeof(*out));
                memset(&out[left + PAGE_W], 0, left * sizeof(*out));
            }
        }
        if (gPcFieldView.smallPage && line == SCREEN_H - 1)
            FillAroundPage(frame);
    }
    AdvanceAffineCounters();
}
