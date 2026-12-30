// What each key, mouse button and gamepad button does. Every one of them does a
// single action, and an action does the same everywhere in the game. The player can
// change them on the pages behind CHANGE KEYS in the option menu.
//
// This file belongs to the program around the game, like settings.c, so a soft reset
// or closing the pause menu doesn't touch it.

#include "global.h"
#include "host.h"
#include "pc_internal.h"

struct KeyName
{
    u8 key;
    const char *name;  // in pokeemerald.ini
    const char *label; // on the page of the option menu
    const char *hint;  // in the small pictures of keys. NULL if it is the label
};

// The codes are those of Windows. Letters and digits are their own codes.
#define KEY_BACKSPACE 0x08
#define KEY_TAB       0x09
#define KEY_ENTER     0x0D
#define KEY_ESCAPE    0x1B
#define KEY_LEFT      0x25
#define KEY_UP        0x26
#define KEY_RIGHT     0x27
#define KEY_DOWN      0x28
#define KEY_LSHIFT    0xA0
#define KEY_RSHIFT    0xA1

static const struct KeyName sKeyNames[] =
{
    {KEY_BACKSPACE, "Backspace", "BACKSPACE"}, {KEY_TAB, "Tab", "TAB"}, {KEY_ENTER, "Enter", "ENTER"},
    {KEY_ESCAPE, "Escape", "ESC"}, {0x20, "Space", "SPACE"}, {0x14, "CapsLock", "CAPS LOCK", "CAPS"},
    {KEY_LEFT, "Left", "LEFT"}, {KEY_UP, "Up", "UP"}, {KEY_RIGHT, "Right", "RIGHT"}, {KEY_DOWN, "Down", "DOWN"},
    {KEY_LSHIFT, "LShift", "L SHIFT", "SHIFT"}, {KEY_RSHIFT, "RShift", "R SHIFT", "SHIFT"},
    {0xA2, "LCtrl", "L CTRL", "CTRL"}, {0xA3, "RCtrl", "R CTRL", "CTRL"},
    {0x21, "PageUp", "PAGE UP", "PG UP"}, {0x22, "PageDown", "PAGE DOWN", "PG DN"},
    {0x23, "End", "END"}, {0x24, "Home", "HOME"}, {0x2D, "Insert", "INSERT", "INS"},
    {0xBC, "Comma", "COMMA"}, {0xBE, "Period", "PERIOD"}, {0xBA, "Semicolon", "SEMICOLON", "SEMI"},
    {0xBF, "Slash", "SLASH"}, {0xBD, "Minus", "MINUS"}, {0xBB, "Equals", "EQUALS", "EQUAL"},
    {0xDB, "LBracket", "L BRACKET", "L BRKT"}, {0xDD, "RBracket", "R BRACKET", "R BRKT"},
    {0xDC, "Backslash", "BACKSLASH", "BSLASH"}, {0xDE, "Quote", "QUOTE"}, {0xC0, "Backquote", "TILDE"},
    {0x60, "Num0", "NUM 0"}, {0x61, "Num1", "NUM 1"}, {0x62, "Num2", "NUM 2"}, {0x63, "Num3", "NUM 3"},
    {0x64, "Num4", "NUM 4"}, {0x65, "Num5", "NUM 5"}, {0x66, "Num6", "NUM 6"}, {0x67, "Num7", "NUM 7"},
    {0x68, "Num8", "NUM 8"}, {0x69, "Num9", "NUM 9"}, {0x6A, "NumTimes", "NUM TIMES", "NUM X"},
    {0x6B, "NumPlus", "NUM PLUS"}, {0x6D, "NumMinus", "NUM MINUS"}, {0x6E, "NumPeriod", "NUM DOT"},
    {0x6F, "NumSlash", "NUM SLASH"},
};

// Indexed by the bits of HostGetGamepad, plus one.
static const struct KeyName sPadNames[] =
{
    {1, "A", "A"}, {2, "B", "B"}, {3, "X", "X"}, {4, "Y", "Y"}, {5, "LB", "LB"}, {6, "RB", "RB"},
    {7, "LT", "LT"}, {8, "RT", "RT"}, {9, "Back", "BACK"}, {10, "Start", "START"},
    {11, "LStick", "L STICK"}, {12, "RStick", "R STICK"},
};

static const char *const sMouseNames[PC_MOUSE_BUTTON_COUNT] = {"Left", "Right", "Middle", "Side1", "Side2"};
static const char *const sMouseHints[PC_MOUSE_BUTTON_COUNT] = {"CLICK", "R CLICK", "WHEEL", "SIDE 1", "SIDE 2"};

struct Action
{
    const char *name;
    u16 button; // the bit in REG_KEYINPUT, or 0
    u8 keys[2];
    u8 pad;
};

static const struct Action sActions[PC_ACTION_COUNT] =
{
    [PC_ACTION_UP]           = {"Up",          DPAD_UP,       {KEY_UP, 'W'}},
    [PC_ACTION_DOWN]         = {"Down",        DPAD_DOWN,     {KEY_DOWN, 'S'}},
    [PC_ACTION_LEFT]         = {"Left",        DPAD_LEFT,     {KEY_LEFT, 'A'}},
    [PC_ACTION_RIGHT]        = {"Right",       DPAD_RIGHT,    {KEY_RIGHT, 'D'}},
    [PC_ACTION_CONFIRM]      = {"Confirm",     A_BUTTON,      {'X', KEY_ENTER}, 1},
    [PC_ACTION_CANCEL]       = {"Cancel",      B_BUTTON,      {'Z', KEY_BACKSPACE}, 2},
    [PC_ACTION_MENU]         = {"Menu",        START_BUTTON,  {KEY_ESCAPE}, 10},
    [PC_ACTION_RUN]          = {"Run",         RUN_BUTTON,    {KEY_LSHIFT, KEY_RSHIFT}, 3},
    [PC_ACTION_ITEM]         = {"Item",        SELECT_BUTTON, {'C'}, 4},
    [PC_ACTION_SORT]         = {"Sort",        SORT_BUTTON,   {'R'}, 7},
    [PC_ACTION_MORE]         = {"More",        MORE_BUTTON,   {'F'}, 9},
    [PC_ACTION_PAGE_LEFT]    = {"PageLeft",    L_BUTTON,      {'Q'}, 5},
    [PC_ACTION_PAGE_RIGHT]   = {"PageRight",   R_BUTTON,      {'E'}, 6},
    [PC_ACTION_FAST_FORWARD] = {"FastForward", 0,             {KEY_TAB}, 8},
    [PC_ACTION_MUTE]         = {"Mute",        0,             {'M'}},
};

static const u8 sDefaultMouse[PC_MOUSE_BUTTON_COUNT] =
{
    PC_ACTION_CONFIRM, PC_ACTION_CANCEL, PC_ACTION_MENU, PC_ACTION_RUN, PC_ACTION_ITEM
};

static const char *const sSections[PC_DEVICE_COUNT] = {"Keyboard", "Gamepad", "Mouse"};

static u8 sKeys[2][PC_ACTION_COUNT][2]; // for the keyboard and the gamepad
static u8 sMouse[PC_MOUSE_BUTTON_COUNT];
static bool32 sLoaded;

static bool8 sIgnored[256]; // held keys that stay off until they are released
static int sIgnoredPad;
static int sCapturing = -1;
static int sLastDevice;
static bool32 sRunHeld;

// Names

static const struct KeyName *FindKeyName(int device, int key)
{
    const struct KeyName *names = device == PC_DEVICE_KEYBOARD ? sKeyNames : sPadNames;
    int count = device == PC_DEVICE_KEYBOARD ? ARRAY_COUNT(sKeyNames) : ARRAY_COUNT(sPadNames);
    static const char sText[] = "A\0B\0C\0D\0E\0F\0G\0H\0I\0J\0K\0L\0M\0N\0O\0P\0Q\0R\0S\0T\0U\0V\0W\0X\0Y\0Z\0"
                                "0\0001\0002\0003\0004\0005\0006\0007\0008\0009";
    static struct KeyName sName;
    int i;

    for (i = 0; i < count; i++)
        if (names[i].key == key)
            return &names[i];
    if (device != PC_DEVICE_KEYBOARD)
        return NULL;
    if (key >= 'A' && key <= 'Z')
        i = key - 'A';
    else if (key >= '0' && key <= '9')
        i = key - '0' + 26;
    else
        return NULL;
    sName.key = key;
    sName.name = sName.label = &sText[i * 2];
    sName.hint = NULL;
    return &sName;
}

static bool32 SameName(const char *a, const char *b)
{
    for (; *a != '\0' || *b != '\0'; a++, b++)
    {
        char x = *a >= 'a' && *a <= 'z' ? *a - 32 : *a;
        char y = *b >= 'a' && *b <= 'z' ? *b - 32 : *b;

        if (x != y)
            return FALSE;
    }
    return TRUE;
}

static int FindKey(int device, const char *text)
{
    int key;

    for (key = 1; key < 256; key++)
    {
        const struct KeyName *name = FindKeyName(device, key);

        if (name != NULL && SameName(name->name, text))
            return key;
    }
    return 0;
}

const char *PcGetKeyLabel(int device, int key)
{
    const struct KeyName *name = FindKeyName(device, key);

    return name != NULL ? name->label : "";
}

const char *PcGetActionHint(int action)
{
    int device = sLastDevice;
    const struct KeyName *name;
    int i;

    PcLoadBindings();
    if (device == PC_DEVICE_KEYBOARD && PcGetSetting(PC_SETTING_CONTROLS) == PC_CONTROLS_MOUSE)
        for (i = 0; i < PC_MOUSE_BUTTON_COUNT; i++)
            if (sMouse[i] == action)
                return sMouseHints[i];
    if (sKeys[device][action][0] == 0 && sKeys[device][action][1] == 0)
        device = PC_DEVICE_KEYBOARD;
    // Most keys type a letter then. These are what Enter and Backspace do.
    if (device == PC_DEVICE_KEYBOARD && PcIsTyping())
        switch (action)
        {
        case PC_ACTION_CONFIRM:
        case PC_ACTION_MORE:
            return "ENTER";
        case PC_ACTION_CANCEL:
            return "BACKSP";
        case PC_ACTION_PAGE_LEFT:
        case PC_ACTION_PAGE_RIGHT:
            return "PAGE";
        }
    name = FindKeyName(device, sKeys[device][action][sKeys[device][action][0] == 0]);
    if (name == NULL)
        return "";
    return name->hint != NULL ? name->hint : name->label;
}

// Settings file

static void SaveKeys(int device, int action)
{
    char text[64] = "None";
    int i, length = 0;

    for (i = 0; i < 2; i++)
    {
        const struct KeyName *name = FindKeyName(device, sKeys[device][action][i]);
        const char *c;

        if (name == NULL)
            continue;
        if (length != 0)
            text[length++] = ' ';
        for (c = name->name; *c != '\0'; c++)
            text[length++] = *c;
        text[length] = '\0';
    }
    HostWriteText(sSections[device], sActions[action].name, text);
}

static void SaveMouse(int button)
{
    HostWriteText(sSections[PC_DEVICE_MOUSE], sMouseNames[button],
                  sMouse[button] == PC_ACTION_NONE ? "None" : sActions[sMouse[button]].name);
}

// Reads up to two names of keys. Returns FALSE if there is no such line.
static bool32 ReadKeys(int device, const char *section, const char *entry, u8 *keys)
{
    char text[64];
    char *c = text;
    int count = 0;

    HostReadText(section, entry, text, sizeof(text));
    if (text[0] == '\0')
        return FALSE;
    keys[0] = keys[1] = 0;
    while (*c != '\0' && count < 2)
    {
        char *word = c;
        bool32 last;

        while (*c != '\0' && *c != ' ' && *c != ',')
            c++;
        last = (*c == '\0');
        *c = '\0';
        keys[count] = FindKey(device, word);
        if (keys[count] != 0)
            count++;
        if (!last)
            c++;
    }
    return TRUE;
}

static bool32 IsEssential(int device, int action)
{
    return action == PC_ACTION_CONFIRM || action == PC_ACTION_CANCEL || action == PC_ACTION_MENU
        || (device == PC_DEVICE_KEYBOARD && action <= PC_ACTION_RIGHT);
}

static void SetDefaultKeys(int device)
{
    int i;

    for (i = 0; i < PC_ACTION_COUNT; i++)
    {
        sKeys[device][i][0] = device == PC_DEVICE_KEYBOARD ? sActions[i].keys[0] : sActions[i].pad;
        sKeys[device][i][1] = device == PC_DEVICE_KEYBOARD ? sActions[i].keys[1] : 0;
    }
}

static void RemoveKey(int device, int key)
{
    int i, j;

    for (i = 0; i < PC_ACTION_COUNT; i++)
        for (j = 0; j < 2; j++)
            if (sKeys[device][i][j] == key)
                sKeys[device][i][j] = 0;
}

// Older versions kept the keys of the GBA's buttons under [Keys]. Takes over those
// that the player changed.
static void LoadOldKeys(void)
{
    static const struct { const char *name; u8 action; u8 keys[2]; } sOld[] =
    {
        {"A", PC_ACTION_CONFIRM, {'X'}}, {"B", PC_ACTION_CANCEL, {'Z'}},
        {"Select", PC_ACTION_ITEM, {KEY_BACKSPACE}}, {"Start", PC_ACTION_MENU, {KEY_ENTER}},
        {"Right", PC_ACTION_RIGHT, {KEY_RIGHT, 'D'}}, {"Left", PC_ACTION_LEFT, {KEY_LEFT, 'A'}},
        {"Up", PC_ACTION_UP, {KEY_UP, 'W'}}, {"Down", PC_ACTION_DOWN, {KEY_DOWN, 'S'}},
        {"R", PC_ACTION_PAGE_RIGHT, {'E'}}, {"L", PC_ACTION_PAGE_LEFT, {'Q'}},
        {"Run", PC_ACTION_RUN, {KEY_LSHIFT, KEY_RSHIFT}},
    };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sOld); i++)
    {
        u8 keys[2];

        if (!ReadKeys(PC_DEVICE_KEYBOARD, "Keys", sOld[i].name, keys) || keys[0] == 0
         || (keys[0] == sOld[i].keys[0] && keys[1] == sOld[i].keys[1])
         || (sOld[i].action == PC_ACTION_ITEM && keys[0] == KEY_BACKSPACE && keys[1] == KEY_RSHIFT)) // the oldest default
            continue;
        RemoveKey(PC_DEVICE_KEYBOARD, keys[0]);
        if (keys[1] != 0)
            RemoveKey(PC_DEVICE_KEYBOARD, keys[1]);
        sKeys[PC_DEVICE_KEYBOARD][sOld[i].action][0] = keys[0];
        sKeys[PC_DEVICE_KEYBOARD][sOld[i].action][1] = keys[1];
    }
}

static void SaveDevice(int device)
{
    int i;

    if (device == PC_DEVICE_MOUSE)
    {
        for (i = PC_MOUSE_RIGHT; i < PC_MOUSE_BUTTON_COUNT; i++)
            SaveMouse(i);
        return;
    }
    for (i = 0; i < PC_ACTION_COUNT; i++)
        if (device == PC_DEVICE_KEYBOARD || i > PC_ACTION_RIGHT)
            SaveKeys(device, i);
}

void PcLoadBindings(void)
{
    char text[64];
    int device, i, j;

    if (sLoaded)
        return;
    sLoaded = TRUE;
    for (device = 0; device < 2; device++)
    {
        SetDefaultKeys(device);
        HostReadText(sSections[device], "Confirm", text, sizeof(text));
        if (text[0] != '\0')
        {
            for (i = 0; i < PC_ACTION_COUNT; i++)
                ReadKeys(device, sSections[device], sActions[i].name, sKeys[device][i]);
        }
        else
        {
            if (device == PC_DEVICE_KEYBOARD)
                LoadOldKeys();
            SaveDevice(device); // so that there is something to edit
        }
        // A file edited by hand could leave the game without a key that it needs.
        for (i = 0; i < PC_ACTION_COUNT; i++)
            if (IsEssential(device, i) && sKeys[device][i][0] == 0 && sKeys[device][i][1] == 0)
            {
                SetDefaultKeys(device);
                break;
            }
    }

    memcpy(sMouse, sDefaultMouse, sizeof(sMouse));
    HostReadText(sSections[PC_DEVICE_MOUSE], sMouseNames[PC_MOUSE_RIGHT], text, sizeof(text));
    if (text[0] == '\0')
        SaveDevice(PC_DEVICE_MOUSE);
    for (i = PC_MOUSE_RIGHT; i < PC_MOUSE_BUTTON_COUNT; i++)
    {
        HostReadText(sSections[PC_DEVICE_MOUSE], sMouseNames[i], text, sizeof(text));
        if (SameName(text, "None"))
            sMouse[i] = PC_ACTION_NONE;
        for (j = 0; j < PC_ACTION_COUNT; j++)
            if (SameName(text, sActions[j].name))
                sMouse[i] = j;
    }
}

// Changes

int PcGetBinding(int device, int action, int slot)
{
    PcLoadBindings();
    return sKeys[device][action][slot];
}

int PcSetBinding(int device, int action, int slot, int key)
{
    u8 (*keys)[2] = sKeys[device];
    int old = PcGetBinding(device, action, slot);
    int i, j;

    if (key == old)
        return PC_ACTION_NONE;
    if (key == 0)
    {
        if (IsEssential(device, action) && keys[action][!slot] == 0)
            return action;
        keys[action][slot] = 0;
        SaveKeys(device, action);
        return PC_ACTION_NONE;
    }
    // The action that had the key gets the old one of this action.
    for (i = 0; i < PC_ACTION_COUNT; i++)
        for (j = 0; j < 2; j++)
            if (keys[i][j] == key)
            {
                if (i != action && old == 0 && IsEssential(device, i) && keys[i][!j] == 0)
                    return i;
                keys[i][j] = old;
                SaveKeys(device, i);
            }
    keys[action][slot] = key;
    SaveKeys(device, action);
    return PC_ACTION_NONE;
}

int PcGetMouseAction(int button)
{
    PcLoadBindings();
    return sMouse[button];
}

void PcSetMouseAction(int button, int action)
{
    PcLoadBindings();
    sMouse[button] = action;
    SaveMouse(button);
}

void PcResetBindings(int device)
{
    PcLoadBindings();
    if (device == PC_DEVICE_MOUSE)
        memcpy(sMouse, sDefaultMouse, sizeof(sMouse));
    else
        SetDefaultKeys(device);
    SaveDevice(device);
}

// Waiting for the player to press a new key

static void IgnoreHeldKeys(void)
{
    int i;

    for (i = 1; i < 256; i++)
        sIgnored[i] = HostKeyHeld(i) != 0;
    sIgnoredPad = HostGetGamepad();
}

void PcStartCapture(int device)
{
    IgnoreHeldKeys();
    HostGetPressedKey();
    sCapturing = device;
}

int PcGetCapturedKey(void)
{
    int key = HostGetPressedKey();
    int pad = HostGetGamepad() & PC_PAD_BUTTONS;
    int i;

    if (sCapturing == PC_DEVICE_GAMEPAD)
    {
        // Escape gives up, in case there is no gamepad.
        if (key == KEY_ESCAPE)
            return PC_CAPTURE_STOP;
        sIgnoredPad &= pad;
        for (i = 0; i < (int)ARRAY_COUNT(sPadNames); i++)
            if ((pad & ~sIgnoredPad) & (1 << i))
                return i + 1;
        return 0;
    }
    if (key == PC_KEY_DELETE)
        return key;
    return FindKeyName(PC_DEVICE_KEYBOARD, key) != NULL ? key : 0;
}

void PcStopCapture(void)
{
    sCapturing = -1;
    IgnoreHeldKeys();
}

// Buttons

#define BIT(action) (1 << (action))

// Returns the actions whose keys are held, as bits.
u32 PcReadActions(int useKeyboard, int typing)
{
    // These always work, so that nobody gets stuck.
    static const u32 sAlways = BIT(PC_ACTION_MENU) | BIT(PC_ACTION_CANCEL) | BIT(PC_ACTION_FAST_FORWARD) | BIT(PC_ACTION_MUTE);
    int pad = HostGetGamepad();
    u32 actions = 0, padActions = 0;
    int i, j;

    PcLoadBindings();
    if (sCapturing >= 0)
        return 0;

    for (i = 0; i < PC_ACTION_COUNT; i++)
        for (j = 0; j < 2; j++)
        {
            int key = sKeys[PC_DEVICE_KEYBOARD][i][j];

            if (key == 0)
                continue;
            if (!HostKeyHeld(key))
                sIgnored[key] = FALSE;
            // Keys that type stay off until they are released, so that the Enter that
            // finishes a name doesn't also choose something afterwards.
            else if (typing && HostKeyTypes(key))
                sIgnored[key] = TRUE;
            else if (!sIgnored[key])
                actions |= BIT(i);
        }
    if (!useKeyboard)
        actions &= sAlways;

    sIgnoredPad &= pad;
    pad &= ~sIgnoredPad;
    for (i = 0; i < PC_ACTION_COUNT; i++)
    {
        int key = sKeys[PC_DEVICE_GAMEPAD][i][0];

        if (key != 0 && (pad & (1 << (key - 1))))
            padActions |= BIT(i);
    }
    if (pad & PC_PAD_UP)
        padActions |= BIT(PC_ACTION_UP);
    if (pad & PC_PAD_DOWN)
        padActions |= BIT(PC_ACTION_DOWN);
    if (pad & PC_PAD_LEFT)
        padActions |= BIT(PC_ACTION_LEFT);
    if (pad & PC_PAD_RIGHT)
        padActions |= BIT(PC_ACTION_RIGHT);

    if (padActions != 0)
        sLastDevice = PC_DEVICE_GAMEPAD;
    else if (actions != 0)
        sLastDevice = PC_DEVICE_KEYBOARD;
    return actions | padActions;
}

void PcUseKeyboardHints(void)
{
    sLastDevice = PC_DEVICE_KEYBOARD;
}

// Does the actions that aren't part of the game, and returns the others as GBA buttons.
u16 PcDoActions(u32 actions)
{
    static bool32 sMuteHeld;
    bool32 mute = (actions & BIT(PC_ACTION_MUTE)) != 0;
    u16 buttons = 0;
    int i;

    for (i = 0; i < PC_ACTION_COUNT; i++)
        if (actions & BIT(i))
            buttons |= sActions[i].button;
    sRunHeld = (buttons & RUN_BUTTON) != 0;
    HostSetFastForward((actions & BIT(PC_ACTION_FAST_FORWARD)) != 0);
    if (mute && !sMuteHeld)
        HostToggleMute();
    sMuteHeld = mute;

    // A GBA's d-pad can't press opposite directions together, and the game
    // misbehaves if they are.
    if ((buttons & (DPAD_LEFT | DPAD_RIGHT)) == (DPAD_LEFT | DPAD_RIGHT))
        buttons &= ~(DPAD_LEFT | DPAD_RIGHT);
    if ((buttons & (DPAD_UP | DPAD_DOWN)) == (DPAD_UP | DPAD_DOWN))
        buttons &= ~(DPAD_UP | DPAD_DOWN);
    return buttons;
}

int PcRunHeld(void)
{
    return sRunHeld;
}
