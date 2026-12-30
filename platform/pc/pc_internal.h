#ifndef GUARD_PC_INTERNAL_H
#define GUARD_PC_INTERNAL_H

#include <stdint.h>

// Shared by the emulated-hardware files.

#define IO16(off) (*(volatile uint16_t *)&gPcIoRegs[off])
#define IO32(off) (*(volatile uint32_t *)&gPcIoRegs[off])
#define IO8(off)  (*(volatile uint8_t *)&gPcIoRegs[off])

void PpuStartFrame(uint32_t *frame);
void PpuDrawLine(int line, uint32_t *frame);
// Draws the pictures of PcSetNotice, once the lines are done.
void PpuDrawNotices(uint32_t *frame);
// Whether a place in the frame is on one of them.
int PpuIsOnNotice(int layer, int frameX, int frameY);

// Copies the finished frame, and shows the copy behind the interface if "show" is set.
void PpuFreezePicture(const uint32_t *frame);
extern int gPcShowFrozenPicture;
extern int gPcFrozenWideView; // whether the copy shows the wide map view

// Finds what part of the GBA's screen is drawn at a place in the frame. Only
// looks at the interface. Gives a place off the screen if there is none.
void PpuFrameToScreen(int frameX, int frameY, int *x, int *y);

// Finds a place in the frame on the map, in pixels from the corner of the GBA's
// screen. Returns FALSE outside the picture.
int PpuFrameToMap(int frameX, int frameY, int *x, int *y);

// Reads the mouse, and returns the actions of the buttons that are held except the left.
uint32_t PcMouseReadActions(void);
uint16_t PcMouseRunFrame(uint16_t keys);
// Keeps the mouse from moving cursors until it is used again.
void PcMouseRest(void);
// Returns whether typing is on.
int PcTypingRunFrame(void);
int PcIsTyping(void);

// bindings.c
void PcLoadBindings(void);
uint32_t PcReadActions(int useKeyboard, int typing);
uint16_t PcDoActions(uint32_t actions);
void PcUseKeyboardHints(void);

// Whether the keyboard's game buttons work, for the chosen controls.
int PcMouseAllowsKeyboard(void);

extern int gPcFrameW; // size of the frame being drawn
extern int gPcFrameH;

// Music and other sounds are kept apart until the end, so that each can have its
// own volume.
enum { BUS_MUSIC, BUS_SOUND, NUM_BUSES };

// Takes the PCM block SoundMain just mixed. Skipped blocks are silent.
void PcAudioPushPcm(int bus, const int8_t *left, const int8_t *right, int count);
// Says which of the two a tone channel, from 0 to 3, is playing.
void PcAudioSetToneBus(int channel, int bus);
void PcAudioRunFrame(void);

#endif // GUARD_PC_INTERNAL_H
