// The list of window sizes for the option menu.

#include "global.h"
#include "host.h"

struct Resolution
{
    int width;
    int height;
};

// Smallest to largest. Only sizes that fit the monitor are offered.
static const struct Resolution sCommon[] =
{
    {960, 640},
    {1280, 720},
    {1280, 800},
    {1366, 768},
    {1440, 960},
    {1600, 900},
    {1920, 1080},
    {1920, 1200},
    {2560, 1080},
    {2560, 1440},
    {2560, 1600},
    {3440, 1440},
    {3840, 2160},
};

static struct Resolution sList[ARRAY_COUNT(sCommon) + 2];
static int sCount;

static int AddResolution(int width, int height)
{
    int i, at = 0;

    while (at < sCount && (sList[at].width < width || (sList[at].width == width && sList[at].height < height)))
        at++;
    if (at < sCount && sList[at].width == width && sList[at].height == height)
        return at;
    for (i = sCount++; i > at; i--)
        sList[i] = sList[i - 1];
    sList[at].width = width;
    sList[at].height = height;
    return at;
}

int PcListResolutions(int *count)
{
    int width, height, current;
    u32 i;

    sCount = 0;
    HostGetMonitorSize(&width, &height);
    for (i = 0; i < ARRAY_COUNT(sCommon); i++)
        if (sCommon[i].width <= width && sCommon[i].height <= height)
            AddResolution(sCommon[i].width, sCommon[i].height);
    AddResolution(width, height);

    // The window can have any size after being dragged.
    HostGetWindowSize(&width, &height);
    current = AddResolution(width, height);
    *count = sCount;
    return current;
}

void PcGetResolution(int index, int *width, int *height)
{
    *width = sList[index].width;
    *height = sList[index].height;
}

void PcSetResolution(int index)
{
    HostSetWindowSize(sList[index].width, sList[index].height);
}
