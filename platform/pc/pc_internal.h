#ifndef GUARD_PC_INTERNAL_H
#define GUARD_PC_INTERNAL_H

#include <stdint.h>

// Shared by the emulated-hardware files.

#define IO16(off) (*(volatile uint16_t *)&gPcIoRegs[off])
#define IO32(off) (*(volatile uint32_t *)&gPcIoRegs[off])
#define IO8(off)  (*(volatile uint8_t *)&gPcIoRegs[off])

void PpuStartFrame(uint32_t *frame);
void PpuDrawLine(int line, uint32_t *frame);
// Draws the picture of PcSetNotice, once the lines are done.
void PpuDrawNotice(uint32_t *frame);

// Copies the finished frame, and shows the copy behind the interface if "show" is set.
void PpuFreezePicture(const uint32_t *frame);
extern int gPcShowFrozenPicture;
extern int gPcFrozenWideView; // whether the copy shows the wide map view

// Finds what part of the GBA's screen is drawn at a place in the frame. Only
// looks at the interface. Gives a place off the screen if there is none.
void PpuFrameToScreen(int frameX, int frameY, int *x, int *y);

uint16_t PcMouseRunFrame(uint16_t keys);

extern int gPcFrameW; // size of the frame being drawn
extern int gPcFrameH;

// Takes the PCM block SoundMain just mixed. NULL-safe: skipped blocks are silent.
void PcAudioPushPcm(const int8_t *left, const int8_t *right, int count);
void PcAudioRunFrame(void);

#endif // GUARD_PC_INTERNAL_H
