#ifndef GUARD_PC_FRAME_SIZE_H
#define GUARD_PC_FRAME_SIZE_H

#include "host.h"

// Returns how many window pixels wide a frame pixel is, or 0 if the window is
// smaller than the frame.
static inline int FrameScaleForWindow(int windowW, int windowH)
{
    int scaleW = windowW / MIN_FRAME_W;
    int scaleH = windowH / MIN_FRAME_H;

    return scaleW < scaleH ? scaleW : scaleH;
}

// Finds the frame size for a window. Each frame pixel covers a whole number of
// window pixels, as many as possible while the frame keeps its minimum size.
// The frame can be up to two pixels too large, and then its edges are cut off.
static inline void FrameSizeForWindow(int windowW, int windowH, int *width, int *height)
{
    int scale = FrameScaleForWindow(windowW, windowH);

    *width = MIN_FRAME_W;
    *height = MIN_FRAME_H;
    if (scale < 1)
        return;
    *width = ((windowW + scale - 1) / scale + 1) & ~1;
    *height = ((windowH + scale - 1) / scale + 1) & ~1;
    if (*width > MAX_FRAME_W)
        *width = MAX_FRAME_W;
    if (*height > MAX_FRAME_H)
        *height = MAX_FRAME_H;
}

#endif // GUARD_PC_FRAME_SIZE_H
