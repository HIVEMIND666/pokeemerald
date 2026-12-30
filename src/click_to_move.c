// Walking with the mouse. A click picks a tile, the shortest way there is found with
// Dijkstra's algorithm, and the player then walks it as if the d-pad were held. The
// game's own collision checks decide what can be walked on.
//
// - A click on something that can't be walked on, such as a person, a sign or water,
//   takes the player next to it, turns them to it and presses the A Button.
// - A click on the player presses the A Button where they stand.
// - A click on a place that can't be reached takes them as close as possible.
// - A second click on the same place makes them run.
// - Holding the button keeps following the mouse. If there is no way to the mouse, the
//   player simply walks in its direction, which can push boulders and cross ice.

#include "global.h"
#include "bike.h"
#include "click_to_move.h"
#include "event_object_movement.h"
#include "field_camera.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "main.h"
#include "metatile_behavior.h"
#include "overworld.h"
#include "rotating_gate.h"
#include "script.h"
#include "sprite.h"
#include "constants/event_bg.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/map_types.h"
#include "constants/metatile_behaviors.h"

#define NUM_ELEVATIONS 16
#define MAX_NODES (MAX_MAP_DATA_SIZE * NUM_ELEVATIONS)
#define NO_NODE (-1)
#define MAX_PATH 1024

// In the cost of a step on normal ground
#define COST_STEP 10
#define COST_GRASS 11 // go around grass if it takes no longer
#define COST_LEDGE 100
#define COST_AVOID 400
// How much farther to walk to face a thing from the front
#define COST_FRONT 60
#define MAX_COST 0x7FFFFFFF

#define DOUBLE_CLICK_FRAMES 24
#define HOLD_FRAMES 16
#define MAX_REPLANS 12

// Ways that the player reached a node
#define NODE_DONE     (1 << 0)
#define NODE_SURFING  (1 << 1)
#define NODE_ONE_WAY  (1 << 2) // has jumped a ledge or left the water to get here
#define NODE_FINAL    (1 << 3) // the path can end but not continue here

struct Node
{
    s32 cost;
    s32 from;
    u8 direction;
    u8 flags;
};

struct Step
{
    s16 x, y; // where it starts
    u8 direction;
};

static struct Node sNodes[MAX_NODES];
static s32 sHeap[MAX_NODES * 4];
static s32 sHeapSize;

static struct
{
    bool8 active;
    bool8 running;
    bool8 interact;  // face the target and press A at the end
    bool8 push;      // walk into the target at the end, such as a door
    bool8 holding;
    bool8 crossed;   // the last step entered another map
    u8 objectId;     // the person that was clicked, or OBJECT_EVENTS_COUNT
    u8 faceDirection;
    u8 replans;
    u8 mapGroup, mapNum;
    s16 targetX, targetY;
    s16 numSteps;
    s16 endX, endY;  // of the path
    s16 lastX, lastY;
    u16 sinceClick;
    u16 held;
    u16 stuck;
    struct Step steps[MAX_PATH];
} sWalk;

static u8 sMarkerId = MAX_SPRITES;

static const u16 sDirectionKeys[] = {0, DPAD_DOWN, DPAD_UP, DPAD_LEFT, DPAD_RIGHT};

static const u32 sMarkerGfx[] = INCGFX_U32("graphics/field_effects/pics/click_marker.png", ".4bpp", "-mwidth 2 -mheight 2");

static const struct OamData sMarkerOam =
{
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = 2,
};

static const struct SpriteFrameImage sMarkerImages[] =
{
    overworld_frame(sMarkerGfx, 2, 2, 0),
    overworld_frame(sMarkerGfx, 2, 2, 1),
    overworld_frame(sMarkerGfx, 2, 2, 2),
    overworld_frame(sMarkerGfx, 2, 2, 3),
};

static const union AnimCmd sMarkerAnim_Target[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(1, 5),
    ANIMCMD_FRAME(2, 5),
    ANIMCMD_FRAME(1, 16),
    ANIMCMD_FRAME(0, 16),
    ANIMCMD_JUMP(3),
};

static const union AnimCmd sMarkerAnim_Unreachable[] =
{
    ANIMCMD_FRAME(3, 30),
    ANIMCMD_END,
};

static const union AnimCmd *const sMarkerAnims[] = {sMarkerAnim_Target, sMarkerAnim_Unreachable};

static void SpriteCB_Marker(struct Sprite *sprite);

// Uses the player's palette, which is always loaded on the map.
static const struct SpriteTemplate sMarkerTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_NONE,
    .oam = &sMarkerOam,
    .anims = sMarkerAnims,
    .images = sMarkerImages,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Marker,
};

#define sUnreachable data[0]

static bool32 MarkerExists(void)
{
    return sMarkerId < MAX_SPRITES && gSprites[sMarkerId].inUse && gSprites[sMarkerId].callback == SpriteCB_Marker;
}

static void SpriteCB_Marker(struct Sprite *sprite)
{
    if (sprite->sUnreachable ? sprite->animEnded : !sWalk.active)
        DestroySprite(sprite);
}

static void ShowMarker(s32 x, s32 y, bool32 unreachable)
{
    struct Sprite *sprite;
    s16 spriteX, spriteY;

    if (MarkerExists())
        DestroySprite(&gSprites[sMarkerId]);
    SetSpritePosToMapCoords(x, y, &spriteX, &spriteY);
    sMarkerId = CreateWorldSpriteAtEnd(&sMarkerTemplate, spriteX + 8, spriteY + 8, 0xFF);
    if (sMarkerId == MAX_SPRITES)
        return;
    sprite = &gSprites[sMarkerId];
    sprite->coordOffsetEnabled = TRUE;
    sprite->oam.priority = 2;
    sprite->sUnreachable = unreachable;
    StartSpriteAnim(sprite, unreachable);
}

static struct ObjectEvent *GetPlayer(void)
{
    return &gObjectEvents[gPlayerAvatar.objectEventId];
}

// Finds the path

static s32 GetNode(s32 x, s32 y, u32 elevation)
{
    return (y * gBackupMapLayout.width + x) * NUM_ELEVATIONS + elevation;
}

static void GetNodeCoords(s32 node, s32 *x, s32 *y)
{
    *x = node / NUM_ELEVATIONS % gBackupMapLayout.width;
    *y = node / NUM_ELEVATIONS / gBackupMapLayout.width;
}

static void PushHeap(s32 node)
{
    s32 i = sHeapSize;

    if (sHeapSize == ARRAY_COUNT(sHeap))
        return;
    sHeapSize++;
    while (i > 0 && sNodes[sHeap[(i - 1) / 2]].cost > sNodes[node].cost)
    {
        sHeap[i] = sHeap[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    sHeap[i] = node;
}

static s32 PopHeap(void)
{
    s32 top = sHeap[0];
    s32 last = sHeap[--sHeapSize];
    s32 i = 0;

    while (i * 2 + 1 < sHeapSize)
    {
        s32 child = i * 2 + 1;

        if (child + 1 < sHeapSize && sNodes[sHeap[child + 1]].cost < sNodes[sHeap[child]].cost)
            child++;
        if (sNodes[sHeap[child]].cost >= sNodes[last].cost)
            break;
        sHeap[i] = sHeap[child];
        i = child;
    }
    sHeap[i] = last;
    return top;
}

static void AddNode(s32 from, s32 x, s32 y, u32 elevation, u8 direction, s32 cost, u8 flags)
{
    s32 index = GetNode(x, y, elevation);
    struct Node *node = &sNodes[index];

    if (node->flags & NODE_DONE)
        return;
    cost += sNodes[from].cost;
    // Of two ways that are as long, take the one with fewer turns.
    if (cost > node->cost || (cost == node->cost && sNodes[from].direction != direction))
        return;
    if (cost < node->cost)
    {
        node->cost = cost;
        PushHeap(index);
    }
    node->from = from;
    node->direction = direction;
    node->flags = flags;
}

// What ObjectEventUpdateElevation does
static u32 GetElevationAfterStep(u32 elevation, s32 fromX, s32 fromY, s32 x, s32 y)
{
    u32 from = MapGridGetElevationAt(fromX, fromY);
    u32 to = MapGridGetElevationAt(x, y);

    if (from == ELEVATION_MULTI_LEVEL || to == ELEVATION_MULTI_LEVEL)
        return elevation;
    return to;
}

static bool32 HasWarp(s32 x, s32 y)
{
    s32 i;

    for (i = 0; i < gMapHeader.events->warpCount; i++)
        if (gMapHeader.events->warps[i].x + MAP_OFFSET == x && gMapHeader.events->warps[i].y + MAP_OFFSET == y)
            return TRUE;
    return FALSE;
}

static u8 GetArrowWarpDirection(s32 x, s32 y)
{
    u8 behavior = MapGridGetMetatileBehaviorAt(x, y);

    if (!HasWarp(x, y))
        return DIR_NONE;
    if (MetatileBehavior_IsSouthArrowWarp(behavior))
        return DIR_SOUTH;
    if (MetatileBehavior_IsNorthArrowWarp(behavior))
        return DIR_NORTH;
    if (MetatileBehavior_IsWestArrowWarp(behavior))
        return DIR_WEST;
    if (MetatileBehavior_IsEastArrowWarp(behavior))
        return DIR_EAST;
    return DIR_NONE;
}

static bool32 IsHole(u8 behavior)
{
    return MetatileBehavior_IsCrackedFloorHole(behavior) || MetatileBehavior_IsBattlePyramidWarp(behavior);
}

// Adds the node that a step leads to, if the step is possible.
static void TryStep(struct ObjectEvent *probe, s32 from, s32 fromX, s32 fromY, u8 direction)
{
    bool32 onBike = (gPlayerAvatar.flags & (PLAYER_AVATAR_FLAG_MACH_BIKE | PLAYER_AVATAR_FLAG_ACRO_BIKE)) != 0;
    u32 elevation = from % NUM_ELEVATIONS;
    u8 flags = sNodes[from].flags & (NODE_SURFING | NODE_ONE_WAY);
    s32 cost = COST_STEP;
    s16 x = fromX, y = fromY;
    u8 behavior, collision;

    MoveCoords(direction, &x, &y);
    if (x < 0 || y < 0 || x >= gBackupMapLayout.width || y >= gBackupMapLayout.height)
        return;
    behavior = MapGridGetMetatileBehaviorAt(x, y);

    if (onBike)
    {
        // Rails can only be ridden along.
        if (MetatileBehavior_IsVerticalRail(probe->currentMetatileBehavior) && direction >= DIR_WEST)
            return;
        if (MetatileBehavior_IsHorizontalRail(probe->currentMetatileBehavior) && direction < DIR_WEST)
            return;
        if (MetatileBehavior_IsRunningDisallowed(behavior)
         || (MetatileBehavior_IsFortreeBridge(behavior) && !(elevation & 1)))
            return;
    }
    if (MetatileBehavior_IsBumpySlope(behavior) || MetatileBehavior_IsIsolatedVerticalRail(behavior)
     || MetatileBehavior_IsIsolatedHorizontalRail(behavior)
     || (MetatileBehavior_IsVerticalRail(behavior) && (!onBike || direction >= DIR_WEST))
     || (MetatileBehavior_IsHorizontalRail(behavior) && (!onBike || direction < DIR_WEST)))
        return;

    if (GetLedgeJumpDirection(x, y, direction) != DIR_NONE)
    {
        s16 ledgeX = x, ledgeY = y;

        MoveCoords(direction, &x, &y);
        if (x < 0 || y < 0 || x >= gBackupMapLayout.width || y >= gBackupMapLayout.height || MapGridGetCollisionAt(x, y))
            return;
        AddNode(from, x, y, GetElevationAfterStep(elevation, ledgeX, ledgeY, x, y), direction, COST_LEDGE, flags | NODE_ONE_WAY);
        return;
    }

    collision = GetCollisionAtCoords(probe, x, y, direction);
    if (collision == COLLISION_ELEVATION_MISMATCH && (flags & NODE_SURFING)
     && MapGridGetElevationAt(x, y) == ELEVATION_DEFAULT
     && GetObjectEventIdByPosition(x, y, ELEVATION_DEFAULT) == OBJECT_EVENTS_COUNT)
    {
        flags = (flags & ~NODE_SURFING) | NODE_ONE_WAY;
        collision = COLLISION_NONE;
    }
    if (collision != COLLISION_NONE || CheckForRotatingGatePuzzleCollisionWithoutAnimation(direction, x, y))
        return;

    if (x == sWalk.targetX && y == sWalk.targetY)
    {
        flags |= NODE_FINAL;
    }
    else
    {
        // Only fall, slide or leave the map if that is where the player wants to go.
        if (IsHole(behavior) || (HasWarp(x, y) && GetArrowWarpDirection(x, y) == DIR_NONE))
            return;
        if (MetatileBehavior_IsCrackedFloor(behavior))
            cost = COST_AVOID;
        else if (MetatileBehavior_IsForcedMovementTile(behavior))
            return;
        else if (MetatileBehavior_IsLandWildEncounter(behavior) && MetatileBehavior_IsPokeGrass(behavior))
            cost = COST_GRASS;
    }
    AddNode(from, x, y, GetElevationAfterStep(elevation, fromX, fromY, x, y), direction, cost, flags);
}

// Finds the shortest way from the player to everywhere.
static void FindPaths(void)
{
    struct ObjectEvent *player = GetPlayer();
    struct ObjectEvent probe = *player;
    s32 count = min(gBackupMapLayout.width * gBackupMapLayout.height * NUM_ELEVATIONS, MAX_NODES);
    s32 start = GetNode(player->currentCoords.x, player->currentCoords.y, player->currentElevation);
    s32 i;

    for (i = 0; i < count; i++)
    {
        sNodes[i].cost = MAX_COST;
        sNodes[i].from = NO_NODE;
        sNodes[i].flags = 0;
    }
    if (start < 0 || start >= count)
        return;
    sNodes[start].cost = 0;
    sNodes[start].direction = player->movementDirection;
    if (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_SURFING)
        sNodes[start].flags = NODE_SURFING;
    sHeapSize = 0;
    PushHeap(start);

    // Stands where the player would be after each step.
    probe.trackedByCamera = FALSE;
    probe.localId = LOCALID_NONE;
    while (sHeapSize != 0)
    {
        s32 node = PopHeap();
        s32 x, y;
        u8 direction;

        if (sNodes[node].flags & NODE_DONE)
            continue;
        sNodes[node].flags |= NODE_DONE;
        if (sNodes[node].flags & NODE_FINAL)
            continue;
        GetNodeCoords(node, &x, &y);
        probe.currentCoords.x = probe.previousCoords.x = x;
        probe.currentCoords.y = probe.previousCoords.y = y;
        probe.currentElevation = node % NUM_ELEVATIONS;
        probe.currentMetatileBehavior = MapGridGetMetatileBehaviorAt(x, y);
        for (direction = DIR_SOUTH; direction <= DIR_EAST; direction++)
            TryStep(&probe, node, x, y, direction);
    }
}

// Returns the best way to stand on a tile.
static s32 GetBestNode(s32 x, s32 y)
{
    s32 best = NO_NODE;
    s32 elevation;

    if (x < 0 || y < 0 || x >= gBackupMapLayout.width || y >= gBackupMapLayout.height)
        return NO_NODE;
    for (elevation = 0; elevation < NUM_ELEVATIONS; elevation++)
    {
        s32 node = GetNode(x, y, elevation);

        if (sNodes[node].cost != MAX_COST && (best == NO_NODE || sNodes[node].cost < sNodes[best].cost))
            best = node;
    }
    return best;
}

static s32 GetNearestNode(s32 targetX, s32 targetY)
{
    s32 count = min(gBackupMapLayout.width * gBackupMapLayout.height * NUM_ELEVATIONS, MAX_NODES);
    s32 best = NO_NODE, bestDistance = 0;
    s32 i;

    for (i = 0; i < count; i++)
    {
        s32 x, y, distance;

        if (sNodes[i].cost == MAX_COST || (sNodes[i].flags & NODE_ONE_WAY))
            continue;
        GetNodeCoords(i, &x, &y);
        distance = (x - targetX) * (x - targetX) + (y - targetY) * (y - targetY);
        if (best == NO_NODE || distance < bestDistance || (distance == bestDistance && sNodes[i].cost < sNodes[best].cost))
        {
            best = i;
            bestDistance = distance;
        }
    }
    return best;
}

// Returns the direction that something has to be used from, or DIR_NONE if any will do.
static u8 GetRequiredDirection(s32 x, s32 y)
{
    static const u8 sDirections[] =
    {
        [BG_EVENT_PLAYER_FACING_NORTH] = DIR_NORTH,
        [BG_EVENT_PLAYER_FACING_SOUTH] = DIR_SOUTH,
        [BG_EVENT_PLAYER_FACING_EAST] = DIR_EAST,
        [BG_EVENT_PLAYER_FACING_WEST] = DIR_WEST,
    };
    s32 i;

    for (i = 0; i < gMapHeader.events->bgEventCount; i++)
    {
        const struct BgEvent *event = &gMapHeader.events->bgEvents[i];

        if (event->x + MAP_OFFSET != x || event->y + MAP_OFFSET != y)
            continue;
        if (event->kind == BG_EVENT_SECRET_BASE)
            return DIR_NORTH;
        if (event->kind < ARRAY_COUNT(sDirections))
            return sDirections[event->kind];
    }
    return DIR_NONE;
}

// Finds where to stand to use something, and which way to look.
static s32 GetNodeBeside(s32 x, s32 y, u8 *faceDirection)
{
    u8 required = GetRequiredDirection(x, y);
    s32 best = NO_NODE, bestCost = MAX_COST;
    u8 direction;

    for (direction = DIR_SOUTH; direction <= DIR_EAST; direction++)
    {
        s16 besideX = x, besideY = y;
        s32 node, cost;

        if (required != DIR_NONE && direction != required)
            continue;
        MoveCoords(GetOppositeDirection(direction), &besideX, &besideY);
        node = GetBestNode(besideX, besideY);
        // People can be talked to over a counter.
        if (node == NO_NODE && sWalk.objectId != OBJECT_EVENTS_COUNT
         && MetatileBehavior_IsCounter(MapGridGetMetatileBehaviorAt(besideX, besideY)))
        {
            MoveCoords(GetOppositeDirection(direction), &besideX, &besideY);
            node = GetBestNode(besideX, besideY);
        }
        if (node == NO_NODE || (sNodes[node].flags & NODE_FINAL))
            continue;
        cost = sNodes[node].cost;
        // Most things have to be used from the front.
        if (direction != DIR_NORTH && sWalk.objectId == OBJECT_EVENTS_COUNT)
            cost += COST_FRONT;
        if (cost < bestCost)
        {
            best = node;
            bestCost = cost;
            *faceDirection = direction;
        }
    }
    return best;
}

static bool32 IsWater(s32 x, s32 y)
{
    return MetatileBehavior_IsSurfableWaterOrUnderwater(MapGridGetMetatileBehaviorAt(x, y));
}

// Finds the place on the shore that is closest to a place on the water, to surf from.
static s32 GetNodeOnShore(s32 targetX, s32 targetY, u8 *faceDirection)
{
    s32 count = min(gBackupMapLayout.width * gBackupMapLayout.height * NUM_ELEVATIONS, MAX_NODES);
    s32 best = NO_NODE, bestDistance = 0;
    s32 i;

    for (i = 0; i < count; i++)
    {
        u8 direction;

        if (sNodes[i].cost == MAX_COST || (sNodes[i].flags & (NODE_ONE_WAY | NODE_SURFING)))
            continue;
        for (direction = DIR_SOUTH; direction <= DIR_EAST; direction++)
        {
            s32 nodeX, nodeY, distance;
            s16 x, y;

            GetNodeCoords(i, &nodeX, &nodeY);
            x = nodeX;
            y = nodeY;
            MoveCoords(direction, &x, &y);
            if (!IsWater(x, y))
                continue;
            distance = (x - targetX) * (x - targetX) + (y - targetY) * (y - targetY);
            if (best == NO_NODE || distance < bestDistance || (distance == bestDistance && sNodes[i].cost < sNodes[best].cost))
            {
                best = i;
                bestDistance = distance;
                *faceDirection = direction;
            }
        }
    }
    return best;
}

static bool32 MakeSteps(s32 end)
{
    s32 node, i, x, y;

    sWalk.numSteps = 0;
    for (node = end; sNodes[node].from != NO_NODE; node = sNodes[node].from)
        sWalk.numSteps++;
    if (sWalk.numSteps > MAX_PATH)
        return FALSE;
    GetNodeCoords(end, &x, &y);
    sWalk.endX = x;
    sWalk.endY = y;
    for (node = end, i = sWalk.numSteps - 1; i >= 0; i--)
    {
        GetNodeCoords(sNodes[node].from, &x, &y);
        sWalk.steps[i].x = x;
        sWalk.steps[i].y = y;
        sWalk.steps[i].direction = sNodes[node].direction;
        node = sNodes[node].from;
    }
    return TRUE;
}

// Plans the way to the target. Returns FALSE if the target can't be reached, and then
// the way leads as close to it as possible.
static bool32 PlanPath(void)
{
    struct ObjectEvent *player = GetPlayer();
    u8 behavior = MapGridGetMetatileBehaviorAt(sWalk.targetX, sWalk.targetY);
    bool32 reachable = TRUE;
    s32 node;

    sWalk.interact = sWalk.push = FALSE;
    sWalk.crossed = FALSE;
    sWalk.numSteps = 0;
    sWalk.endX = player->currentCoords.x;
    sWalk.endY = player->currentCoords.y;
    if (player->currentCoords.x == sWalk.targetX && player->currentCoords.y == sWalk.targetY)
    {
        sWalk.faceDirection = GetArrowWarpDirection(sWalk.targetX, sWalk.targetY);
        sWalk.push = (sWalk.faceDirection != DIR_NONE);
        return TRUE;
    }

    FindPaths();
    node = GetBestNode(sWalk.targetX, sWalk.targetY);
    if (node != NO_NODE)
    {
        // Leaving through an exit takes one more step off the map.
        sWalk.faceDirection = GetArrowWarpDirection(sWalk.targetX, sWalk.targetY);
        sWalk.push = (sWalk.faceDirection != DIR_NONE);
    }
    else
    {
        node = GetNodeBeside(sWalk.targetX, sWalk.targetY, &sWalk.faceDirection);
        if (node == NO_NODE && !(gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_SURFING) && IsWater(sWalk.targetX, sWalk.targetY))
            node = GetNodeOnShore(sWalk.targetX, sWalk.targetY, &sWalk.faceDirection);
        if (node != NO_NODE)
        {
            sWalk.interact = TRUE;
            // Doors open when the player walks into them.
            if (sWalk.objectId == OBJECT_EVENTS_COUNT && HasWarp(sWalk.targetX, sWalk.targetY)
             && MetatileBehavior_IsDoor(behavior) && sWalk.faceDirection == DIR_NORTH)
            {
                sWalk.interact = FALSE;
                sWalk.push = TRUE;
            }
        }
        else
        {
            node = GetNearestNode(sWalk.targetX, sWalk.targetY);
            reachable = FALSE;
        }
    }
    if (node == NO_NODE || !MakeSteps(node))
    {
        sWalk.numSteps = 0;
        sWalk.endX = player->currentCoords.x;
        sWalk.endY = player->currentCoords.y;
        sWalk.interact = sWalk.push = FALSE;
        reachable = FALSE;
    }
    return reachable;
}

// Follows the path

static void StopWalk(void)
{
    sWalk.active = FALSE;
    sWalk.running = FALSE;
}

static void StartWalk(s32 x, s32 y)
{
    s32 i;

    sWalk.active = TRUE;
    sWalk.targetX = x;
    sWalk.targetY = y;
    sWalk.replans = 0;
    sWalk.stuck = 0;
    sWalk.mapGroup = gSaveBlock1Ptr->location.mapGroup;
    sWalk.mapNum = gSaveBlock1Ptr->location.mapNum;
    sWalk.objectId = OBJECT_EVENTS_COUNT;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        const struct ObjectEvent *object = &gObjectEvents[i];

        if (object->active && !object->isPlayer && !object->invisible && i != gPlayerAvatar.objectEventId
         && object->currentCoords.x == x && object->currentCoords.y == y)
            sWalk.objectId = i;
    }
}

// Finds the tile under the mouse. The upper half of a person counts too, because
// people are taller than their tile.
static bool32 GetTileUnderMouse(s32 *tileX, s32 *tileY, bool32 findPeople)
{
    s16 originX, originY;
    int x, y;
    s32 i;

    if (!PcMouseGetMapPos(&x, &y))
        return FALSE;
    SetSpritePosToMapCoords(0, 0, &originX, &originY);
    x -= originX + gSpriteCoordOffsetX;
    y -= originY + gSpriteCoordOffsetY;
    *tileX = x >> 4;
    *tileY = y >> 4;
    if (!findPeople)
        return TRUE;

    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
        if (gObjectEvents[i].active && gObjectEvents[i].currentCoords.x == *tileX && gObjectEvents[i].currentCoords.y == *tileY)
            return TRUE;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        const struct ObjectEvent *object = &gObjectEvents[i];

        if (object->active && !object->invisible && object->currentCoords.x == *tileX && object->currentCoords.y == *tileY + 1
         && GetObjectEventGraphicsInfo(object->graphicsId)->height > 16 && (y & 15) >= 4)
        {
            (*tileY)++;
            break;
        }
    }
    return TRUE;
}

static void HandleClick(u16 *newKeys)
{
    const struct ObjectEvent *player = GetPlayer();
    bool32 again;
    s32 x, y;

    if (!GetTileUnderMouse(&x, &y, TRUE))
        return;
    sWalk.holding = TRUE;
    sWalk.held = 0;
    if (x == player->currentCoords.x && y == player->currentCoords.y)
    {
        StopWalk();
        // Standing on an exit, a click on it leaves.
        if (GetArrowWarpDirection(x, y) != DIR_NONE)
        {
            StartWalk(x, y);
            PlanPath();
            return;
        }
        *newKeys |= A_BUTTON;
        if (gMapHeader.mapType == MAP_TYPE_UNDERWATER)
            *newKeys |= B_BUTTON; // to come up
        return;
    }

    again = sWalk.active && sWalk.sinceClick < DOUBLE_CLICK_FRAMES
         && abs(x - sWalk.targetX) <= 1 && abs(y - sWalk.targetY) <= 1;
    sWalk.sinceClick = 0;
    if (again)
    {
        sWalk.running = TRUE;
        return;
    }
    StopWalk();
    StartWalk(x, y);
    ShowMarker(x, y, !PlanPath());
}

// Returns the direction to walk in while the button is held, if there is no path.
static u8 FollowHeldMouse(void)
{
    const struct ObjectEvent *player = GetPlayer();
    s32 x, y, dx, dy;

    if (!GetTileUnderMouse(&x, &y, FALSE))
        return DIR_NONE;
    dx = x - player->currentCoords.x;
    dy = y - player->currentCoords.y;
    if (dx == 0 && dy == 0)
    {
        StopWalk();
        return DIR_NONE;
    }
    if (!sWalk.active || x != sWalk.targetX || y != sWalk.targetY)
    {
        StartWalk(x, y);
        // Being held isn't a click, so don't use anything.
        if (PlanPath() && !sWalk.interact && !sWalk.push)
        {
            ShowMarker(x, y, FALSE);
            return DIR_NONE;
        }
        StopWalk();
    }
    else
    {
        return DIR_NONE;
    }
    if (abs(dx) > abs(dy))
        return dx < 0 ? DIR_WEST : DIR_EAST;
    return dy < 0 ? DIR_NORTH : DIR_SOUTH;
}

// Whether to let go of the d-pad to stop in time. A Mach Bike rolls on for as many
// tiles as its speed.
static bool32 ShouldBrake(s32 step)
{
    s32 left = sWalk.numSteps - step;
    s32 next = gPlayerAvatar.bikeFrameCounter + (gPlayerAvatar.bikeFrameCounter >> 1);
    s32 i;

    if (!(gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_MACH_BIKE) || next <= left - 1)
        return FALSE;
    // From a standstill, the first tile is slow again.
    if (gPlayerAvatar.bikeSpeed == PLAYER_SPEED_STANDING)
        return gPlayerAvatar.bikeFrameCounter != 0;
    // Too fast to stop there. Roll past, and then come back slowly.
    if (gPlayerAvatar.bikeSpeed > left)
        return TRUE;
    for (i = step; i < sWalk.numSteps && i < step + gPlayerAvatar.bikeSpeed; i++)
        if (sWalk.steps[i].direction != GetPlayerMovementDirection())
            return FALSE;
    return TRUE;
}

// Turns to the target, and then uses it or walks into it.
static u16 FinishWalk(u16 *newKeys)
{
    u8 direction = sWalk.faceDirection;

    // Still rolling. If the bike rolls past, it comes back.
    if ((gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_MACH_BIKE) && gPlayerAvatar.bikeSpeed != PLAYER_SPEED_STANDING)
        return 0;
    if (!sWalk.interact && !sWalk.push)
    {
        StopWalk();
        return 0;
    }
    // Come to a stop first, so that the player turns without bumping into it.
    if (gPlayerAvatar.runningState == MOVING && !sWalk.push)
        return 0;
    if (GetPlayerFacingDirection() != direction)
        return sDirectionKeys[direction];
    if (sWalk.push)
    {
        // The warp stops the walk. Give up if there was none.
        if (++sWalk.stuck > 30)
            StopWalk();
        return sDirectionKeys[direction];
    }
    *newKeys |= A_BUTTON;
    StopWalk();
    return 0;
}

// Returns the buttons that make the next step.
static u16 ContinueWalk(u16 *newKeys)
{
    const struct ObjectEvent *player = GetPlayer();
    s32 x = player->currentCoords.x;
    s32 y = player->currentCoords.y;
    s32 step;
    bool32 replan = FALSE;

    // Follow a person who walks away.
    if (sWalk.objectId != OBJECT_EVENTS_COUNT)
    {
        const struct ObjectEvent *object = &gObjectEvents[sWalk.objectId];

        if (!object->active)
        {
            StopWalk();
            return 0;
        }
        if (object->currentCoords.x != sWalk.targetX || object->currentCoords.y != sWalk.targetY)
        {
            sWalk.targetX = object->currentCoords.x;
            sWalk.targetY = object->currentCoords.y;
            replan = TRUE;
        }
    }

    if (x != sWalk.lastX || y != sWalk.lastY)
    {
        sWalk.lastX = x;
        sWalk.lastY = y;
        sWalk.stuck = 0;
    }

    for (step = 0; step < sWalk.numSteps; step++)
        if (sWalk.steps[step].x == x && sWalk.steps[step].y == y)
            break;
    // Neither on the way nor at its end, such as after a bike rolled too far.
    if (step == sWalk.numSteps && (x != sWalk.endX || y != sWalk.endY))
        replan = TRUE;
    if (sWalk.crossed)
        replan = TRUE;

    if (!replan && step < sWalk.numSteps)
    {
        s16 nextX = x, nextY = y;

        MoveCoords(sWalk.steps[step].direction, &nextX, &nextY);
        // Someone may have walked into the way.
        if (GetCollisionAtCoords(GetPlayer(), nextX, nextY, sWalk.steps[step].direction) == COLLISION_OBJECT_EVENT)
            replan = TRUE;
        // Turning and landing take time, but not this long.
        else if (++sWalk.stuck > 60)
            replan = TRUE;
    }

    if (replan)
    {
        if (++sWalk.replans > MAX_REPLANS && sWalk.objectId == OBJECT_EVENTS_COUNT && !sWalk.crossed)
        {
            StopWalk();
            return 0;
        }
        sWalk.stuck = 0;
        PlanPath();
        step = 0;
    }

    if (step >= sWalk.numSteps)
        return FinishWalk(newKeys);
    if (ShouldBrake(step))
        return 0;
    return sDirectionKeys[sWalk.steps[step].direction];
}

void ClickToMove(u16 *newKeys, u16 *heldKeys)
{
    u8 behavior;

    if (PcGetSetting(PC_SETTING_CONTROLS) != PC_CONTROLS_MOUSE)
    {
        StopWalk();
        return;
    }
    if (sWalk.sinceClick < 0xFFFF)
        sWalk.sinceClick++;
    if (!PcMouseHeld())
        sWalk.holding = FALSE;

    if (ArePlayerFieldControlsLocked())
    {
        // Getting on land locks the controls for a moment, and so do scripts.
        if (!gPlayerAvatar.preventStep || !(gPlayerAvatar.flags & (PLAYER_AVATAR_FLAG_SURFING | PLAYER_AVATAR_FLAG_ON_FOOT)))
            StopWalk();
        sWalk.holding = FALSE;
        return;
    }
    if (sWalk.active && (sWalk.mapGroup != gSaveBlock1Ptr->location.mapGroup || sWalk.mapNum != gSaveBlock1Ptr->location.mapNum))
        StopWalk();
    // A gamepad takes over.
    if (*heldKeys & DPAD_ANY)
    {
        StopWalk();
        return;
    }

    if (PcMouseClicked())
        HandleClick(newKeys);

    // Paths start and end in the middle of a tile.
    if (gPlayerAvatar.tileTransitionState == T_TILE_TRANSITION || gPlayerAvatar.preventStep)
        return;
    // Ice and currents take the player along. Don't walk back afterwards.
    behavior = GetPlayer()->currentMetatileBehavior;
    if (sWalk.active && (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_FORCED_MOVE)
     && MetatileBehavior_IsForcedMovementTile(behavior) && !MetatileBehavior_IsCrackedFloor(behavior))
        StopWalk();

    if (sWalk.holding && ++sWalk.held > HOLD_FRAMES)
    {
        u8 direction = FollowHeldMouse();

        if (direction != DIR_NONE)
        {
            *heldKeys |= sDirectionKeys[direction];
            return;
        }
    }
    if (sWalk.active)
        *heldKeys |= ContinueWalk(newKeys);
}

bool32 ClickToMoveIsRunning(void)
{
    return sWalk.active && sWalk.running;
}

void ClickToMoveChangeMap(s32 x, s32 y)
{
    if (!sWalk.active)
        return;
    sWalk.targetX -= x;
    sWalk.targetY -= y;
    sWalk.crossed = TRUE;
    sWalk.mapGroup = gSaveBlock1Ptr->location.mapGroup;
    sWalk.mapNum = gSaveBlock1Ptr->location.mapNum;
}
