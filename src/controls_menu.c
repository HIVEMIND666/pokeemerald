#include "global.h"
#include "controls_menu.h"
#include "main.h"
#include "menu.h"
#include "option_menu.h"
#include "sound.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/songs.h"

// The pages of the option menu where the player chooses what the keys do. They take the
// place of the option menu's own pages in the same two windows. What the actions are
// for is in platform/pc/bindings.c.

#define COMPOUND_STRING(text) (const u8[])_(text) // for tables
#define STATIC_STRING(text) ({static const u8 sString[] = _(text); sString;}) // for code

#define ROW_TABS (-1)
#define ROW_HEIGHT 16
#define VISIBLE_ROWS 6
#define HELP_TOP (VISIBLE_ROWS * ROW_HEIGHT)
#define SLOT_LEFT 102
#define SLOT_WIDTH 48
#define ARROW_LEFT 200
#define CAPTURE_FRAMES (5 * 60)

// The rows after the actions or the buttons of the mouse
enum
{
    ROW_RESET,
    ROW_CANCEL,
    NUM_EXTRA_ROWS
};

// On the mouse's page, after its buttons
#define MOUSE_WHEEL_ROW PC_MOUSE_BUTTON_COUNT

static void Task_ControlsMenu(u8 taskId);
static void Task_WaitForKey(u8 taskId);

static struct
{
    void (*close)(u8 taskId);
    const u8 *message; // shown instead of the help until the cursor moves
    u8 messageBuffer[60];
    s16 timer;
    s8 row;
    u8 slot;
    u8 top;
    u8 device;
    bool8 confirmReset;
} sMenu = {0};

static const u8 *const sDeviceNames[PC_DEVICE_COUNT] =
{
    [PC_DEVICE_KEYBOARD] = COMPOUND_STRING("KEYBOARD"),
    [PC_DEVICE_GAMEPAD]  = COMPOUND_STRING("GAMEPAD"),
    [PC_DEVICE_MOUSE]    = COMPOUND_STRING("MOUSE"),
};

static const u8 *const sMouseNames[PC_MOUSE_BUTTON_COUNT + 1] =
{
    [PC_MOUSE_LEFT]   = COMPOUND_STRING("LEFT CLICK"),
    [PC_MOUSE_RIGHT]  = COMPOUND_STRING("RIGHT CLICK"),
    [PC_MOUSE_MIDDLE] = COMPOUND_STRING("WHEEL CLICK"),
    [PC_MOUSE_SIDE_1] = COMPOUND_STRING("SIDE 1"),
    [PC_MOUSE_SIDE_2] = COMPOUND_STRING("SIDE 2"),
    [MOUSE_WHEEL_ROW] = COMPOUND_STRING("WHEEL"),
};

static const struct
{
    const u8 *name;
    const u8 *help;
} sActions[PC_ACTION_COUNT + 1] =
{
    [PC_ACTION_UP]           = {COMPOUND_STRING("UP"), COMPOUND_STRING("Moves you and the cursor.")},
    [PC_ACTION_DOWN]         = {COMPOUND_STRING("DOWN"), COMPOUND_STRING("Moves you and the cursor.")},
    [PC_ACTION_LEFT]         = {COMPOUND_STRING("LEFT"), COMPOUND_STRING("Moves you and the cursor.")},
    [PC_ACTION_RIGHT]        = {COMPOUND_STRING("RIGHT"), COMPOUND_STRING("Moves you and the cursor.")},
    [PC_ACTION_CONFIRM]      = {COMPOUND_STRING("CONFIRM"), COMPOUND_STRING("Talks to people and chooses.")},
    [PC_ACTION_CANCEL]       = {COMPOUND_STRING("CANCEL"), COMPOUND_STRING("Goes back, or answers NO.")},
    [PC_ACTION_MENU]         = {COMPOUND_STRING("MENU"), COMPOUND_STRING("Opens the MENU and pauses.")},
    [PC_ACTION_RUN]          = {COMPOUND_STRING("RUN"), COMPOUND_STRING("Runs, or does ACRO BIKE tricks.")},
    [PC_ACTION_ITEM]         = {COMPOUND_STRING("USE ITEM"), COMPOUND_STRING("Uses the registered item.")},
    [PC_ACTION_SORT]         = {COMPOUND_STRING("SORT"), COMPOUND_STRING("Moves things around in lists.")},
    [PC_ACTION_MORE]         = {COMPOUND_STRING("MORE"), COMPOUND_STRING("Shows more, or jumps to OK.")},
    [PC_ACTION_PAGE_LEFT]    = {COMPOUND_STRING("PAGE LEFT"), COMPOUND_STRING("Turns to the page before.")},
    [PC_ACTION_PAGE_RIGHT]   = {COMPOUND_STRING("PAGE RIGHT"), COMPOUND_STRING("Turns to the next page.")},
    [PC_ACTION_FAST_FORWARD] = {COMPOUND_STRING("FAST FORWARD"), COMPOUND_STRING("Speeds up the game while held.")},
    [PC_ACTION_MUTE]         = {COMPOUND_STRING("MUTE"), COMPOUND_STRING("Turns the sound off and on.")},
    [PC_ACTION_NONE]         = {COMPOUND_STRING("NOTHING"), COMPOUND_STRING("Does nothing.")},
};

// Contents of the rows

// The gamepad's directions can't be changed.
static s32 GetFirstAction(void)
{
    return sMenu.device == PC_DEVICE_GAMEPAD ? PC_ACTION_CONFIRM : PC_ACTION_UP;
}

static s32 CountRows(void)
{
    if (sMenu.device == PC_DEVICE_MOUSE)
        return PC_MOUSE_BUTTON_COUNT + 1 + NUM_EXTRA_ROWS;
    return PC_ACTION_COUNT - GetFirstAction() + NUM_EXTRA_ROWS;
}

static bool32 IsExtraRow(s32 row, s32 extra)
{
    return row == CountRows() - NUM_EXTRA_ROWS + extra;
}

static bool32 IsBindingRow(s32 row)
{
    return row >= 0 && row < CountRows() - NUM_EXTRA_ROWS;
}

static s32 CountSlots(void)
{
    return sMenu.device == PC_DEVICE_KEYBOARD ? 2 : 1;
}

static u8 *AsciiToGameText(u8 *dest, const char *src)
{
    for (; *src != '\0'; src++)
    {
        if (*src >= 'A' && *src <= 'Z')
            *dest++ = CHAR_A + *src - 'A';
        else if (*src >= '0' && *src <= '9')
            *dest++ = CHAR_0 + *src - '0';
        else
            *dest++ = CHAR_SPACE;
    }
    *dest = EOS;
    return dest;
}

static const u8 *GetHelp(void)
{
    if (sMenu.message != NULL)
        return sMenu.message;
    if (sMenu.row == ROW_TABS)
        return STATIC_STRING("Letters still type when you name\nsomething.");
    if (IsExtraRow(sMenu.row, ROW_RESET))
        return STATIC_STRING("Undoes the changes to this page.");
    if (IsExtraRow(sMenu.row, ROW_CANCEL))
        return STATIC_STRING("Returns to the options.");
    if (sMenu.device != PC_DEVICE_MOUSE)
        return sActions[GetFirstAction() + sMenu.row].help;
    if (sMenu.row == MOUSE_WHEEL_ROW)
        return STATIC_STRING("Moves through lists.");
    return sActions[PcGetMouseAction(sMenu.row)].help;
}

// Drawing

static s32 GetTabX(s32 device)
{
    s32 x = 14, i;

    for (i = 0; i < device; i++)
        x += GetStringWidth(FONT_NORMAL, sDeviceNames[i], 0) + 14;
    return x;
}

static void DrawTabs(void)
{
    s32 i;

    FillWindowPixelBuffer(WIN_OPTION_HEADER, PIXEL_FILL(1));
    for (i = 0; i < PC_DEVICE_COUNT; i++)
        OptionMenu_Print(WIN_OPTION_HEADER, FONT_NORMAL, sDeviceNames[i], GetTabX(i), 1, i == sMenu.device);
    if (sMenu.row == ROW_TABS)
    {
        OptionMenu_Print(WIN_OPTION_HEADER, FONT_NORMAL, STATIC_STRING("{LEFT_ARROW}"), 2, 1, TRUE);
        OptionMenu_Print(WIN_OPTION_HEADER, FONT_NORMAL, STATIC_STRING("{RIGHT_ARROW}"), 198, 1, TRUE);
    }
    CopyWindowToVram(WIN_OPTION_HEADER, COPYWIN_FULL);
}

static void DrawSlot(s32 row, s32 slot, s32 y)
{
    bool32 selected = (row == sMenu.row && slot == sMenu.slot);
    u8 text[24];
    u32 font = FONT_NORMAL;

    if (selected && FuncIsActiveTask(Task_WaitForKey))
        StringCopy(text, STATIC_STRING("PRESS…"));
    else
        AsciiToGameText(text, PcGetKeyLabel(sMenu.device, PcGetBinding(sMenu.device, GetFirstAction() + row, slot)));
    if (text[0] == EOS)
        StringCopy(text, STATIC_STRING("---"));
    if (GetStringWidth(font, text, 0) > SLOT_WIDTH)
        font = FONT_NARROW;
    OptionMenu_Print(WIN_OPTIONS, font, text, SLOT_LEFT + slot * (SLOT_WIDTH + 2), y, selected);
}

static void DrawRow(s32 row)
{
    s32 y = (row - sMenu.top) * ROW_HEIGHT + 1;
    const u8 *name;
    s32 i;

    if (IsExtraRow(row, ROW_RESET))
        name = STATIC_STRING("RESET THIS PAGE");
    else if (IsExtraRow(row, ROW_CANCEL))
        name = gText_OptionMenuCancel;
    else if (sMenu.device == PC_DEVICE_MOUSE)
        name = sMouseNames[row];
    else
        name = sActions[GetFirstAction() + row].name;
    AddTextPrinterParameterized(WIN_OPTIONS, FONT_NORMAL, name, 8, y, TEXT_SKIP_DRAW, NULL);

    if (!IsBindingRow(row))
        return;
    if (sMenu.device != PC_DEVICE_MOUSE)
    {
        for (i = 0; i < CountSlots(); i++)
            DrawSlot(row, i, y);
        return;
    }
    if (row == MOUSE_WHEEL_ROW)
        name = STATIC_STRING("UP AND DOWN");
    else
        name = sActions[PcGetMouseAction(row)].name;
    OptionMenu_Print(WIN_OPTIONS, FONT_NORMAL, name, SLOT_LEFT, y, row != PC_MOUSE_LEFT && row != MOUSE_WHEEL_ROW);
}

static void DrawPage(void)
{
    s32 i;

    FillWindowPixelBuffer(WIN_OPTIONS, PIXEL_FILL(1));
    for (i = sMenu.top; i < min(sMenu.top + VISIBLE_ROWS, CountRows()); i++)
        DrawRow(i);
    if (sMenu.top != 0)
        OptionMenu_Print(WIN_OPTIONS, FONT_NORMAL, STATIC_STRING("{UP_ARROW}"), ARROW_LEFT, 1, TRUE);
    if (sMenu.top + VISIBLE_ROWS < CountRows())
        OptionMenu_Print(WIN_OPTIONS, FONT_NORMAL, STATIC_STRING("{DOWN_ARROW}"), ARROW_LEFT, HELP_TOP - ROW_HEIGHT + 1, TRUE);
    OptionMenu_Print(WIN_OPTIONS, FONT_NARROW, GetHelp(), 8, HELP_TOP + 1, FALSE);
    CopyWindowToVram(WIN_OPTIONS, COPYWIN_FULL);
    OptionMenu_HighlightRow(sMenu.row == ROW_TABS ? ROW_TABS : sMenu.row - sMenu.top);
}

static void Redraw(void)
{
    DrawTabs();
    DrawPage();
}

// Changes

static void MoveTo(s32 row, s32 slot)
{
    sMenu.row = row;
    sMenu.slot = slot;
    sMenu.message = NULL;
    sMenu.confirmReset = FALSE;
    if (row != ROW_TABS)
    {
        if (row < sMenu.top)
            sMenu.top = row;
        if (row >= sMenu.top + VISIBLE_ROWS)
            sMenu.top = row - VISIBLE_ROWS + 1;
    }
    else
    {
        sMenu.top = 0;
    }
    Redraw();
}

static void ChangeDevice(s32 step)
{
    sMenu.device = (sMenu.device + step + PC_DEVICE_COUNT) % PC_DEVICE_COUNT;
    sMenu.top = 0;
    MoveTo(sMenu.row == ROW_TABS ? ROW_TABS : 0, 0);
}

static void ShowMessage(const u8 *name, const u8 *text)
{
    StringCopy(StringCopy(sMenu.messageBuffer, name), text);
    sMenu.message = sMenu.messageBuffer;
}

static void SetKey(s32 key)
{
    s32 action = GetFirstAction() + sMenu.row;
    s32 old = PcGetBinding(sMenu.device, action, sMenu.slot);
    s32 owner = PC_ACTION_NONE;
    s32 blocked, i;

    if (key == PC_KEY_DELETE)
        key = 0;
    for (i = 0; i < PC_ACTION_COUNT && key != 0; i++)
        if (i != action && (PcGetBinding(sMenu.device, i, 0) == key || PcGetBinding(sMenu.device, i, 1) == key))
            owner = i;

    blocked = PcSetBinding(sMenu.device, action, sMenu.slot, key);
    if (blocked != PC_ACTION_NONE)
    {
        ShowMessage(sActions[blocked].name, STATIC_STRING(" needs a key."));
        PlaySE(SE_FAILURE);
        return;
    }
    if (owner != PC_ACTION_NONE)
        ShowMessage(sActions[owner].name, old != 0 ? STATIC_STRING(" has the old key now.") : STATIC_STRING(" lost this key."));
    PlaySE(SE_SELECT);
}

static void StepMouseAction(s32 step)
{
    // The directions are for the wheel.
    const s32 first = PC_ACTION_CONFIRM;
    const s32 count = PC_ACTION_COUNT + 1 - first;

    if (sMenu.row == PC_MOUSE_LEFT || sMenu.row == MOUSE_WHEEL_ROW)
    {
        sMenu.message = STATIC_STRING("This one always does the same.");
        PlaySE(SE_FAILURE);
    }
    else
    {
        PcSetMouseAction(sMenu.row, (PcGetMouseAction(sMenu.row) - first + step + count) % count + first);
        PlaySE(SE_SELECT);
    }
    DrawPage();
}

static void Task_WaitForKey(u8 taskId)
{
    s32 key = PcGetCapturedKey();

    PcMouseSelect(-1, 0);
    if (key == 0 && --sMenu.timer != 0 && !JOY_NEW(A_BUTTON))
        return;
    PcStopCapture();
    gTasks[taskId].func = Task_ControlsMenu;
    sMenu.message = NULL;
    if (key > 0)
        SetKey(key);
    DrawPage();
}

static void Choose(u8 taskId)
{
    if (sMenu.row == ROW_TABS)
        return;
    if (IsExtraRow(sMenu.row, ROW_CANCEL))
    {
        sMenu.close(taskId);
    }
    else if (IsExtraRow(sMenu.row, ROW_RESET))
    {
        if (sMenu.confirmReset)
        {
            PcResetBindings(sMenu.device);
            sMenu.message = STATIC_STRING("The first settings are back.");
        }
        else
        {
            sMenu.message = STATIC_STRING("Choose it again to reset the page.");
        }
        sMenu.confirmReset ^= TRUE;
        PlaySE(SE_SELECT);
        DrawPage();
    }
    else if (sMenu.device == PC_DEVICE_MOUSE)
    {
        StepMouseAction(1);
    }
    else
    {
        PcStartCapture(sMenu.device);
        sMenu.timer = CAPTURE_FRAMES;
        sMenu.message = sMenu.device == PC_DEVICE_KEYBOARD ? STATIC_STRING("Press the new key, or DELETE for none.")
                                                          : STATIC_STRING("Press the new button.");
        gTasks[taskId].func = Task_WaitForKey;
        PlaySE(SE_SELECT);
        DrawPage();
    }
}

static void FollowMouse(void)
{
    s32 item = -1;
    s32 x, y, i;

    if (sMenu.top != 0)
        PcMouseAddButton(16 + ARROW_LEFT - 2, 40, 12, ROW_HEIGHT, DPAD_UP);
    if (sMenu.top + VISIBLE_ROWS < CountRows())
        PcMouseAddButton(16 + ARROW_LEFT - 2, 40 + HELP_TOP - ROW_HEIGHT, 12, ROW_HEIGHT, DPAD_DOWN);

    if (PcMouseInWindow(WIN_OPTION_HEADER, &x, &y))
    {
        for (i = 0; i < PC_DEVICE_COUNT - 1 && x >= GetTabX(i + 1) - 7; i++)
            ;
        if (PcMouseClicked() && i != sMenu.device)
            ChangeDevice(i - sMenu.device);
    }
    else if (PcMouseInWindow(WIN_OPTIONS, &x, &y) && y < HELP_TOP && x < ARROW_LEFT - 2)
    {
        s32 row = sMenu.top + y / ROW_HEIGHT;

        if (row < CountRows())
        {
            item = row * 2;
            if (IsBindingRow(row) && CountSlots() == 2 && x >= SLOT_LEFT + SLOT_WIDTH)
                item++;
        }
    }
    if (PcMouseSelect(item, sMenu.row == ROW_TABS ? -1 : sMenu.row * 2 + sMenu.slot))
        MoveTo(item / 2, item % 2);
}

static void Task_ControlsMenu(u8 taskId)
{
    s32 rows = CountRows();

    FollowMouse();
    if (JOY_NEW(L_BUTTON))
    {
        ChangeDevice(-1);
    }
    else if (JOY_NEW(R_BUTTON))
    {
        ChangeDevice(1);
    }
    else if (JOY_NEW(A_BUTTON))
    {
        Choose(taskId);
    }
    else if (JOY_NEW(B_BUTTON))
    {
        sMenu.close(taskId);
    }
    else if (JOY_REPEAT(DPAD_UP))
    {
        s32 row = sMenu.row == ROW_TABS ? rows - 1 : sMenu.row - 1;

        MoveTo(row, IsBindingRow(row) ? sMenu.slot : 0);
    }
    else if (JOY_REPEAT(DPAD_DOWN))
    {
        s32 row = sMenu.row == rows - 1 ? ROW_TABS : sMenu.row + 1;

        MoveTo(row, IsBindingRow(row) ? sMenu.slot : 0);
    }
    else if (JOY_REPEAT(DPAD_LEFT | DPAD_RIGHT))
    {
        s32 step = JOY_REPEAT(DPAD_RIGHT) ? 1 : -1;

        if (sMenu.row == ROW_TABS)
            ChangeDevice(step);
        else if (!IsBindingRow(sMenu.row))
            return;
        else if (sMenu.device == PC_DEVICE_MOUSE)
            StepMouseAction(step);
        else if (CountSlots() == 2)
            MoveTo(sMenu.row, !sMenu.slot);
    }
}

void OpenControlsMenu(u8 taskId, void (*close)(u8 taskId))
{
    memset(&sMenu, 0, sizeof(sMenu));
    sMenu.close = close;
    gTasks[taskId].func = Task_ControlsMenu;
    Redraw();
}
