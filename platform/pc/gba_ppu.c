// Software version of the GBA's picture processor. Draws one scanline at a
// time so that the game's per-scanline register tricks work.

#include "global.h"
#include "host.h"
#include "pc_internal.h"

#define TRANSPARENT 0x8000

enum { LAYER_BG0, LAYER_BG1, LAYER_BG2, LAYER_BG3, LAYER_OBJ, LAYER_BACKDROP };

// Bit 5 of a window mask enables color effects, bits 0-4 the layers.
#define WIN_EFFECTS 0x20

static u16 sBgLine[4][SCREEN_W];
static u16 sObjLine[SCREEN_W];
static u8 sObjPriority[SCREEN_W];
static u8 sObjBlend[SCREEN_W];
static u8 sObjWindow[SCREEN_W];
static u8 sWindowMask[SCREEN_W];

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

void PpuStartFrame(void)
{
    int i;

    for (i = 0; i < 2; i++)
    {
        sAffine[i].lastRegX = IO32(REG_OFFSET_BG2X + i * 0x10);
        sAffine[i].lastRegY = IO32(REG_OFFSET_BG2Y + i * 0x10);
        sAffine[i].x = SignExtend28(sAffine[i].lastRegX);
        sAffine[i].y = SignExtend28(sAffine[i].lastRegY);
    }
}

static void DrawTextBg(int bg, int line)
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
    u16 *out = sBgLine[bg];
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

static void DrawAffineBg(int bg, int line)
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
    s32 x = sAffine[n].x - pb * (line % mosaicV);
    s32 y = sAffine[n].y - pd * (line % mosaicV);
    u16 *out = sBgLine[bg];
    int i;

    for (i = 0; i < SCREEN_W; i++, x += pa, y += pc)
    {
        s32 px = x >> 8;
        s32 py = y >> 8;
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
        for (i = 0; i < SCREEN_W; i++)
            out[i] = out[i - i % mosaicH];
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

static void DrawObjs(int line, u16 dispcnt)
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
        int width, height, boxW, boxH, x, y, row, col, i;
        int mosaicH = 1, mosaicV = 1;
        s32 pa = 0x100, pb = 0, pc = 0, pd = 0x100;
        u32 tile = attr2 & 0x3FF;
        u32 priority = (attr2 >> 10) & 3;
        bool32 bpp8 = (attr0 & 0x2000) != 0;

        if (!affine && (attr0 & 0x200))
            continue; // hidden

        width = sWidths[attr0 >> 14][attr1 >> 14];
        height = sHeights[attr0 >> 14][attr1 >> 14];
        boxW = width;
        boxH = height;
        if (affine && (attr0 & 0x200))
        {
            boxW *= 2;
            boxH *= 2;
        }

        // Objects wrap around the bottom of the 256-line space.
        y = attr0 & 0xFF;
        row = (line - y) & 0xFF;
        if (row >= boxH)
            continue;

        x = attr1 & 0x1FF;
        if (x >= SCREEN_W)
            x -= 512;
        if (x + boxW <= 0)
            continue;

        if (attr0 & 0x1000)
        {
            mosaicH = ((mosaic >> 8) & 0xF) + 1;
            mosaicV = (mosaic >> 12) + 1;
            row -= line % mosaicV;
            if (row < 0)
                row = 0;
        }

        if (affine)
        {
            const u16 *params = (const u16 *)gPcOam + ((attr1 >> 9) & 0x1F) * 16;

            pa = (s16)params[3];
            pb = (s16)params[7];
            pc = (s16)params[11];
            pd = (s16)params[15];
        }

        for (i = 0; i < boxW; i++)
        {
            int sx = x + i;
            int tx, ty;
            u32 addr, pixel;

            if (sx < 0 || sx >= SCREEN_W)
                continue;

            col = i;
            if (mosaicH > 1)
            {
                col -= sx % mosaicH;
                if (col < 0)
                    col = 0;
            }

            if (affine)
            {
                int dx = col - boxW / 2;
                int dy = row - boxH / 2;

                tx = ((pa * dx + pb * dy) >> 8) + width / 2;
                ty = ((pc * dx + pd * dy) >> 8) + height / 2;
                if (tx < 0 || ty < 0 || tx >= width || ty >= height)
                    continue;
            }
            else
            {
                tx = (attr1 & 0x1000) ? width - 1 - col : col;
                ty = (attr1 & 0x2000) ? height - 1 - row : row;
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

static void FillWindowH(u16 h, u8 mask)
{
    int left = h >> 8;
    int right = h & 0xFF;
    int i;

    if (left <= right)
    {
        for (i = left; i < right && i < SCREEN_W; i++)
            sWindowMask[i] = mask;
    }
    else
    {
        for (i = 0; i < right && i < SCREEN_W; i++)
            sWindowMask[i] = mask;
        for (i = left; i < SCREEN_W; i++)
            sWindowMask[i] = mask;
    }
}

static void BuildWindowMask(int line, u16 dispcnt)
{
    u16 winIn = IO16(REG_OFFSET_WININ);
    u16 winOut = IO16(REG_OFFSET_WINOUT);
    int i;

    if (!(dispcnt & (DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON)))
    {
        memset(sWindowMask, 0x3F, sizeof(sWindowMask));
        return;
    }

    memset(sWindowMask, winOut & 0x3F, sizeof(sWindowMask));

    if (dispcnt & DISPCNT_OBJWIN_ON)
        for (i = 0; i < SCREEN_W; i++)
            if (sObjWindow[i])
                sWindowMask[i] = (winOut >> 8) & 0x3F;

    if ((dispcnt & DISPCNT_WIN1_ON) && IsInWindowV(IO16(REG_OFFSET_WIN1V), line))
        FillWindowH(IO16(REG_OFFSET_WIN1H), (winIn >> 8) & 0x3F);
    if ((dispcnt & DISPCNT_WIN0_ON) && IsInWindowV(IO16(REG_OFFSET_WIN0V), line))
        FillWindowH(IO16(REG_OFFSET_WIN0H), winIn & 0x3F);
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

void PpuDrawLine(int line, u32 *out)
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

    UpdateAffineCounters();

    if (dispcnt & DISPCNT_FORCED_BLANK)
    {
        for (i = 0; i < SCREEN_W; i++)
            out[i] = 0xF8F8F8;
        AdvanceAffineCounters();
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
                DrawAffineBg(bg, line);
            else
                DrawTextBg(bg, line);
            order[numBgs++] = bg;
        }
    }

    memset(sObjPriority, 4, sizeof(sObjPriority));
    memset(sObjBlend, 0, sizeof(sObjBlend));
    memset(sObjWindow, 0, sizeof(sObjWindow));
    if (dispcnt & DISPCNT_OBJ_ON)
        DrawObjs(line, dispcnt);
    BuildWindowMask(line, dispcnt);

    for (i = 0; i < SCREEN_W; i++)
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

    AdvanceAffineCounters();
}
