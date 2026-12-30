#ifndef GUARD_SCENERY_H
#define GUARD_SCENERY_H

struct SceneryRegion;

const struct SceneryRegion *FindScenery(s32 *mapX, s32 *mapY);
const struct MapLayout *FindSceneryBlock(const struct SceneryRegion *region, s32 x, s32 y, u16 *block);

#endif // GUARD_SCENERY_H
