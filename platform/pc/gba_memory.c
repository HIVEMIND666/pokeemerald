// The GBA's memory map, DMA, interrupts and frame timing.

#include "global.h"
#include "main.h"
#include "host.h"
#include "pc_internal.h"

// Slack after the video memories absorbs small overruns that are harmless on
// hardware, where the regions are mirrored.
#define SLACK 0x4000

ALIGNED(16) unsigned char gPcEwram[EWRAM_SIZE];
ALIGNED(16) unsigned char gPcIwram[IWRAM_SIZE];
ALIGNED(16) unsigned char gPcIoRegs[0x400];
ALIGNED(16) unsigned char gPcPltt[PLTT_SIZE + SLACK];
ALIGNED(16) unsigned char gPcVram[VRAM_SIZE + SLACK];
ALIGNED(16) unsigned char gPcOam[OAM_SIZE + SLACK];
struct SoundInfo *gPcSoundInfoPtr;
unsigned short gPcIntrCheck;
void *gPcIntrVector;

static u32 sFramebuffer[MAX_FRAME_W * MAX_FRAME_H];
int gPcFrameW = MIN_FRAME_W;
int gPcFrameH = MIN_FRAME_H;
int gPcViewExtraX = (MIN_FRAME_W - SCREEN_W) / 2;
int gPcViewExtraY = (MIN_FRAME_H - SCREEN_H) / 2;

// DMA

static struct
{
    u32 src;
    u32 dest;
    u32 destReload;
    u32 control;
} sHBlankDma[4];

static void RunDmaTransfer(u32 *srcPtr, u32 *destPtr, u32 control)
{
    u32 flags = control >> 16;
    u32 count = control & 0xFFFF;
    u32 src = *srcPtr;
    u32 dest = *destPtr;
    s32 unit = (flags & DMA_32BIT) ? 4 : 2;
    s32 srcStep = unit;
    s32 destStep = unit;

    if (count == 0)
        count = 0x10000;

    if ((flags & 0x180) == DMA_SRC_DEC)
        srcStep = -unit;
    else if ((flags & 0x180) == DMA_SRC_FIXED)
        srcStep = 0;

    if ((flags & 0x60) == DMA_DEST_DEC)
        destStep = -unit;
    else if ((flags & 0x60) == DMA_DEST_FIXED)
        destStep = 0;

    src &= ~(unit - 1);
    dest &= ~(unit - 1);

    while (count-- != 0)
    {
        if (unit == 4)
            *(vu32 *)dest = *(vu32 *)src;
        else
            *(vu16 *)dest = *(vu16 *)src;
        src += srcStep;
        dest += destStep;
    }

    *srcPtr = src;
    *destPtr = dest;
}

void PcDmaSet(int dmaNum, u32 src, u32 dest, u32 control)
{
    vu32 *regs = (vu32 *)&gPcIoRegs[REG_OFFSET_DMA0 + dmaNum * 12];
    u32 flags = control >> 16;

    regs[0] = src;
    regs[1] = dest;
    regs[2] = control;

    if (!(flags & DMA_ENABLE))
        return;

    if ((flags & DMA_START_MASK) == DMA_START_NOW)
    {
        RunDmaTransfer(&src, &dest, control);
        regs[2] = control & ~((u32)DMA_ENABLE << 16);
    }
    else
    {
        sHBlankDma[dmaNum].src = src;
        sHBlankDma[dmaNum].dest = dest;
        sHBlankDma[dmaNum].destReload = dest;
        sHBlankDma[dmaNum].control = control;
    }
}

static void RunHBlankDmas(void)
{
    int i;

    for (i = 0; i < 4; i++)
    {
        vu32 *regs = (vu32 *)&gPcIoRegs[REG_OFFSET_DMA0 + i * 12];
        u32 flags = regs[2] >> 16;

        // The enable bit is read back from the register so DmaStop works.
        if (!(flags & DMA_ENABLE) || (flags & DMA_START_MASK) != DMA_START_HBLANK)
            continue;

        RunDmaTransfer(&sHBlankDma[i].src, &sHBlankDma[i].dest, sHBlankDma[i].control);

        if ((flags & 0x60) == DMA_DEST_RELOAD)
            sHBlankDma[i].dest = sHBlankDma[i].destReload;
        if (!(flags & DMA_REPEAT))
            regs[2] &= ~((u32)DMA_ENABLE << 16);
    }
}

// Interrupts. The indices match gIntrTableTemplate in main.c.

#define INTR_INDEX_VCOUNT 0
#define INTR_INDEX_HBLANK 3
#define INTR_INDEX_VBLANK 4

static void RaiseInterrupt(int index, u16 flag)
{
    if (REG_IME && (REG_IE & flag))
        gIntrTable[index]();
}

static void SetDispStatFlags(u16 set, u16 clear)
{
    REG_DISPSTAT = (REG_DISPSTAT & ~clear) | set;
}

static void RunLine(int line)
{
    REG_VCOUNT = line;
    SetDispStatFlags(0, DISPSTAT_HBLANK | DISPSTAT_VCOUNT);

    if (line == (REG_DISPSTAT >> 8))
    {
        SetDispStatFlags(DISPSTAT_VCOUNT, 0);
        if (REG_DISPSTAT & DISPSTAT_VCOUNT_INTR)
            RaiseInterrupt(INTR_INDEX_VCOUNT, INTR_FLAG_VCOUNT);
    }

    if (line < SCREEN_H)
        PpuDrawLine(line, sFramebuffer);

    SetDispStatFlags(DISPSTAT_HBLANK, 0);
    if (line < SCREEN_H)
        RunHBlankDmas();
    if (REG_DISPSTAT & DISPSTAT_HBLANK_INTR)
        RaiseInterrupt(INTR_INDEX_HBLANK, INTR_FLAG_HBLANK);
}

void PcFreezePicture(void)
{
    PpuFreezePicture(sFramebuffer);
}

void PcShowFrozenPicture(int show)
{
    gPcShowFrozenPicture = show;
}

static int sVBlankPolls;
static bool8 sInFrame;

void PcPollVBlank(void)
{
    if (!sInFrame && ++sVBlankPolls >= 1000)
        PcRunFrame();
}

static void ReadButtons(void)
{
    bool32 typing = PcTypingRunFrame();
    u32 actions = PcReadActions(PcMouseAllowsKeyboard(), typing);
    u32 mouseActions = PcMouseReadActions();
    u16 buttons = PcDoActions(actions | mouseActions);

    REG_KEYINPUT = KEYS_MASK & ~(buttons | PcMouseRunFrame(actions != 0 ? buttons : 0));
}

void PcRunFrame(void)
{
    int line;

    sInFrame = TRUE;
    sVBlankPolls = 0;

    // The game waits for VBlank, so it always calls this with the "beam" on
    // line 160, just after the previous VBlank interrupt.
    for (line = 161; line < 228; line++)
        RunLine(line);

    SetDispStatFlags(0, DISPSTAT_VBLANK);
    PpuStartFrame(sFramebuffer);
    for (line = 0; line < SCREEN_H; line++)
        RunLine(line);

    PpuDrawNotices(sFramebuffer);
    HostPresent(sFramebuffer, gPcFrameW, gPcFrameH);
    HostPace();
    HostGetFrameSize(&gPcFrameW, &gPcFrameH);
    gPcViewExtraX = (gPcFrameW - SCREEN_W) / 2;
    gPcViewExtraY = (gPcFrameH - SCREEN_H) / 2;
    ReadButtons();

    // Timer 1 seeds the random number generator and the trainer ID.
    if (REG_TM1CNT_H & TIMER_ENABLE)
        REG_TM1CNT_L = HostEntropy();

    REG_VCOUNT = SCREEN_H;
    SetDispStatFlags(DISPSTAT_VBLANK, DISPSTAT_HBLANK | DISPSTAT_VCOUNT);
    if (REG_DISPSTAT & DISPSTAT_VBLANK_INTR)
        RaiseInterrupt(INTR_INDEX_VBLANK, INTR_FLAG_VBLANK);

    PcAudioRunFrame();
    sInFrame = FALSE;
}
