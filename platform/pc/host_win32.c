// Windows backend: window, keyboard, gamepad, sound and timing.
// Uses only libraries that come with Windows, so the game is a single .exe.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host.h"
#include "gba_faults.h"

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

static HWND sWindow;
static CRITICAL_SECTION sFrameLock;
static CRITICAL_SECTION sSaveLock;
static uint32_t sFrame[FRAME_W * FRAME_H];
static char sSavePath[MAX_PATH];
static char sSettingsPath[MAX_PATH];
static char sCrashPath[MAX_PATH];
static volatile LONG sFastForward;
static volatile LONG sHasFocus;
static volatile LONG sMuted;
static volatile LONG sWideView = TRUE;
static DWORD sGameThreadId;

// Video

void HostPresent(const uint32_t *pixels)
{
    EnterCriticalSection(&sFrameLock);
    memcpy(sFrame, pixels, sizeof(sFrame));
    LeaveCriticalSection(&sFrameLock);
    InvalidateRect(sWindow, NULL, FALSE);
}

// Draws the frame as large as fits with square pixels, with black bars around it.
static void Paint(HDC dc)
{
    static uint32_t sPixels[FRAME_W * FRAME_H];
    BITMAPINFO info = {0};
    HBRUSH black = GetStockObject(BLACK_BRUSH);
    RECT client, bar;
    int width, height, x, y;

    GetClientRect(sWindow, &client);
    width = client.right;
    height = client.right * FRAME_H / FRAME_W;
    if (height > client.bottom)
    {
        height = client.bottom;
        width = client.bottom * FRAME_W / FRAME_H;
    }
    // Whole-number scales keep every pixel the same size, so use one unless the
    // window is smaller than the frame.
    if (width >= FRAME_W)
    {
        width = width / FRAME_W * FRAME_W;
        height = width / FRAME_W * FRAME_H;
    }
    x = (client.right - width) / 2;
    y = (client.bottom - height) / 2;

    SetRect(&bar, 0, 0, client.right, y);
    FillRect(dc, &bar, black);
    SetRect(&bar, 0, y + height, client.right, client.bottom);
    FillRect(dc, &bar, black);
    SetRect(&bar, 0, y, x, y + height);
    FillRect(dc, &bar, black);
    SetRect(&bar, x + width, y, client.right, y + height);
    FillRect(dc, &bar, black);

    EnterCriticalSection(&sFrameLock);
    memcpy(sPixels, sFrame, sizeof(sPixels));
    LeaveCriticalSection(&sFrameLock);

    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = FRAME_W;
    info.bmiHeader.biHeight = -FRAME_H; // top-down
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    SetStretchBltMode(dc, width < FRAME_W ? HALFTONE : COLORONCOLOR);
    SetBrushOrgEx(dc, 0, 0, NULL);
    StretchDIBits(dc, x, y, width, height, 0, 0, FRAME_W, FRAME_H, sPixels, &info, DIB_RGB_COLORS, SRCCOPY);
}

static void SetWindowScale(int scale)
{
    RECT rect = {0, 0, FRAME_W * scale, FRAME_H * scale};
    DWORD style = GetWindowLongA(sWindow, GWL_STYLE);

    AdjustWindowRect(&rect, style, FALSE);
    SetWindowPos(sWindow, NULL, 0, 0, rect.right - rect.left, rect.bottom - rect.top, SWP_NOMOVE | SWP_NOZORDER);
}

static void ToggleFullscreen(void)
{
    static WINDOWPLACEMENT sPlacement = {sizeof(sPlacement)};
    DWORD style = GetWindowLongA(sWindow, GWL_STYLE);

    if (style & WS_OVERLAPPEDWINDOW)
    {
        MONITORINFO monitor = {sizeof(monitor)};

        if (!GetWindowPlacement(sWindow, &sPlacement)
         || !GetMonitorInfoA(MonitorFromWindow(sWindow, MONITOR_DEFAULTTOPRIMARY), &monitor))
            return;
        SetWindowLongA(sWindow, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(sWindow, HWND_TOP, monitor.rcMonitor.left, monitor.rcMonitor.top,
                     monitor.rcMonitor.right - monitor.rcMonitor.left,
                     monitor.rcMonitor.bottom - monitor.rcMonitor.top, SWP_FRAMECHANGED);
    }
    else
    {
        SetWindowLongA(sWindow, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(sWindow, &sPlacement);
        SetWindowPos(sWindow, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
}

int HostWideView(void)
{
    return sWideView;
}

static void ToggleWideView(void)
{
    sWideView = !sWideView;
    WritePrivateProfileStringA("Display", "WideView", sWideView ? "1" : "0", sSettingsPath);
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
    {"Select", KEY_SELECT, {VK_BACK, VK_RSHIFT}},
    {"Start",  KEY_START,  {VK_RETURN, 0}},
    {"Right",  KEY_RIGHT,  {VK_RIGHT, 'D'}},
    {"Left",   KEY_LEFT,   {VK_LEFT, 'A'}},
    {"Up",     KEY_UP,     {VK_UP, 'W'}},
    {"Down",   KEY_DOWN,   {VK_DOWN, 'S'}},
    {"R",      KEY_R,      {'E', 0}},
    {"L",      KEY_L,      {'Q', 0}},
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
                      "[Display]\nWideView=1\n");
        fclose(file);
        return;
    }

    sWideView = GetPrivateProfileIntA("Display", "WideView", 1, sSettingsPath) != 0;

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
        {0x1000, KEY_A}, {0x2000, KEY_B}, {0x4000, KEY_B}, // A; B and X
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

uint16_t HostGetKeys(void)
{
    uint16_t keys = 0;
    size_t i;
    int j;

    if (!sHasFocus)
        return 0;

    for (i = 0; i < sizeof(sBindings) / sizeof(sBindings[0]); i++)
        for (j = 0; j < 2; j++)
            if (sBindings[i].keys[j] != 0 && (GetAsyncKeyState(sBindings[i].keys[j]) & 0x8000))
                keys |= sBindings[i].button;
    // Alt+Enter toggles fullscreen and shouldn't also press Start.
    if (GetAsyncKeyState(VK_MENU) & 0x8000)
        keys &= ~KEY_START;
    keys |= GetGamepadKeys();

    // A GBA's d-pad can't press opposite directions together, and the game
    // misbehaves if they are.
    if ((keys & (KEY_LEFT | KEY_RIGHT)) == (KEY_LEFT | KEY_RIGHT))
        keys &= ~(KEY_LEFT | KEY_RIGHT);
    if ((keys & (KEY_UP | KEY_DOWN)) == (KEY_UP | KEY_DOWN))
        keys &= ~(KEY_UP | KEY_DOWN);
    return keys;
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

    if (sFastForward && ++sSkip % 4 != 0)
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
    case WM_ERASEBKGND:
        return 1;
    case WM_SETFOCUS:
        sHasFocus = TRUE;
        return 0;
    case WM_KILLFOCUS:
        sHasFocus = FALSE;
        sFastForward = FALSE;
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_TAB)
            sFastForward = TRUE;
        if (lParam & (1 << 30))
            return 0; // held down
        if (wParam == VK_F11)
            ToggleFullscreen();
        else if (wParam >= VK_F1 && wParam <= VK_F6)
            SetWindowScale(wParam - VK_F1 + 1);
        else if (wParam == VK_F7)
            ToggleWideView();
        else if (wParam == 'M')
            sMuted = !sMuted;
        else if (wParam == VK_ESCAPE && !(GetWindowLongA(window, GWL_STYLE) & WS_OVERLAPPEDWINDOW))
            ToggleFullscreen();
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

    // The largest whole-number size that leaves room on the screen.
    {
        int scale = (GetSystemMetrics(SM_CYSCREEN) * 3 / 4) / FRAME_H;

        SetWindowScale(scale < 1 ? 1 : scale);
    }
    ShowWindow(sWindow, SW_SHOWNORMAL);

    // The game gets its own thread so that dragging the window doesn't pause it.
    CreateThread(NULL, 4 * 1024 * 1024, GameThread, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, &sGameThreadId);

    while (GetMessageA(&message, NULL, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return 0;
}
