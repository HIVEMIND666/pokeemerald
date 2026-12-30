#include "global.h"
#include "option_menu.h"
#include "bg.h"
#include "controls_menu.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "m4a.h"
#include "main.h"
#include "menu.h"
#include "palette.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "window.h"
#include "gba/m4a_internal.h"
#include "constants/rgb.h"
#include "constants/songs.h"

// The options are on four pages, whose names are in the box at the top. The cursor
// can go up there to change the page, and L and R change it from anywhere.

#define COMPOUND_STRING(text) (const u8[])_(text)

enum
{
    PAGE_GAME,
    PAGE_CONTROLS,
    PAGE_SOUND,
    PAGE_SCREEN,
    PAGE_COUNT
};

enum
{
    OPTION_TEXT_SPEED,
    OPTION_BATTLE_SCENE,
    OPTION_BATTLE_STYLE,
    OPTION_FAST_FORWARD,
    OPTION_AUTOSAVE,
    OPTION_FRAME,
    OPTION_CONTROLS,
    OPTION_RUNNING,
    OPTION_CHANGE_KEYS,
    OPTION_MUSIC_VOLUME,
    OPTION_SOUND_VOLUME,
    OPTION_SPEAKERS,
    OPTION_RESOLUTION,
    OPTION_MAP_VIEW,
    OPTION_MENU_SIZE,
    OPTION_COUNT,
    OPTION_CANCEL = OPTION_COUNT // on every page
};

enum
{
    STYLE_CHOICES, // shows every value side by side
    STYLE_LIST,    // shows only the current value
    STYLE_BAR,
    STYLE_PAGE     // opens a page of its own
};

struct Option
{
    u8 page;
    u8 style;
    const u8 *name;
    const u8 *choices[3];
};

#define ROW_TABS (-1)
#define MAX_ROWS 7
#define ROW_HEIGHT 16
#define VALUES_LEFT 104
#define VALUES_RIGHT 198
#define BAR_STEP 9

static void Task_OptionMenuFadeIn(u8 taskId);
static void Task_OptionMenuProcessInput(u8 taskId);
static void Task_OptionMenuFadeOut(u8 taskId);
static void LoadValues(void);
static void DrawTabs(void);
static void DrawPage(void);
static void HighlightRow(void);
static void DrawBgWindowFrames(void);

static struct
{
    s16 values[OPTION_COUNT];
    s16 oldResolution;
    s16 numResolutions;
    u8 rows[MAX_ROWS]; // the options on this page
    u8 numRows;
    u8 page;
    s8 row;
} sMenu = {0};

static const u16 sOptionMenuText_Pal[] = INCGFX_U16("graphics/interface/option_menu_text.pal", ".gbapal");
// note: this is only used in the Japanese release
static const u8 sEqualSignGfx[] = INCGFX_U8("graphics/interface/option_menu_equals_sign.png", ".4bpp");

static const u8 *const sPageNames[PAGE_COUNT] =
{
    [PAGE_GAME]     = COMPOUND_STRING("GAME"),
    [PAGE_CONTROLS] = COMPOUND_STRING("CONTROLS"),
    [PAGE_SOUND]    = COMPOUND_STRING("SOUND"),
    [PAGE_SCREEN]   = COMPOUND_STRING("SCREEN"),
};

static const struct Option sOptions[OPTION_COUNT] =
{
    [OPTION_TEXT_SPEED] = {PAGE_GAME, STYLE_CHOICES, gText_TextSpeed,
        {COMPOUND_STRING("SLOW"), COMPOUND_STRING("MID"), COMPOUND_STRING("FAST")}},
    [OPTION_BATTLE_SCENE] = {PAGE_GAME, STYLE_CHOICES, gText_BattleScene,
        {COMPOUND_STRING("ON"), COMPOUND_STRING("OFF")}},
    [OPTION_BATTLE_STYLE] = {PAGE_GAME, STYLE_CHOICES, gText_BattleStyle,
        {COMPOUND_STRING("SHIFT"), COMPOUND_STRING("SET")}},
    [OPTION_FAST_FORWARD] = {PAGE_GAME, STYLE_CHOICES, COMPOUND_STRING("FAST FORWARD"),
        {COMPOUND_STRING("×2"), COMPOUND_STRING("×4"), COMPOUND_STRING("×8")}},
    [OPTION_AUTOSAVE] = {PAGE_GAME, STYLE_CHOICES, COMPOUND_STRING("AUTOSAVE"),
        {COMPOUND_STRING("ON"), COMPOUND_STRING("OFF")}},
    [OPTION_FRAME] = {PAGE_GAME, STYLE_LIST, gText_Frame},
    [OPTION_CONTROLS] = {PAGE_CONTROLS, STYLE_LIST, COMPOUND_STRING("PLAY WITH"),
        {COMPOUND_STRING("KEYBOARD"), COMPOUND_STRING("KEYS & MOUSE"), COMPOUND_STRING("MOUSE")}},
    [OPTION_RUNNING] = {PAGE_CONTROLS, STYLE_CHOICES, COMPOUND_STRING("RUNNING"),
        {COMPOUND_STRING("HOLD KEY"), COMPOUND_STRING("ALWAYS")}},
    [OPTION_CHANGE_KEYS] = {PAGE_CONTROLS, STYLE_PAGE, COMPOUND_STRING("CHANGE KEYS")},
    [OPTION_MUSIC_VOLUME] = {PAGE_SOUND, STYLE_BAR, COMPOUND_STRING("MUSIC")},
    [OPTION_SOUND_VOLUME] = {PAGE_SOUND, STYLE_BAR, COMPOUND_STRING("SOUND EFFECTS")},
    [OPTION_SPEAKERS] = {PAGE_SOUND, STYLE_CHOICES, COMPOUND_STRING("OUTPUT"),
        {COMPOUND_STRING("MONO"), COMPOUND_STRING("STEREO")}},
    [OPTION_RESOLUTION] = {PAGE_SCREEN, STYLE_LIST, COMPOUND_STRING("RESOLUTION")},
    [OPTION_MAP_VIEW] = {PAGE_SCREEN, STYLE_CHOICES, COMPOUND_STRING("MAP VIEW"),
        {COMPOUND_STRING("CLASSIC"), COMPOUND_STRING("WIDE")}},
    [OPTION_MENU_SIZE] = {PAGE_SCREEN, STYLE_CHOICES, COMPOUND_STRING("MENU SIZE"),
        {COMPOUND_STRING("LARGE"), COMPOUND_STRING("SMALL")}},
};

// Shown below the options on the page of the controls.
static const u8 *const sControlsHelp[PC_CONTROLS_COUNT] =
{
    [PC_CONTROLS_KEYBOARD] = COMPOUND_STRING("The mouse does nothing."),
    [PC_CONTROLS_KEYS_AND_MOUSE] = COMPOUND_STRING("Walk with the keys. The mouse\nworks in menus."),
    [PC_CONTROLS_MOUSE] = COMPOUND_STRING("Click to walk, twice to run.\nHold to steer."),
};

static const struct WindowTemplate sOptionMenuWinTemplates[] =
{
    [WIN_OPTION_HEADER] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 1,
        .width = 26,
        .height = 2,
        .paletteNum = 1,
        .baseBlock = 2
    },
    [WIN_OPTIONS] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 5,
        .width = 26,
        .height = 14,
        .paletteNum = 1,
        .baseBlock = 0x36
    },
    DUMMY_WIN_TEMPLATE
};

static const struct BgTemplate sOptionMenuBgTemplates[] =
{
    {
        .bg = 1,
        .charBaseIndex = 1,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0
    },
    {
        .bg = 0,
        .charBaseIndex = 1,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0
    }
};

static const u16 sOptionMenuBg_Pal[] = {RGB(17, 18, 31)};

static void MainCB2(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VBlankCB(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

void CB2_InitOptionMenu(void)
{
    switch (gMain.state)
    {
    default:
    case 0:
        SetVBlankCallback(NULL);
        gMain.state++;
        break;
    case 1:
        DmaClearLarge16(3, (void *)(VRAM), VRAM_SIZE, 0x1000);
        DmaClear32(3, OAM, OAM_SIZE);
        DmaClear16(3, PLTT, PLTT_SIZE);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sOptionMenuBgTemplates, ARRAY_COUNT(sOptionMenuBgTemplates));
        ChangeBgX(0, 0, BG_COORD_SET);
        ChangeBgY(0, 0, BG_COORD_SET);
        ChangeBgX(1, 0, BG_COORD_SET);
        ChangeBgY(1, 0, BG_COORD_SET);
        ChangeBgX(2, 0, BG_COORD_SET);
        ChangeBgY(2, 0, BG_COORD_SET);
        ChangeBgX(3, 0, BG_COORD_SET);
        ChangeBgY(3, 0, BG_COORD_SET);
        InitWindows(sOptionMenuWinTemplates);
        DeactivateAllTextPrinters();
        SetGpuReg(REG_OFFSET_WIN0H, 0);
        SetGpuReg(REG_OFFSET_WIN0V, 0);
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0 | WINOUT_WIN01_BG1 | WINOUT_WIN01_CLR);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG0 | BLDCNT_EFFECT_DARKEN);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 4);
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        ShowBg(0);
        ShowBg(1);
        gMain.state++;
        break;
    case 2:
        ResetPaletteFade();
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        gMain.state++;
        break;
    case 3:
        LoadBgTiles(1, GetWindowFrameTilesPal(gSaveBlock2Ptr->optionsWindowFrameType)->tiles, 0x120, 0x1A2);
        gMain.state++;
        break;
    case 4:
        LoadPalette(sOptionMenuBg_Pal, BG_PLTT_ID(0), sizeof(sOptionMenuBg_Pal));
        LoadPalette(GetWindowFrameTilesPal(gSaveBlock2Ptr->optionsWindowFrameType)->pal, BG_PLTT_ID(7), PLTT_SIZE_4BPP);
        gMain.state++;
        break;
    case 5:
        LoadPalette(sOptionMenuText_Pal, BG_PLTT_ID(1), sizeof(sOptionMenuText_Pal));
        gMain.state++;
        break;
    case 6:
        LoadValues();
        PutWindowTilemap(WIN_OPTION_HEADER);
        DrawTabs();
        gMain.state++;
        break;
    case 7:
        PutWindowTilemap(WIN_OPTIONS);
        DrawPage();
        gMain.state++;
    case 8:
        DrawBgWindowFrames();
        gMain.state++;
        break;
    case 9:
        CreateTask(Task_OptionMenuFadeIn, 0);
        HighlightRow();
        gMain.state++;
        break;
    case 10:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        SetVBlankCallback(VBlankCB);
        SetMainCallback2(MainCB2);
        return;
    }
}

static void LoadValues(void)
{
    int count;

    sMenu.page = PAGE_GAME;
    sMenu.row = 0;
    sMenu.values[OPTION_TEXT_SPEED] = gSaveBlock2Ptr->optionsTextSpeed;
    sMenu.values[OPTION_BATTLE_SCENE] = gSaveBlock2Ptr->optionsBattleSceneOff;
    sMenu.values[OPTION_BATTLE_STYLE] = gSaveBlock2Ptr->optionsBattleStyle;
    sMenu.values[OPTION_FAST_FORWARD] = PcGetSetting(PC_SETTING_FAST_FORWARD);
    sMenu.values[OPTION_AUTOSAVE] = !PcGetAutosave();
    sMenu.values[OPTION_FRAME] = gSaveBlock2Ptr->optionsWindowFrameType;
    sMenu.values[OPTION_CONTROLS] = PcGetSetting(PC_SETTING_CONTROLS);
    sMenu.values[OPTION_RUNNING] = PcGetSetting(PC_SETTING_ALWAYS_RUN);
    sMenu.values[OPTION_MUSIC_VOLUME] = PcGetSetting(PC_SETTING_MUSIC_VOLUME);
    sMenu.values[OPTION_SOUND_VOLUME] = PcGetSetting(PC_SETTING_SOUND_VOLUME);
    sMenu.values[OPTION_SPEAKERS] = gSaveBlock2Ptr->optionsSound;
    sMenu.values[OPTION_RESOLUTION] = sMenu.oldResolution = PcListResolutions(&count);
    sMenu.numResolutions = count;
    sMenu.values[OPTION_MAP_VIEW] = PcGetWideView();
    sMenu.values[OPTION_MENU_SIZE] = PcGetSmallInterface();
}

static s32 CountValues(u8 option)
{
    s32 count = 0;

    switch (option)
    {
    case OPTION_FRAME:
        return WINDOW_FRAMES_COUNT;
    case OPTION_RESOLUTION:
        return sMenu.numResolutions;
    case OPTION_MUSIC_VOLUME:
    case OPTION_SOUND_VOLUME:
        return PC_MAX_VOLUME + 1;
    }
    while (count < (s32)ARRAY_COUNT(sOptions[option].choices) && sOptions[option].choices[count] != NULL)
        count++;
    return count;
}

// The resolution and the controls only change when the menu closes. Otherwise the
// keyboard would stop working as soon as the choice reached "MOUSE".
static void ApplyValue(u8 option)
{
    s32 value = sMenu.values[option];

    switch (option)
    {
    case OPTION_TEXT_SPEED:
        gSaveBlock2Ptr->optionsTextSpeed = value;
        break;
    case OPTION_BATTLE_SCENE:
        gSaveBlock2Ptr->optionsBattleSceneOff = value;
        break;
    case OPTION_BATTLE_STYLE:
        gSaveBlock2Ptr->optionsBattleStyle = value;
        break;
    case OPTION_FAST_FORWARD:
        PcSetSetting(PC_SETTING_FAST_FORWARD, value);
        break;
    case OPTION_AUTOSAVE:
        PcSetAutosave(!value);
        break;
    case OPTION_FRAME:
        gSaveBlock2Ptr->optionsWindowFrameType = value;
        LoadBgTiles(1, GetWindowFrameTilesPal(value)->tiles, 0x120, 0x1A2);
        LoadPalette(GetWindowFrameTilesPal(value)->pal, BG_PLTT_ID(7), PLTT_SIZE_4BPP);
        break;
    case OPTION_RUNNING:
        PcSetSetting(PC_SETTING_ALWAYS_RUN, value);
        break;
    case OPTION_MUSIC_VOLUME:
        PcSetSetting(PC_SETTING_MUSIC_VOLUME, value);
        break;
    case OPTION_SOUND_VOLUME:
        PcSetSetting(PC_SETTING_SOUND_VOLUME, value);
        PlaySE(SE_SELECT); // to hear how loud it is
        break;
    case OPTION_SPEAKERS:
        gSaveBlock2Ptr->optionsSound = value;
        SetPokemonCryStereo(value);
        break;
    case OPTION_MAP_VIEW:
        PcSetWideView(value);
        break;
    case OPTION_MENU_SIZE:
        PcSetSmallInterface(value);
        break;
    }
}

void OptionMenu_Print(u8 windowId, u8 fontId, const u8 *text, s32 x, s32 y, bool32 selected)
{
    static const u8 sPlain[] = _("{COLOR GREEN}{SHADOW LIGHT_GREEN}");
    static const u8 sSelected[] = _("{COLOR RED}{SHADOW LIGHT_RED}");
    u8 buffer[100];

    StringCopy(StringCopy(buffer, selected ? sSelected : sPlain), text);
    AddTextPrinterParameterized(windowId, fontId, buffer, x, y, TEXT_SKIP_DRAW, NULL);
}

static void PrintColored(u8 windowId, const u8 *text, s32 x, s32 y, bool32 selected)
{
    OptionMenu_Print(windowId, FONT_NORMAL, text, x, y, selected);
}

static s32 GetTabX(s32 page)
{
    s32 x = 14, i;

    for (i = 0; i < page; i++)
        x += GetStringWidth(FONT_NORMAL, sPageNames[i], 0) + 12;
    return x;
}

static void DrawTabs(void)
{
    static const u8 sLeft[] = _("{LEFT_ARROW}");
    static const u8 sRight[] = _("{RIGHT_ARROW}");
    s32 i;

    FillWindowPixelBuffer(WIN_OPTION_HEADER, PIXEL_FILL(1));
    for (i = 0; i < PAGE_COUNT; i++)
        PrintColored(WIN_OPTION_HEADER, sPageNames[i], GetTabX(i), 1, i == sMenu.page);
    if (sMenu.row == ROW_TABS)
    {
        PrintColored(WIN_OPTION_HEADER, sLeft, 2, 1, TRUE);
        PrintColored(WIN_OPTION_HEADER, sRight, 198, 1, TRUE);
    }
    CopyWindowToVram(WIN_OPTION_HEADER, COPYWIN_FULL);
}

static s32 GetChoiceX(u8 option, s32 choice)
{
    const u8 *const *choices = sOptions[option].choices;
    s32 last = CountValues(option) - 1;
    s32 width = GetStringWidth(FONT_NORMAL, choices[choice], 0);

    if (choice == 0)
        return VALUES_LEFT;
    if (choice == last)
        return VALUES_RIGHT - width;
    // With the same space on both sides
    return (VALUES_LEFT + GetStringWidth(FONT_NORMAL, choices[0], 0)
          + VALUES_RIGHT - GetStringWidth(FONT_NORMAL, choices[last], 0) - width) / 2;
}

static void DrawValue(s32 row)
{
    u8 option = sMenu.rows[row];
    s32 y = row * ROW_HEIGHT;
    s32 value = sMenu.values[option];
    s32 i;

    FillWindowPixelRect(WIN_OPTIONS, PIXEL_FILL(1), VALUES_LEFT, y, 208 - VALUES_LEFT, ROW_HEIGHT);
    switch (sOptions[option].style)
    {
    case STYLE_CHOICES:
        for (i = 0; i < CountValues(option); i++)
            PrintColored(WIN_OPTIONS, sOptions[option].choices[i], GetChoiceX(option, i), y + 1, i == value);
        break;
    case STYLE_LIST:
    {
        static const u8 sType[] = _("TYPE ");
        static const u8 sTimes[] = _("x");
        u8 buffer[20];
        const u8 *text = sOptions[option].choices[value % 3];

        if (option == OPTION_FRAME)
        {
            ConvertIntToDecimalStringN(StringCopy(buffer, sType), value + 1, STR_CONV_MODE_LEFT_ALIGN, 2);
            text = buffer;
        }
        else if (option == OPTION_RESOLUTION)
        {
            int width, height;
            u8 *end;

            PcGetResolution(value, &width, &height);
            end = ConvertIntToDecimalStringN(buffer, width, STR_CONV_MODE_LEFT_ALIGN, 4);
            ConvertIntToDecimalStringN(StringCopy(end, sTimes), height, STR_CONV_MODE_LEFT_ALIGN, 4);
            text = buffer;
        }
        PrintColored(WIN_OPTIONS, text, VALUES_LEFT, y + 1, TRUE);
        break;
    }
    case STYLE_BAR:
        for (i = 0; i < PC_MAX_VOLUME; i++)
        {
            bool32 on = i < value;
            s32 x = VALUES_LEFT + i * BAR_STEP;

            FillWindowPixelRect(WIN_OPTIONS, PIXEL_FILL(on ? TEXT_COLOR_LIGHT_RED : TEXT_COLOR_LIGHT_GREEN), x + 1, y + 4, 7, 10);
            FillWindowPixelRect(WIN_OPTIONS, PIXEL_FILL(on ? TEXT_COLOR_RED : TEXT_COLOR_LIGHT_GREEN), x, y + 3, 7, 10);
        }
        break;
    }
    if (option == OPTION_CONTROLS)
    {
        FillWindowPixelRect(WIN_OPTIONS, PIXEL_FILL(1), 0, sMenu.numRows * ROW_HEIGHT, 208, 112 - sMenu.numRows * ROW_HEIGHT);
        PrintColored(WIN_OPTIONS, sControlsHelp[value], 8, 112 - 34, FALSE);
    }
}

static void DrawPage(void)
{
    s32 i;

    sMenu.numRows = 0;
    for (i = 0; i < OPTION_COUNT; i++)
        if (sOptions[i].page == sMenu.page)
            sMenu.rows[sMenu.numRows++] = i;
    sMenu.rows[sMenu.numRows++] = OPTION_CANCEL;

    FillWindowPixelBuffer(WIN_OPTIONS, PIXEL_FILL(1));
    for (i = 0; i < sMenu.numRows; i++)
    {
        const u8 *name = sMenu.rows[i] == OPTION_CANCEL ? gText_OptionMenuCancel : sOptions[sMenu.rows[i]].name;

        AddTextPrinterParameterized(WIN_OPTIONS, FONT_NORMAL, name, 8, i * ROW_HEIGHT + 1, TEXT_SKIP_DRAW, NULL);
        if (sMenu.rows[i] != OPTION_CANCEL)
            DrawValue(i);
    }
    CopyWindowToVram(WIN_OPTIONS, COPYWIN_FULL);
}

void OptionMenu_HighlightRow(s32 row)
{
    if (row == ROW_TABS)
    {
        // The whole list is dark.
        SetGpuReg(REG_OFFSET_WIN0H, 0);
        SetGpuReg(REG_OFFSET_WIN0V, 0);
        return;
    }
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(16, DISPLAY_WIDTH - 16));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(row * ROW_HEIGHT + 40, row * ROW_HEIGHT + 40 + ROW_HEIGHT));
}

static void HighlightRow(void)
{
    OptionMenu_HighlightRow(sMenu.row);
}

static void MoveToRow(s32 row)
{
    s32 old = sMenu.row;

    sMenu.row = row;
    if ((old == ROW_TABS) != (row == ROW_TABS))
        DrawTabs();
    HighlightRow();
}

static void ChangePage(s32 page)
{
    sMenu.page = (page + PAGE_COUNT) % PAGE_COUNT;
    if (sMenu.row != ROW_TABS)
        sMenu.row = 0;
    DrawTabs();
    DrawPage();
    HighlightRow();
}

static void SetValue(s32 row, s32 value)
{
    u8 option = sMenu.rows[row];

    if (sMenu.values[option] == value)
        return;
    sMenu.values[option] = value;
    ApplyValue(option);
    DrawValue(row);
    CopyWindowToVram(WIN_OPTIONS, COPYWIN_GFX);
}

static void StepValue(s32 row, s32 step)
{
    u8 option = sMenu.rows[row];
    s32 count = CountValues(option);
    s32 value = sMenu.values[option] + step;

    if (sOptions[option].style == STYLE_BAR)
        value = min(max(value, 0), count - 1);
    else
        value = (value + count) % count;
    SetValue(row, value);
}

// Chooses the value under the mouse.
static void ClickValue(s32 row, s32 x)
{
    u8 option = sMenu.rows[row];
    s32 last = CountValues(option) - 1;
    s32 i;

    switch (sOptions[option].style)
    {
    case STYLE_CHOICES:
        for (i = 0; i < last; i++)
        {
            s32 end = GetChoiceX(option, i) + GetStringWidth(FONT_NORMAL, sOptions[option].choices[i], 0);

            if (x < (end + GetChoiceX(option, i + 1)) / 2)
                break;
        }
        SetValue(row, i);
        break;
    case STYLE_LIST:
        StepValue(row, 1);
        break;
    case STYLE_BAR:
        i = min(max((x - VALUES_LEFT) / BAR_STEP + 1, 1), last);
        // Clicking the only full step empties the bar.
        SetValue(row, (i == 1 && sMenu.values[option] == 1) ? 0 : i);
        break;
    }
}

static void Task_OptionMenuFadeIn(u8 taskId)
{
    if (!gPaletteFade.active)
        gTasks[taskId].func = Task_OptionMenuProcessInput;
}

static void FollowMouse(void)
{
    s32 row = ROW_TABS - 1;
    s32 x, y, i;

    if (PcMouseInWindow(WIN_OPTION_HEADER, &x, &y))
    {
        for (i = 0; i < PAGE_COUNT - 1 && x >= GetTabX(i + 1) - 6; i++)
            ;
        if (PcMouseClicked() && i != sMenu.page)
            ChangePage(i);
    }
    else if (PcMouseInWindow(WIN_OPTIONS, &x, &y) && y / ROW_HEIGHT < sMenu.numRows)
    {
        row = y / ROW_HEIGHT;
        // Clicking a value chooses it. Clicking its name only moves the highlight.
        if (sMenu.rows[row] != OPTION_CANCEL && sOptions[sMenu.rows[row]].style != STYLE_PAGE && PcMouseClicked() && x >= VALUES_LEFT - 4)
            ClickValue(row, x);
    }
    if (PcMouseSelect(row < 0 ? -1 : row, sMenu.row))
        MoveToRow(row);
}

static void CloseMenu(u8 taskId)
{
    PcSetSetting(PC_SETTING_CONTROLS, sMenu.values[OPTION_CONTROLS]);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = Task_OptionMenuFadeOut;
}

static void ReturnFromControlsMenu(u8 taskId)
{
    DrawTabs();
    DrawPage();
    HighlightRow();
    gTasks[taskId].func = Task_OptionMenuProcessInput;
}

static void Task_OptionMenuProcessInput(u8 taskId)
{
    FollowMouse();
    if (JOY_NEW(L_BUTTON))
    {
        ChangePage(sMenu.page - 1);
    }
    else if (JOY_NEW(R_BUTTON))
    {
        ChangePage(sMenu.page + 1);
    }
    else if (JOY_NEW(B_BUTTON) || (JOY_NEW(A_BUTTON) && sMenu.row != ROW_TABS && sMenu.rows[sMenu.row] == OPTION_CANCEL))
    {
        CloseMenu(taskId);
    }
    else if (JOY_NEW(A_BUTTON) && sMenu.row != ROW_TABS && sOptions[sMenu.rows[sMenu.row]].style == STYLE_PAGE)
    {
        PlaySE(SE_SELECT);
        OpenControlsMenu(taskId, ReturnFromControlsMenu);
    }
    else if (JOY_NEW(DPAD_UP))
    {
        MoveToRow(sMenu.row == ROW_TABS ? sMenu.numRows - 1 : sMenu.row - 1);
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        MoveToRow(sMenu.row == sMenu.numRows - 1 ? ROW_TABS : sMenu.row + 1);
    }
    else if (JOY_REPEAT(DPAD_LEFT | DPAD_RIGHT))
    {
        s32 step = JOY_REPEAT(DPAD_RIGHT) ? 1 : -1;

        if (sMenu.row == ROW_TABS)
            ChangePage(sMenu.page + step);
        else if (sMenu.rows[sMenu.row] != OPTION_CANCEL && sOptions[sMenu.rows[sMenu.row]].style != STYLE_PAGE)
            StepValue(sMenu.row, step);
    }
}

static void Task_OptionMenuFadeOut(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        DestroyTask(taskId);
        FreeAllWindowBuffers();
        // Leave the window alone unless the player chose another size.
        if (sMenu.values[OPTION_RESOLUTION] != sMenu.oldResolution)
            PcSetResolution(sMenu.values[OPTION_RESOLUTION]);
        SetMainCallback2(gMain.savedCallback);
    }
}

#define TILE_TOP_CORNER_L 0x1A2
#define TILE_TOP_EDGE     0x1A3
#define TILE_TOP_CORNER_R 0x1A4
#define TILE_LEFT_EDGE    0x1A5
#define TILE_RIGHT_EDGE   0x1A7
#define TILE_BOT_CORNER_L 0x1A8
#define TILE_BOT_EDGE     0x1A9
#define TILE_BOT_CORNER_R 0x1AA

static void DrawBgWindowFrames(void)
{
    //                     bg, tile,              x, y, width, height, palNum
    // Draw title window frame
    FillBgTilemapBufferRect(1, TILE_TOP_CORNER_L,  1,  0,  1,  1,  7);
    FillBgTilemapBufferRect(1, TILE_TOP_EDGE,      2,  0, 27,  1,  7);
    FillBgTilemapBufferRect(1, TILE_TOP_CORNER_R, 28,  0,  1,  1,  7);
    FillBgTilemapBufferRect(1, TILE_LEFT_EDGE,     1,  1,  1,  2,  7);
    FillBgTilemapBufferRect(1, TILE_RIGHT_EDGE,   28,  1,  1,  2,  7);
    FillBgTilemapBufferRect(1, TILE_BOT_CORNER_L,  1,  3,  1,  1,  7);
    FillBgTilemapBufferRect(1, TILE_BOT_EDGE,      2,  3, 27,  1,  7);
    FillBgTilemapBufferRect(1, TILE_BOT_CORNER_R, 28,  3,  1,  1,  7);

    // Draw options list window frame
    FillBgTilemapBufferRect(1, TILE_TOP_CORNER_L,  1,  4,  1,  1,  7);
    FillBgTilemapBufferRect(1, TILE_TOP_EDGE,      2,  4, 26,  1,  7);
    FillBgTilemapBufferRect(1, TILE_TOP_CORNER_R, 28,  4,  1,  1,  7);
    FillBgTilemapBufferRect(1, TILE_LEFT_EDGE,     1,  5,  1, 18,  7);
    FillBgTilemapBufferRect(1, TILE_RIGHT_EDGE,   28,  5,  1, 18,  7);
    FillBgTilemapBufferRect(1, TILE_BOT_CORNER_L,  1, 19,  1,  1,  7);
    FillBgTilemapBufferRect(1, TILE_BOT_EDGE,      2, 19, 26,  1,  7);
    FillBgTilemapBufferRect(1, TILE_BOT_CORNER_R, 28, 19,  1,  1,  7);

    CopyBgTilemapBufferToVram(1);
}
