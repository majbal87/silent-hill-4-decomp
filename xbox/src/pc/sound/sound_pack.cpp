/* pc/sound/sound_pack.cpp: the sound effects. sound.xwb, a wave bank, holds them all behind a table; it is read whole into memory. A stage's own
   seq?.xwb holds the parts of music made of several loops.

   XBOX: this file is the Xbox's own; only the class and most of the names are the PC's. What sounds has one of 106 voices, each a DirectSound
   buffer that plays its sound straight out of the bank's memory: 0 to 49 for sounds without a place, 50 to 99 for sounds at a place, 100 to 105
   for the stage's music. Nothing has to be filled while a voice plays (the PC's `update` is gone); `state` asks DirectSound how a voice stands.
   SoundEngine decides what is played, and how loud. Volumes are hundredths of a decibel here, 0 the loudest; places are in meters. */
#include <math.h>
#include <string.h>
#include "pc_sound.h"
extern "C" {
#include "sys_sound.h"
}

/* The first 0x50 bytes of a bank; the table of its sounds (PackSound) follows, then the sounds. */
#define BANK_MARK 0x444e4257            /* "WBND" */
struct BankHead {
    u32 mark;                           /* 00 */
    u32 version;                        /* 04  1 */
    u32 unknown_08;                     /* 08  not read */
    u32 n_sounds;                       /* 0c */
    char name[0x40];                    /* 10  not read; public readers of the format find the bank's name here */
};

/* the stages' music, by SoundEngine::seq_pack; there is no number 3 */
static char seq_file[7][10] = { "seq0.xwb", "seq1.xwb", "seq2.xwb", "", "seq4.xwb", "seq5.xwb", "seq6.xwb" };

/* Returns the first free voice for a sound without a place; -1 if 50 voices are taken, of whichever kind. */
// XBOX 0x00016230 PC 0x004089e0
int SoundPack::findFreeVoice()
{
    int i;

    if (n_used >= PACK_PLAIN_VOICES) return -1;
    for (i = 0; i < PACK_PLAIN_VOICES; i++) {
        if (!voices[i].used) break;
    }
    return i;
}

/* XBOX only; the name is ours. The same for a sound at a place: voices 50 to 99. */
// XBOX 0x00016290
int SoundPack::findFreeVoice3D()
{
    int i;

    if (n_used >= PACK_PLAIN_VOICES) return -1;
    for (i = PACK_PLAIN_VOICES; i < PACK_VOICES; i++) {
        if (!voices[i].used) break;
    }
    return i;
}

/* XBOX only; the name is ours. Makes DirectSound's description of a sound's format out of the bank's one number: packed sound (Xbox ADPCM) has
   blocks of 36 bytes a channel that hold 64 samples; plain sound has 8 or 16 bits a sample. */
// XBOX 0x00016320
void SoundPack::getFormat(PackSound *sound, PackFormat *format)
{
    memset(format, 0, sizeof(*format));
    format->wfx.nChannels = (WORD)(sound->format >> 1 & 7);
    format->wfx.nSamplesPerSec = sound->format >> 4 & 0x7ffffff;
    if (sound->format & 1) {
        format->wfx.wFormatTag = WAVE_FORMAT_XBOX_ADPCM;
        format->wfx.nBlockAlign = format->wfx.nChannels * 36;
        format->samples_per_block = 64;
        format->wfx.cbSize = 2;
        format->wfx.wBitsPerSample = 4;
        format->wfx.nAvgBytesPerSec = (format->wfx.nSamplesPerSec >> 6) * format->wfx.nBlockAlign;
    } else {
        format->wfx.wFormatTag = WAVE_FORMAT_PCM;
        format->wfx.wBitsPerSample = (sound->format & 0x80000000) ? 16 : 8;
        format->wfx.nBlockAlign = format->wfx.nChannels * format->wfx.wBitsPerSample / 8;
        format->wfx.nAvgBytesPerSec = format->wfx.nBlockAlign * format->wfx.nSamplesPerSec;
    }
}

/* XBOX only; the name is ours. Makes the voices 0 to n - 1, for sounds without a place, and, unless the output is mono, the 50 behind them for
   sounds at a place. Each gets the whole bank as its sound; what it plays of it is set when it starts. The first ones go to the front
   speakers, or to all six if the output is OUTPUT_SURROUND. Returns E_OUTOFMEMORY if DirectSound does not make one. */
// XBOX 0x000163d0
HRESULT SoundPack::makeVoices(u32 n, void *data, u32 bytes, int output)
{
    DsMixBins bins;
    DsMixBinVolume front[2];
    DsMixBinVolume six[6];
    u32 i;
    WAVEFORMATEX format = { WAVE_FORMAT_PCM };

    format.nChannels = 1;
    format.nSamplesPerSec = 44100;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 2;
    format.nAvgBytesPerSec = 88200;
    DsBufferDesc desc = { 0 };
    desc.format = &format;
    desc.bytes = 0;
    this->output = output;
    six[0].bin = DSMIXBIN_FRONT_LEFT;
    six[0].volume = 0;
    six[1].bin = DSMIXBIN_FRONT_RIGHT;
    six[1].volume = 0;
    six[2].bin = DSMIXBIN_FRONT_CENTER;
    six[2].volume = 0;
    six[3].bin = DSMIXBIN_LOW_FREQUENCY;
    six[3].volume = 0;
    six[4].bin = DSMIXBIN_BACK_LEFT;
    six[4].volume = 0;
    six[5].bin = DSMIXBIN_BACK_RIGHT;
    six[5].volume = 0;
    if (output == OUTPUT_STEREO) {
        front[0].bin = DSMIXBIN_FRONT_LEFT;
        front[0].volume = 0;
        front[1].bin = DSMIXBIN_FRONT_RIGHT;
        front[1].volume = 0;
        bins.count = 2;
        bins.pairs = front;
        desc.bins = &bins;
    } else if (output == OUTPUT_SURROUND) {
        bins.count = 6;
        bins.pairs = six;
        desc.bins = &bins;
    }
    for (i = 0; i < n; i++) {
        if (FAILED(DirectSoundCreateBuffer(&desc, &voices[i].buffer))) return E_OUTOFMEMORY;
        voices[i].buffer->SetBufferData(data, bytes);
        voices[i].used = 0;
    }
    if (output != OUTPUT_MONO) {
        memset(&desc, 0, sizeof(desc));
        desc.bytes = 0;
        desc.format = &format;
        desc.flags = DSBCAPS_CTRL3D | BUFFER_FLAG_40000;
        for (i = n; i < n + PACK_PLAIN_VOICES; i++) {
            if (FAILED(DirectSoundCreateBuffer(&desc, &voices[i].buffer))) return E_OUTOFMEMORY;
            voices[i].buffer->SetBufferData(data, bytes);
            voices[i].used = 0;
        }
    }
    n_used = 0;
    return S_OK;
}

/* Reads the bank: its head, the table of its sounds, and the sounds themselves into memory the sound chip can read; then makes the voices.
   Returns E_FAIL if the file cannot be opened or read, E_UNEXPECTED if it is not a bank of version 1 with n_sounds sounds or the rest cannot
   be read, E_OUTOFMEMORY if there is no memory or no voice. */
// XBOX 0x000165c0 PC 0x00408ac0
HRESULT SoundPack::load(char *name, int output)
{
    BankHead head;
    DWORD done;
    HANDLE file;
    DWORD start, size;

    file = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return E_FAIL;
    if (!ReadFile(file, &head, sizeof(head), &done, NULL)) {
        CloseHandle(file);
        return E_FAIL;
    }
    if (head.mark != BANK_MARK || head.version != 1 || head.n_sounds != n_sounds) {
        CloseHandle(file);
        return E_UNEXPECTED;
    }
    if (!ReadFile(file, sounds, n_sounds * sizeof(PackSound), &done, NULL)) {
        CloseHandle(file);
        return E_UNEXPECTED;
    }
    start = SetFilePointer(file, 0, NULL, FILE_CURRENT);
    size = SetFilePointer(file, 0, NULL, FILE_END) - start;
    SetFilePointer(file, start, NULL, FILE_BEGIN);
    data = (u8 *)XPhysicalAlloc(size, XPHYS_ANY_ADDRESS, 0, PAGE_READWRITE);
    if (!data) {
        CloseHandle(file);
        return E_OUTOFMEMORY;
    }
    if (!ReadFile(file, data, size, &done, NULL)) {
        CloseHandle(file);
        return E_UNEXPECTED;
    }
    if (FAILED(makeVoices(PACK_PLAIN_VOICES, data, size, output))) {
        CloseHandle(file);
        return E_OUTOFMEMORY;
    }
    CloseHandle(file);
    return S_OK;
}

/* Once, when the game starts (SoundEngine::start). Returns E_FAIL if the bank cannot be loaded. */
// XBOX 0x00016720 PC 0x00408c40
HRESULT SoundPack::init(char *name, int n_sounds, int output, float seconds_per_tick)
{
    this->n_sounds = n_sounds;
    this->seconds_per_tick = seconds_per_tick;
    if (FAILED(load(name, output))) return E_FAIL;
    return S_OK;
}

// XBOX 0x00016760 PC 0x00408ca0
int SoundPack::pause(int voice)
{
    voices[voice].buffer->Pause(1);
    return 0;
}

// XBOX 0x00016780 PC 0x00408ce0
int SoundPack::resume(int voice)
{
    voices[voice].buffer->Pause(0);
    return 0;
}

// XBOX 0x000167a0 PC 0x00408d20
int SoundPack::stop(int voice)
{
    voices[voice].buffer->Stop();
    return 0;
}

/* XBOX only, in the place of the PC's `update`; the name is ours. Returns how the voice stands, VOICE_...; a voice that has played to its end is
   given free here. */
// XBOX 0x000167c0
int SoundPack::state(int voice)
{
    DWORD status;

    if (voices[voice].used) {
        voices[voice].buffer->GetStatus(&status);
        if (status & BUFFER_STATUS_PAUSED) return VOICE_PAUSED;
        if (status & DSBSTATUS_LOOPING) return VOICE_LOOPS;
        if (status & DSBSTATUS_PLAYING) return VOICE_PLAYS;
        n_used--;
        voices[voice].used = 0;
    }
    return VOICE_OVER;
}

/* The volume of a voice without a place, and where it sounds from: pan 0 left, PAN_MIDDLE, 127 right. What is done depends on the output:
   - mono: the volume alone.
   - stereo: the front left and right speakers. Off the middle, one side gets louder and the other quieter by the same share, 1/64 for each step
     of pan, no louder than full and no quieter than a thousandth.
   - six speakers, SPEAKERS_MUSIC (the stage's music, startSeq): front left and right at the volume, the centre a tenth of it, both rear speakers a
     fifth, the subwoofer silent.
   - six speakers, else: in the middle the centre alone; off the middle front left and right as in stereo; all others silent.
   The first time for a voice since it was started, the list of six speakers is handed to DirectSound (set_bins). Always returns 0.
   level[0] and level[1] are left and right; with SPEAKERS_MUSIC, level[1] is the centre and level[2] the rear. */
// XBOX 0x00016830 PC 0x00409040
int SoundPack::setVolume(int voice, int volume, int pan, int speakers)
{
    DsMixBins bins;
    DsMixBinVolume front[2];
    float level[5];             /* shares of full volume, then hundredths of a decibel. MATCH: five, of which the code uses three: with
                                   level[3] the floats take other places on the stack (190 of 279 instructions the same, not 278) */
    DsMixBinVolume six[6];

    six[0].bin = DSMIXBIN_FRONT_LEFT;
    six[0].volume = 0;
    six[1].bin = DSMIXBIN_FRONT_RIGHT;
    six[1].volume = 0;
    six[2].bin = DSMIXBIN_FRONT_CENTER;
    six[2].volume = 0;
    six[3].bin = DSMIXBIN_LOW_FREQUENCY;
    six[3].volume = 0;
    six[4].bin = DSMIXBIN_BACK_LEFT;
    six[4].volume = 0;
    six[5].bin = DSMIXBIN_BACK_RIGHT;
    six[5].volume = 0;

    if (output == OUTPUT_MONO) {
        voices[voice].buffer->SetVolume(volume);
        return 0;
    }
    if (output == OUTPUT_STEREO) {
        if (pan == PAN_MIDDLE) {
            level[0] = level[1] = (float)volume;
        } else {
            float d;

            level[1] = powf(10.0f, volume * 0.0005f);
            d = abs(pan - PAN_MIDDLE) * level[1] * (1.0f / 64.0f);
            if (pan < PAN_MIDDLE) {
                level[0] = d + level[1];
                level[1] = level[1] - d;
                if (level[0] > 1.0f) level[0] = 1.0f;
                if (level[1] < 0.001f) level[1] = 0.001f;
            } else {
                level[0] = level[1] - d;
                level[1] = level[1] + d;
                if (level[1] > 1.0f) level[1] = 1.0f;
                if (level[0] < 0.001f) level[0] = 0.001f;
            }
            level[0] = log10f(level[0]) * 2000.0f;
            level[1] = log10f(level[1]) * 2000.0f;
        }
        bins.pairs = front;
        front[0].volume = (int)level[0];
        front[1].volume = (int)level[1];
        bins.count = 2;
        front[0].bin = DSMIXBIN_FRONT_LEFT;
        front[1].bin = DSMIXBIN_FRONT_RIGHT;
        voices[voice].buffer->SetMixBinVolumes(&bins);
        return 0;
    }

    if (speakers == SPEAKERS_MUSIC) {
        bins.pairs = six;
        bins.count = 6;
        if (voices[voice].set_bins) {
            voices[voice].buffer->SetMixBins(&bins);
            voices[voice].set_bins = 0;
        }
        float v = powf(10.0f, volume * 0.0005f);
        level[1] = v * 0.1f;
        level[2] = v * 0.2f;
        six[0].volume = volume;
        six[1].volume = volume;
        level[1] = log10f(level[1]) * 2000.0f;
        level[2] = log10f(level[2]) * 2000.0f;
        six[2].volume = (int)level[1];
        six[3].volume = SILENCE;
        six[5].volume = six[4].volume = (int)level[2];
        voices[voice].buffer->SetMixBinVolumes(&bins);
        return 0;
    } else {
        bins.pairs = six;
        bins.count = 6;
        if (voices[voice].set_bins) {
            voices[voice].buffer->SetMixBins(&bins);
            voices[voice].set_bins = 0;
        }
        if (pan == PAN_MIDDLE) {
            six[0].volume = SILENCE;
            six[1].volume = SILENCE;
            six[3].volume = SILENCE;
            six[4].volume = SILENCE;
            six[5].volume = SILENCE;
            six[2].volume = volume;
            voices[voice].buffer->SetMixBinVolumes(&bins);
            return 0;
        } else {
            float d;

            level[1] = powf(10.0f, volume * 0.0005f);
            d = abs(pan - PAN_MIDDLE) * level[1] * (1.0f / 64.0f);
            if (pan < PAN_MIDDLE) {
                level[0] = d + level[1];
                level[1] = level[1] - d;
                if (level[0] > 1.0f) level[0] = 1.0f;
                if (level[1] < 0.001f) level[1] = 0.001f;
            } else {
                level[0] = level[1] - d;
                level[1] = level[1] + d;
                if (level[1] > 1.0f) level[1] = 1.0f;
                if (level[0] < 0.001f) level[0] = 0.001f;
            }
            level[0] = log10f(level[0]) * 2000.0f;
            level[1] = log10f(level[1]) * 2000.0f;
            six[0].volume = (int)level[0];
            six[1].volume = (int)level[1];
            six[2].volume = SILENCE;
            six[3].volume = SILENCE;
            six[5].volume = six[4].volume = SILENCE;
        }
    }
    voices[voice].buffer->SetMixBinVolumes(&bins);
    return 0;
}

/* The place, and the speed since the last call, for the Doppler effect. DirectSound uses them from the next CommitDeferredSettings on
   (SoundEngine::setListener). */
// XBOX 0x00016c80 PC 0x004090e0
void SoundPack::setPosition(int voice, D3DXVECTOR3 pos)
{
    LARGE_INTEGER now;
    __int64 passed;

    voices[voice].buffer->SetPosition(pos.x, pos.y, pos.z, DS3D_DEFERRED);
    QueryPerformanceCounter(&now);
    passed = now.QuadPart - voices[voice].time.QuadPart;
    voices[voice].time = now;
    float ticks = (float)passed;    /* MATCH: a variable of its own: without it the division stands one load later */
    D3DXVECTOR3 speed = (pos - voices[voice].pos) / (ticks * seconds_per_tick);
    voices[voice].pos = pos;
    voices[voice].buffer->SetVelocity(speed.x, speed.y, speed.z, DS3D_DEFERRED);
}

/* one and a half times as loud, but not above 0 */
inline int volumeHigher(int volume)
{
    float v = powf(10.0f, volume * 0.0005f) * 1.5f;
    if (v > 1.0f) v = 1.0f;
    return (int)(log10f(v) * 2000.0f);
}

// XBOX 0x00016d90 PC 0x00409230
int SoundPack::setVolume3D(int voice, int volume)
{
    voices[voice].buffer->SetVolume(volumeHigher(volume));
    return 0;
}

// XBOX 0x00016e00 PC 0x004092a0
void SoundPack::setVolumePosition(int voice, int volume, D3DXVECTOR3 pos)
{
    setVolume3D(voice, volume);
    setPosition(voice, pos);
}

/* Reads the stage's music, seq<number>.xwb: a bank like sound.xwb, with up to six sounds. Its six voices play two channels and go to the front
   speakers, or to all six if the output is OUTPUT_SURROUND; their format is two channels, 16 bits, 11,025 samples a second until a part starts
   (startSeq). Returns false if anything fails. */
// XBOX 0x00016e40 PC 0x004092f0
bool SoundPack::loadSeq(int number)
{
    char name[100];
    BankHead head;
    DsMixBinVolume six[6];
    DsMixBinVolume front[2];
    DWORD done;
    DsMixBins bins;
    int i;
    HANDLE file;
    DWORD start, size;

    strcpy(name, sfFilePathSoundData());
    strcat(name, seq_file[number]);
    file = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return false;
    if (!ReadFile(file, &head, sizeof(head), &done, NULL) || head.mark != BANK_MARK || head.version != 1) {
        CloseHandle(file);
        return false;
    }
    if (!ReadFile(file, seq_sounds, head.n_sounds * sizeof(PackSound), &done, NULL)) {
        CloseHandle(file);
        return false;
    }
    start = SetFilePointer(file, 0, NULL, FILE_CURRENT);
    size = SetFilePointer(file, 0, NULL, FILE_END) - start;
    SetFilePointer(file, start, NULL, FILE_BEGIN);
    seq_data = (u8 *)XPhysicalAlloc(size, XPHYS_ANY_ADDRESS, 0, PAGE_READWRITE);
    if (!seq_data) {
        CloseHandle(file);
        return false;
    }
    if (!ReadFile(file, seq_data, size, &done, NULL)) {
        CloseHandle(file);
        return false;
    }

    WAVEFORMATEX format = { WAVE_FORMAT_PCM };
    format.nChannels = 2;
    format.nSamplesPerSec = 11025;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 4;
    format.nAvgBytesPerSec = 44100;
    DsBufferDesc desc = { 0 };
    desc.format = &format;
    desc.bytes = 0;
    six[0].bin = DSMIXBIN_FRONT_LEFT;
    six[0].volume = 0;
    six[1].bin = DSMIXBIN_FRONT_RIGHT;
    six[1].volume = 0;
    six[2].bin = DSMIXBIN_FRONT_CENTER;
    six[2].volume = 0;
    six[3].bin = DSMIXBIN_LOW_FREQUENCY;
    six[3].volume = 0;
    six[4].bin = DSMIXBIN_BACK_LEFT;
    six[4].volume = 0;
    six[5].bin = DSMIXBIN_BACK_RIGHT;
    six[5].volume = 0;
    if (output != OUTPUT_SURROUND) {
        front[0].bin = DSMIXBIN_FRONT_LEFT;
        front[0].volume = 0;
        front[1].bin = DSMIXBIN_FRONT_RIGHT;
        front[1].volume = 0;
        bins.count = 2;
        bins.pairs = front;
        desc.bins = &bins;
    } else {
        bins.count = 6;
        bins.pairs = six;
        desc.bins = &bins;
    }
    for (i = 0; i < PACK_SEQ_VOICES; i++) {
        if (FAILED(DirectSoundCreateBuffer(&desc, &voices[PACK_VOICES + i].buffer))) {
            CloseHandle(file);
            return false;
        }
        voices[PACK_VOICES + i].buffer->SetBufferData(seq_data, size);
        voices[PACK_VOICES + i].used = 0;
    }
    CloseHandle(file);
    return true;
}

/* Gives the stage's music back: its six voices and its memory. */
// XBOX 0x00017100 PC 0x00409450
void SoundPack::freeSeq()
{
    int i;

    for (i = PACK_VOICES; i < PACK_VOICES + PACK_SEQ_VOICES; i++) {
        if (voices[i].used) {
            voices[i].used = 0;
            n_used--;
        }
        if (voices[i].buffer) {
            voices[i].buffer->Release();
            voices[i].buffer = NULL;
        }
    }
    if (seq_data) XPhysicalFree(seq_data);
    seq_data = NULL;
}

// XBOX 0x00017150 PC 0x0040a4b0
SoundPack::SoundPack()
{
    data = NULL;
    seq_data = NULL;
    n_used = 0;
    for (int i = 0; i < PACK_VOICES + PACK_SEQ_VOICES; i++) {
        voices[i].buffer = NULL;
        voices[i].used = 0;
    }
}

/* XBOX only: when the program ends, through the engine's destructor (0x18f50). */
// XBOX 0x00017180
SoundPack::~SoundPack()
{
    freeSeq();
    for (int i = 0; i < PACK_VOICES; i++) {
        if (voices[i].buffer) voices[i].buffer->Release();
    }
    if (data) XPhysicalFree(data);
}

/* Everything back: before a reset (SoundEngine::end). */
// XBOX 0x000171c0 PC 0x00409480
void SoundPack::release()
{
    int i;

    freeSeq();
    for (i = 0; i < PACK_VOICES; i++) {
        voices[i].used = 0;
        if (voices[i].buffer) {
            voices[i].buffer->Release();
            voices[i].buffer = NULL;
        }
    }
    n_used = 0;
    if (data) XPhysicalFree(data);
    data = NULL;
}

/* A sound without a place. loop: go back to the sound's loop point at its end. rate: samples per second, whatever the bank says; so one sound can
   serve for several effects of different pitch. speakers: handed on to setVolume. synch: do not begin until the engine tells DirectSound to let
   all such voices go at once (SoundEngine::startWaiting).
   Returns E_PENDING if no voice is free, E_FAIL if DirectSound does not play it, else S_OK and the voice's number in *voice. */
// XBOX 0x00017210 PC 0x00409530
HRESULT SoundPack::start(int sound, int loop, int volume, int pan, int rate, int *voice, int speakers, bool synch)
{
    PackFormat format;
    int v = findFreeVoice();

    if (v == -1) return E_PENDING;
    getFormat(&sounds[sound], &format);
    format.wfx.nSamplesPerSec = rate;
    voices[v].buffer->SetFormat(&format.wfx);
    voices[v].buffer->SetPlayRegion(sounds[sound].start, sounds[sound].size);
    voices[v].buffer->SetLoopRegion(sounds[sound].loop_start, sounds[sound].loop_size);
    voices[v].set_bins = 1;
    setVolume(v, volume, pan, speakers);
    if (synch) {
        if (FAILED(voices[v].buffer->PlayEx(0, (loop ? DSBPLAY_LOOPING : 0) | PLAY_FROM_START | PLAY_WAITS_FOR_SYNCH))) return E_FAIL;
    } else {
        if (FAILED(voices[v].buffer->PlayEx(0, (loop ? DSBPLAY_LOOPING : 0) | PLAY_FROM_START))) return E_FAIL;
    }
    voices[v].used = 1;
    n_used++;
    *voice = v;
    return S_OK;
}

/* A sound at a place, in meters. distances: how it gets fainter (SoundEngine::setDistances). The voice is sent to the four inputs of the 3D
   sound, the centre, the echo and the subwoofer. The other parameters and what is returned: as for start. */
// XBOX 0x00017330 PC 0x00409a30
HRESULT SoundPack::start3D(int sound, int loop, int volume, D3DXVECTOR3 pos, int rate, int *voice, SoundDistances distances, bool synch)
{
    PackFormat format;
    DsMixBins bins;
    DsMixBinVolume seven[7];
    int v = findFreeVoice3D();

    if (v == -1) return E_PENDING;
    getFormat(&sounds[sound], &format);
    format.wfx.nSamplesPerSec = rate;
    voices[v].buffer->SetFormat(&format.wfx);
    voices[v].buffer->SetPlayRegion(sounds[sound].start, sounds[sound].size);
    voices[v].buffer->SetLoopRegion(sounds[sound].loop_start, sounds[sound].loop_size);
    seven[0].bin = MIXBIN_3D_FRONT_LEFT;
    seven[0].volume = 0;
    seven[1].bin = MIXBIN_3D_BACK_LEFT;
    seven[1].volume = 0;
    seven[2].bin = MIXBIN_3D_FRONT_RIGHT;
    seven[2].volume = 0;
    seven[3].bin = MIXBIN_3D_BACK_RIGHT;
    seven[3].volume = 0;
    seven[4].bin = DSMIXBIN_FRONT_CENTER;
    seven[4].volume = 0;
    seven[5].bin = DSMIXBIN_I3DL2;
    seven[5].volume = 0;
    seven[6].bin = DSMIXBIN_LOW_FREQUENCY;
    seven[6].volume = 0;
    bins.count = 7;
    bins.pairs = seven;
    voices[v].buffer->SetMixBins(&bins);
    voices[v].buffer->SetMinDistance(distances.min, DS3D_DEFERRED);
    voices[v].buffer->SetMaxDistance(distances.max, DS3D_DEFERRED);
    voices[v].buffer->SetRolloffFactor(distances.rolloff, DS3D_DEFERRED);
    voices[v].buffer->SetDopplerFactor(distances.doppler, DS3D_DEFERRED);
    voices[v].buffer->SetPosition(pos.x, pos.y, pos.z, DS3D_DEFERRED);
    voices[v].buffer->SetVelocity(0.0f, 0.0f, 0.0f, DS3D_DEFERRED);
    QueryPerformanceCounter(&voices[v].time);
    voices[v].pos = pos;
    voices[v].set_bins = 1;
    setVolume3D(v, volume);
    if (synch) {
        if (FAILED(voices[v].buffer->PlayEx(0, (loop ? DSBPLAY_LOOPING : 0) | PLAY_FROM_START | PLAY_WAITS_FOR_SYNCH))) return E_FAIL;
    } else {
        if (FAILED(voices[v].buffer->PlayEx(0, (loop ? DSBPLAY_LOOPING : 0) | PLAY_FROM_START))) return E_FAIL;
    }
    voices[v].used = 1;
    n_used++;
    *voice = v;
    return S_OK;
}

/* A part of the stage's music: sound number `sound` of seq?.xwb on one of the voices 100 to 105, with all six speakers if there are six
   (setVolume). Returns as start does. */
// XBOX 0x00017570 PC 0x0040a080
HRESULT SoundPack::startSeq(int sound, int loop, int volume, int *voice)
{
    PackFormat format;
    int v;

    for (v = PACK_VOICES; v < PACK_VOICES + PACK_SEQ_VOICES; v++) {
        if (!voices[v].used) break;
    }
    if (v == PACK_VOICES + PACK_SEQ_VOICES) v = -1;
    if (v == -1) return E_PENDING;
    getFormat(&seq_sounds[sound], &format);
    voices[v].buffer->SetFormat(&format.wfx);
    voices[v].buffer->SetPlayRegion(seq_sounds[sound].start, seq_sounds[sound].size);
    voices[v].buffer->SetLoopRegion(seq_sounds[sound].loop_start, seq_sounds[sound].loop_size);
    voices[v].set_bins = 1;
    setVolume(v, volume, PAN_MIDDLE, SPEAKERS_MUSIC);
    if (FAILED(voices[v].buffer->PlayEx(0, (loop ? DSBPLAY_LOOPING : 0) | PLAY_FROM_START))) return E_FAIL;
    voices[v].used = 1;
    n_used++;
    *voice = v;
    return S_OK;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
