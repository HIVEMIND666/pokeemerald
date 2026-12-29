// Settings of the PC port itself, such as the volume. They are kept in
// pokeemerald.ini, not in the save file, so saves still work on a GBA.
//
// This file belongs to the program around the game, so a soft reset doesn't
// touch it.

#include "global.h"
#include "host.h"

struct Setting
{
    const char *name;
    int fallback;
    int max;
};

static const struct Setting sSettings[PC_SETTING_COUNT] =
{
    [PC_SETTING_CONTROLS]     = {"Controls",    PC_CONTROLS_KEYS_AND_MOUSE, PC_CONTROLS_COUNT - 1},
    [PC_SETTING_ALWAYS_RUN]   = {"AlwaysRun",   FALSE, TRUE},
    [PC_SETTING_MUSIC_VOLUME] = {"MusicVolume", PC_MAX_VOLUME, PC_MAX_VOLUME},
    [PC_SETTING_SOUND_VOLUME] = {"SoundVolume", PC_MAX_VOLUME, PC_MAX_VOLUME},
    [PC_SETTING_FAST_FORWARD] = {"FastForward", 1, 2},
};

static int sValues[PC_SETTING_COUNT];
static bool32 sLoaded;

void PcLoadSettings(void)
{
    int i;

    for (i = 0; i < PC_SETTING_COUNT; i++)
    {
        int value = HostReadSetting(sSettings[i].name, sSettings[i].fallback);

        sValues[i] = (value < 0 || value > sSettings[i].max) ? sSettings[i].fallback : value;
    }
    sLoaded = TRUE;
}

int PcGetSetting(int setting)
{
    if (!sLoaded)
        PcLoadSettings();
    return sValues[setting];
}

void PcSetSetting(int setting, int value)
{
    if (PcGetSetting(setting) == value)
        return;
    sValues[setting] = value;
    HostWriteSetting(sSettings[setting].name, value);
}

int PcGetWideView(void)
{
    return HostWideView();
}

void PcSetWideView(int on)
{
    HostSetWideView(on);
}

int PcGetSmallInterface(void)
{
    return HostSmallInterfaceChosen();
}

void PcSetSmallInterface(int on)
{
    HostSetSmallInterface(on);
}
