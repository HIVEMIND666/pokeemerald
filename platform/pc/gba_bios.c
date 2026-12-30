// C versions of the GBA BIOS calls the game uses, plus boot and soft reset.

// global.h defines macros that break these headers, so they go first.
#include <math.h>
#include <setjmp.h>
#include <stdlib.h>
#include "global.h"
#include "main.h"
#include "malloc.h"
#include "host.h"

// syscall.h wraps these in alignment-checking macros.
#undef CpuSet
#undef CpuFastSet

void CpuSet(const void *src, void *dest, u32 control)
{
    u32 count = control & 0x1FFFFF;
    bool32 fixed = (control & CPU_SET_SRC_FIXED) != 0;

    if (control & CPU_SET_32BIT)
    {
        const vu32 *s = (const vu32 *)((u32)src & ~3);
        vu32 *d = (vu32 *)((u32)dest & ~3);

        while (count-- != 0)
        {
            *d++ = *s;
            if (!fixed)
                s++;
        }
    }
    else
    {
        const vu16 *s = (const vu16 *)((u32)src & ~1);
        vu16 *d = (vu16 *)((u32)dest & ~1);

        while (count-- != 0)
        {
            *d++ = *s;
            if (!fixed)
                s++;
        }
    }
}

void CpuFastSet(const void *src, void *dest, u32 control)
{
    // The BIOS copies in blocks of 8 words.
    u32 count = ((control & 0x1FFFFF) + 7) & ~7;

    CpuSet(src, dest, count | CPU_SET_32BIT | (control & CPU_FAST_SET_SRC_FIXED));
}

static void Lz77Decompress(const u8 *src, u8 *dest)
{
    u32 remaining = src[1] | (src[2] << 8) | (src[3] << 16);

    src += 4;
    while (remaining != 0)
    {
        u32 flags = *src++;
        int i;

        for (i = 0; i < 8 && remaining != 0; i++, flags <<= 1)
        {
            if (flags & 0x80)
            {
                u32 length = (src[0] >> 4) + 3;
                u32 distance = (((src[0] & 0xF) << 8) | src[1]) + 1;

                src += 2;
                while (length-- != 0 && remaining != 0)
                {
                    *dest = *(dest - distance);
                    dest++;
                    remaining--;
                }
            }
            else
            {
                *dest++ = *src++;
                remaining--;
            }
        }
    }
}

void LZ77UnCompWram(const u32 *src, void *dest)
{
    Lz77Decompress((const u8 *)src, dest);
}

void LZ77UnCompVram(const u32 *src, void *dest)
{
    Lz77Decompress((const u8 *)src, dest);
}

static void RunLengthDecompress(const u8 *src, u8 *dest)
{
    u32 remaining = src[1] | (src[2] << 8) | (src[3] << 16);

    src += 4;
    while (remaining != 0)
    {
        u32 flag = *src++;

        if (flag & 0x80)
        {
            u32 length = (flag & 0x7F) + 3;
            u8 value = *src++;

            while (length-- != 0 && remaining != 0)
            {
                *dest++ = value;
                remaining--;
            }
        }
        else
        {
            u32 length = (flag & 0x7F) + 1;

            while (length-- != 0 && remaining != 0)
            {
                *dest++ = *src++;
                remaining--;
            }
        }
    }
}

void RLUnCompWram(const u32 *src, void *dest)
{
    RunLengthDecompress((const u8 *)src, dest);
}

void RLUnCompVram(const u32 *src, void *dest)
{
    RunLengthDecompress((const u8 *)src, dest);
}

s32 Div(s32 num, s32 denom)
{
    return denom == 0 ? 0 : num / denom;
}

u16 Sqrt(u32 num)
{
    u32 result = 0;
    u32 bit = 1u << 30;

    while (bit > num)
        bit >>= 2;
    while (bit != 0)
    {
        if (num >= result + bit)
        {
            num -= result + bit;
            result = (result >> 1) + bit;
        }
        else
        {
            result >>= 1;
        }
        bit >>= 2;
    }
    return result;
}

// The BIOS's fixed-point polynomial, so results match to the last bit.
static s32 ArcTan(s32 i)
{
    s32 a = -((i * i) >> 14);
    s32 b = ((0xA9 * a) >> 14) + 0x390;

    b = ((b * a) >> 14) + 0x91C;
    b = ((b * a) >> 14) + 0xFB6;
    b = ((b * a) >> 14) + 0x16AA;
    b = ((b * a) >> 14) + 0x2081;
    b = ((b * a) >> 14) + 0x3651;
    b = ((b * a) >> 14) + 0xA2F9;
    return (i * b) >> 16;
}

u16 ArcTan2(s16 x, s16 y)
{
    if (y == 0)
        return x >= 0 ? 0 : 0x8000;
    if (x == 0)
        return y >= 0 ? 0x4000 : 0xC000;
    if (y >= 0)
    {
        if (x >= 0)
        {
            if (x >= y)
                return ArcTan((y << 14) / x);
        }
        else if (-x >= y)
        {
            return ArcTan((y << 14) / x) + 0x8000;
        }
        return 0x4000 - ArcTan((x << 14) / y);
    }
    else
    {
        if (x <= 0)
        {
            if (-x > -y)
                return ArcTan((y << 14) / x) + 0x8000;
        }
        else if (x >= -y)
        {
            return ArcTan((y << 14) / x) + 0x10000;
        }
        return 0xC000 - ArcTan((x << 14) / y);
    }
}

// The BIOS sine table has 256 steps with 14 fractional bits.
static s32 BiosSin(u8 theta)
{
    return (s32)lrint(sin(theta * (3.14159265358979323846 / 128.0)) * 16384.0);
}

static s32 BiosCos(u8 theta)
{
    return BiosSin(theta + 64);
}

void BgAffineSet(struct BgAffineSrcData *src, struct BgAffineDstData *dest, s32 count)
{
    while (count-- > 0)
    {
        s32 sinA = BiosSin(src->alpha >> 8);
        s32 cosA = BiosCos(src->alpha >> 8);
        s32 pa = (src->sx * cosA) >> 14;
        s32 pb = -((src->sx * sinA) >> 14);
        s32 pc = (src->sy * sinA) >> 14;
        s32 pd = (src->sy * cosA) >> 14;

        dest->pa = pa;
        dest->pb = pb;
        dest->pc = pc;
        dest->pd = pd;
        dest->dx = src->texX - pa * src->scrX - pb * src->scrY;
        dest->dy = src->texY - pc * src->scrX - pd * src->scrY;
        src++;
        dest++;
    }
}

void ObjAffineSet(struct ObjAffineSrcData *src, void *dest, s32 count, s32 offset)
{
    u8 *d = dest;

    while (count-- > 0)
    {
        s32 sinA = BiosSin(src->rotation >> 8);
        s32 cosA = BiosCos(src->rotation >> 8);

        *(s16 *)(d + 0 * offset) = (src->xScale * cosA) >> 14;
        *(s16 *)(d + 1 * offset) = -((src->xScale * sinA) >> 14);
        *(s16 *)(d + 2 * offset) = (src->yScale * sinA) >> 14;
        *(s16 *)(d + 3 * offset) = (src->yScale * cosA) >> 14;
        d += 4 * offset;
        src++;
    }
}

void VBlankIntrWait(void)
{
    PcRunFrame();
}

void RegisterRamReset(u32 resetFlags)
{
    // Only used on the way to a soft reset, which restores all memory.
}

// Boot and soft reset.
//
// A reset has to put every game variable back to its power-on value. The game
// objects are linked between data_start.o and data_end.o, so the markers below
// bound all of their variables. The initial values are saved once at startup.

extern u8 gPcDataStart[], gPcDataEnd[], gPcBssStart[], gPcBssEnd[];
extern u8 *gPcInitialData;
extern jmp_buf gPcResetPoint;

void SoftReset(u32 resetFlags)
{
    longjmp(gPcResetPoint, 1);
}

// The pause menu's copy of the game's memory. The markers bound all of it. The stack
// isn't included, so the caller has to be in the main loop both times.

extern u8 *gPcSavedState;

void PcSaveState(void)
{
    u32 dataSize = gPcDataEnd - gPcDataStart;
    u32 bssSize = gPcBssEnd - gPcBssStart;

    if (gPcSavedState == NULL)
        gPcSavedState = malloc(dataSize + bssSize);
    memcpy(gPcSavedState, gPcDataStart, dataSize);
    memcpy(gPcSavedState + dataSize, gPcBssStart, bssSize);
}

void PcRestoreState(void)
{
    u32 dataSize = gPcDataEnd - gPcDataStart;

    memcpy(gPcDataStart, gPcSavedState, dataSize);
    memcpy(gPcBssStart, gPcSavedState + dataSize, gPcBssEnd - gPcBssStart);
}

void PcGameMain(void)
{
    u32 dataSize = gPcDataEnd - gPcDataStart;

    if (gPcInitialData == NULL)
    {
        gPcInitialData = malloc(dataSize);
        memcpy(gPcInitialData, gPcDataStart, dataSize);
    }

    if (setjmp(gPcResetPoint) != 0)
    {
        memcpy(gPcDataStart, gPcInitialData, dataSize);
        memset(gPcBssStart, 0, gPcBssEnd - gPcBssStart);
    }

    // The state the BIOS leaves behind. While the screen is blanked, SetGpuReg
    // writes registers directly, which is how the VBlank interrupt gets enabled.
    REG_DISPCNT = DISPCNT_FORCED_BLANK;
    REG_KEYINPUT = KEYS_MASK;
    REG_VCOUNT = DISPLAY_HEIGHT;
    AgbMain();
}
