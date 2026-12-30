// C version of src/m4a_1.s: the sound driver's PCM mixer and song player.
// Labels in comments refer to that file.

#include "global.h"
// The header declares this with no parameters, but it is called with one.
#define SoundMainBTM SoundMainBTM_WrongPrototype
#include "gba/m4a_internal.h"
#undef SoundMainBTM
#include "pc_internal.h"

#define TONEDATA_TYPE_REV 0x10
#define TONEDATA_TYPE_CMP 0x20
#define SOUND_CHANNEL_SF_SPECIAL 0x20
#define WAVE_DATA_FLAG_LOOP 0xC0

#define FRACTION_BITS 23
#define FRACTION_MASK 0x7FFFFF

extern const s8 gDeltaEncodingTable[];
extern const u8 gClockTable[];
extern void *const gMPlayJumpTableTemplate[];

u32 MidiKeyToFreq(struct WaveData *wav, u8 key, u8 fineAdjust);

static s8 sDecodingBuffer[0x40];

// Music is mixed in the driver's own buffer, and other sounds in this one.
static s8 sSoundBuffer[PCM_DMA_BUF_SIZE * 2];
static u8 sChannelBus[MAX_DIRECTSOUND_CHANNELS];

extern struct MusicPlayerInfo gMPlayInfo_BGM;

u32 umul3232H32(u32 multiplier, u32 multiplicand)
{
    return ((u64)multiplier * multiplicand) >> 32;
}

// Mixer

static void ApplyReverb(struct SoundInfo *soundInfo, s8 *start, s8 *buffer, s32 count)
{
    s8 *next = (soundInfo->pcmDmaCounter == 2) ? start : buffer + count;
    s32 reverb = soundInfo->reverb;

    while (count-- > 0)
    {
        s32 sum = buffer[PCM_DMA_BUF_SIZE] + buffer[0] + next[PCM_DMA_BUF_SIZE] + next[0];

        sum = (sum * reverb) >> 9;
        if (sum & 0x80)
            sum++;
        buffer[PCM_DMA_BUF_SIZE] = sum;
        buffer[0] = sum;
        buffer++;
        next++;
    }
}

// Returns FALSE if the channel is silent this frame.
static bool32 UpdateEnvelope(struct SoundInfo *soundInfo, struct SoundChannel *chan)
{
    struct WaveData *wav = chan->wav;
    u8 flags = chan->statusFlags;
    u32 env;
    u32 volume;

    if (!(flags & SOUND_CHANNEL_SF_ON))
        return FALSE;

    if (flags & SOUND_CHANNEL_SF_START)
    {
        if (flags & SOUND_CHANNEL_SF_STOP)
            goto stop;

        flags = SOUND_CHANNEL_SF_ENV_ATTACK;
        chan->currentPointer = wav->data + chan->count;
        chan->count = wav->size - chan->count;
        chan->fw = 0;
        env = 0;
        if ((wav->status >> 8) & WAVE_DATA_FLAG_LOOP)
            flags |= SOUND_CHANNEL_SF_LOOP;
        goto attack;
    }

    env = chan->envelopeVolume;
    if (flags & SOUND_CHANNEL_SF_IEC)
    {
        u8 length = chan->pseudoEchoLength--;

        if (length <= 1)
            goto stop;
    }
    else if (flags & SOUND_CHANNEL_SF_STOP)
    {
        env = (env * chan->release) >> 8;
        if (env <= chan->pseudoEchoVolume)
        {
        pseudo_echo:
            env = chan->pseudoEchoVolume;
            if (env == 0)
                goto stop;
            flags |= SOUND_CHANNEL_SF_IEC;
        }
    }
    else if ((flags & SOUND_CHANNEL_SF_ENV) == SOUND_CHANNEL_SF_ENV_DECAY)
    {
        env = (env * chan->decay) >> 8;
        if (env <= chan->sustain)
        {
            env = chan->sustain;
            if (env == 0)
                goto pseudo_echo;
            flags--;
        }
    }
    else if ((flags & SOUND_CHANNEL_SF_ENV) == SOUND_CHANNEL_SF_ENV_ATTACK)
    {
    attack:
        env += chan->attack;
        if (env >= 0xFF)
        {
            env = 0xFF;
            flags--;
        }
    }

    chan->statusFlags = flags;
    chan->envelopeVolume = env;
    volume = ((soundInfo->masterVolume + 1) * env) >> 4;
    chan->envelopeVolumeRight = (chan->rightVolume * volume) >> 8;
    chan->envelopeVolumeLeft = (chan->leftVolume * volume) >> 8;
    return TRUE;

stop:
    chan->statusFlags = 0;
    return FALSE;
}

static inline void MixSample(s8 *buffer, const struct SoundChannel *chan, s32 sample)
{
    buffer[0] += (sample * chan->envelopeVolumeRight) >> 8;
    buffer[PCM_DMA_BUF_SIZE] += (sample * chan->envelopeVolumeLeft) >> 8;
}

// Finds how far past the loop start playback lands after running out of
// samples. Updates *count for the new pass through the loop.
static s32 WrapLoop(s32 *count, s32 loopLength)
{
    s32 overrun = -*count;

    while ((*count += loopLength) <= 0)
        overrun -= loopLength;
    return overrun;
}

// SoundMainRAM_Unk2: returns one sample of a delta-compressed wave.
static s32 DecodeSample(struct SoundChannel *chan, u32 index)
{
    u32 *cachedBlock = (u32 *)&chan->xpi;
    u32 block = index >> 6;

    if (*cachedBlock != block)
    {
        const u8 *src = (const u8 *)chan->wav->data + block * 0x21;
        s8 value = *src++;
        int i;

        *cachedBlock = block;
        sDecodingBuffer[0] = value;
        for (i = 1; i < 0x40; i++)
        {
            // Byte 0's high nibble is unused, so odd samples are low nibbles.
            if (i & 1)
                value += gDeltaEncodingTable[*src++ & 0xF];
            else
                value += gDeltaEncodingTable[*src >> 4];
            sDecodingBuffer[i] = value;
        }
    }
    return sDecodingBuffer[index & 0x3F];
}

// SoundMainRAM_Unk1: compressed and/or reversed waves (Pokemon cries).
static void MixSpecialChannel(struct SoundInfo *soundInfo, struct SoundChannel *chan, s8 *buffer, s32 samples, s32 loopLength)
{
    struct WaveData *wav = chan->wav;
    bool32 reversed = (chan->type & TONEDATA_TYPE_REV) != 0;
    bool32 compressed = wav->type != 0;
    s32 count = chan->count;
    u32 fraction = chan->fw;
    u32 step = (chan->type & TONEDATA_TYPE_FIX) ? 1 << FRACTION_BITS : soundInfo->divFreq * chan->frequency;
    s32 direction = reversed ? -1 : 1;
    u32 pos; // sample index if compressed, otherwise an address
    s32 cur, next;

    if (!(chan->statusFlags & SOUND_CHANNEL_SF_SPECIAL))
    {
        chan->statusFlags |= SOUND_CHANNEL_SF_SPECIAL;
        if (reversed)
            chan->currentPointer = wav->data + wav->size - (chan->currentPointer - wav->data);
        if (compressed)
            chan->currentPointer = (s8 *)(chan->currentPointer - wav->data);
    }

    if (!compressed && !reversed)
        return; // the driver plays nothing for this combination

    pos = (u32)chan->currentPointer;
    if (reversed)
        pos--;
    *(u32 *)&chan->xpi = 0xFF000000;

#define READ(p) (compressed ? DecodeSample(chan, p) : *(s8 *)(p))

    cur = READ(pos);
    next = READ(pos + direction);
    while (samples-- > 0)
    {
        u32 advance;

        MixSample(buffer++, chan, cur + ((s32)(fraction * (next - cur)) >> FRACTION_BITS));
        fraction += step;
        advance = fraction >> FRACTION_BITS;
        if (advance == 0)
            continue;

        fraction &= FRACTION_MASK;
        count -= advance;
        if (count > 0)
        {
            pos += direction * advance;
        }
        else if (loopLength != 0 && !reversed)
        {
            pos = wav->loopStart + WrapLoop(&count, loopLength);
        }
        else
        {
            chan->statusFlags = 0;
            count = 0;
            break;
        }
        cur = READ(pos);
        next = READ(pos + direction);
    }
#undef READ

    if (reversed)
        pos++;
    chan->currentPointer = (s8 *)pos;
    chan->count = count;
    chan->fw = fraction;
}

static void MixChannel(struct SoundInfo *soundInfo, struct SoundChannel *chan, s8 *buffer, s32 samples)
{
    struct WaveData *wav = chan->wav;
    s8 *loopStart = NULL;
    s32 loopLength = 0;
    s32 count = chan->count;
    s8 *src = chan->currentPointer;

    if (chan->statusFlags & SOUND_CHANNEL_SF_LOOP)
    {
        loopStart = wav->data + wav->loopStart;
        loopLength = wav->size - wav->loopStart;
    }

    if (chan->type & (TONEDATA_TYPE_CMP | TONEDATA_TYPE_REV))
    {
        MixSpecialChannel(soundInfo, chan, buffer, samples, loopLength);
        return;
    }

    if (chan->type & TONEDATA_TYPE_FIX)
    {
        // Plays at the mixing rate, without resampling.
        while (samples-- > 0)
        {
            MixSample(buffer++, chan, *src++);
            if (--count == 0)
            {
                if (loopLength == 0)
                {
                    chan->statusFlags = 0;
                    break;
                }
                count = loopLength;
                src = loopStart;
            }
        }
    }
    else
    {
        u32 step = soundInfo->divFreq * chan->frequency;
        u32 fraction = chan->fw;

        while (samples-- > 0)
        {
            u32 advance;

            MixSample(buffer++, chan, src[0] + ((s32)(fraction * (src[1] - src[0])) >> FRACTION_BITS));
            fraction += step;
            advance = fraction >> FRACTION_BITS;
            if (advance == 0)
                continue;

            fraction &= FRACTION_MASK;
            count -= advance;
            if (count > 0)
            {
                src += advance;
            }
            else if (loopLength != 0)
            {
                src = loopStart + WrapLoop(&count, loopLength);
            }
            else
            {
                chan->statusFlags = 0;
                count = 0;
                break;
            }
        }
        chan->fw = fraction;
    }

    chan->count = count;
    chan->currentPointer = src;
}

void SoundMain(void)
{
    struct SoundInfo *soundInfo = SOUND_INFO_PTR;
    s8 *const starts[NUM_BUSES] = {soundInfo->pcmBuffer, sSoundBuffer};
    s8 *buffers[NUM_BUSES];
    s32 samples, offset;
    int i, bus;

    if (soundInfo->ident != ID_NUMBER)
        return;
    soundInfo->ident++;

    if (soundInfo->MPlayMainHead != NULL)
        soundInfo->MPlayMainHead(soundInfo->musicPlayerHead);
    soundInfo->CgbSound();

    samples = soundInfo->pcmSamplesPerVBlank;
    offset = 0;
    if (soundInfo->pcmDmaCounter > 1)
        offset = samples * (soundInfo->pcmDmaPeriod - (soundInfo->pcmDmaCounter - 1));

    for (bus = 0; bus < NUM_BUSES; bus++)
    {
        s8 *buffer = buffers[bus] = starts[bus] + offset;

        if (soundInfo->reverb != 0)
        {
            ApplyReverb(soundInfo, starts[bus], buffer, samples);
        }
        else
        {
            memset(buffer, 0, samples);
            memset(buffer + PCM_DMA_BUF_SIZE, 0, samples);
        }
    }

    for (i = 0; i < soundInfo->maxChans; i++)
        if (UpdateEnvelope(soundInfo, &soundInfo->chans[i]))
            MixChannel(soundInfo, &soundInfo->chans[i], buffers[sChannelBus[i]], samples);

    // On hardware DMA would play this block from the ring buffer. The ring is
    // still needed here because reverb reads earlier blocks from it.
    for (bus = 0; bus < NUM_BUSES; bus++)
        PcAudioPushPcm(bus, buffers[bus] + PCM_DMA_BUF_SIZE, buffers[bus], samples);

    soundInfo->ident = ID_NUMBER;
}

void m4aSoundVSync(void)
{
    struct SoundInfo *soundInfo = SOUND_INFO_PTR;

    if (soundInfo->ident - ID_NUMBER > 1)
        return;
    if ((s8)--soundInfo->pcmDmaCounter <= 0)
        soundInfo->pcmDmaCounter = soundInfo->pcmDmaPeriod;
}

// SoundMainBTM: installed in the jump table as Clear64byte.
void SoundMainBTM(void *dest)
{
    memset(dest, 0, 64);
}

// Song player

void RealClearChain(void *x)
{
    struct SoundChannel *chan = x;
    struct MusicPlayerTrack *track = chan->track;
    struct SoundChannel *next, *prev;

    if (track == NULL)
        return;

    next = chan->nextChannelPointer;
    prev = chan->prevChannelPointer;
    if (prev != NULL)
        prev->nextChannelPointer = next;
    else
        track->chan = next;
    if (next != NULL)
        next->prevChannelPointer = prev;
    chan->track = NULL;
}

void MPlayJumpTableCopy(MPlayFunc *mplayJumpTable)
{
    int i;

    for (i = 0; i < 36; i++)
        mplayJumpTable[i] = gMPlayJumpTableTemplate[i];
}

static void ClearModM_(struct MusicPlayerTrack *track)
{
    track->modM = 0;
    track->lfoSpeedC = 0;
    track->flags |= (track->modT == 0) ? MPT_FLG_PITCHG : MPT_FLG_VOLCHG;
}

void ply_fine(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    struct SoundChannel *chan;

    for (chan = track->chan; chan != NULL; chan = chan->nextChannelPointer)
    {
        if (chan->statusFlags & SOUND_CHANNEL_SF_ON)
            chan->statusFlags |= SOUND_CHANNEL_SF_STOP;
        RealClearChain(chan);
    }
    track->flags = 0;
}

void ply_goto(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    const u8 *p = track->cmdPtr;

    track->cmdPtr = (u8 *)(p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24));
}

void ply_patt(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    if (track->patternLevel >= 3)
    {
        ply_fine(mplayInfo, track);
        return;
    }
    track->patternStack[track->patternLevel++] = track->cmdPtr + 4;
    ply_goto(mplayInfo, track);
}

void ply_pend(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    if (track->patternLevel != 0)
        track->cmdPtr = track->patternStack[--track->patternLevel];
}

void ply_rept(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    u8 count = *track->cmdPtr++;

    if (count == 0)
    {
        ply_goto(mplayInfo, track); // repeat forever
    }
    else if (++track->repN < count)
    {
        ply_goto(mplayInfo, track);
    }
    else
    {
        track->repN = 0;
        track->cmdPtr += 4;
    }
}

void ply_prio(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->priority = *track->cmdPtr++;
}

void ply_tempo(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    mplayInfo->tempoD = *track->cmdPtr++ * 2;
    mplayInfo->tempoI = (mplayInfo->tempoD * mplayInfo->tempoU) >> 8;
}

void ply_keysh(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->keyShift = *track->cmdPtr++;
    track->flags |= MPT_FLG_PITCHG;
}

void ply_voice(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->tone = mplayInfo->tone[*track->cmdPtr++];
}

void ply_vol(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->vol = *track->cmdPtr++;
    track->flags |= MPT_FLG_VOLCHG;
}

void ply_pan(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->pan = *track->cmdPtr++ - C_V;
    track->flags |= MPT_FLG_VOLCHG;
}

void ply_bend(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->bend = *track->cmdPtr++ - C_V;
    track->flags |= MPT_FLG_PITCHG;
}

void ply_bendr(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->bendRange = *track->cmdPtr++;
    track->flags |= MPT_FLG_PITCHG;
}

void ply_lfodl(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->lfoDelay = *track->cmdPtr++;
}

void ply_modt(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    u8 modT = *track->cmdPtr++;

    if (track->modT != modT)
    {
        track->modT = modT;
        track->flags |= MPT_FLG_VOLCHG | MPT_FLG_PITCHG;
    }
}

void ply_tune(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->tune = *track->cmdPtr++ - C_V;
    track->flags |= MPT_FLG_PITCHG;
}

void ply_port(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    u8 reg = *track->cmdPtr++;

    IO8(REG_OFFSET_SOUND1CNT_L + reg) = *track->cmdPtr++;
}

void ply_lfos(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->lfoSpeed = *track->cmdPtr++;
    if (track->lfoSpeed == 0)
        ClearModM_(track);
}

void ply_mod(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    track->mod = *track->cmdPtr++;
    if (track->mod == 0)
        ClearModM_(track);
}

void ply_endtie(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    struct SoundChannel *chan;

    if (*track->cmdPtr < 0x80)
        track->key = *track->cmdPtr++;

    for (chan = track->chan; chan != NULL; chan = chan->nextChannelPointer)
    {
        if ((chan->statusFlags & (SOUND_CHANNEL_SF_START | SOUND_CHANNEL_SF_ENV))
         && !(chan->statusFlags & SOUND_CHANNEL_SF_STOP)
         && chan->midiKey == track->key)
        {
            chan->statusFlags |= SOUND_CHANNEL_SF_STOP;
            return;
        }
    }
}

void TrackStop(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    struct SoundChannel *chan;

    if (!(track->flags & MPT_FLG_EXIST))
        return;

    for (chan = track->chan; chan != NULL; chan = chan->nextChannelPointer)
    {
        if (chan->statusFlags != 0)
        {
            if (chan->type & TONEDATA_TYPE_CGB)
                SOUND_INFO_PTR->CgbOscOff(chan->type & TONEDATA_TYPE_CGB);
            chan->statusFlags = 0;
        }
        chan->track = NULL;
    }
    track->chan = NULL;
}

static void SetChannelVolume(struct SoundChannel *chan, struct MusicPlayerTrack *track)
{
    s32 pan = (s8)chan->rhythmPan;
    u32 right = ((128 + pan) * chan->velocity * track->volMR) >> 14;
    u32 left = ((127 - pan) * chan->velocity * track->volML) >> 14;

    chan->rightVolume = min(right, 0xFF);
    chan->leftVolume = min(left, 0xFF);
}

// Picks a PCM channel: a free one, else the least important one that this
// note may replace. Returns NULL if every channel matters more.
static struct SoundChannel *FindPcmChannel(struct SoundInfo *soundInfo, struct MusicPlayerTrack *track, u32 priority)
{
    struct SoundChannel *best = NULL;
    struct MusicPlayerTrack *bestTrack = track;
    bool32 foundStopping = FALSE;
    int i;

    for (i = 0; i < soundInfo->maxChans; i++)
    {
        struct SoundChannel *chan = &soundInfo->chans[i];

        if (!(chan->statusFlags & SOUND_CHANNEL_SF_ON))
            return chan;

        if (chan->statusFlags & SOUND_CHANNEL_SF_STOP)
        {
            if (!foundStopping)
            {
                foundStopping = TRUE;
                priority = chan->priority;
                bestTrack = chan->track;
                best = chan;
                continue;
            }
        }
        else if (foundStopping)
        {
            continue;
        }

        if (chan->priority < priority || (chan->priority == priority && chan->track >= bestTrack))
        {
            priority = chan->priority;
            bestTrack = chan->track;
            best = chan;
        }
    }
    return best;
}

void ply_note(u32 note_cmd, struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    struct SoundInfo *soundInfo = SOUND_INFO_PTR;
    struct ToneData *tone = &track->tone;
    struct SoundChannel *chan;
    u32 key = track->key;
    u32 priority;
    u32 cgbType;
    s32 rhythmPan = 0;
    s32 pitch;
    int bus = (mplayInfo == &gMPlayInfo_BGM) ? BUS_MUSIC : BUS_SOUND;

    track->gateTime = gClockTable[note_cmd];
    if (*track->cmdPtr < 0x80)
    {
        track->key = *track->cmdPtr++;
        if (*track->cmdPtr < 0x80)
        {
            track->velocity = *track->cmdPtr++;
            if (*track->cmdPtr < 0x80)
                track->gateTime += *track->cmdPtr++;
        }
    }
    key = track->key;

    if (tone->type & (TONEDATA_TYPE_RHY | TONEDATA_TYPE_SPL))
    {
        u8 type = tone->type;
        u32 index = key;

        // A key split's table pointer is stored where the envelope would be.
        if (type & TONEDATA_TYPE_SPL)
            index = (*(u8 **)&tone->attack)[key];
        tone = (struct ToneData *)tone->wav + index;
        if (tone->type & (TONEDATA_TYPE_RHY | TONEDATA_TYPE_SPL))
            return;
        if (type & TONEDATA_TYPE_RHY)
        {
            if (tone->pan_sweep & 0x80)
                rhythmPan = (tone->pan_sweep - TONEDATA_P_S_PAN) * 2;
            key = tone->key;
        }
    }

    priority = min(mplayInfo->priority + track->priority, 0xFF);
    cgbType = tone->type & TONEDATA_TYPE_CGB;
    if (cgbType != 0)
    {
        if (soundInfo->cgbChans == NULL)
            return;
        chan = (struct SoundChannel *)&soundInfo->cgbChans[cgbType - 1];
        if ((chan->statusFlags & SOUND_CHANNEL_SF_ON)
         && !(chan->statusFlags & SOUND_CHANNEL_SF_STOP)
         && (chan->priority > priority || (chan->priority == priority && chan->track < track)))
            return;
        PcAudioSetToneBus(cgbType - 1, bus);
    }
    else
    {
        chan = FindPcmChannel(soundInfo, track, priority);
        if (chan == NULL)
            return;
        sChannelBus[chan - soundInfo->chans] = bus;
    }

    ClearChain(chan);
    chan->prevChannelPointer = NULL;
    chan->nextChannelPointer = track->chan;
    if (track->chan != NULL)
        track->chan->prevChannelPointer = chan;
    track->chan = chan;
    chan->track = track;

    track->lfoDelayC = track->lfoDelay;
    if (track->lfoDelay != 0)
        ClearModM_(track);
    TrkVolPitSet(mplayInfo, track);

    chan->gateTime = track->gateTime;
    chan->midiKey = track->key;
    chan->velocity = track->velocity;
    chan->priority = priority;
    chan->key = key;
    chan->rhythmPan = rhythmPan;
    chan->type = tone->type;
    chan->wav = tone->wav;
    chan->attack = tone->attack;
    chan->decay = tone->decay;
    chan->sustain = tone->sustain;
    chan->release = tone->release;
    chan->pseudoEchoVolume = track->pseudoEchoVolume;
    chan->pseudoEchoLength = track->pseudoEchoLength;
    SetChannelVolume(chan, track);

    pitch = max(chan->key + (s8)track->keyM, 0);
    if (cgbType != 0)
    {
        struct CgbChannel *cgbChan = (struct CgbChannel *)chan;

        cgbChan->length = tone->length;
        if ((tone->pan_sweep & 0x80) || !(tone->pan_sweep & 0x70))
            cgbChan->sweep = 8;
        else
            cgbChan->sweep = tone->pan_sweep;
        chan->frequency = soundInfo->MidiKeyToCgbFreq(cgbType, pitch, track->pitM);
    }
    else
    {
        chan->count = track->unk_3C;
        chan->frequency = MidiKeyToFreq(chan->wav, pitch, track->pitM);
    }

    chan->statusFlags = SOUND_CHANNEL_SF_START;
    track->flags &= 0xF0;
}

// Runs one track for one tick.
static void RunTrack(struct SoundInfo *soundInfo, struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    struct SoundChannel *chan;

    for (chan = track->chan; chan != NULL; chan = chan->nextChannelPointer)
    {
        if (!(chan->statusFlags & SOUND_CHANNEL_SF_ON))
            ClearChain(chan);
        else if (chan->gateTime != 0 && --chan->gateTime == 0)
            chan->statusFlags |= SOUND_CHANNEL_SF_STOP;
    }

    if (track->flags & MPT_FLG_START)
    {
        Clear64byte(track);
        track->flags = MPT_FLG_EXIST;
        track->bendRange = 2;
        track->volX = 64;
        track->lfoSpeed = 22;
        track->tone.type = 1;
    }

    while (track->wait == 0)
    {
        u32 cmd = *track->cmdPtr;

        if (cmd < 0x80)
        {
            cmd = track->runningStatus;
        }
        else
        {
            track->cmdPtr++;
            if (cmd >= 0xBD)
                track->runningStatus = cmd;
        }

        if (cmd >= 0xCF)
        {
            soundInfo->plynote(cmd - 0xCF, mplayInfo, track);
        }
        else if (cmd > 0xB0)
        {
            mplayInfo->cmd = cmd - 0xB1;
            soundInfo->MPlayJumpTable[cmd - 0xB1](mplayInfo, track);
            if (track->flags == 0)
                return;
        }
        else
        {
            track->wait = gClockTable[cmd - 0x80];
        }
    }
    track->wait--;

    if (track->lfoSpeed != 0 && track->mod != 0)
    {
        if (track->lfoDelayC != 0)
        {
            track->lfoDelayC--;
        }
        else
        {
            s32 phase = track->lfoSpeedC + track->lfoSpeed;
            s32 wave;

            // Triangle wave
            track->lfoSpeedC = phase;
            if ((s8)(phase - 0x40) < 0)
                wave = (s8)phase;
            else
                wave = 0x80 - phase;
            wave = (track->mod * wave) >> 6;

            if ((s8)wave != track->modM)
            {
                track->modM = wave;
                track->flags |= (track->modT == 0) ? MPT_FLG_PITCHG : MPT_FLG_VOLCHG;
            }
        }
    }
}

static void ApplyTrackChanges(struct SoundInfo *soundInfo, struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *track)
{
    struct SoundChannel *chan;

    if (!(track->flags & MPT_FLG_EXIST) || !(track->flags & (MPT_FLG_VOLCHG | MPT_FLG_PITCHG)))
        return;

    TrkVolPitSet(mplayInfo, track);
    for (chan = track->chan; chan != NULL; chan = chan->nextChannelPointer)
    {
        struct CgbChannel *cgbChan = (struct CgbChannel *)chan;
        u32 cgbType = chan->type & TONEDATA_TYPE_CGB;

        if (!(chan->statusFlags & SOUND_CHANNEL_SF_ON))
        {
            ClearChain(chan);
            continue;
        }
        if (track->flags & MPT_FLG_VOLCHG)
        {
            SetChannelVolume(chan, track);
            if (cgbType != 0)
                cgbChan->modify |= CGB_CHANNEL_MO_VOL;
        }
        if (track->flags & MPT_FLG_PITCHG)
        {
            s32 pitch = max(chan->key + (s8)track->keyM, 0);

            if (cgbType != 0)
            {
                chan->frequency = soundInfo->MidiKeyToCgbFreq(cgbType, pitch, track->pitM);
                cgbChan->modify |= CGB_CHANNEL_MO_PIT;
            }
            else
            {
                chan->frequency = MidiKeyToFreq(chan->wav, pitch, track->pitM);
            }
        }
    }
    track->flags &= 0xF0;
}

void MPlayMain(struct MusicPlayerInfo *mplayInfo)
{
    struct SoundInfo *soundInfo = SOUND_INFO_PTR;
    u32 tempo;
    int i;

    if (mplayInfo->ident != ID_NUMBER)
        return;
    mplayInfo->ident++;

    if (mplayInfo->MPlayMainNext != NULL)
        mplayInfo->MPlayMainNext(mplayInfo->musicPlayerNext);

    if (mplayInfo->status & MUSICPLAYER_STATUS_PAUSE)
        goto done;
    FadeOutBody(mplayInfo);
    if (mplayInfo->status & MUSICPLAYER_STATUS_PAUSE)
        goto done;

    // Songs tick whenever the tempo counter passes 150, so 75 BPM is one tick
    // per frame.
    tempo = mplayInfo->tempoC + mplayInfo->tempoI;
    mplayInfo->tempoC = tempo;
    while (tempo >= 150)
    {
        u32 activeTracks = 0;

        for (i = 0; i < mplayInfo->trackCount; i++)
        {
            if (mplayInfo->tracks[i].flags & MPT_FLG_EXIST)
            {
                activeTracks |= 1 << i;
                RunTrack(soundInfo, mplayInfo, &mplayInfo->tracks[i]);
            }
        }

        mplayInfo->clock++;
        if (activeTracks == 0)
        {
            mplayInfo->status = MUSICPLAYER_STATUS_PAUSE;
            goto done;
        }
        mplayInfo->status = activeTracks;
        tempo = mplayInfo->tempoC - 150;
        mplayInfo->tempoC = tempo;
    }

    for (i = 0; i < mplayInfo->trackCount; i++)
        ApplyTrackChanges(soundInfo, mplayInfo, &mplayInfo->tracks[i]);

done:
    mplayInfo->ident = ID_NUMBER;
}
