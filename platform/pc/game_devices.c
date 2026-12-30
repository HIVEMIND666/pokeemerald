// Cartridge and accessory hardware: save memory, clock, link adapters.

#include "global.h"
#include "gba/flash_internal.h"
#include "agb_flash.h"
#include "librfu.h"
#include "siirtc.h"
#include "host.h"
#include <stdio.h>
#include <time.h>

// Save memory: a 1 Mbit flash chip kept in a file. The layout is the same as
// other GBA emulators' .sav files.

#define SECTOR_BYTES 0x1000

static u8 sFlash[FLASH_ROM_SIZE_1M];
static u8 sAutosave[FLASH_ROM_SIZE_1M]; // blank if there is none
static u8 *sChip = sFlash; // the one that the game sees

u16 (*ProgramFlashByte)(u16, u32, u8);
u16 (*ProgramFlashSector)(u16, u8 *);
u16 (*EraseFlashChip)(void);
u16 (*EraseFlashSector)(u16);

static u16 WriteFlashFile(u32 offset, u32 size)
{
    const char *path = HostSavePath();
    FILE *file;
    bool32 ok = FALSE;

    if (sChip == sAutosave)
        return 0; // PcFinishAutosave writes all of it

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
    sChip[offset] = data;
    return WriteFlashFile(offset, 1);
}

static u16 PcProgramFlashSector(u16 sectorNum, u8 *src)
{
    memcpy(&sChip[sectorNum * SECTOR_BYTES], src, SECTOR_BYTES);
    return WriteFlashFile(sectorNum * SECTOR_BYTES, SECTOR_BYTES);
}

static u16 PcEraseFlashSector(u16 sectorNum)
{
    memset(&sChip[sectorNum * SECTOR_BYTES], 0xFF, SECTOR_BYTES);
    return WriteFlashFile(sectorNum * SECTOR_BYTES, SECTOR_BYTES);
}

static u16 PcEraseFlashChip(void)
{
    memset(sChip, 0xFF, FLASH_ROM_SIZE_1M);
    return WriteFlashFile(0, FLASH_ROM_SIZE_1M);
}

static void ReadSaveFile(const char *path, u8 *dest)
{
    FILE *file = fopen(path, "rb");

    memset(dest, 0xFF, FLASH_ROM_SIZE_1M);
    if (file != NULL)
    {
        // A short or missing file leaves the rest blank, like a new cartridge.
        size_t bytesRead = fread(dest, 1, FLASH_ROM_SIZE_1M, file);

        (void)bytesRead;
        fclose(file);
    }
}

// Makes the name of a file beside the save file, such as pokeemerald-autosave.sav.
static const char *GetPathBesideSave(const char *suffix)
{
    static char sPath[1024];
    const char *save = HostSavePath();
    size_t length = strlen(save);

    if (length > 4 && strcmp(&save[length - 4], ".sav") == 0)
        length -= 4;
    snprintf(sPath, sizeof(sPath), "%.*s%s.sav", (int)length, save, suffix);
    return sPath;
}

u16 IdentifyFlash(void)
{
    ReadSaveFile(HostSavePath(), sFlash);
    ReadSaveFile(GetPathBesideSave("-autosave"), sAutosave);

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
    memcpy(dest, &sChip[sectorNum * SECTOR_BYTES + offset], size);
}

u32 ProgramFlashSectorAndVerify(u16 sectorNum, u8 *src)
{
    return ProgramFlashSector(sectorNum, src);
}

// The autosave has the same format as the save file, and holds everything that is in
// it too. To get an autosave back by hand, copy it over the save file.

void PcUseAutosave(int use)
{
    sChip = use ? sAutosave : sFlash;
}

void PcStartAutosave(void)
{
    memcpy(sAutosave, sFlash, sizeof(sAutosave));
    PcUseAutosave(TRUE);
}

int PcFinishAutosave(int keepOld)
{
    char path[1024], newPath[1024];
    FILE *file;
    bool32 ok = FALSE;

    PcUseAutosave(FALSE);
    strcpy(path, GetPathBesideSave("-autosave"));
    strcpy(newPath, GetPathBesideSave("-autosave-new"));
    HostLockSave();
    // The old file stays until the new one is complete.
    file = fopen(newPath, "wb");
    if (file != NULL)
    {
        ok = fwrite(sAutosave, 1, sizeof(sAutosave), file) == sizeof(sAutosave);
        if (fclose(file) != 0)
            ok = FALSE;
        if (ok && keepOld)
            HostMoveFile(path, GetPathBesideSave("-autosave-previous"));
        if (ok)
            ok = HostMoveFile(newPath, path);
        if (!ok)
            remove(newPath);
    }
    HostUnlockSave();
    return ok;
}

int PcAutosaveHasSameSectors(int first, int count)
{
    return memcmp(&sAutosave[first * SECTOR_BYTES], &sFlash[first * SECTOR_BYTES], count * SECTOR_BYTES) == 0;
}

void PcDeleteAutosave(void)
{
    memset(sAutosave, 0xFF, sizeof(sAutosave));
    remove(GetPathBesideSave("-autosave"));
}

int PcGetAutosave(void)
{
    return HostGetAutosave();
}

void PcSetAutosave(int on)
{
    HostSetAutosave(on);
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

// Cartridge header fields the game reads back.
const u8 RomHeaderGameCode[4] = {'B', 'P', 'E', 'E'};
const u8 RomHeaderSoftwareVersion = 0;
