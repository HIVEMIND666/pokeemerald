#ifndef GUARD_PC_HOST_H
#define GUARD_PC_HOST_H

#include <stdint.h>

// Services each operating system backend (host_win32.c, host_headless.c)
// provides to the platform layer.

#define SCREEN_W 240
#define SCREEN_H 160
// The picture is drawn at this many times the GBA's resolution. The wide map
// view depends on it being 2: see VIEW_EXTRA_X and VIEW_EXTRA_Y.
#define FRAME_SCALE 2
#define FRAME_W (SCREEN_W * FRAME_SCALE)
#define FRAME_H (SCREEN_H * FRAME_SCALE)
#define HOST_SAMPLE_RATE 48000
#define GBA_FRAME_RATE 59.7275

// Shows a finished FRAME_W x FRAME_H XRGB8888 frame.
void HostPresent(const uint32_t *pixels);
// Blocks until the next frame is due.
void HostPace(void);
// Returns the held buttons as GBA KEYINPUT bits, 1 = held.
uint16_t HostGetKeys(void);
// Whether to show more of the map while walking around.
int HostWideView(void);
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

// Boots the game. Never returns.
void PcGameMain(void);

#endif // GUARD_PC_HOST_H
