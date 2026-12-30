// Backend without a window, for automated tests on Linux.
//
// usage: pokeemerald-headless [--frames N] [--keys SCRIPT] [--shots DIR]
//                             [--view wide|normal] [--size WxH] [--every N] [--commands -] [--wav FILE] [--save FILE]
//
// SCRIPT holds lines of "FRAME BUTTONS DURATION", such as "600 A 4". BUTTONS
// is a comma-separated list. "FRAME SHOT NAME" saves DIR/NAME.ppm. The buttons are
// those of the gamepad with their first settings: A, B, START, SELECT (ITEM), L, R,
// RUN, SORT, MORE, FAST, UP, DOWN, LEFT and RIGHT.
//
// With "--commands -" it instead reads commands from standard input:
//   run N [BUTTONS]          runs N frames with the buttons held
//   keys [CODE]...           holds these keys of the keyboard from now on
//   view wide|normal         turns the wide map view on or off
//   interface small|large    sets the scale of text and menus in the wide map view
//   size WxH                 sets the size of the imaginary window
//   mouse X Y                puts the mouse at a place in the frame
//   click BUTTON [N]         clicks in the next frame, and holds for N frames. BUTTON is
//                            left, right, middle, side1 or side2
//   wheel N                  turns the wheel, positive for up
//   type TEXT                types text, with < for Backspace and > for Enter
//   shot NAME                saves DIR/NAME.ppm
//   call FUNCTION [ARG]...   calls a game function between frames
//   peek SYMBOL OFFSET [LEN] prints memory. "*SYMBOL" follows a pointer first
//   poke SYMBOL OFFSET BYTE...

#define _GNU_SOURCE
#include "frame_size.h"
#include "gba_faults.h"
#include <dlfcn.h>
#include <execinfo.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

static int sWideView = 1;
static int sAutosave = 1;
static int sSmallInterface = 1;
static int sWindowW = 960;
static int sWindowH = 640;
static struct HostMouse sMouse = {-1, -1};
static int sHoldFrames;
static int sTyping;
static char sTyped[1024];
static int sKeys[8];
static int sPressedKey;

struct Event
{
    int frame;
    int duration;
    uint16_t keys;
    char shot[64];
};

static struct Event sEvents[65536];
static int sNumEvents;
static int sFrame;
static int sMaxFrames = 600;
static int sShotInterval;
static const char *sShotDir = ".";
static const char *sSavePath = "headless.sav";
static int sInteractive;
static int sFramesToRun;
static uint16_t sCommandKeys;
static FILE *sWav;
static uint32_t sWavBytes;

static void FinishWav(void)
{
    uint32_t rate = HOST_SAMPLE_RATE, fmtSize = 16, byteRate = rate * 4, riffSize = sWavBytes + 36;
    uint16_t pcm = 1, channels = 2, align = 4, bits = 16;

    if (sWav == NULL)
        return;
    fseek(sWav, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, sWav); fwrite(&riffSize, 4, 1, sWav);
    fwrite("WAVEfmt ", 1, 8, sWav); fwrite(&fmtSize, 4, 1, sWav);
    fwrite(&pcm, 2, 1, sWav); fwrite(&channels, 2, 1, sWav);
    fwrite(&rate, 4, 1, sWav); fwrite(&byteRate, 4, 1, sWav);
    fwrite(&align, 2, 1, sWav); fwrite(&bits, 2, 1, sWav);
    fwrite("data", 1, 4, sWav); fwrite(&sWavBytes, 4, 1, sWav);
    fclose(sWav);
}

static void SaveShot(const char *name, const uint32_t *pixels, int width, int height)
{
    char path[512];
    FILE *file;
    int i;

    snprintf(path, sizeof(path), "%s/%s.ppm", sShotDir, name);
    file = fopen(path, "wb");
    if (file == NULL)
        return;
    fprintf(file, "P6 %d %d 255\n", width, height);
    for (i = 0; i < width * height; i++)
    {
        fputc(pixels[i] >> 16, file);
        fputc(pixels[i] >> 8, file);
        fputc(pixels[i], file);
    }
    fclose(file);
}

int HostWideView(void)
{
    return sWideView;
}

int HostSmallInterface(void)
{
    return sSmallInterface && FrameScaleForWindow(sWindowW, sWindowH) >= 2;
}

int HostSmallInterfaceChosen(void)
{
    return sSmallInterface;
}

void HostSetWideView(int on)
{
    sWideView = on;
}

void HostSetSmallInterface(int on)
{
    sSmallInterface = on;
}

int HostReadSetting(const char *name, int fallback)
{
    return fallback;
}

void HostWriteSetting(const char *name, int value)
{
}

void HostReadText(const char *section, const char *name, char *text, int size)
{
    text[0] = '\0';
}

void HostWriteText(const char *section, const char *name, const char *text)
{
}

void HostGetFrameSize(int *width, int *height)
{
    FrameSizeForWindow(sWindowW, sWindowH, width, height);
}

void HostGetMonitorSize(int *width, int *height)
{
    *width = 1920;
    *height = 1080;
}

void HostGetWindowSize(int *width, int *height)
{
    *width = sWindowW;
    *height = sWindowH;
}

void HostSetWindowSize(int width, int height)
{
    sWindowW = width;
    sWindowH = height;
}

static uint16_t ParseKeys(char *list)
{
    // In the order of the bits of HostGetGamepad
    static const char *const sNames[] = {"A", "B", "RUN", "SELECT", "L", "R", "SORT", "FAST", "MORE", "START",
                                         "LSTICK", "RSTICK", "UP", "DOWN", "LEFT", "RIGHT"};
    uint16_t keys = 0;
    char *state, *name;
    int i;

    for (name = strtok_r(list, ",", &state); name != NULL; name = strtok_r(NULL, ",", &state))
        for (i = 0; i < 16; i++)
            if (strcmp(name, sNames[i]) == 0)
                keys |= 1 << i;
    return keys;
}

static unsigned FindSymbol(const char *name)
{
    int follow = (name[0] == '*');
    unsigned *symbol = dlsym(NULL, name + follow);

    if (symbol == NULL)
    {
        printf("no symbol %s\n", name);
        return 0;
    }
    return follow ? *symbol : (unsigned)symbol;
}

static void RunCommands(const uint32_t *pixels, int width, int height)
{
    char line[1024];

    while (sFramesToRun == 0)
    {
        char *words[32] = {0};
        char *state;
        int count = 0;
        unsigned address;
        int i;

        alarm(0);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            FinishWav();
            exit(0);
        }
        alarm(5);
        if (strncmp(line, "type ", 5) == 0)
        {
            line[strcspn(line, "\n")] = '\0';
            if (sTyping)
                snprintf(sTyped, sizeof(sTyped), "%s", line + 5);
            continue;
        }
        for (words[0] = strtok_r(line, " \n", &state); words[count] != NULL && count < 31;)
            words[++count] = strtok_r(NULL, " \n", &state);
        if (count == 0)
            continue;

        if (strcmp(words[0], "run") == 0 && count >= 2)
        {
            sFramesToRun = atoi(words[1]);
            sCommandKeys = count > 2 ? ParseKeys(words[2]) : 0;
        }
        else if (strcmp(words[0], "view") == 0 && count == 2)
        {
            sWideView = (strcmp(words[1], "wide") == 0);
        }
        else if (strcmp(words[0], "interface") == 0 && count == 2)
        {
            sSmallInterface = (strcmp(words[1], "small") == 0);
        }
        else if (strcmp(words[0], "size") == 0 && count == 2)
        {
            sscanf(words[1], "%dx%d", &sWindowW, &sWindowH);
        }
        else if (strcmp(words[0], "mouse") == 0 && count == 3)
        {
            sMouse.x = atoi(words[1]);
            sMouse.y = atoi(words[2]);
        }
        else if (strcmp(words[0], "click") == 0 && count >= 2)
        {
            static const char *const sNames[] = {"left", "right", "middle", "side1", "side2"};

            for (i = 0; i < 5; i++)
                if (strcmp(words[1], sNames[i]) == 0)
                    sMouse.clicked = sMouse.held = 1 << i;
            sHoldFrames = count > 2 ? atoi(words[2]) : 4;
        }
        else if (strcmp(words[0], "wheel") == 0 && count == 2)
        {
            sMouse.wheel = atoi(words[1]);
        }
        else if (strcmp(words[0], "keys") == 0)
        {
            for (i = 0; i < 8; i++)
                sKeys[i] = i + 1 < count ? strtoul(words[i + 1], NULL, 0) : 0;
            sPressedKey = sKeys[0];
        }
        else if (strcmp(words[0], "shot") == 0 && count == 2)
        {
            SaveShot(words[1], pixels, width, height);
        }
        else if (count >= 2 && (address = FindSymbol(words[1])) != 0)
        {
            if (strcmp(words[0], "call") == 0)
            {
                unsigned args[6] = {0};

                for (i = 0; i < 6 && i + 2 < count; i++)
                    args[i] = words[i + 2][0] == '&' ? FindSymbol(&words[i + 2][1]) : strtoul(words[i + 2], NULL, 0);
                printf("= %x\n", ((unsigned (*)())address)(args[0], args[1], args[2], args[3], args[4], args[5]));
            }
            else if (strcmp(words[0], "peek") == 0 && count >= 3)
            {
                address += strtoul(words[2], NULL, 0);
                for (i = 0; i < (count > 3 ? atoi(words[3]) : 4); i++)
                    printf("%02x ", ((uint8_t *)address)[i]);
                printf("\n");
            }
            else if (strcmp(words[0], "poke") == 0)
            {
                address += strtoul(words[2], NULL, 0);
                for (i = 3; i < count; i++)
                    ((uint8_t *)address)[i - 3] = strtoul(words[i], NULL, 0);
            }
        }
    }
    sFramesToRun--;
}

void HostPresent(const uint32_t *pixels, int width, int height)
{
    int i;

    if (sInteractive)
    {
        RunCommands(pixels, width, height);
        sFrame++;
        return;
    }

    for (i = 0; i < sNumEvents; i++)
        if (sEvents[i].frame == sFrame && sEvents[i].shot[0] != '\0')
            SaveShot(sEvents[i].shot, pixels, width, height);
    if (sShotInterval != 0 && sFrame % sShotInterval == 0)
    {
        char name[32];

        snprintf(name, sizeof(name), "f%06d", sFrame);
        SaveShot(name, pixels, width, height);
    }
    if (++sFrame >= sMaxFrames)
    {
        FinishWav();
        printf("ran %d frames\n", sFrame);
        exit(0);
    }
}

void HostPace(void)
{
}

static uint16_t GetKeys(void)
{
    uint16_t keys = 0;
    int i;

    if (sInteractive)
        return sCommandKeys;
    for (i = 0; i < sNumEvents; i++)
        if (sFrame >= sEvents[i].frame && sFrame < sEvents[i].frame + sEvents[i].duration)
            keys |= sEvents[i].keys;
    return keys;
}

int HostGetGamepad(void)
{
    return GetKeys();
}

int HostKeyHeld(int key)
{
    int i;

    for (i = 0; i < 8; i++)
        if (sKeys[i] == key)
            return 1;
    return 0;
}

int HostKeyTypes(int key)
{
    return key == 0x08 || key == 0x0D || key == 0xA0 || key == 0xA1 || key == ' ' || (key >= '0' && key <= 'Z') || key >= 0xBA;
}

int HostGetPressedKey(void)
{
    int key = sPressedKey;

    sPressedKey = 0;
    return key;
}

void HostSetFastForward(int on)
{
}

void HostToggleMute(void)
{
}

void HostSetTyping(int on)
{
    if (on != sTyping)
        sTyped[0] = '\0';
    sTyping = on;
}

int HostGetTypedChar(void)
{
    int c = sTyped[0];

    if (c != '\0')
        memmove(sTyped, sTyped + 1, strlen(sTyped));
    return c == '<' ? '\b' : c == '>' ? '\r' : c;
}

void HostGetMouse(struct HostMouse *mouse)
{
    *mouse = sMouse;
    sMouse.clicked = sMouse.wheel = 0;
    if (sHoldFrames != 0 && --sHoldFrames == 0)
        sMouse.held = 0;
}

void HostQueueAudio(const int16_t *samples, int numFrames)
{
    if (sWav != NULL)
    {
        fwrite(samples, 4, numFrames, sWav);
        sWavBytes += numFrames * 4;
    }
}

int HostAudioFramesWanted(void)
{
    return (int)((sFrame + 1) * (HOST_SAMPLE_RATE / GBA_FRAME_RATE)) - (int)(sFrame * (HOST_SAMPLE_RATE / GBA_FRAME_RATE));
}

uint16_t HostEntropy(void)
{
    return sFrame * 40503; // repeatable, so test runs can be compared
}

const char *HostSavePath(void)
{
    return sSavePath;
}

void HostLockSave(void)
{
}

void HostUnlockSave(void)
{
}

int HostMoveFile(const char *from, const char *to)
{
    return rename(from, to) == 0;
}

int HostGetAutosave(void)
{
    return sAutosave;
}

void HostSetAutosave(int on)
{
    sAutosave = on;
}

static void OnFault(int sig, siginfo_t *info, void *context)
{
    static const int sRegs[8] = {REG_EAX, REG_ECX, REG_EDX, REG_EBX, REG_ESP, REG_EBP, REG_ESI, REG_EDI};
    static greg_t sSeen[256];
    static int sNumSeen;
    greg_t *gregs = ((ucontext_t *)context)->uc_mcontext.gregs;
    greg_t eip = gregs[REG_EIP];
    struct FaultState state;
    void *trace[32];
    int i;

    for (i = 0; i < 8; i++)
        state.regs[i] = (uint32_t *)&gregs[sRegs[i]];
    state.eip = (uint32_t *)&gregs[REG_EIP];
    state.eflags = (uint32_t *)&gregs[REG_EFL];

    if (sig == SIGTRAP && FinishNullAccess(&state))
        return;
    if ((sig == SIGSEGV && FixNullAccess(&state, (uint32_t)info->si_addr)) || (sig == SIGFPE && FixDivide(&state)))
    {
        // Report each place once.
        for (i = 0; i < sNumSeen; i++)
            if (sSeen[i] == eip)
                return;
        if (sNumSeen < 256)
            sSeen[sNumSeen++] = eip;
        fprintf(stderr, "tolerated %s at frame %d, pc=%08x\n", sig == SIGFPE ? "divide by zero" : "NULL access", sFrame, (unsigned)eip);
        return;
    }

    fprintf(stderr, "signal %d at frame %d, pc=%08x, address=%p\n", sig, sFrame, (unsigned)eip, info->si_addr);
    backtrace_symbols_fd(trace, backtrace(trace, 32), 2);
    _exit(2);
}

static void ReportHang(int sig)
{
    static int sLastFrame = -1;
    void *trace[32];

    if (sFrame == sLastFrame)
    {
        fprintf(stderr, "stuck at frame %d\n", sFrame);
        backtrace_symbols_fd(trace, backtrace(trace, 32), 2);
        _exit(3);
    }
    sLastFrame = sFrame;
    alarm(5);
}

static void LoadScript(const char *path)
{
    char line[256], action[64], arg[64];
    FILE *file = fopen(path, "r");
    int frame;

    if (file == NULL)
    {
        perror(path);
        exit(1);
    }
    while (fgets(line, sizeof(line), file) != NULL)
    {
        struct Event *event = &sEvents[sNumEvents];

        if (line[0] == '#' || sscanf(line, "%d %63s %63s", &frame, action, arg) != 3)
            continue;
        event->frame = frame;
        if (strcmp(action, "SHOT") == 0)
        {
            strcpy(event->shot, arg);
        }
        else
        {
            event->duration = atoi(arg);
            event->keys = ParseKeys(action);
        }
        sNumEvents++;
    }
    fclose(file);
}

int main(int argc, char **argv)
{
    static char sAltStack[65536];
    stack_t altStack = {.ss_sp = sAltStack, .ss_size = sizeof(sAltStack)};
    struct sigaction action = {0};
    int i;

    for (i = 1; i + 1 < argc; i += 2)
    {
        if (strcmp(argv[i], "--frames") == 0)
            sMaxFrames = atoi(argv[i + 1]);
        else if (strcmp(argv[i], "--keys") == 0)
            LoadScript(argv[i + 1]);
        else if (strcmp(argv[i], "--shots") == 0)
            sShotDir = argv[i + 1];
        else if (strcmp(argv[i], "--commands") == 0)
            sInteractive = 1;
        else if (strcmp(argv[i], "--view") == 0)
            sWideView = (strcmp(argv[i + 1], "wide") == 0);
        else if (strcmp(argv[i], "--size") == 0)
            sscanf(argv[i + 1], "%dx%d", &sWindowW, &sWindowH);
        else if (strcmp(argv[i], "--every") == 0)
            sShotInterval = atoi(argv[i + 1]);
        else if (strcmp(argv[i], "--save") == 0)
            sSavePath = argv[i + 1];
        else if (strcmp(argv[i], "--wav") == 0)
        {
            sWav = fopen(argv[i + 1], "wb");
            fseek(sWav, 44, SEEK_SET);
        }
    }

    sigaltstack(&altStack, NULL);
    action.sa_sigaction = OnFault;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigaction(SIGSEGV, &action, NULL);
    sigaction(SIGBUS, &action, NULL);
    sigaction(SIGTRAP, &action, NULL);
    sigaction(SIGFPE, &action, NULL);
    sigaction(SIGILL, &action, NULL);
    signal(SIGALRM, ReportHang);
    alarm(5);

    PcGameMain();
    return 0;
}
