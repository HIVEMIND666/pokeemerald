// Typed text, for the screens that ask for a name.

#include "global.h"
#include "host.h"
#include "pc_internal.h"

// How long typing stays on after the screen last asked for it, in frames.
#define KEEP_FRAMES 4

static int sKeepFrames;

// Runs between frames, before the buttons are read.
int PcTypingRunFrame(void)
{
    bool32 typing = (sKeepFrames != 0);

    HostSetTyping(typing);
    if (typing)
        sKeepFrames--;
    return typing;
}

void PcKeepTyping(void)
{
    sKeepFrames = KEEP_FRAMES;
}

int PcIsTyping(void)
{
    return sKeepFrames != 0;
}

int PcGetTypedChar(void)
{
    int c = sKeepFrames != 0 ? HostGetTypedChar() : 0;

    if (c != 0)
    {
        PcMouseRest();
        PcUseKeyboardHints();
    }
    return c;
}
