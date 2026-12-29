#ifndef GUARD_PC_PORT_H
#define GUARD_PC_PORT_H

// Interface between the decompiled game and the PC platform layer.
// Included by every game source file when PC_PORT is defined.

// Runs one 59.73 Hz video frame: draws the 160 visible scanlines, fires the
// HBlank/VCount/VBlank handlers at the same points the GBA would, outputs
// audio, polls input and waits until it is time for the next frame.
void PcRunFrame(void);

#endif // GUARD_PC_PORT_H
