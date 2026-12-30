#include "global.h"
#include "overworld.h"
#include "scenery.h"
#include "constants/layouts.h"
#include "constants/maps.h"

extern const struct MapLayout *const gMapLayouts[];

// The land and sea around a region's maps, drawn by tools/scenery. It has its own
// coordinates, in which every map of the region has a fixed place.
struct SceneryMap
{
    u8 group;
    u8 num;
    s16 x;
    s16 y;
};

struct SceneryRegion
{
    s16 width;
    s16 height;
    int numMaps;
    const struct SceneryMap *maps;
    const u8 *cells;      // indices into metatiles, 0 for none
    const u16 *metatiles; // with an index into sources in the top 6 bits
    u16 sources[4];       // layouts with the tilesets to use
};

#include "data/scenery.h"

// Finds the scenery around the current map, and the map's place in it.
const struct SceneryRegion *FindScenery(s32 *mapX, s32 *mapY)
{
    static const struct SceneryRegion *sRegion;
    static const struct SceneryMap *sMap;
    static s16 sGroup = -1, sNum = -1;
    int i, j;

    if (sGroup != gSaveBlock1Ptr->location.mapGroup || sNum != gSaveBlock1Ptr->location.mapNum)
    {
        sGroup = gSaveBlock1Ptr->location.mapGroup;
        sNum = gSaveBlock1Ptr->location.mapNum;
        sRegion = NULL;
        for (i = 0; i < ARRAY_COUNT(sSceneryRegions) && sRegion == NULL; i++)
        {
            for (j = 0; j < sSceneryRegions[i].numMaps; j++)
            {
                sMap = &sSceneryRegions[i].maps[j];
                if (sMap->group == sGroup && sMap->num == sNum)
                {
                    sRegion = &sSceneryRegions[i];
                    break;
                }
            }
        }
    }
    if (sRegion != NULL)
    {
        *mapX = sMap->x;
        *mapY = sMap->y;
    }
    return sRegion;
}

// Looks for a position in the region's maps that aren't connected to this one,
// and then in the scenery around them.
const struct MapLayout *FindSceneryBlock(const struct SceneryRegion *region, s32 x, s32 y, u16 *block)
{
    const struct MapLayout *layout;
    int i;
    u16 cell;

    if (x < 0 || y < 0 || x >= region->width || y >= region->height)
        return NULL;
    cell = region->metatiles[region->cells[x + y * region->width]];
    if (cell != 0)
    {
        *block = cell & MAPGRID_METATILE_ID_MASK;
        return gMapLayouts[region->sources[cell >> 10] - 1];
    }
    for (i = 0; i < region->numMaps; i++)
    {
        const struct SceneryMap *map = &region->maps[i];

        if (x < map->x || y < map->y)
            continue;
        layout = Overworld_GetMapHeaderByGroupAndId(map->group, map->num)->mapLayout;
        if (x < map->x + layout->width && y < map->y + layout->height)
        {
            *block = layout->map[(x - map->x) + (y - map->y) * layout->width];
            return layout;
        }
    }
    return NULL;
}
