// Windows backend: window, keyboard, gamepad, sound and timing.
// Uses only libraries that come with Windows, so the game is a single .exe.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "frame_size.h"
#include "gba_faults.h"
#include "pc_port.h"

#define WINDOW_CLASS "PokemonEmeraldPC"
#define WINDOW_TITLE "Pokemon Emerald"

#define KEY_A      0x001
#define KEY_B      0x002
#define KEY_SELECT 0x004
#define KEY_START  0x008
#define KEY_RIGHT  0x010
#define KEY_LEFT   0x020
#define KEY_UP     0x040
#define KEY_DOWN   0x080
#define KEY_R      0x100
#define KEY_L      0x200
#define KEY_RUN    0x400 // not a GBA button

#define WM_SET_SIZE (WM_APP + 0)

static HWND sWindow;
static CRITICAL_SECTION sFrameLock;
static CRITICAL_SECTION sSaveLock;
static uint32_t sFrame[MAX_FRAME_W * MAX_FRAME_H];
static int sFrameW = MIN_FRAME_W;
static int sFrameH = MIN_FRAME_H;
static volatile LONG sClientSize = MAKELONG(MIN_FRAME_W, MIN_FRAME_H);
static char sSavePath[MAX_PATH];
static char sSettingsPath[MAX_PATH];
static char sCrashPath[MAX_PATH];
static volatile LONG sFastForward;
static volatile LONG sHasFocus;
static volatile LONG sMuted;
static volatile LONG sWideView = TRUE;
static volatile LONG sSmallInterface = TRUE;
static int sAutosave = TRUE;
static volatile LONG sMousePos = MAKELONG(-1, -1); // in the window
static volatile LONG sMouseHeld; // MK_LBUTTON and MK_RBUTTON
static volatile LONG sMouseClicks;
static volatile LONG sMouseWheel;
static volatile LONG sTyping;
static volatile char sTyped[64]; // a queue from the window's thread to the game's
static volatile LONG sTypedStart, sTypedEnd;
static volatile LONG sMenuPressed;
static DWORD sGameThreadId;

// Video

void HostGetFrameSize(int *width, int *height)
{
    LONG size = sClientSize;

    FrameSizeForWindow(LOWORD(size), HIWORD(size), width, height);
}

void HostPresent(const uint32_t *pixels, int width, int height)
{
    EnterCriticalSection(&sFrameLock);
    memcpy(sFrame, pixels, width * height * sizeof(*pixels));
    sFrameW = width;
    sFrameH = height;
    LeaveCriticalSection(&sFrameLock);
    InvalidateRect(sWindow, NULL, FALSE);
}

static void Paint(HDC dc)
{
    static uint32_t sPixels[MAX_FRAME_W * MAX_FRAME_H];
    BITMAPINFO info = {0};
    HBRUSH black = GetStockObject(BLACK_BRUSH);
    RECT client, bar;
    int frameW, frameH, width, height, x, y, scale;

    EnterCriticalSection(&sFrameLock);
    frameW = sFrameW;
    frameH = sFrameH;
    memcpy(sPixels, sFrame, frameW * frameH * sizeof(*sPixels));
    LeaveCriticalSection(&sFrameLock);

    GetClientRect(sWindow, &client);
    scale = FrameScaleForWindow(client.right, client.bottom);
    FindPictureArea(client.right, client.bottom, frameW, frameH, &x, &y, &width, &height);

    if (y > 0)
    {
        SetRect(&bar, 0, 0, client.right, y);
        FillRect(dc, &bar, black);
    }
    if (y + height < client.bottom)
    {
        SetRect(&bar, 0, y + height, client.right, client.bottom);
        FillRect(dc, &bar, black);
    }
    if (x > 0)
    {
        SetRect(&bar, 0, y, x, y + height);
        FillRect(dc, &bar, black);
    }
    if (x + width < client.right)
    {
        SetRect(&bar, x + width, y, client.right, y + height);
        FillRect(dc, &bar, black);
    }

    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = frameW;
    info.bmiHeader.biHeight = -frameH; // top-down
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    SetStretchBltMode(dc, scale < 1 ? HALFTONE : COLORONCOLOR);
    SetBrushOrgEx(dc, 0, 0, NULL);
    StretchDIBits(dc, x, y, width, height, 0, 0, frameW, frameH, sPixels, &info, DIB_RGB_COLORS, SRCCOPY);
}

static WINDOWPLACEMENT sPlacement = {sizeof(sPlacement)}; // from before removing the border

static BOOL HasBorder(void)
{
    return (GetWindowLongA(sWindow, GWL_STYLE) & WS_OVERLAPPEDWINDOW) != 0;
}

static void RemoveBorder(void)
{
    GetWindowPlacement(sWindow, &sPlacement);
    SetWindowLongA(sWindow, GWL_STYLE, GetWindowLongA(sWindow, GWL_STYLE) & ~WS_OVERLAPPEDWINDOW);
}

static void RestoreBorder(void)
{
    SetWindowLongA(sWindow, GWL_STYLE, GetWindowLongA(sWindow, GWL_STYLE) | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(sWindow, &sPlacement);
    SetWindowPos(sWindow, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

static MONITORINFO GetMonitor(void)
{
    MONITORINFO monitor = {sizeof(monitor)};

    GetMonitorInfoA(MonitorFromWindow(sWindow, MONITOR_DEFAULTTOPRIMARY), &monitor);
    return monitor;
}

static void ToggleFullscreen(void)
{
    if (HasBorder())
    {
        RECT screen = GetMonitor().rcMonitor;

        RemoveBorder();
        SetWindowPos(sWindow, HWND_TOP, screen.left, screen.top, screen.right - screen.left,
                     screen.bottom - screen.top, SWP_FRAMECHANGED);
    }
    else
    {
        RestoreBorder();
    }
}

// Gives the picture area this size, in the middle of the monitor. Sizes that
// leave no room for the title bar or taskbar, such as the monitor's own size,
// get a window without a border.
static void SetWindowSize(int width, int height)
{
    MONITORINFO monitor = GetMonitor();
    RECT area = monitor.rcWork;
    RECT rect = {0, 0, width, height};

    if (width > monitor.rcMonitor.right - monitor.rcMonitor.left
     || height > monitor.rcMonitor.bottom - monitor.rcMonitor.top)
        return;

    if (!HasBorder())
        RestoreBorder();
    if (IsZoomed(sWindow))
        ShowWindow(sWindow, SW_RESTORE);

    AdjustWindowRect(&rect, GetWindowLongA(sWindow, GWL_STYLE), FALSE);
    if (rect.right - rect.left > area.right - area.left || rect.bottom - rect.top > area.bottom - area.top)
    {
        RemoveBorder();
        area = monitor.rcMonitor;
        SetRect(&rect, 0, 0, width, height);
    }
    OffsetRect(&rect, -rect.left, -rect.top);
    SetWindowPos(sWindow, HWND_TOP, area.left + (area.right - area.left - rect.right) / 2,
                 area.top + (area.bottom - area.top - rect.bottom) / 2, rect.right, rect.bottom, SWP_FRAMECHANGED);
}

void HostGetMonitorSize(int *width, int *height)
{
    RECT screen = GetMonitor().rcMonitor;

    *width = screen.right - screen.left;
    *height = screen.bottom - screen.top;
}

void HostGetWindowSize(int *width, int *height)
{
    LONG size = sClientSize;

    *width = LOWORD(size);
    *height = HIWORD(size);
}

void HostSetWindowSize(int width, int height)
{
    char value[16];

    snprintf(value, sizeof(value), "%d", width);
    WritePrivateProfileStringA("Display", "Width", value, sSettingsPath);
    snprintf(value, sizeof(value), "%d", height);
    WritePrivateProfileStringA("Display", "Height", value, sSettingsPath);
    // Only the window's own thread can resize it without waiting.
    PostMessageA(sWindow, WM_SET_SIZE, 0, MAKELPARAM(width, height));
}

int HostWideView(void)
{
    return sWideView;
}

// In a small window the text would be too small to read.
int HostSmallInterface(void)
{
    LONG size = sClientSize;

    return sSmallInterface && FrameScaleForWindow(LOWORD(size), HIWORD(size)) >= 2;
}

int HostSmallInterfaceChosen(void)
{
    return sSmallInterface;
}

void HostSetSmallInterface(int on)
{
    sSmallInterface = on;
    WritePrivateProfileStringA("Display", "SmallInterface", sSmallInterface ? "1" : "0", sSettingsPath);
}

void HostSetWideView(int on)
{
    sWideView = on;
    WritePrivateProfileStringA("Display", "WideView", sWideView ? "1" : "0", sSettingsPath);
}

int HostReadSetting(const char *name, int fallback)
{
    return GetPrivateProfileIntA("Options", name, fallback, sSettingsPath);
}

void HostWriteSetting(const char *name, int value)
{
    char text[16];

    snprintf(text, sizeof(text), "%d", value);
    WritePrivateProfileStringA("Options", name, text, sSettingsPath);
}

// Input

struct Binding
{
    const char *name;
    uint16_t button;
    int keys[2];
};

// Defaults. Each can be changed in pokeemerald.ini.
static struct Binding sBindings[] =
{
    {"A",      KEY_A,      {'X', 0}},
    {"B",      KEY_B,      {'Z', 0}},
    {"Select", KEY_SELECT, {VK_BACK, 0}},
    {"Start",  KEY_START,  {VK_RETURN, 0}},
    {"Right",  KEY_RIGHT,  {VK_RIGHT, 'D'}},
    {"Left",   KEY_LEFT,   {VK_LEFT, 'A'}},
    {"Up",     KEY_UP,     {VK_UP, 'W'}},
    {"Down",   KEY_DOWN,   {VK_DOWN, 'S'}},
    {"R",      KEY_R,      {'E', 0}},
    {"L",      KEY_L,      {'Q', 0}},
    {"Run",    KEY_RUN,    {VK_LSHIFT, VK_RSHIFT}},
};

static const struct { const char *name; int key; } sKeyNames[] =
{
    {"Backspace", VK_BACK}, {"Tab", VK_TAB}, {"Enter", VK_RETURN}, {"Space", VK_SPACE},
    {"Left", VK_LEFT}, {"Right", VK_RIGHT}, {"Up", VK_UP}, {"Down", VK_DOWN},
    {"LShift", VK_LSHIFT}, {"RShift", VK_RSHIFT}, {"LCtrl", VK_LCONTROL}, {"RCtrl", VK_RCONTROL},
    {"Comma", VK_OEM_COMMA}, {"Period", VK_OEM_PERIOD}, {"Semicolon", VK_OEM_1}, {"Slash", VK_OEM_2},
};

static int ParseKeyName(const char *name)
{
    size_t i;

    if (name[0] != '\0' && name[1] == '\0')
    {
        char c = name[0];

        if (c >= 'a' && c <= 'z')
            c -= 'a' - 'A';
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
            return c;
    }
    for (i = 0; i < sizeof(sKeyNames) / sizeof(sKeyNames[0]); i++)
        if (lstrcmpiA(name, sKeyNames[i].name) == 0)
            return sKeyNames[i].key;
    return 0;
}

static const char *GetKeyName(int key, char *buffer)
{
    size_t i;

    for (i = 0; i < sizeof(sKeyNames) / sizeof(sKeyNames[0]); i++)
        if (sKeyNames[i].key == key)
            return sKeyNames[i].name;
    buffer[0] = key;
    buffer[1] = '\0';
    return buffer;
}

static void LoadSettings(void)
{
    size_t i;

    if (GetFileAttributesA(sSettingsPath) == INVALID_FILE_ATTRIBUTES)
    {
        // Write the defaults so there is something to edit.
        FILE *file = fopen(sSettingsPath, "w");

        if (file == NULL)
            return;
        fprintf(file, "; Up to two keys per button, separated by a space. Keys are A-Z, 0-9,\n"
                      "; Backspace, Tab, Enter, Space, Left, Right, Up, Down, LShift, RShift,\n"
                      "; LCtrl, RCtrl, Comma, Period, Semicolon and Slash.\n"
                      "; Delete this file to restore the defaults.\n"
                      "[Keys]\n");
        for (i = 0; i < sizeof(sBindings) / sizeof(sBindings[0]); i++)
        {
            char first[2], second[2];

            fprintf(file, "%s=%s", sBindings[i].name, GetKeyName(sBindings[i].keys[0], first));
            if (sBindings[i].keys[1] != 0)
                fprintf(file, " %s", GetKeyName(sBindings[i].keys[1], second));
            fprintf(file, "\n");
        }
        fprintf(file, "\n; 1 shows more of the map while walking around, 0 shows as much as a GBA.\n"
                      "; F7 switches while playing.\n"
                      "[Display]\nWideView=1\n"
                      "; 1 draws text and menus at the size of the map, 0 twice as large.\n"
                      "; F8 switches while playing.\n"
                      "SmallInterface=1\n"
                      "\n; 1 saves the game by itself now and then, in a file of its own.\n"
                      "[Game]\nAutosave=1\n");
        fclose(file);
        return;
    }

    // Older settings had no key for running, and had right Shift as Select.
    {
        char value[128];

        if (GetPrivateProfileStringA("Keys", "Run", "", value, sizeof(value), sSettingsPath) == 0)
        {
            WritePrivateProfileStringA("Keys", "Run", "LShift RShift", sSettingsPath);
            GetPrivateProfileStringA("Keys", "Select", "", value, sizeof(value), sSettingsPath);
            if (lstrcmpiA(value, "Backspace RShift") == 0)
                WritePrivateProfileStringA("Keys", "Select", "Backspace", sSettingsPath);
        }
    }

    sWideView = GetPrivateProfileIntA("Display", "WideView", 1, sSettingsPath) != 0;
    sSmallInterface = GetPrivateProfileIntA("Display", "SmallInterface", 1, sSettingsPath) != 0;
    sAutosave = GetPrivateProfileIntA("Game", "Autosave", 1, sSettingsPath) != 0;

    for (i = 0; i < sizeof(sBindings) / sizeof(sBindings[0]); i++)
    {
        char value[128];
        char *name;
        int keys[2] = {0, 0};
        int count = 0;

        GetPrivateProfileStringA("Keys", sBindings[i].name, "", value, sizeof(value), sSettingsPath);
        for (name = strtok(value, " ,"); name != NULL && count < 2; name = strtok(NULL, " ,"))
            if ((keys[count] = ParseKeyName(name)) != 0)
                count++;
        if (count != 0)
            memcpy(sBindings[i].keys, keys, sizeof(keys));
    }
}

// XInput is loaded by hand so the game still starts if it isn't installed.
struct GamepadState
{
    DWORD packet;
    WORD buttons;
    BYTE leftTrigger, rightTrigger;
    SHORT leftX, leftY, rightX, rightY;
};

static DWORD (WINAPI *sXInputGetState)(DWORD, struct GamepadState *);

static void LoadGamepadLibrary(void)
{
    static const char *const sNames[] = {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"};
    int i;

    for (i = 0; i < 3 && sXInputGetState == NULL; i++)
    {
        HMODULE library = LoadLibraryA(sNames[i]);

        if (library != NULL)
            sXInputGetState = (void *)GetProcAddress(library, "XInputGetState");
    }
}

static uint16_t GetGamepadKeys(void)
{
    static const struct { WORD pad; uint16_t button; } sButtons[] =
    {
        {0x1000, KEY_A}, {0x2000, KEY_B}, {0x4000, KEY_RUN}, // A, B and X
        {0x0020, KEY_SELECT}, {0x0010, KEY_START},
        {0x0008, KEY_RIGHT}, {0x0004, KEY_LEFT}, {0x0001, KEY_UP}, {0x0002, KEY_DOWN},
        {0x0200, KEY_R}, {0x0100, KEY_L},
    };
    static int sPad = -1;
    static int sRescanDelay;
    struct GamepadState state;
    uint16_t result = 0;
    size_t i;

    if (sXInputGetState == NULL)
        return 0;
    if (sPad < 0)
    {
        // Looking for missing pads is slow, so only do it every two seconds.
        if (sRescanDelay-- > 0)
            return 0;
        sRescanDelay = 120;
        for (i = 0; i < 4 && sPad < 0; i++)
            if (sXInputGetState(i, &state) == ERROR_SUCCESS)
                sPad = i;
        if (sPad < 0)
            return 0;
    }
    if (sXInputGetState(sPad, &state) != ERROR_SUCCESS)
    {
        sPad = -1;
        return 0;
    }

    for (i = 0; i < sizeof(sButtons) / sizeof(sButtons[0]); i++)
        if (state.buttons & sButtons[i].pad)
            result |= sButtons[i].button;
    if (state.leftX > 16000)
        result |= KEY_RIGHT;
    if (state.leftX < -16000)
        result |= KEY_LEFT;
    if (state.leftY > 16000)
        result |= KEY_UP;
    if (state.leftY < -16000)
        result |= KEY_DOWN;
    return result;
}

static int sRunHeld;

int HostRunHeld(void)
{
    return sRunHeld;
}

// Typing

void HostSetTyping(int on)
{
    if (on && !sTyping)
        sTypedStart = sTypedEnd;
    sTyping = on;
}

int HostGetTypedChar(void)
{
    LONG start = sTypedStart;
    int c;

    if (start == sTypedEnd)
        return 0;
    c = sTyped[start];
    InterlockedExchange(&sTypedStart, (start + 1) % sizeof(sTyped));
    return c;
}

static void QueueTypedChar(WPARAM c, int repeated)
{
    LONG end = sTypedEnd;
    LONG next = (end + 1) % sizeof(sTyped);

    // Only Backspace repeats. A letter held a little too long shouldn't fill the name.
    if (!sTyping || next == sTypedStart || (repeated && c != '\b'))
        return;
    if (c != '\b' && c != '\r' && (c < ' ' || c > '~'))
        return;
    sTyped[end] = c;
    InterlockedExchange(&sTypedEnd, next);
}

// Whether a key types text, or helps to.
static int IsTypingKey(int key)
{
    if (key == VK_LSHIFT || key == VK_RSHIFT || key == VK_BACK || key == VK_RETURN)
        return TRUE;
    return (MapVirtualKeyA(key, MAPVK_VK_TO_CHAR) & 0xFFFF) >= ' ';
}

uint16_t HostGetKeys(int useKeyboard)
{
    // Keys held since typing. They stay off until they are released, so that the Enter
    // that finishes a name doesn't also open the start menu.
    static char sIgnored[sizeof(sBindings) / sizeof(sBindings[0])][2];
    uint16_t keys = 0;
    size_t i;
    int j;

    sRunHeld = 0;
    if (!sHasFocus)
        return 0;

    for (i = 0; i < sizeof(sBindings) / sizeof(sBindings[0]); i++)
        for (j = 0; j < 2; j++)
        {
            int key = sBindings[i].keys[j];

            if (key == 0 || !(GetAsyncKeyState(key) & 0x8000))
                sIgnored[i][j] = FALSE;
            else if (sTyping && IsTypingKey(key))
                sIgnored[i][j] = TRUE;
            else if (useKeyboard && !sIgnored[i][j])
                keys |= sBindings[i].button;
        }
    // Alt+Enter toggles fullscreen and shouldn't also press Start.
    if (GetAsyncKeyState(VK_MENU) & 0x8000)
        keys &= ~KEY_START;
    keys |= GetGamepadKeys();
    sRunHeld = (keys & KEY_RUN) != 0;
    keys &= ~KEY_RUN;

    // A GBA's d-pad can't press opposite directions together, and the game
    // misbehaves if they are.
    if ((keys & (KEY_LEFT | KEY_RIGHT)) == (KEY_LEFT | KEY_RIGHT))
        keys &= ~(KEY_LEFT | KEY_RIGHT);
    if ((keys & (KEY_UP | KEY_DOWN)) == (KEY_UP | KEY_DOWN))
        keys &= ~(KEY_UP | KEY_DOWN);
    return keys;
}

// Holding or tapping Shift normally offers to turn on Sticky Keys or Filter Keys,
// which would interrupt running. Turns those shortcuts off while the game has the
// focus, unless the player uses the features.
static void AllowShiftShortcuts(BOOL allow)
{
    static STICKYKEYS sSticky = {sizeof(sSticky)};
    static FILTERKEYS sFilter = {sizeof(sFilter)};
    static BOOL sOff;

    if (sOff == !allow)
        return;
    if (!allow)
    {
        STICKYKEYS sticky;
        FILTERKEYS filter;

        if (!SystemParametersInfoA(SPI_GETSTICKYKEYS, sizeof(sSticky), &sSticky, 0)
         || !SystemParametersInfoA(SPI_GETFILTERKEYS, sizeof(sFilter), &sFilter, 0))
            return;
        sticky = sSticky;
        filter = sFilter;
        if (!(sticky.dwFlags & SKF_STICKYKEYSON))
            sticky.dwFlags &= ~(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY);
        if (!(filter.dwFlags & FKF_FILTERKEYSON))
            filter.dwFlags &= ~(FKF_HOTKEYACTIVE | FKF_CONFIRMHOTKEY);
        SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(sticky), &sticky, 0);
        SystemParametersInfoA(SPI_SETFILTERKEYS, sizeof(filter), &filter, 0);
    }
    else
    {
        SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(sSticky), &sSticky, 0);
        SystemParametersInfoA(SPI_SETFILTERKEYS, sizeof(sFilter), &sFilter, 0);
    }
    sOff = !allow;
}

int HostMenuPressed(void)
{
    return InterlockedExchange(&sMenuPressed, 0);
}

void HostGetMouse(struct HostMouse *mouse)
{
    LONG pos = sMousePos;
    LONG size = sClientSize;
    LONG held = sMouseHeld;
    LONG clicks = InterlockedExchange(&sMouseClicks, 0);
    int x, y, width, height;

    FindPictureArea(LOWORD(size), HIWORD(size), sFrameW, sFrameH, &x, &y, &width, &height);
    mouse->x = mouse->y = -1;
    if ((short)LOWORD(pos) >= x && (short)HIWORD(pos) >= y && width > 0 && height > 0)
    {
        mouse->x = ((short)LOWORD(pos) - x) * sFrameW / width;
        mouse->y = ((short)HIWORD(pos) - y) * sFrameH / height;
    }
    mouse->leftHeld = (held & MK_LBUTTON) != 0;
    mouse->rightHeld = (held & MK_RBUTTON) != 0;
    mouse->leftClicked = (clicks & MK_LBUTTON) != 0;
    mouse->rightClicked = (clicks & MK_RBUTTON) != 0;
    // Smooth wheels report fractions of a step. Keep them until they add up.
    mouse->wheel = sMouseWheel / WHEEL_DELTA;
    InterlockedExchangeAdd(&sMouseWheel, -mouse->wheel * WHEEL_DELTA);
}

// Sound

#define NUM_BUFFERS 16
#define BUFFER_FRAMES 1024
#define TARGET_QUEUED (HOST_SAMPLE_RATE / 15) // about 67 ms

static HWAVEOUT sWaveOut;
static WAVEHDR sBuffers[NUM_BUFFERS];
static int16_t sBufferData[NUM_BUFFERS][BUFFER_FRAMES * 2];
static int sNextBuffer;

static void InitAudio(void)
{
    WAVEFORMATEX format = {0};
    int i;

    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = HOST_SAMPLE_RATE;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 4;
    format.nAvgBytesPerSec = HOST_SAMPLE_RATE * 4;
    if (waveOutOpen(&sWaveOut, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
    {
        sWaveOut = NULL; // no sound device: play silently
        return;
    }
    for (i = 0; i < NUM_BUFFERS; i++)
    {
        sBuffers[i].lpData = (LPSTR)sBufferData[i];
        sBuffers[i].dwBufferLength = sizeof(sBufferData[i]);
        waveOutPrepareHeader(sWaveOut, &sBuffers[i], sizeof(WAVEHDR));
        sBuffers[i].dwFlags |= WHDR_DONE;
    }
}

static int GetQueuedFrames(void)
{
    int total = 0;
    int i;

    for (i = 0; i < NUM_BUFFERS; i++)
        if (!(sBuffers[i].dwFlags & WHDR_DONE))
            total += sBuffers[i].dwBufferLength / 4;
    return total;
}

int HostAudioFramesWanted(void)
{
    static double sRemainder;
    double wanted = HOST_SAMPLE_RATE / GBA_FRAME_RATE;
    int count;

    // The sound card's clock and ours drift apart, so stretch the sound by up
    // to 0.5% to hold the queue at a steady length.
    if (sWaveOut != NULL)
    {
        double error = (double)(TARGET_QUEUED - GetQueuedFrames()) / TARGET_QUEUED;

        if (error > 1)
            error = 1;
        if (error < -1)
            error = -1;
        wanted *= 1 + 0.005 * error;
    }
    wanted += sRemainder;
    count = (int)wanted;
    sRemainder = wanted - count;
    return count;
}

void HostQueueAudio(const int16_t *samples, int numFrames)
{
    WAVEHDR *buffer = &sBuffers[sNextBuffer];

    if (sWaveOut == NULL || numFrames > BUFFER_FRAMES)
        return;

    // After starting up or falling behind, refill the queue with silence first
    // so that one late frame doesn't cause a string of gaps.
    if (GetQueuedFrames() == 0)
    {
        int i;

        for (i = 0; i < 3; i++)
        {
            buffer = &sBuffers[sNextBuffer];
            memset(buffer->lpData, 0, sizeof(sBufferData[0]));
            buffer->dwBufferLength = sizeof(sBufferData[0]);
            waveOutWrite(sWaveOut, buffer, sizeof(WAVEHDR));
            sNextBuffer = (sNextBuffer + 1) % NUM_BUFFERS;
        }
        buffer = &sBuffers[sNextBuffer];
    }

    if (!(buffer->dwFlags & WHDR_DONE))
        return; // full, as when fast-forwarding
    if (sFastForward && GetQueuedFrames() > TARGET_QUEUED)
        return;

    if (sMuted)
        memset(buffer->lpData, 0, numFrames * 4);
    else
        memcpy(buffer->lpData, samples, numFrames * 4);
    buffer->dwBufferLength = numFrames * 4;
    waveOutWrite(sWaveOut, buffer, sizeof(WAVEHDR));
    sNextBuffer = (sNextBuffer + 1) % NUM_BUFFERS;
}

// Timing

void HostPace(void)
{
    static LARGE_INTEGER sFrequency;
    static double sNextFrame;
    static int sSkip;
    LARGE_INTEGER now;
    double time;

    if (sFrequency.QuadPart == 0)
        QueryPerformanceFrequency(&sFrequency);
    QueryPerformanceCounter(&now);
    time = (double)now.QuadPart / sFrequency.QuadPart;

    if (sFastForward && ++sSkip % (2 << PcGetSetting(PC_SETTING_FAST_FORWARD)) != 0)
    {
        sNextFrame = time;
        return;
    }

    sNextFrame += 1.0 / GBA_FRAME_RATE;
    // Don't race to catch up after a long pause.
    if (sNextFrame < time - 0.1)
        sNextFrame = time;

    while (time < sNextFrame)
    {
        double left = sNextFrame - time;

        if (left > 0.002)
            Sleep((DWORD)((left - 0.001) * 1000));
        else
            Sleep(0);
        QueryPerformanceCounter(&now);
        time = (double)now.QuadPart / sFrequency.QuadPart;
    }
}

uint16_t HostEntropy(void)
{
    LARGE_INTEGER now;

    QueryPerformanceCounter(&now);
    return (uint16_t)(now.QuadPart ^ (now.QuadPart >> 16));
}

// Files

const char *HostSavePath(void)
{
    return sSavePath;
}

void HostLockSave(void)
{
    EnterCriticalSection(&sSaveLock);
}

void HostUnlockSave(void)
{
    LeaveCriticalSection(&sSaveLock);
}

int HostMoveFile(const char *from, const char *to)
{
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING);
}

int HostGetAutosave(void)
{
    return sAutosave;
}

void HostSetAutosave(int on)
{
    sAutosave = on;
    WritePrivateProfileStringA("Game", "Autosave", on ? "1" : "0", sSettingsPath);
}

static void InitPaths(void)
{
    char base[MAX_PATH];
    char *dot, *slash;

    GetModuleFileNameA(NULL, base, sizeof(base) - 16);
    base[sizeof(base) - 16] = '\0';
    dot = strrchr(base, '.');
    slash = strrchr(base, '\\');
    if (dot != NULL && dot > slash)
        *dot = '\0';
    snprintf(sSavePath, sizeof(sSavePath), "%s.sav", base);
    snprintf(sSettingsPath, sizeof(sSettingsPath), "%s.ini", base);
    snprintf(sCrashPath, sizeof(sCrashPath), "%s-crash.txt", base);
}

// Crashes

// Sees every exception first, and lets the ones a GBA would ignore continue.
static LONG CALLBACK FixException(EXCEPTION_POINTERS *exception)
{
    CONTEXT *context = exception->ContextRecord;
    EXCEPTION_RECORD *record = exception->ExceptionRecord;
    struct FaultState state =
    {
        {(uint32_t *)&context->Eax, (uint32_t *)&context->Ecx, (uint32_t *)&context->Edx, (uint32_t *)&context->Ebx,
         (uint32_t *)&context->Esp, (uint32_t *)&context->Ebp, (uint32_t *)&context->Esi, (uint32_t *)&context->Edi},
        (uint32_t *)&context->Eip,
        (uint32_t *)&context->EFlags,
    };
    int fixed = 0;

    if (GetCurrentThreadId() != sGameThreadId)
        return EXCEPTION_CONTINUE_SEARCH;

    switch (record->ExceptionCode)
    {
    case EXCEPTION_ACCESS_VIOLATION:
        fixed = FixNullAccess(&state, record->ExceptionInformation[1]);
        break;
    case EXCEPTION_SINGLE_STEP:
        fixed = FinishNullAccess(&state);
        break;
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_INT_OVERFLOW:
        fixed = FixDivide(&state);
        break;
    }
    return fixed ? EXCEPTION_CONTINUE_EXECUTION : EXCEPTION_CONTINUE_SEARCH;
}

static LONG WINAPI OnException(EXCEPTION_POINTERS *exception)
{
    CONTEXT *context = exception->ContextRecord;
    EXCEPTION_RECORD *record = exception->ExceptionRecord;
    char message[MAX_PATH + 256];
    FILE *file;

    file = fopen(sCrashPath, "w");
    if (file != NULL)
    {
        DWORD *stack = (DWORD *)context->Esp;
        int i;

        fprintf(file, "code %08lx at %08lx, address %08lx\n", record->ExceptionCode, context->Eip,
                record->NumberParameters >= 2 ? (DWORD)record->ExceptionInformation[1] : 0);
        fprintf(file, "eax %08lx ebx %08lx ecx %08lx edx %08lx\nesi %08lx edi %08lx ebp %08lx esp %08lx\nstack:\n",
                context->Eax, context->Ebx, context->Ecx, context->Edx,
                context->Esi, context->Edi, context->Ebp, context->Esp);
        for (i = 0; i < 256 && !IsBadReadPtr(&stack[i], 4); i++)
            fprintf(file, "%08lx%c", stack[i], i % 8 == 7 ? '\n' : ' ');
        fclose(file);
    }
    AllowShiftShortcuts(TRUE);
    snprintf(message, sizeof(message), "The game crashed. Your last save is safe.\n\nDetails were written to:\n%s", sCrashPath);
    MessageBoxA(sWindow, message, WINDOW_TITLE, MB_OK | MB_ICONERROR);
    ExitProcess(1);
}

// Window

static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT paint;

        Paint(BeginPaint(window, &paint));
        EndPaint(window, &paint);
        return 0;
    }
    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED)
            sClientSize = lParam;
        return 0;
    case WM_SET_SIZE:
        SetWindowSize(LOWORD(lParam), HIWORD(lParam));
        return 0;
    case WM_SETCURSOR:
        // The pointer does nothing when playing with the keyboard only.
        if (LOWORD(lParam) == HTCLIENT && PcGetSetting(PC_SETTING_CONTROLS) == PC_CONTROLS_KEYBOARD)
        {
            SetCursor(NULL);
            return TRUE;
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_SETFOCUS:
        sHasFocus = TRUE;
        AllowShiftShortcuts(FALSE);
        return 0;
    case WM_KILLFOCUS:
        sHasFocus = FALSE;
        sFastForward = FALSE;
        sMouseHeld = 0;
        AllowShiftShortcuts(TRUE);
        return 0;
    case WM_MOUSEACTIVATE:
        // The click that switches to the game shouldn't also choose something.
        return sHasFocus ? MA_ACTIVATE : MA_ACTIVATEANDEAT;
    case WM_MOUSEMOVE:
        sMousePos = lParam;
        return 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        sMousePos = lParam;
        sMouseHeld = wParam & (MK_LBUTTON | MK_RBUTTON);
        InterlockedOr(&sMouseClicks, message == WM_LBUTTONDOWN ? MK_LBUTTON : MK_RBUTTON);
        SetCapture(window); // to notice the release outside the window too
        return 0;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        sMouseHeld = wParam & (MK_LBUTTON | MK_RBUTTON);
        if (sMouseHeld == 0)
            ReleaseCapture();
        return 0;
    case WM_MBUTTONDOWN:
        sMenuPressed = TRUE;
        return 0;
    case WM_MOUSEWHEEL:
        InterlockedExchangeAdd(&sMouseWheel, GET_WHEEL_DELTA_WPARAM(wParam));
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_TAB)
            sFastForward = TRUE;
        if (lParam & (1 << 30))
            return 0; // held down
        if (wParam == VK_F11)
            ToggleFullscreen();
        else if (wParam >= VK_F1 && wParam <= VK_F6)
            SetWindowSize(MIN_FRAME_W * (wParam - VK_F1 + 1), MIN_FRAME_H * (wParam - VK_F1 + 1));
        else if (wParam == VK_F7)
            HostSetWideView(!sWideView);
        else if (wParam == VK_F8)
            HostSetSmallInterface(!sSmallInterface);
        else if (wParam == 'M' && !sTyping)
            sMuted = !sMuted;
        else if (wParam == VK_ESCAPE)
            sMenuPressed = TRUE;
        return 0;
    case WM_CHAR:
        QueueTypedChar(wParam, (lParam & (1 << 30)) != 0);
        return 0;
    case WM_KEYUP:
        if (wParam == VK_TAB)
            sFastForward = FALSE;
        return 0;
    case WM_SYSKEYDOWN:
        if (wParam == VK_RETURN && !(lParam & (1 << 30)))
        {
            ToggleFullscreen();
            return 0;
        }
        break;
    case WM_SYSCHAR:
        if (wParam == VK_RETURN)
            return 0; // no beep
        break;
    case WM_SYSCOMMAND:
        // Don't let the screen saver start or Alt open an invisible menu.
        if ((wParam & 0xFFF0) == SC_SCREENSAVE || (wParam & 0xFFF0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        AllowShiftShortcuts(TRUE);
        // Wait for any save in progress, then stop the game thread for good.
        EnterCriticalSection(&sSaveLock);
        ExitProcess(0);
    }
    return DefWindowProcA(window, message, wParam, lParam);
}

static DWORD WINAPI GameThread(LPVOID param)
{
    sGameThreadId = GetCurrentThreadId();
    PcGameMain();
    return 0;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR commandLine, int show)
{
    WNDCLASSA windowClass = {0};
    MSG message;

    AddVectoredExceptionHandler(1, FixException);
    SetUnhandledExceptionFilter(OnException);
    SetProcessDPIAware();
    timeBeginPeriod(1);
    InitializeCriticalSection(&sFrameLock);
    InitializeCriticalSection(&sSaveLock);
    InitPaths();
    LoadSettings();
    PcLoadSettings();
    LoadGamepadLibrary();
    InitAudio();

    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    windowClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    windowClass.lpszClassName = WINDOW_CLASS;
    RegisterClassA(&windowClass);
    sWindow = CreateWindowA(WINDOW_CLASS, WINDOW_TITLE, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                            CW_USEDEFAULT, CW_USEDEFAULT, NULL, NULL, instance, NULL);
    if (sWindow == NULL)
        return 1;

    // Start with the largest whole-number size that leaves room on the screen.
    {
        int scale = (GetSystemMetrics(SM_CYSCREEN) * 3 / 4) / MIN_FRAME_H;

        if (scale < 1)
            scale = 1;
        SetWindowSize(MIN_FRAME_W * scale, MIN_FRAME_H * scale);
    }
    // Then use the size chosen in the option menu, if there is one.
    {
        int width = GetPrivateProfileIntA("Display", "Width", 0, sSettingsPath);
        int height = GetPrivateProfileIntA("Display", "Height", 0, sSettingsPath);

        if (width > 0 && height > 0)
            SetWindowSize(width, height);
    }
    ShowWindow(sWindow, SW_SHOW);

    // The game gets its own thread so that dragging the window doesn't pause it.
    CreateThread(NULL, 4 * 1024 * 1024, GameThread, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, &sGameThreadId);

    while (GetMessageA(&message, NULL, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return 0;
}
