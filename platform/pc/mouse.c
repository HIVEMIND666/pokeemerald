// Mouse control. Menus ask what the mouse points at and move their own cursors.
// Each click does one of these:
// - If it is on an item of an open menu, that menu selects the item and sees a
//   press of the A Button in the same frame. Clicks beside the items do nothing.
// - If no menu asked about the mouse this frame, the click is the A Button from
//   the next frame on, which advances text, talks to people and so on.
// A right click is the B Button in the same way, and the wheel is up and down.

#include "global.h"
#include "host.h"
#include "main.h"
#include "overworld.h"
#include "script.h"
#include "window.h"
#include "pc_internal.h"

// A picture that acts as a button, such as the arrow of a scrolling list.
struct MouseButton
{
    int left, top, width, height;
    int buttons;
};

#define MAX_BUTTONS 8
#define REPEAT_START 20
#define REPEAT_CONTINUE 5

// How long a click waits for a cursor to stop moving.
#define WAIT_FRAMES 12

static struct HostMouse sMouse;
static int sX, sY; // on the GBA's screen
static bool32 sInUse; // more recently than the buttons
static bool32 sClicked, sRightClicked;
static bool32 sClickUsed, sRightClickUsed;
static bool32 sMenuOpen; // a menu asked about the mouse this frame
static bool32 sWait;
static int sWaitTimer;
static int sWheel;
static int sWheelPresses;
static bool32 sWheelReleased;
static u16 sHeldButtons; // held by the mouse's buttons
static struct MouseButton sButtons[MAX_BUTTONS];
static int sNumButtons;
static int sRepeatTimer;

// Decides what happens to the clicks that the last frame's game code ignored.
static void FinishClicks(void)
{
    if (sWait)
    {
        sWaitTimer = WAIT_FRAMES;
        return;
    }
    if (sWaitTimer != 0 && !sMenuOpen)
    {
        if (--sWaitTimer == 0)
            sClicked = sRightClicked = FALSE;
        return;
    }
    if (sClicked && !sClickUsed && !sMenuOpen)
        sHeldButtons |= A_BUTTON;
    if (sRightClicked && !sRightClickUsed)
        sHeldButtons |= B_BUTTON;
    sClicked = sRightClicked = FALSE;
    sWaitTimer = 0;
}

// Checks the buttons that the game showed in the last frame.
static u16 PressMouseButtons(void)
{
    int i;

    for (i = 0; i < sNumButtons; i++)
    {
        const struct MouseButton *button = &sButtons[i];

        if (!PcMouseInBox(button->left, button->top, button->width, button->height))
            continue;
        if (sMouse.leftClicked)
            sRepeatTimer = REPEAT_START;
        else if (!sMouse.leftHeld || sRepeatTimer == 0 || --sRepeatTimer != 0)
            return 0;
        else
            sRepeatTimer = REPEAT_CONTINUE;
        sClicked = FALSE;
        // Lists scroll in place when the wheel turns.
        if (button->buttons == DPAD_UP)
            sWheel = 1;
        else if (button->buttons == DPAD_DOWN)
            sWheel = -1;
        else
            return button->buttons;
        return 0;
    }
    if (!sMouse.leftHeld)
        sRepeatTimer = 0;
    return 0;
}

int PcMouseAllowsKeyboard(void)
{
    // With mouse controls, the keyboard only works in the few places that the
    // mouse can't handle, so that nobody gets stuck there.
    return PcGetSetting(PC_SETTING_CONTROLS) != PC_CONTROLS_MOUSE
        || (!sMenuOpen && (gMain.callback2 != CB2_Overworld || ArePlayerFieldControlsLocked()));
}

// Runs between frames. Takes the buttons that are held, and adds the mouse's.
u16 PcMouseRunFrame(u16 keys)
{
    struct HostMouse old = sMouse;
    u16 buttons;

    FinishClicks();
    // Out on the map, the wheel would turn the player around.
    if (sMenuOpen || gMain.callback2 != CB2_Overworld)
        sWheelPresses = min(max(sWheelPresses + sWheel, -8), 8);
    sWait = sMenuOpen = sClickUsed = sRightClickUsed = FALSE;

    HostGetMouse(&sMouse);
    if (PcGetSetting(PC_SETTING_CONTROLS) == PC_CONTROLS_KEYBOARD)
    {
        memset(&sMouse, 0, sizeof(sMouse));
        sMouse.x = sMouse.y = -1;
    }
    PpuFrameToScreen(sMouse.x, sMouse.y, &sX, &sY);
    if (sMouse.x != old.x || sMouse.y != old.y || sMouse.leftClicked || sMouse.rightClicked)
        sInUse = TRUE;
    if (sMouse.leftClicked)
        sClicked = TRUE;
    if (sMouse.rightClicked)
        sRightClicked = TRUE;
    sWheel = sMouse.wheel;

    buttons = sHeldButtons | PressMouseButtons();
    sNumButtons = 0;
    if (!sMouse.leftHeld)
        sHeldButtons &= ~A_BUTTON;
    if (!sMouse.rightHeld)
        sHeldButtons &= ~B_BUTTON;

    // Each step of the wheel is a press and a release.
    if (sWheelPresses != 0 && sWheelReleased)
    {
        buttons |= sWheelPresses > 0 ? DPAD_UP : DPAD_DOWN;
        sWheelPresses += sWheelPresses > 0 ? -1 : 1;
        sWheelReleased = FALSE;
    }
    else
    {
        sWheelReleased = TRUE;
    }
    // Leave the cursor alone while something else moves it.
    if (keys != 0 || (buttons & DPAD_ANY))
        sInUse = FALSE;
    return keys | buttons;
}

void PcMouseRest(void)
{
    sInUse = FALSE;
}

int PcMouseInBox(int left, int top, int width, int height)
{
    return sX >= left && sX < left + width && sY >= top && sY < top + height;
}

int PcMouseInWindow(int windowId, int *x, int *y)
{
    const struct WindowTemplate *window = &gWindows[windowId].window;
    int offsetX = IO16(REG_OFFSET_BG0HOFS + window->bg * 4);
    int offsetY = IO16(REG_OFFSET_BG0VOFS + window->bg * 4);

    if (sX < 0 || sY < 0 || sX >= SCREEN_W || sY >= SCREEN_H)
        return FALSE;
    // Backgrounds repeat every 256 or 512 pixels, depending on their size.
    *x = (sX + offsetX - window->tilemapLeft * 8) & 0xFF;
    *y = (sY + offsetY - window->tilemapTop * 8) & (IO16(REG_OFFSET_BG0CNT + window->bg * 2) & BGCNT_TXT256x512 ? 0x1FF : 0xFF);
    return *x < window->width * 8 && *y < window->height * 8;
}

void PcMouseGetPos(int *x, int *y)
{
    *x = sX;
    *y = sY;
}

int PcMouseSelect(int item, int current)
{
    sMenuOpen = TRUE;
    if (item < 0 || (!sClicked && !sInUse))
        return FALSE;
    if (sClicked && !sClickUsed)
    {
        gMain.newKeys |= A_BUTTON;
        sClickUsed = TRUE;
    }
    return item != current;
}

int PcMouseClicked(void)
{
    if (!sClicked || sClickUsed)
        return FALSE;
    sClickUsed = TRUE;
    return TRUE;
}

int PcMouseRightClicked(int ready)
{
    if (!sRightClicked)
        return FALSE;
    if (!ready)
    {
        sWait = TRUE;
        return FALSE;
    }
    sRightClickUsed = TRUE;
    return TRUE;
}

int PcMouseHeld(void)
{
    return sMouse.leftHeld;
}

int PcMouseGetMapPos(int *x, int *y)
{
    return PpuFrameToMap(sMouse.x, sMouse.y, x, y);
}

int PcMouseWheel(void)
{
    int wheel = sWheel;

    sWheel = 0;
    return wheel;
}

void PcMouseAddButton(int left, int top, int width, int height, int buttons)
{
    struct MouseButton *button = &sButtons[sNumButtons];

    if (sNumButtons == MAX_BUTTONS)
        return;
    sNumButtons++;
    button->left = left;
    button->top = top;
    button->width = width;
    button->height = height;
    button->buttons = buttons;
}

void PcMouseWait(void)
{
    sWait = TRUE;
}
