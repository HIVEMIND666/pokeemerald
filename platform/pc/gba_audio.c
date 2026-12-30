// Turns the game's PCM mix and the GBA's four tone channels into 48 kHz stereo.

#include "global.h"
#include "gba/m4a_internal.h"
#include "host.h"
#include "pc_internal.h"

#define MAX_FRAME_SAMPLES 2048
#define PCM_BLOCK_MAX 1024
// The tone channels run at a multiple of the output rate to reduce aliasing.
#define OVERSAMPLE 4
#define PSG_RATE (HOST_SAMPLE_RATE * OVERSAMPLE)

// PCM

static s8 sPcm[NUM_BUSES][2][PCM_BLOCK_MAX + 3]; // 3 samples of history, then the new block
static int sPcmCount;

void PcAudioPushPcm(int bus, const s8 *left, const s8 *right, int count)
{
    if (count > PCM_BLOCK_MAX)
        count = PCM_BLOCK_MAX;
    memcpy(&sPcm[bus][0][3], left, count);
    memcpy(&sPcm[bus][1][3], right, count);
    sPcmCount = count;
}

static float InterpolatePcm(const s8 *s, float t)
{
    // Catmull-Rom spline through s[0..3], evaluated between s[1] and s[2].
    float a = -0.5f * s[0] + 1.5f * s[1] - 1.5f * s[2] + 0.5f * s[3];
    float b = s[0] - 2.5f * s[1] + 2.0f * s[2] - 0.5f * s[3];
    float c = -0.5f * s[0] + 0.5f * s[2];

    return ((a * t + b) * t + c) * t + s[1];
}

// Tone channels

struct ToneChannel
{
    bool8 on;
    u8 volume;
    u8 envPeriod;
    u8 envTimer;
    bool8 envUp;
    bool8 lengthOn;
    s32 length;
    float phase;
    // Channel 1 sweep
    u16 sweepFreq;
    u8 sweepTimer;
    // Channel 4
    u16 lfsr;
};

static struct ToneChannel sTone[4];
static u8 sToneBus[4];
static float sBusVolume[NUM_BUSES];
static int sSequencerTimer;
static int sSequencerStep;

static const u16 sControlRegs[4] = {REG_OFFSET_NR14, REG_OFFSET_NR24, REG_OFFSET_NR34, REG_OFFSET_NR44};
static const u16 sEnvelopeRegs[4] = {REG_OFFSET_NR12, REG_OFFSET_NR22, 0, REG_OFFSET_NR42};
static const u16 sLengthRegs[4] = {REG_OFFSET_NR11, REG_OFFSET_NR21, REG_OFFSET_NR31, REG_OFFSET_NR41};
static const u16 sFreqRegs[4] = {REG_OFFSET_NR13, REG_OFFSET_NR23, REG_OFFSET_NR33, REG_OFFSET_NR43};

void PcAudioSetToneBus(int channel, int bus)
{
    sToneBus[channel] = bus;
}

static u32 GetToneFreq(int ch)
{
    return IO8(sFreqRegs[ch]) | ((IO8(sControlRegs[ch]) & 7) << 8);
}

static void SetToneFreq(int ch, u32 freq)
{
    IO8(sFreqRegs[ch]) = freq;
    IO8(sControlRegs[ch]) = (IO8(sControlRegs[ch]) & ~7) | (freq >> 8);
}

static void ReadTriggers(void)
{
    int ch;

    for (ch = 0; ch < 4; ch++)
    {
        struct ToneChannel *tone = &sTone[ch];
        u8 control = IO8(sControlRegs[ch]);

        tone->lengthOn = (control & 0x40) != 0;
        if (control & 0x80)
        {
            // Bit 7 is write-only on hardware. Clearing it marks it as handled.
            IO8(sControlRegs[ch]) = control & 0x7F;

            tone->on = TRUE;
            tone->length = (ch == 2) ? 256 - IO8(REG_OFFSET_NR31) : 64 - (IO8(sLengthRegs[ch]) & 0x3F);
            if (ch != 2)
            {
                u8 envelope = IO8(sEnvelopeRegs[ch]);

                tone->volume = envelope >> 4;
                tone->envUp = (envelope & 8) != 0;
                tone->envPeriod = envelope & 7;
                tone->envTimer = tone->envPeriod;
            }
            if (ch == 0)
            {
                tone->sweepFreq = GetToneFreq(0);
                tone->sweepTimer = (IO8(REG_OFFSET_NR10) >> 4) & 7;
            }
            if (ch == 3)
                tone->lfsr = 0x7FFF;
        }
        // Channels whose DAC is off are silent.
        if (ch == 2 ? !(IO8(REG_OFFSET_NR30) & 0x80) : !(IO8(sEnvelopeRegs[ch]) & 0xF8))
            tone->on = FALSE;
    }
}

static void StepSequencer(void)
{
    int ch;

    // 512 Hz: length at 256 Hz, sweep at 128 Hz, envelope at 64 Hz.
    if (!(sSequencerStep & 1))
    {
        for (ch = 0; ch < 4; ch++)
            if (sTone[ch].lengthOn && sTone[ch].length > 0 && --sTone[ch].length == 0)
                sTone[ch].on = FALSE;
    }

    if ((sSequencerStep & 3) == 2)
    {
        u8 sweep = IO8(REG_OFFSET_NR10);
        u8 period = (sweep >> 4) & 7;
        u8 shift = sweep & 7;

        if (period != 0 && sTone[0].on)
        {
            if (sTone[0].sweepTimer > 1)
            {
                sTone[0].sweepTimer--;
            }
            else
            {
                s32 delta = sTone[0].sweepFreq >> shift;
                s32 freq = sTone[0].sweepFreq + ((sweep & 8) ? -delta : delta);

                sTone[0].sweepTimer = period;
                if (freq > 2047)
                {
                    sTone[0].on = FALSE;
                }
                else if (shift != 0 && freq >= 0)
                {
                    sTone[0].sweepFreq = freq;
                    SetToneFreq(0, freq);
                }
            }
        }
    }

    if (sSequencerStep == 7)
    {
        for (ch = 0; ch < 4; ch++)
        {
            struct ToneChannel *tone = &sTone[ch];

            if (ch == 2 || tone->envPeriod == 0)
                continue;
            if (tone->envTimer > 1)
            {
                tone->envTimer--;
                continue;
            }
            tone->envTimer = tone->envPeriod;
            if (tone->envUp && tone->volume < 15)
                tone->volume++;
            else if (!tone->envUp && tone->volume > 0)
                tone->volume--;
        }
    }

    sSequencerStep = (sSequencerStep + 1) & 7;
}

// Returns the channel's output from -15 to 15 and advances it one step.
static float RunToneChannel(int ch)
{
    static const float sDuty[4] = {0.125f, 0.25f, 0.5f, 0.75f};
    struct ToneChannel *tone = &sTone[ch];
    float out;

    if (!tone->on)
        return 0;

    if (ch < 2)
    {
        out = tone->phase < sDuty[IO8(sLengthRegs[ch]) >> 6] ? tone->volume : -(float)tone->volume;
        tone->phase += 131072.0f / (2048 - GetToneFreq(ch)) / PSG_RATE;
        if (tone->phase >= 1)
            tone->phase -= (int)tone->phase;
    }
    else if (ch == 2)
    {
        static const float sVolumes[4] = {0, 1, 0.5f, 0.25f};
        u8 volumeReg = IO8(REG_OFFSET_NR32);
        float volume = (volumeReg & 0x80) ? 0.75f : sVolumes[(volumeReg >> 5) & 3];
        int pos = (int)(tone->phase * 32) & 31;
        u8 pair = IO8(REG_OFFSET_WAVE_RAM0 + pos / 2);
        int sample = (pos & 1) ? pair & 0xF : pair >> 4;

        out = (sample * 2 - 15) * volume;
        tone->phase += 65536.0f / (2048 - GetToneFreq(2)) / PSG_RATE;
        if (tone->phase >= 1)
            tone->phase -= (int)tone->phase;
    }
    else
    {
        u8 reg = IO8(REG_OFFSET_NR43);
        float divisor = (reg & 7) ? (reg & 7) : 0.5f;
        float rate = 524288.0f / divisor / (2 << (reg >> 4));

        out = (tone->lfsr & 1) ? -(float)tone->volume : tone->volume;
        tone->phase += rate / PSG_RATE;
        while (tone->phase >= 1)
        {
            u16 bit = (tone->lfsr ^ (tone->lfsr >> 1)) & 1;

            tone->lfsr = (tone->lfsr >> 1) | (bit << 14);
            if (reg & 8)
                tone->lfsr = (tone->lfsr & ~0x40) | (bit << 6);
            tone->phase -= 1;
        }
    }
    return out;
}

static void RunTones(float *left, float *right)
{
    u8 volume = IO8(REG_OFFSET_NR50);
    u8 pan = IO8(REG_OFFSET_NR51);
    float l = 0, r = 0;
    int i, ch;

    for (i = 0; i < OVERSAMPLE; i++)
    {
        sSequencerTimer += 512;
        if (sSequencerTimer >= PSG_RATE)
        {
            sSequencerTimer -= PSG_RATE;
            StepSequencer();
        }
        for (ch = 0; ch < 4; ch++)
        {
            float out = RunToneChannel(ch) * sBusVolume[sToneBus[ch]];

            if (pan & (0x10 << ch))
                l += out;
            if (pan & (1 << ch))
                r += out;
        }
    }

    // Each tone channel spans a quarter of the 10-bit output range.
    *left = l / OVERSAMPLE * (128.0f / 15) * (((volume >> 4) & 7) + 1) / 8;
    *right = r / OVERSAMPLE * (128.0f / 15) * ((volume & 7) + 1) / 8;
}

// Mixes the tones with the two PCM streams, as routed by SOUNDCNT_H. The game's
// mono and stereo setting works through these routing bits. Stream A holds the
// right side of the mix and stream B the left.
static float MixSide(float tones, float pcmA, float pcmB, bool32 useA, bool32 useB)
{
    static const float sToneMix[4] = {0.25f, 0.5f, 1, 1};
    u16 control = REG_SOUNDCNT_H;

    tones *= sToneMix[control & 3];
    if (useA)
        tones += pcmA * ((control & SOUND_A_MIX_FULL) ? 4 : 2);
    if (useB)
        tones += pcmB * ((control & SOUND_B_MIX_FULL) ? 4 : 2);
    return tones;
}

static s16 ToSample(float value, float *average)
{
    // The hardware clips to 10 bits, -512 to 511.
    if (value > 511)
        value = 511;
    if (value < -512)
        value = -512;

    // Like the capacitors on a GBA's output, remove any constant offset
    // (below about 5 Hz), which would click when sounds start and stop.
    *average += (value - *average) * (2 * 3.14159f * 5 / HOST_SAMPLE_RATE);
    value = (value - *average) * 48;
    if (value > 32767)
        value = 32767;
    if (value < -32768)
        value = -32768;
    return (s16)value;
}

// Even steps in volume sound uneven, because hearing isn't linear.
static float GetVolume(int setting)
{
    float volume = (float)PcGetSetting(setting) / PC_MAX_VOLUME;

    return volume * volume;
}

// Reads one side of the PCM mix, with the player's volume settings.
static float ReadPcm(int side, int index, float t)
{
    return InterpolatePcm(&sPcm[BUS_MUSIC][side][index], t) * sBusVolume[BUS_MUSIC]
         + InterpolatePcm(&sPcm[BUS_SOUND][side][index], t) * sBusVolume[BUS_SOUND];
}

void PcAudioRunFrame(void)
{
    static s16 sOut[MAX_FRAME_SAMPLES * 2];
    static float sAverage[2];
    int count = HostAudioFramesWanted();
    int bus, side, i;

    if (count > MAX_FRAME_SAMPLES)
        count = MAX_FRAME_SAMPLES;

    if (sPcmCount == 0)
    {
        // The driver is paused, so this frame's PCM is silent.
        sPcmCount = 224;
        for (bus = 0; bus < NUM_BUSES; bus++)
            for (side = 0; side < 2; side++)
                memset(&sPcm[bus][side][3], 0, sPcmCount);
    }

    ReadTriggers();
    sBusVolume[BUS_MUSIC] = GetVolume(PC_SETTING_MUSIC_VOLUME);
    sBusVolume[BUS_SOUND] = GetVolume(PC_SETTING_SOUND_VOLUME);

    for (i = 0; i < count; i++)
    {
        float pos = (float)i * sPcmCount / count;
        int index = (int)pos;
        float t = pos - index;
        float left, right;
        float pcmB = ReadPcm(0, index, t);
        float pcmA = ReadPcm(1, index, t);

        RunTones(&left, &right);
        left = MixSide(left, pcmA, pcmB, REG_SOUNDCNT_H & SOUND_A_LEFT_OUTPUT, REG_SOUNDCNT_H & SOUND_B_LEFT_OUTPUT);
        right = MixSide(right, pcmA, pcmB, REG_SOUNDCNT_H & SOUND_A_RIGHT_OUTPUT, REG_SOUNDCNT_H & SOUND_B_RIGHT_OUTPUT);
        sOut[i * 2] = ToSample(left, &sAverage[0]);
        sOut[i * 2 + 1] = ToSample(right, &sAverage[1]);
    }

    for (bus = 0; bus < NUM_BUSES; bus++)
        for (side = 0; side < 2; side++)
            memmove(sPcm[bus][side], &sPcm[bus][side][sPcmCount], 3);
    sPcmCount = 0;

    HostQueueAudio(sOut, count);
}
