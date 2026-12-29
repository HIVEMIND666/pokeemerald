#ifndef GUARD_PC_PORT_H
#define GUARD_PC_PORT_H

// Interface between the decompiled game and the PC platform layer.
// Included by every game source file when PC_PORT is defined.

// Runs one 59.73 Hz video frame: draws the 160 visible scanlines, fires the
// HBlank/VCount/VBlank handlers at the same points the GBA would, outputs
// audio, polls input and waits until it is time for the next frame.
void PcRunFrame(void);

// Called when the game finds that work done by the VBlank interrupt is still
// pending. Some code, such as map loading, checks in a loop without waiting
// for VBlank itself. After many checks in one frame, this runs a frame so
// that such loops can finish.
void PcPollVBlank(void);

// How much more of the map than the GBA the game shows, in pixels past each edge
// of the original screen area.
extern int gPcViewExtraX;
extern int gPcViewExtraY;

// Records which part of the map to draw in the next frame. Called at VBlank.
void PcUpdateFieldView(void);

// Marks the intro, title screen and credits, which are always drawn large.
void PcSetMovie(int isMovie);

// The window sizes offered in the option menu. PcListResolutions makes the list,
// returns the index of the current size and sets the length.
int PcListResolutions(int *count);
void PcGetResolution(int index, int *width, int *height);
void PcSetResolution(int index);

#endif // GUARD_PC_PORT_H
