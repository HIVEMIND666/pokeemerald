// Backend without a window, for automated tests on Linux.
//
// usage: pokeemerald-headless [--frames N] [--keys SCRIPT] [--shots DIR]
//                             [--every N] [--wav FILE] [--save FILE]
//
// SCRIPT holds lines of "FRAME BUTTONS DURATION", such as "600 A 4". BUTTONS
// is a comma-separated list. "FRAME SHOT NAME" saves DIR/NAME.ppm.

#define _GNU_SOURCE
#include "host.h"
#include <execinfo.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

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

static void SaveShot(const char *name, const uint32_t *pixels)
{
    char path[512];
    FILE *file;
    int i;

    snprintf(path, sizeof(path), "%s/%s.ppm", sShotDir, name);
    file = fopen(path, "wb");
    if (file == NULL)
        return;
    fprintf(file, "P6 %d %d 255\n", SCREEN_W, SCREEN_H);
    for (i = 0; i < SCREEN_W * SCREEN_H; i++)
    {
        fputc(pixels[i] >> 16, file);
        fputc(pixels[i] >> 8, file);
        fputc(pixels[i], file);
    }
    fclose(file);
}

void HostPresent(const uint32_t *pixels)
{
    int i;

    for (i = 0; i < sNumEvents; i++)
        if (sEvents[i].frame == sFrame && sEvents[i].shot[0] != '\0')
            SaveShot(sEvents[i].shot, pixels);
    if (sShotInterval != 0 && sFrame % sShotInterval == 0)
    {
        char name[32];

        snprintf(name, sizeof(name), "f%06d", sFrame);
        SaveShot(name, pixels);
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

uint16_t HostGetKeys(void)
{
    uint16_t keys = 0;
    int i;

    for (i = 0; i < sNumEvents; i++)
        if (sFrame >= sEvents[i].frame && sFrame < sEvents[i].frame + sEvents[i].duration)
            keys |= sEvents[i].keys;
    return keys;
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

static void ReportCrash(int sig, siginfo_t *info, void *context)
{
    ucontext_t *uc = context;
    void *trace[32];

    fprintf(stderr, "signal %d at frame %d, pc=%08x, address=%p\n", sig, sFrame,
            (unsigned)uc->uc_mcontext.gregs[REG_EIP], info->si_addr);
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
    static const char *const sNames[10] = {"A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L"};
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
        char *name;
        int i;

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
            for (name = strtok(action, ","); name != NULL; name = strtok(NULL, ","))
                for (i = 0; i < 10; i++)
                    if (strcmp(name, sNames[i]) == 0)
                        event->keys |= 1 << i;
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
    action.sa_sigaction = ReportCrash;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigaction(SIGSEGV, &action, NULL);
    sigaction(SIGBUS, &action, NULL);
    sigaction(SIGFPE, &action, NULL);
    sigaction(SIGILL, &action, NULL);
    signal(SIGALRM, ReportHang);
    alarm(5);

    PcGameMain();
    return 0;
}
