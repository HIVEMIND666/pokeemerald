// Works out the map tiles around the GBA's screen area for the wide map view.
//
// The game's tilemaps only cover the original screen. Tiles beyond it come
// straight from the map data, including the maps next to the current one, which
// can use tilesets and palettes that are not loaded in VRAM.

#include "global.h"
#include "battle_transition.h"
#include "field_camera.h"
#include "field_effect.h"
#include "fieldmap.h"
#include "global.fieldmap.h"
#include "main.h"
#include "overworld.h"
#include "palette.h"
#include "scenery.h"
#include "constants/field_effects.h"
#include "field_view.h"
#include "host.h"
#include "pc_internal.h"

#define MAX_TILESETS 24
#define TILESET_BYTES 0x4000

struct FieldView gPcFieldView;
struct FieldLayoutGfx gPcFieldLayouts[MAX_OTHER_LAYOUTS];

static const struct MapLayout *sLayouts[MAX_OTHER_LAYOUTS];
static int sNumLayouts;

// Unpacked tilesets of neighboring maps
static struct
{
    const struct Tileset *tileset;
    u8 tiles[TILESET_BYTES * 2];
} sTilesets[MAX_TILESETS];
static int sNextTileset;

extern u16 *gOverworldTilemapBuffer_Bg1;
void PcGetFieldTileOffset(u8 *x, u8 *y);

static const u8 *GetTilesetTiles(const struct Tileset *tileset)
{
    int i;

    if (!tileset->isCompressed)
        return (const u8 *)tileset->tiles;

    for (i = 0; i < MAX_TILESETS; i++)
        if (sTilesets[i].tileset == tileset)
            return sTilesets[i].tiles;

    i = sNextTileset;
    sNextTileset = (sNextTileset + 1) % MAX_TILESETS;
    memset(sTilesets[i].tiles, 0, sizeof(sTilesets[i].tiles));
    if ((tileset->tiles[0] >> 8) > sizeof(sTilesets[i].tiles))
        return sTilesets[i].tiles;
    LZ77UnCompWram(tileset->tiles, sTilesets[i].tiles);
    sTilesets[i].tileset = tileset;
    return sTilesets[i].tiles;
}

// Neighboring maps' palettes are not loaded, so fades and weather don't reach
// them. This finds what is being done to each color channel by comparing the
// loaded palettes before and after, and does the same to the others.
static void BuildColorCurves(u8 curves[3][32])
{
    int c, i;

    for (c = 0; c < 3; c++)
    {
        int sum[32] = {0}, count[32] = {0};
        int last = -1;

        for (i = 0; i < NUM_PALS_IN_PRIMARY * 16; i++)
        {
            int from = (gPlttBufferUnfaded[i] >> (c * 5)) & 31;

            if (i % 16 == 0)
                continue;
            sum[from] += (((const u16 *)gPcPltt)[i] >> (c * 5)) & 31;
            count[from]++;
        }
        for (i = 0; i < 32; i++)
        {
            int value, k;

            if (count[i] == 0)
                continue;
            value = (sum[i] + count[i] / 2) / count[i];
            curves[c][i] = value;
            for (k = last + 1; k < i; k++)
                curves[c][k] = (last < 0) ? value * k / i
                                          : curves[c][last] + (value - curves[c][last]) * (k - last) / (i - last);
            last = i;
        }
        for (i = last + 1; i < 32; i++)
            curves[c][i] = (last < 0) ? i : curves[c][last];
    }
}

static void UpdatePalettes(void)
{
    static u8 sCurves[3][32];
    int i, pal, k;

    if (sNumLayouts == 0)
        return;
    BuildColorCurves(sCurves);

    for (i = 0; i < sNumLayouts; i++)
    {
        for (pal = 0; pal < NUM_PALS_TOTAL; pal++)
        {
            const struct Tileset *tileset = (pal < NUM_PALS_IN_PRIMARY) ? sLayouts[i]->primaryTileset : sLayouts[i]->secondaryTileset;

            if (!gPcFieldLayouts[i].ownPalette[pal])
                continue;
            for (k = 0; k < 16; k++)
            {
                u16 color = tileset->palettes[pal][k];

                gPcFieldLayouts[i].palettes[pal][k] = sCurves[0][color & 31]
                                                    | (sCurves[1][(color >> 5) & 31] << 5)
                                                    | (sCurves[2][(color >> 10) & 31] << 10);
            }
        }
    }
}

// Returns the source for a layout's tiles, setting it up if it is new.
static u8 GetLayoutSource(const struct MapLayout *layout)
{
    const struct MapLayout *current = gMapHeader.mapLayout;
    struct FieldLayoutGfx *gfx;
    bool32 ownPrimary = (layout->primaryTileset != current->primaryTileset);
    bool32 ownSecondary = (layout->secondaryTileset != current->secondaryTileset);
    int i;

    if (!ownPrimary && !ownSecondary)
        return FIELD_SOURCE_VRAM;

    for (i = 0; i < sNumLayouts; i++)
        if (sLayouts[i] == layout)
            return FIELD_SOURCE_OTHER + i;
    if (sNumLayouts == MAX_OTHER_LAYOUTS)
        return FIELD_SOURCE_VRAM;

    sLayouts[sNumLayouts] = layout;
    gfx = &gPcFieldLayouts[sNumLayouts];
    gfx->tiles[0] = ownPrimary ? GetTilesetTiles(layout->primaryTileset) : NULL;
    gfx->tiles[1] = ownSecondary ? GetTilesetTiles(layout->secondaryTileset) : NULL;
    for (i = 0; i < NUM_PALS_TOTAL; i++)
        gfx->ownPalette[i] = (i < NUM_PALS_IN_PRIMARY) ? ownPrimary : ownSecondary;
    return FIELD_SOURCE_OTHER + sNumLayouts++;
}

// Looks for a position in the maps connected to this one, and then in the maps
// connected to those, which covers the corners.
static const struct MapLayout *FindConnectedBlock(const struct MapHeader *header, s32 x, s32 y, int depth, u16 *block)
{
    const struct MapConnection *connection;
    int i, pass;

    if (header->connections == NULL)
        return NULL;

    for (pass = 0; pass < depth; pass++)
    {
        for (i = 0, connection = header->connections->connections; i < header->connections->count; i++, connection++)
        {
            const struct MapHeader *other;
            const struct MapLayout *layout;
            s32 otherX = x, otherY = y;

            if (connection->direction < CONNECTION_SOUTH || connection->direction > CONNECTION_EAST)
                continue;
            other = GetMapHeaderFromConnection(connection);
            layout = other->mapLayout;

            switch (connection->direction)
            {
            case CONNECTION_SOUTH:
                otherX -= connection->offset;
                otherY -= header->mapLayout->height;
                break;
            case CONNECTION_NORTH:
                otherX -= connection->offset;
                otherY += layout->height;
                break;
            case CONNECTION_WEST:
                otherX += layout->width;
                otherY -= connection->offset;
                break;
            case CONNECTION_EAST:
                otherX -= header->mapLayout->width;
                otherY -= connection->offset;
                break;
            }

            if (pass == 0)
            {
                if (otherX >= 0 && otherY >= 0 && otherX < layout->width && otherY < layout->height)
                {
                    *block = layout->map[otherX + otherY * layout->width];
                    return layout;
                }
            }
            else
            {
                layout = FindConnectedBlock(other, otherX, otherY, depth - 1, block);
                if (layout != NULL)
                    return layout;
            }
        }
    }
    return NULL;
}

static void SetMetatile(int col, int row, const struct MapLayout *layout, u16 metatileId, u8 source)
{
    static const struct FieldTile sBlank = {0, FIELD_SOURCE_VRAM};
    const struct Tileset *tileset = layout->primaryTileset;
    const u16 *tiles;
    int bottom, top, i;

    if (metatileId >= NUM_METATILES_TOTAL)
        metatileId = 0;
    if (metatileId >= NUM_METATILES_IN_PRIMARY)
    {
        tileset = layout->secondaryTileset;
        metatileId -= NUM_METATILES_IN_PRIMARY;
    }
    tiles = &tileset->metatiles[metatileId * NUM_TILES_PER_METATILE];

    // The same layers as DrawMetatile in field_camera.c, as indices from BG1.
    switch (UNPACK_LAYER_TYPE(tileset->metatileAttributes[metatileId]))
    {
    case METATILE_LAYER_TYPE_SPLIT:
        bottom = 2;
        top = 0;
        break;
    case METATILE_LAYER_TYPE_COVERED:
        bottom = 2;
        top = 1;
        break;
    default:
        bottom = 1;
        top = 0;
        break;
    }

    for (i = 0; i < 4; i++)
    {
        int y = row * 2 + i / 2;
        int x = col * 2 + i % 2;
        struct FieldTile lower = {tiles[i], source};
        struct FieldTile upper = {tiles[i + 4], source};

        gPcFieldView.tiles[0][y][x] = sBlank;
        gPcFieldView.tiles[1][y][x] = sBlank;
        gPcFieldView.tiles[2][y][x] = sBlank;
        gPcFieldView.tiles[bottom][y][x] = lower;
        gPcFieldView.tiles[top][y][x] = upper;
    }
}

static void UseTilemap(int col, int row)
{
    int bg, i;

    for (bg = 0; bg < 3; bg++)
        for (i = 0; i < 4; i++)
            gPcFieldView.tiles[bg][row * 2 + i / 2][col * 2 + i % 2].source = FIELD_SOURCE_TILEMAP;
}

void PcUpdateFieldView(void)
{
    const struct SceneryRegion *scenery;
    s32 mapWidth, mapHeight, sceneryX, sceneryY;
    int col, row, firstCol, lastCol, firstRow, lastRow, margin;

    // The pause menu looks like the start menu on the map, if that is behind it.
    if (gPcShowFrozenPicture)
    {
        gPcFieldView.active = gPcFrozenWideView;
        gPcFieldView.fillInterface = FALSE;
        return;
    }

    gPcFieldView.active = HostWideView()
                       && (gMain.callback2 == CB2_Overworld || gMain.callback2 == CB2_OverworldBasic)
                       && gOverworldTilemapBuffer_Bg1 != NULL
                       && gMapHeader.mapLayout != NULL;
    if (!gPcFieldView.active)
        return;

    PcGetFieldTileOffset(&gPcFieldView.tileOffsetX, &gPcFieldView.tileOffsetY);
    mapWidth = gBackupMapLayout.width - MAP_OFFSET_W;
    mapHeight = gBackupMapLayout.height - MAP_OFFSET_H;
    sNumLayouts = 0;
    scenery = FindScenery(&sceneryX, &sceneryY);
    gPcFieldView.fillInterface = IsBattleTransitionActive()
                              || FieldEffectActiveListContains(FLDEFF_FIELD_MOVE_SHOW_MON);

    // With some room for the camera shaking or panning. Battle transitions can
    // slide lines of the map by a whole GBA screen.
    margin = gPcFieldView.fillInterface ? SCREEN_W / 16 + 1 : 3;
    firstCol = max(FIELD_COLS_LEFT - VIEW_EXTRA_X / 16 - margin, 0);
    lastCol = min(FIELD_COLS_LEFT + (SCREEN_W + VIEW_EXTRA_X) / 16 + margin, FIELD_COLS - 1);
    firstRow = max(FIELD_ROWS_ABOVE - VIEW_EXTRA_Y / 16 - 1, 0);
    lastRow = min(FIELD_ROWS_ABOVE + (SCREEN_H + VIEW_EXTRA_Y) / 16 + 6, FIELD_ROWS - 1);

    for (row = firstRow; row <= lastRow; row++)
    {
        for (col = firstCol; col <= lastCol; col++)
        {
            s32 viewX = col - FIELD_COLS_LEFT;
            s32 viewY = row - FIELD_ROWS_ABOVE;
            s32 gridX = gSaveBlock1Ptr->pos.x + viewX;
            s32 gridY = gSaveBlock1Ptr->pos.y + viewY;
            s32 x = gridX - MAP_OFFSET;
            s32 y = gridY - MAP_OFFSET;
            const struct MapLayout *layout = gMapHeader.mapLayout;
            u16 block;

            if (x >= 0 && y >= 0 && x < mapWidth && y < mapHeight)
            {
                // The game's tilemap has doors and other things that are drawn
                // without changing the map.
                if (viewX >= 0 && viewX < 15 && viewY >= 0 && viewY < 15)
                    UseTilemap(col, row);
                else
                    SetMetatile(col, row, layout, MapGridGetMetatileIdAt(gridX, gridY), FIELD_SOURCE_VRAM);
                continue;
            }

            layout = FindConnectedBlock(&gMapHeader, x, y, scenery != NULL ? 1 : 2, &block);
            if (layout == NULL && scenery != NULL)
                layout = FindSceneryBlock(scenery, sceneryX + x, sceneryY + y, &block);
            if (layout != NULL)
            {
                block = UNPACK_METATILE(block);
                // Most of the scenery only needs the tiles that all of a region's maps share.
                if (block < NUM_METATILES_IN_PRIMARY && layout->primaryTileset == gMapHeader.mapLayout->primaryTileset)
                    SetMetatile(col, row, layout, block, FIELD_SOURCE_VRAM);
                else
                    SetMetatile(col, row, layout, block, GetLayoutSource(layout));
            }
            else
            {
                layout = gMapHeader.mapLayout;
                block = layout->border[((gridX + 1) & 1) + (((gridY + 1) & 1) << 1)];
                SetMetatile(col, row, layout, UNPACK_METATILE(block), FIELD_SOURCE_VRAM);
            }
        }
    }
    UpdatePalettes();
}
