#ifndef GUARD_PC_HOST_H
#define GUARD_PC_HOST_H

#include <stdint.h>

// Services each operating system backend (host_win32.c, host_headless.c)
// provides to the platform layer.

#define SCREEN_W 240
#define SCREEN_H 160
// The picture is at least twice the GBA's resolution. It gets wider or taller to
// match the shape of the window, and the extra space shows more of the map.
#define FRAME_SCALE 2
#define MIN_FRAME_W (SCREEN_W * FRAME_SCALE)
#define MIN_FRAME_H (SCREEN_H * FRAME_SCALE)
#define MAX_FRAME_W 1280
#define MAX_FRAME_H 640
#define HOST_SAMPLE_RATE 48000
#define GBA_FRAME_RATE 59.7275

// Returns the size the next frame should have. Both are even numbers.
void HostGetFrameSize(int *width, int *height);
// Shows a finished XRGB8888 frame.
void HostPresent(const uint32_t *pixels, int width, int height);
// Blocks until the next frame is due.
void HostPace(void);
// Whether a key is held, by its Windows code. bindings.c decides what it does.
int HostKeyHeld(int key);
// Whether a key types text, or helps to.
int HostKeyTypes(int key);
// Returns a key that was pressed since the last call, or 0. Leaves out keys that
// belong to the window, such as F11.
int HostGetPressedKey(void);

// The held buttons of the gamepad: A, B, X, Y, LB, RB, LT, RT, Back, Start, and
// pushing in the sticks, from bit 0 on.
#define PC_PAD_BUTTONS 0x0FFF
#define PC_PAD_UP      0x1000
#define PC_PAD_DOWN    0x2000
#define PC_PAD_LEFT    0x4000
#define PC_PAD_RIGHT   0x8000
int HostGetGamepad(void);

void HostSetFastForward(int on);
void HostToggleMute(void);

// Typed characters are only kept while typing is on.
void HostSetTyping(int on);
// Returns the next typed character: ASCII, '\b' or '\r'. 0 if there is none.
int HostGetTypedChar(void);

struct HostMouse
{
    int x, y; // in the frame, and may be outside it
    int held, clicked; // since the last call. A bit for each PC_MOUSE_ button
    int wheel; // steps since the last call, positive when away from the player
};
void HostGetMouse(struct HostMouse *mouse);
// Whether to show more of the map while walking around.
int HostWideView(void);
// Whether the wide map view draws text and menus at the map's scale, not doubled.
int HostSmallInterface(void);
// The player's choice, which HostSmallInterface ignores in a small window.
int HostSmallInterfaceChosen(void);
void HostSetWideView(int on);
void HostSetSmallInterface(int on);
// Read and write a number in the settings file.
int HostReadSetting(const char *name, int fallback);
void HostWriteSetting(const char *name, int value);
// Read and write text in a section of it. The text is empty if there is no such line.
void HostReadText(const char *section, const char *name, char *text, int size);
void HostWriteText(const char *section, const char *name, const char *text);
// The sizes, in pixels, of the monitor and of the picture area of the window.
void HostGetMonitorSize(int *width, int *height);
void HostGetWindowSize(int *width, int *height);
// Resizes the window and remembers the size for next time.
void HostSetWindowSize(int width, int height);
// Queues interleaved stereo samples.
void HostQueueAudio(const int16_t *samples, int numFrames);
// Returns how many stereo samples to make for this frame.
int HostAudioFramesWanted(void);
// A 16-bit value that changes unpredictably. Stands in for a free-running timer.
uint16_t HostEntropy(void);

// Path of the 128 KB save file.
const char *HostSavePath(void);
// Held while the save file is written, so closing the window can't cut it short.
void HostLockSave(void);
void HostUnlockSave(void);
// Renames a file, replacing any that has the new name. Returns 0 if it can't.
int HostMoveFile(const char *from, const char *to);
// Whether the player wants autosaves.
int HostGetAutosave(void);
void HostSetAutosave(int on);

// Boots the game. Never returns.
void PcGameMain(void);

#endif // GUARD_PC_HOST_H
