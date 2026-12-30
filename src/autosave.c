#include "global.h"
#include "autosave.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "field_player_avatar.h"
#include "field_specials.h"
#include "fieldmap.h"
#include "link.h"
#include "main.h"
#include "menu.h"
#include "metatile_behavior.h"
#include "overworld.h"
#include "palette.h"
#include "safari_zone.h"
#include "save.h"
#include "script.h"
#include "text_window.h"
#include "trig.h"
#include "constants/battle_pyramid.h"

// Saves the game by itself while the player walks around, and shows a small
// sign when it did. The save goes to a file of its own: see WriteAutosave.

// How long after the last save the next one comes, in frames. The first is for
// when the player has been in a battle or has gone somewhere else since then.
#define DELAY_AFTER_EVENT (60 * 60)
#define DELAY_MAX         (3 * 60 * 60)

// The sign: a window with a Poké Ball that closes and rocks, as when it has
// caught something. It slides in from the top like the names of places do.
#define SIGN_WIDTH       96
#define SIGN_HEIGHT      32
#define SIGN_SLIDE_SPEED 2
#define SIGN_SLIDE_TIME  (SIGN_HEIGHT / SIGN_SLIDE_SPEED)
#define SIGN_CLOSE_TIME  (SIGN_SLIDE_TIME + 12)
#define SIGN_ROCK_START  (SIGN_CLOSE_TIME + 14)
#define SIGN_ROCK_LENGTH 24
#define SIGN_ROCK_END    (SIGN_ROCK_START + SIGN_ROCK_LENGTH * 2)
#define SIGN_LEAVE_TIME  (SIGN_ROCK_END + 50)
#define SIGN_END_TIME    (SIGN_LEAVE_TIME + SIGN_SLIDE_TIME)

#define BALL_SIZE 16
#define BALL_X    10
#define BALL_Y    8
#define TEXT_X    29
#define TEXT_Y    9
#define TEXT_WIDTH 64

static const u8 sBall_Gfx[] = INCGFX_U8("graphics/balls/poke.png", ".4bpp");
static const u16 sBall_Pal[] = INCGFX_U16("graphics/balls/poke.png", ".gbapal");
static const u8 sText_Gfx[] = INCGFX_U8("graphics/interface/autosaved.png", ".4bpp");

static u32 sFramesSinceSave;
static bool8 sSomethingHappened;
static s8 sMapGroup;
static s8 sMapNum;
static bool8 sSignShown;
static u16 sSignTimer;
static u16 sSign[SIGN_WIDTH * SIGN_HEIGHT];

// Starts the wait for the next autosave, after any kind of save or load.
void ResetAutosaveTimer(void)
{
    sFramesSinceSave = 0;
    sSomethingHappened = FALSE;
    sMapGroup = gSaveBlock1Ptr->location.mapGroup;
    sMapNum = gSaveBlock1Ptr->location.mapNum;
}

static u8 GetPixel(const u8 *tiles, u32 widthInTiles, u32 x, u32 y)
{
    const u8 *tile = &tiles[((y / 8) * widthInTiles + x / 8) * TILE_SIZE_4BPP];

    return (tile[(y % 8) * 4 + (x % 8) / 2] >> ((x % 2) * 4)) & 0xF;
}

static void DrawSignWindow(void)
{
    const struct TilesPal *frame = GetWindowFrameTilesPal(gSaveBlock2Ptr->optionsWindowFrameType);
    u32 x, y;

    for (y = 0; y < SIGN_HEIGHT; y++)
    {
        for (x = 0; x < SIGN_WIDTH; x++)
        {
            // The frame's picture is 3x3 tiles, and the middle ones repeat.
            u32 col = x < 8 ? 0 : x < SIGN_WIDTH - 8 ? 1 : 2;
            u32 row = y < 8 ? 0 : y < SIGN_HEIGHT - 8 ? 1 : 2;
            u8 pixel = GetPixel(frame->tiles, 3, col * 8 + x % 8, row * 8 + y % 8);
            u16 color = pixel != 0 ? frame->pal[pixel] : PC_NOTICE_TRANSPARENT;

            if (col == 1 && row == 1)
                color = gStandardMenuPalette[TEXT_COLOR_WHITE];
            sSign[y * SIGN_WIDTH + x] = color;
        }
    }
    for (y = 0; y < SIGN_HEIGHT - TEXT_Y - 8; y++)
    {
        for (x = 0; x < TEXT_WIDTH; x++)
        {
            u8 pixel = GetPixel(sText_Gfx, TEXT_WIDTH / 8, x, y);

            if (pixel != 0)
                sSign[(TEXT_Y + y) * SIGN_WIDTH + TEXT_X + x] = gStandardMenuPalette[pixel];
        }
    }
}

static void DrawSignBall(void)
{
    // The picture has the closed ball above the half open one.
    u32 picture = sSignTimer < SIGN_CLOSE_TIME ? BALL_SIZE : 0;
    s32 angle = 0;
    s32 x, y;

    if (sSignTimer >= SIGN_ROCK_START && sSignTimer < SIGN_ROCK_END)
        angle = Sin((sSignTimer - SIGN_ROCK_START) * 256 / SIGN_ROCK_LENGTH & 0xFF, 20) & 0xFF;

    for (y = 0; y < BALL_SIZE; y++)
    {
        for (x = 0; x < BALL_SIZE; x++)
        {
            // Turn around the middle of the ball, in half pixels.
            s32 dx = x * 2 - (BALL_SIZE - 1);
            s32 dy = y * 2 - (BALL_SIZE - 1);
            s32 ballX = ((dx * Cos(angle, 256) + dy * Sin(angle, 256)) / 256 + BALL_SIZE) >> 1;
            s32 ballY = ((dy * Cos(angle, 256) - dx * Sin(angle, 256)) / 256 + BALL_SIZE) >> 1;
            u16 color = gStandardMenuPalette[TEXT_COLOR_WHITE];

            if (ballX >= 0 && ballX < BALL_SIZE && ballY >= 0 && ballY < BALL_SIZE)
            {
                u8 pixel = GetPixel(sBall_Gfx, BALL_SIZE / 8, ballX, picture + ballY);

                if (pixel != 0)
                    color = sBall_Pal[pixel];
            }
            sSign[(BALL_Y + y) * SIGN_WIDTH + BALL_X + x] = color;
        }
    }
}

static void ShowSign(void)
{
    sSignShown = TRUE;
    sSignTimer = 0;
    DrawSignWindow();
}

static void UpdateSign(void)
{
    s32 rows;

    if (!sSignShown)
        return;
    sSignTimer++;
    // Make way for menus and messages, as the names of places do.
    if (sSignTimer >= SIGN_END_TIME || gMain.callback2 != CB2_Overworld || ArePlayerFieldControlsLocked())
    {
        sSignShown = FALSE;
        PcSetNotice(NULL, 0, 0, 0);
        return;
    }
    if (sSignTimer < SIGN_SLIDE_TIME)
        rows = sSignTimer * SIGN_SLIDE_SPEED;
    else
        rows = min((SIGN_END_TIME - sSignTimer) * SIGN_SLIDE_SPEED, SIGN_HEIGHT);
    DrawSignBall();
    PcSetNotice(sSign, SIGN_WIDTH, SIGN_HEIGHT, rows);
}

// Runs every frame, whatever the game is doing.
void UpdateAutosave(void)
{
    sFramesSinceSave++;
    if (gMain.inBattle)
        sSomethingHappened = TRUE;
    UpdateSign();
}

// Whether the start menu would have SAVE in it.
static bool32 IsSavingAllowedHere(void)
{
    return !IsOverworldLinkActive()
        && !InUnionRoom()
        && !GetSafariZoneFlag()
        && !InBattlePike()
        && CurrentBattlePyramidLocation() == PYRAMID_LOCATION_NONE
        && !InMultiPartnerRoom();
}

// Called on the map in each frame that the player could open the start menu, or
// is walking.
void TryAutosave(void)
{
    s16 x, y;

    if (gSaveBlock1Ptr->location.mapGroup != sMapGroup || gSaveBlock1Ptr->location.mapNum != sMapNum)
        sSomethingHappened = TRUE;
    if (sFramesSinceSave < (sSomethingHappened ? DELAY_AFTER_EVENT : DELAY_MAX))
        return;
    PlayerGetDestCoords(&x, &y);
    if (gPlayerAvatar.tileTransitionState != T_NOT_MOVING
     || MetatileBehavior_IsForcedMovementTile(MapGridGetMetatileBehaviorAt(x, y))
     || gPaletteFade.active
     || !PcGetAutosave()
     || !IsSavingAllowedHere())
        return;

    if (WriteAutosave())
        ShowSign();
    // After a failure, try again later.
    ResetAutosaveTimer();
}
