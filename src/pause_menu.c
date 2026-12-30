// Opens the start menu in all the places where the map's own can't: battles,
// cutscenes, other menus and so on. It looks and works the same.
//
// Anything could be going on in the game then, so nothing is asked to stop. All of
// the game's memory is copied instead (PcSaveState). The menu and the pages it opens
// are then free to use the memory, and closing the menu puts the copy back. The game
// can't tell that time has passed.
//
// This also means that nothing done during a pause lasts, except for the options. So
// the party and bag only let the player look, and saving is gray.

#include "global.h"
#include "battle.h"
#include "battle_pyramid_bag.h"
#include "bg.h"
#include "dma3.h"
#include "event_data.h"
#include "frontier_pass.h"
#include "gpu_regs.h"
#include "item_menu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "option_menu.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pause_menu.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokenav.h"
#include "scanline_effect.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "start_menu.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "trainer_card.h"
#include "window.h"
#include "gba/m4a_internal.h"
#include "constants/rgb.h"
#include "constants/songs.h"

// How long the normal start menu may take to open. Longer than a step.
#define REQUEST_FRAMES 24

// The picture of the paused game shows where the menu's screen is empty, multiplied
// by the backdrop's color. This keeps it as it is, but lets it fade.
#define BACKDROP_COLOR RGB_WHITE

enum
{
    STATE_INPUT,
    STATE_FADE_OUT,
};

static bool8 sInGame; // past the title screen and introduction
static bool8 sIsOpen;
static bool8 sIsClosing;
static bool8 sStartButtonUsed; // a screen checked for the Start Button in the last frame
static u8 sRequestTimer;
static u16 sIgnoredKeys;

static u8 sState;
static u8 sActions[MAX_START_MENU_ACTIONS];
static u8 sNumActions;
static u8 sCursorPos;

static const struct BgTemplate sBgTemplate =
{
    .bg = 0,
    .charBaseIndex = 2,
    .mapBaseIndex = 31,
    .screenSize = 0,
    .paletteMode = 0,
    .priority = 0,
    .baseTile = 0
};

static const u8 sTextColors[][3] =
{
    {TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY},
    {TEXT_COLOR_WHITE, TEXT_COLOR_LIGHT_GRAY, TEXT_COLOR_WHITE}, // unavailable
};

struct Options
{
    u8 buttonMode;
    u8 textSpeed;
    u8 windowFrameType;
    u8 sound;
    u8 battleStyle;
    u8 battleSceneOff;
};

static void GetOptions(struct Options *options)
{
    options->buttonMode = gSaveBlock2Ptr->optionsButtonMode;
    options->textSpeed = gSaveBlock2Ptr->optionsTextSpeed;
    options->windowFrameType = gSaveBlock2Ptr->optionsWindowFrameType;
    options->sound = gSaveBlock2Ptr->optionsSound;
    options->battleStyle = gSaveBlock2Ptr->optionsBattleStyle;
    options->battleSceneOff = gSaveBlock2Ptr->optionsBattleSceneOff;
}

static void KeepOptions(const struct Options *options)
{
    gSaveBlock2Ptr->optionsButtonMode = options->buttonMode;
    gSaveBlock2Ptr->optionsTextSpeed = options->textSpeed;
    gSaveBlock2Ptr->optionsWindowFrameType = options->windowFrameType;
    gSaveBlock2Ptr->optionsBattleStyle = options->battleStyle;
    gSaveBlock2Ptr->optionsBattleSceneOff = options->battleSceneOff;
    if (gSaveBlock2Ptr->optionsSound != options->sound)
    {
        gSaveBlock2Ptr->optionsSound = options->sound;
        SetPokemonCryStereo(options->sound);
    }
}

bool32 PauseMenu_IsOpen(void)
{
    return sIsOpen;
}

bool32 PauseMenu_IsStartMenuRequested(void)
{
    return sRequestTimer != 0;
}

bool32 IsStartButtonPressed(void)
{
    sStartButtonUsed = TRUE;
    return JOY_NEW(START_BUTTON) != 0;
}

u16 PauseMenu_FilterKeys(u16 keys)
{
    sIgnoredKeys &= keys;
    return keys & ~sIgnoredKeys;
}

static bool32 IsActionAvailable(u8 action)
{
    switch (action)
    {
    case MENU_ACTION_POKEDEX:
        return GetNationalPokedexCount(FLAG_GET_SEEN) != 0;
    case MENU_ACTION_POKEMON:
        return gPlayerPartyCount != 0;
    case MENU_ACTION_BAG:
    case MENU_ACTION_PYRAMID_BAG:
    case MENU_ACTION_POKENAV:
    case MENU_ACTION_PLAYER:
    case MENU_ACTION_OPTION:
    case MENU_ACTION_EXIT:
        return TRUE;
    default:
        return FALSE;
    }
}

static void OpenPage(u8 action)
{
    switch (action)
    {
    case MENU_ACTION_POKEDEX:
        SetMainCallback2(CB2_OpenPokedex);
        break;
    case MENU_ACTION_POKEMON:
        SetMainCallback2(CB2_PartyMenuFromStartMenu);
        break;
    case MENU_ACTION_BAG:
        SetMainCallback2(CB2_BagMenuFromStartMenu);
        break;
    case MENU_ACTION_PYRAMID_BAG:
        SetMainCallback2(CB2_PyramidBagMenuFromStartMenu);
        break;
    case MENU_ACTION_POKENAV:
        SetMainCallback2(CB2_InitPokeNav);
        break;
    case MENU_ACTION_PLAYER:
        if (FlagGet(FLAG_SYS_FRONTIER_PASS))
            ShowFrontierPass(CB2_InitPauseMenu);
        else
            ShowPlayerTrainerCard(CB2_InitPauseMenu);
        break;
    case MENU_ACTION_OPTION:
        SetMainCallback2(CB2_InitOptionMenu);
        gMain.savedCallback = CB2_InitPauseMenu;
        break;
    }
}

static void HandleInput(void)
{
    u8 action;

    Menu_FollowMouse(Menu_GetMouseItem());
    if (JOY_NEW(DPAD_UP))
    {
        PlaySE(SE_SELECT);
        Menu_MoveCursor(-1);
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        PlaySE(SE_SELECT);
        Menu_MoveCursor(1);
    }
    sCursorPos = Menu_GetCursorPos();
    action = sActions[sCursorPos];

    if (JOY_NEW(A_BUTTON))
    {
        if (!IsActionAvailable(action))
        {
            PlaySE(SE_FAILURE);
            return;
        }
        PlaySE(SE_SELECT);
        if (action == MENU_ACTION_EXIT)
        {
            sIsClosing = TRUE;
            return;
        }
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        sState = STATE_FADE_OUT;
    }
    else if (JOY_NEW(START_BUTTON | B_BUTTON))
    {
        sIsClosing = TRUE;
    }
}

static void VBlankCB_PauseMenu(void)
{
    TransferPlttBuffer();
}

static void CB2_PauseMenu(void)
{
    if (sState == STATE_FADE_OUT)
    {
        if (!gPaletteFade.active)
        {
            SetVBlankCallback(NULL);
            PcShowFrozenPicture(FALSE);
            FreeAllWindowBuffers();
            OpenPage(sActions[sCursorPos]);
            return;
        }
    }
    else if (!gPaletteFade.active)
    {
        HandleInput();
    }
    UpdatePaletteFade();
}

static void DrawMenu(void)
{
    u8 windowId;
    s32 i;

    sNumActions = GetStartMenuActions(sActions);
    windowId = AddStartMenuWindow(sNumActions);
    DrawStdWindowFrame(windowId, FALSE);
    for (i = 0; i < sNumActions; i++)
    {
        StringExpandPlaceholders(gStringVar4, GetStartMenuActionText(sActions[i]));
        AddTextPrinterParameterized3(windowId, FONT_NORMAL, 8, i * 16 + 9, sTextColors[!IsActionAvailable(sActions[i])], TEXT_SKIP_DRAW, gStringVar4);
    }
    sCursorPos = InitMenuNormal(windowId, FONT_NORMAL, 0, 9, 16, sNumActions, sCursorPos);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

// Whatever ran before may have left anything behind, so this sets up everything.
void CB2_InitPauseMenu(void)
{
    u32 i;

    SetVBlankCallback(NULL);
    SetHBlankCallback(NULL);
    ScanlineEffect_Stop();
    DmaStop(0);
    DmaStop(1);
    DmaStop(2);
    DmaStop(3);
    ClearDma3Requests();

    InitGpuRegManager();
    REG_DISPCNT = DISPCNT_FORCED_BLANK; // makes SetGpuReg write right away
    for (i = REG_OFFSET_BG0CNT; i <= REG_OFFSET_BLDY; i += 2)
        *(vu16 *)(REG_BASE + i) = 0;
    DisableInterrupts(0xFFFF);
    EnableInterrupts(INTR_FLAG_VBLANK | INTR_FLAG_VCOUNT);
    CpuFill32(0, (void *)VRAM, VRAM_SIZE);
    CpuFill32(0, (void *)PLTT, PLTT_SIZE);

    InitHeap(gHeap, HEAP_SIZE);
    ForgetMonSpritesGfxManagers();
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    ResetTempTileDataBuffers();

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, &sBgTemplate, 1);
    SetBgTilemapBuffer(0, AllocZeroed(BG_SCREEN_SIZE));
    InitStandardTextBoxWindows();
    InitTextBoxGfxAndPrinters();
    LoadPalette(gStandardMenuPalette, BG_PLTT_ID(15), PLTT_SIZE_4BPP);
    FillPalette(BACKDROP_COLOR, BG_PLTT_ID(0), PLTT_SIZEOF(1));
    DrawMenu();
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    ShowBg(0);

    if (gMain.savedCallback != NULL) // back from a page
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        UpdatePaletteFade();
    }
    TransferPlttBuffer();
    PcShowFrozenPicture(TRUE);
    sState = STATE_INPUT;
    gMain.savedCallback = CB2_InitPauseMenu;
    SetVBlankCallback(VBlankCB_PauseMenu);
    SetMainCallback2(CB2_PauseMenu);
}

static void RunPauseMenu(void)
{
    struct Options options;
    u16 heldKeys;

    // The paused game must not see the press that opened the menu.
    gMain.newKeys &= ~START_BUTTON;
    gMain.newKeysRaw &= ~START_BUTTON;
    gMain.newAndRepeatedKeys &= ~START_BUTTON;
    sRequestTimer = 0;

    PcSaveState();
    PcFreezePicture();
    sIsOpen = TRUE;
    sIsClosing = FALSE;
    sCursorPos = 0;
    PcSetNotice(NULL, 0, 0, 0); // it is in the frozen picture
    m4aMPlayAllStop();
    ResetMapMusic();
    // The pages check these to find out if they are part of a battle.
    gMain.inBattle = FALSE;
    gBattleTypeFlags = 0;
    gMonSpritesGfxPtr = NULL;
    gMain.savedCallback = NULL;
    SetTrainerHillVBlankCounter(NULL);
    SetMainCallback1(NULL);
    SetMainCallback2(CB2_InitPauseMenu);
    PlaySE(SE_WIN_OPEN);
    while (!sIsClosing)
        RunPausedFrame();

    GetOptions(&options);
    heldKeys = REG_KEYINPUT ^ KEYS_MASK;
    PcRestoreState();
    KeepOptions(&options);
    sIgnoredKeys = heldKeys;
}

void PauseMenu_Update(void)
{
    bool32 menuKey = PcMenuKeyPressed();
    bool32 startUsed = sStartButtonUsed;

    sStartButtonUsed = FALSE;
    if (gMain.callback2 == CB2_Overworld)
        sInGame = TRUE;
    if (!sInGame)
        return;

    if (sIsOpen)
    {
        if (menuKey && gMain.callback2 == CB2_PauseMenu)
            gMain.newKeys |= START_BUTTON;
        return;
    }

    if (gMain.callback2 == CB2_Overworld)
    {
        if (IsStartMenuActive())
        {
            sRequestTimer = 0;
            if (menuKey)
                gMain.newKeys |= START_BUTTON; // closes it
            return;
        }
        // The normal start menu opens as soon as the player finishes their step. If it
        // can't, such as when they slide on ice, this one opens.
        if (!ArePlayerFieldControlsLocked())
        {
            if (sRequestTimer == 0)
            {
                if (menuKey || JOY_NEW(START_BUTTON))
                    sRequestTimer = REQUEST_FRAMES;
                return;
            }
            if (--sRequestTimer != 0)
                return;
            menuKey = TRUE;
        }
    }
    if (sRequestTimer != 0) // something else started first
        menuKey = TRUE;
    if (menuKey || (JOY_NEW(START_BUTTON) && !startUsed))
        RunPauseMenu();
}
