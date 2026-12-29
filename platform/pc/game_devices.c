// Cartridge and accessory hardware: save memory, clock, link adapters.

#include "global.h"
#include "gba/flash_internal.h"
#include "agb_flash.h"
#include "librfu.h"
#include "libgcnmultiboot.h"
#include "siirtc.h"
#include "host.h"
#include <stdio.h>
#include <time.h>

// Save memory: a 1 Mbit flash chip kept in a file. The layout is the same as
// other GBA emulators' .sav files.

#define SECTOR_BYTES 0x1000

static u8 sFlash[FLASH_ROM_SIZE_1M];

u16 (*ProgramFlashByte)(u16, u32, u8);
u16 (*ProgramFlashSector)(u16, u8 *);
u16 (*EraseFlashChip)(void);
u16 (*EraseFlashSector)(u16);

static u16 WriteFlashFile(u32 offset, u32 size)
{
    const char *path = HostSavePath();
    FILE *file;
    bool32 ok = FALSE;

    HostLockSave();
    file = fopen(path, "r+b");
    if (file == NULL)
    {
        // Create the whole file the first time.
        file = fopen(path, "wb");
        offset = 0;
        size = sizeof(sFlash);
    }
    if (file != NULL)
    {
        ok = fseek(file, offset, SEEK_SET) == 0 && fwrite(&sFlash[offset], 1, size, file) == size;
        if (fclose(file) != 0)
            ok = FALSE;
    }
    HostUnlockSave();
    return ok ? 0 : 1; // nonzero makes the game report a failed save
}

static u16 PcProgramFlashByte(u16 sectorNum, u32 offset, u8 data)
{
    offset += sectorNum * SECTOR_BYTES;
    sFlash[offset] = data;
    return WriteFlashFile(offset, 1);
}

static u16 PcProgramFlashSector(u16 sectorNum, u8 *src)
{
    memcpy(&sFlash[sectorNum * SECTOR_BYTES], src, SECTOR_BYTES);
    return WriteFlashFile(sectorNum * SECTOR_BYTES, SECTOR_BYTES);
}

static u16 PcEraseFlashSector(u16 sectorNum)
{
    memset(&sFlash[sectorNum * SECTOR_BYTES], 0xFF, SECTOR_BYTES);
    return WriteFlashFile(sectorNum * SECTOR_BYTES, SECTOR_BYTES);
}

static u16 PcEraseFlashChip(void)
{
    memset(sFlash, 0xFF, sizeof(sFlash));
    return WriteFlashFile(0, sizeof(sFlash));
}

u16 IdentifyFlash(void)
{
    FILE *file;

    memset(sFlash, 0xFF, sizeof(sFlash));
    file = fopen(HostSavePath(), "rb");
    if (file != NULL)
    {
        // A short or missing file leaves the rest blank, like a new cartridge.
        size_t bytesRead = fread(sFlash, 1, sizeof(sFlash), file);

        (void)bytesRead;
        fclose(file);
    }

    ProgramFlashByte = PcProgramFlashByte;
    ProgramFlashSector = PcProgramFlashSector;
    EraseFlashSector = PcEraseFlashSector;
    EraseFlashChip = PcEraseFlashChip;
    return 0;
}

u16 SetFlashTimerIntr(u8 timerNum, void (**intrFunc)(void))
{
    return 0;
}

void ReadFlash(u16 sectorNum, u32 offset, u8 *dest, u32 size)
{
    memcpy(dest, &sFlash[sectorNum * SECTOR_BYTES + offset], size);
}

u32 ProgramFlashSectorAndVerify(u16 sectorNum, u8 *src)
{
    return ProgramFlashSector(sectorNum, src);
}

// Clock: the computer's local time.

static u8 ToBcd(int value)
{
    return ((value / 10) << 4) | (value % 10);
}

void SiiRtcUnprotect(void)
{
}

void SiiRtcProtect(void)
{
}

u8 SiiRtcProbe(void)
{
    return 1;
}

bool8 SiiRtcReset(void)
{
    return TRUE;
}

bool8 SiiRtcGetStatus(struct SiiRtcInfo *rtc)
{
    rtc->status = SIIRTCINFO_24HOUR;
    return TRUE;
}

bool8 SiiRtcGetDateTime(struct SiiRtcInfo *rtc)
{
    time_t now = time(NULL);
    struct tm *local = localtime(&now);

    rtc->year = ToBcd(local->tm_year % 100);
    rtc->month = ToBcd(local->tm_mon + 1);
    rtc->day = ToBcd(local->tm_mday);
    rtc->dayOfWeek = local->tm_wday;
    rtc->hour = ToBcd(local->tm_hour);
    rtc->minute = ToBcd(local->tm_min);
    rtc->second = ToBcd(min(local->tm_sec, 59));
    return TRUE;
}

// Link hardware: nothing is ever connected.

u32 AgbRFU_checkID(u8 maxTries)
{
    return 0; // no wireless adapter
}

void GameCubeMultiBoot_Main(struct GcmbStruct *pStruct)
{
}

void GameCubeMultiBoot_ExecuteProgram(struct GcmbStruct *pStruct)
{
}

void GameCubeMultiBoot_Init(struct GcmbStruct *pStruct)
{
    memset(pStruct, 0, sizeof(*pStruct));
}

void GameCubeMultiBoot_HandleSerialInterrupt(struct GcmbStruct *pStruct)
{
}

void GameCubeMultiBoot_Quit(void)
{
}

// Cartridge header fields the game reads back.
const u8 RomHeaderGameCode[4] = {'B', 'P', 'E', 'E'};
const u8 RomHeaderSoftwareVersion = 0;
