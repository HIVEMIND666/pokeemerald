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

// Lays out the frame for a window. Each frame pixel covers a whole number of
// window pixels, as many as possible while the frame keeps its minimum size.
// The frame can be up to two pixels too large, and then its edges are cut off.
static inline void FrameLayoutForWindow(int windowW, int windowH, int smallPage, struct FrameLayout *layout)
{
    int scale = FrameScaleForWindow(windowW, windowH);

    layout->width = MIN_FRAME_W;
    layout->height = MIN_FRAME_H;
    layout->scale = scale;
    layout->pageScale = FRAME_SCALE;
    if (scale < 1)
        return;
    if (smallPage && scale >= 2)
    {
        // About two thirds of the size of a large page, in window pixels.
        scale = (scale * FRAME_SCALE * 2 + 2) / 3;
        layout->pageScale = (scale % 2 == 0) ? 2 : 1;
        scale /= layout->pageScale;
        layout->scale = scale;
    }
    layout->width = ((windowW + scale - 1) / scale + 1) & ~1;
    layout->height = ((windowH + scale - 1) / scale + 1) & ~1;
    if (layout->width > MAX_FRAME_W)
        layout->width = MAX_FRAME_W;
    if (layout->height > MAX_FRAME_H)
        layout->height = MAX_FRAME_H;
}

#endif // GUARD_PC_FRAME_SIZE_H
