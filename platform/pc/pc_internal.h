#ifndef GUARD_PC_INTERNAL_H
#define GUARD_PC_INTERNAL_H

#include <stdint.h>

// Shared by the emulated-hardware files.

#define IO16(off) (*(volatile uint16_t *)&gPcIoRegs[off])
#define IO32(off) (*(volatile uint32_t *)&gPcIoRegs[off])
#define IO8(off)  (*(volatile uint8_t *)&gPcIoRegs[off])

void PpuStartFrame(uint32_t *frame);
void PpuDrawLine(int line, uint32_t *frame);

extern struct FrameLayout gPcFrameLayout; // of the frame being drawn
#define gPcFrameW gPcFrameLayout.width
#define gPcFrameH gPcFrameLayout.height

// Takes the PCM block SoundMain just mixed. NULL-safe: skipped blocks are silent.
void PcAudioPushPcm(const int8_t *left, const int8_t *right, int count);
void PcAudioRunFrame(void);

#endif // GUARD_PC_INTERNAL_H
