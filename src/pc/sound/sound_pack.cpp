/* pc/sound/sound_pack.cpp: the sound effects. sound.pac holds them all as WAV files behind a table; it is
   read whole into memory. A stage's own seq?.pac holds the parts of music made of several loops.

   What sounds has one of 60 voices, each with a DirectSound buffer that plays round and round. It is a ring of four blocks; update, called once a frame,
   fills each block again when it has been played. SoundEngine decides what is played, and how loud. Volumes are hundredths of a decibel here, 0 the
   loudest; places are in meters. */
#include <math.h>
#include <string.h>
#include "pc_sound.h"
#include "pc_settings.h"            /* cpu_class */
extern "C" {
#include "pc_preload.h"
#include "sys_sound.h"
}

#define PACK_MARK 0x41504453            /* "SDPA" */
#define WAV_CHANNELS 0x16               /* places in the head of a WAV file */
#define WAV_RATE 0x18
#define WAV_FRAME_SIZE 0x20
#define WAV_BITS 0x22
#define WAV_DATA 0x2c

/* Which stage has which is in SoundEngine::loadSeq; the number is not the stage's. There is no number 3. */
char seq_pack_names[7][10] = { "seq0.pac", "seq1.pac", "seq2.pac", "", "seq4.pac", "seq5.pac", "seq6.pac" };

/* By stage: input gain, mix (decibels), time (milliseconds), the high tones' time as a share of that. Hardly ever used in this program: reverb is for
   a cpu_class above 1, and that stays 0 (checkSpec in pc/main.c). The exception is in SoundEngine::setOutput, and it always gets the first row. */
DSFXWavesReverb reverb_by_stage[12] = {
    { 0.0f, -12.0f, 1500.0f, 0.001f },
    { 0.0f, -20.0f, 500.0f, 0.001f },
    { 0.0f, -12.0f, 1500.0f, 0.001f },
    { 0.0f, -12.0f, 200.0f, 0.001f },
    { 0.0f, -12.0f, 1500.0f, 0.001f },
    { 0.0f, -12.0f, 1500.0f, 0.001f },
    { 0.0f, -12.0f, 1500.0f, 0.001f },
    { 0.0f, -12.0f, 1500.0f, 0.001f },
    { 0.0f, -20.0f, 500.0f, 0.001f },
    { 0.0f, -12.0f, 1500.0f, 0.001f },
    { 0.0f, -12.0f, 1500.0f, 0.001f },
    { 0.0f, -12.0f, 1500.0f, 0.001f },
};

LARGE_INTEGER unused_time;              /* only set to 0 */

/* Returns -1 if all voices are taken. */
// PC 0x004089e0
int SoundPack::findFreeVoice()
{
    int i;

    if (n_used >= PACK_VOICES) return -1;
    for (i = 0; i < PACK_VOICES; i++) {
        if (!voices[i].used) break;
    }
    return i;
}

// PC 0x0040a4b0
SoundPack::SoundPack()
{
    data = NULL;
    seq_data = NULL;
    n_used = 0;
    unused_time.QuadPart = 0;
    reverb_stage = 0;
    for (int i = 0; i < PACK_VOICES; i++) {
        voices[i].buffer = NULL;
        voices[i].buffer_3d = NULL;
        voices[i].reverb = NULL;
    }
}

/* Reads the head and the table at once. The sounds themselves are only ordered here: they are read in the background (adx_file.c), and nobody asks
   here whether they have come. */
// PC 0x00408ac0
HRESULT SoundPack::load(char *name, int output)
{
    PackHeader head;
    DWORD n;
    HANDLE file = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    if (file == INVALID_HANDLE_VALUE) return E_FAIL;
    if (!ReadFile(file, &head, sizeof head, &n, NULL)) {
        CloseHandle(file);
        return E_FAIL;
    }
    if (head.mark == PACK_MARK && head.n_sounds == n_sounds && ReadFile(file, sounds, n_sounds * sizeof(PackSound), &n, NULL)) {
        int pos = 0;
        u32 size = SetFilePointer(file, 0, NULL, FILE_END);
        int start;
        int i;

        data = (u8 *)VirtualAlloc(NULL, size, MEM_COMMIT, PAGE_READWRITE);
        if (!data) {
            CloseHandle(file);
            return E_OUTOFMEMORY;
        }
        start = 0;
        CloseHandle(file);
        adxFileReadWithCallback(0, name, data, size, NULL, 0, &start, &size, &pos);

        this->output = output;
        for (i = 0; i < PACK_VOICES; i++) voices[i].used = 0;
        n_used = 0;
        return S_OK;
    }
    CloseHandle(file);
    return E_UNEXPECTED;
}

// PC 0x00408c40
HRESULT SoundPack::init(char *name, int n_sounds, int output, float seconds_per_tick)
{
    this->n_sounds = n_sounds;
    this->seconds_per_tick = seconds_per_tick;
    if (FAILED(load(name, output))) return E_FAIL;
    return S_OK;
}

// PC 0x00408c80
void SoundPack::play(int voice)
{
    voices[voice].buffer->Play(0, 0, DSBPLAY_LOOPING);
}

// PC 0x00408ca0
int SoundPack::pause(int voice)
{
    DWORD status;

    voices[voice].buffer->GetStatus(&status);
    if (status & DSBSTATUS_PLAYING) voices[voice].buffer->Stop();
    return 0;
}

// PC 0x00408ce0
int SoundPack::resume(int voice)
{
    DWORD status;

    voices[voice].buffer->GetStatus(&status);
    if (!(status & DSBSTATUS_PLAYING)) voices[voice].buffer->Play(0, 0, DSBPLAY_LOOPING);
    return 0;
}

// PC 0x00408d20
int SoundPack::stop(int voice)
{
    voices[voice].buffer->Stop();
    n_used--;
    voices[voice].used = 0;
    return 0;
}

/* Puts the next VOICE_BLOCK_SIZE bytes of a voice's sound at the address `to`; behind the end the loop begins again or silence follows. BLOCK_LAST:
   the sound ends in this block, or before it.
   MATCH: a macro, not a function */
#define FILL_BLOCK(voice, block, from, to)                                                                    \
{                                                                                                             \
    u32 n, rest;                                                                                              \
    if (voices[voice].read + VOICE_BLOCK_SIZE <= voices[voice].end) {                                         \
        memCopyFast((u8 *)(to), from + voices[voice].read, VOICE_BLOCK_SIZE);                                  \
        voices[voice].read += VOICE_BLOCK_SIZE;                                                               \
        voices[voice].block_state[block] = BLOCK_FILLED;                                                      \
    } else if (voices[voice].loop) {                                                                          \
        n = voices[voice].end - voices[voice].read;                                                           \
        memcpy((u8 *)(to), from + voices[voice].read, n);                                                     \
        rest = VOICE_BLOCK_SIZE - n;                                                                          \
        voices[voice].block_state[block] = BLOCK_FILLED;                                                      \
        while (rest) {                                                                                        \
            n = voices[voice].end - voices[voice].loop_start;                                                 \
            if (n < rest) {                                                                                   \
                memcpy((u8 *)((to) + VOICE_BLOCK_SIZE - rest), from + voices[voice].loop_start, n);           \
                rest -= voices[voice].end - voices[voice].loop_start;                                         \
            } else {                                                                                          \
                memcpy((u8 *)((to) + VOICE_BLOCK_SIZE - rest), from + voices[voice].loop_start, rest);        \
                voices[voice].read = voices[voice].loop_start + rest;                                         \
                rest = 0;                                                                                     \
            }                                                                                                 \
        }                                                                                                     \
    } else if (voices[voice].end > voices[voice].read) {                                                      \
        n = voices[voice].end - voices[voice].read;                                                           \
        memcpy((u8 *)(to), from + voices[voice].read, n);                                                     \
        rest = VOICE_BLOCK_SIZE - n;                                                                          \
        voices[voice].read = voices[voice].end;                                                               \
        memset((u8 *)((to) + VOICE_BLOCK_SIZE - rest), 0, rest);                                              \
        voices[voice].block_state[block] = BLOCK_LAST;                                                        \
    } else {                                                                                                  \
        memset((u8 *)(to), 0, VOICE_BLOCK_SIZE);                                                              \
        voices[voice].block_state[block] = BLOCK_LAST;                                                        \
    }                                                                                                         \
}

/* Once a frame for each voice that sounds: fills block `block` again when it has been played. Returns 0 if that was the last block: the voice is free
   again. 1: it goes on; -1: the voice is not in use. is_seq: the data are in the stage's seq?.pac.

   The block has been played when DirectSound is neither reading in it nor has it between its play and its write position (what lies there is already on
   its way out). side: where the play position is, 1 behind the block, -1 before it. The same as SoundStreams::checkBlock. */
// PC 0x00408d50
int SoundPack::update(int voice, bool is_seq)
{
    int side, block;
    DWORD play, write;
    DWORD to;
    DWORD size;
    u8 *from;

    if (!voices[voice].used) return -1;

    side = 1;
    block = voices[voice].block;
    voices[voice].buffer->GetCurrentPosition(&play, &write);
    if (play <= (block + 1) * VOICE_BLOCK_SIZE) side = play < block * VOICE_BLOCK_SIZE ? -1 : 0;
    if (write <= (block + 1) * VOICE_BLOCK_SIZE) {
        if (write >= block * VOICE_BLOCK_SIZE) return 1;
        side = -side;
    }

    if (side == 1 || (side == -1 && play > write)) {
        if (voices[voice].block_state[block] == BLOCK_LAST) {
            voices[voice].buffer->Stop();
            n_used--;
            voices[voice].used = 0;
            return 0;
        }

        from = is_seq ? seq_data : data;
        voices[voice].buffer->Lock(block * VOICE_BLOCK_SIZE, VOICE_BLOCK_SIZE, (void **)&to, &size, NULL, NULL, 0);
        FILL_BLOCK(voice, block, from, to);
        voices[voice].buffer->Unlock((void *)to, size, NULL, 0);
        voices[voice].block = (voices[voice].block + 1) % VOICE_BLOCKS;
    }
    return 1;
}

/* one and a half times as loud, but not above 0 */
inline int volumeHigher(int volume)
{
    float v = powf(10.0f, volume * 0.0005f) * 1.5f;
    if (v > 1.0f) v = 1.0f;
    return (int)(log10f(v) * 2000.0f);
}

/* Changed by hand after Konami's build: the jump behind `output == OUTPUT_3D` (0x40904b) was replaced by two empty instructions, so that the
   volume is always lowered. This is Konami's version. */
// PC-EDITED 0x00409040
int SoundPack::setVolume(int voice, int volume, int pan)
{
#ifdef GOG_EDITS                        /* a fifth as loud, whatever the output is set to */
    voices[voice].buffer->SetVolume(volumeLower(volume));
#else
    voices[voice].buffer->SetVolume(output == OUTPUT_3D ? volumeLower(volume) : volume);
#endif
    if (output) voices[voice].buffer->SetPan((pan - PAN_MIDDLE) * 156);
    return 0;
}

/* The place, and the speed since the last call, for the Doppler effect. DirectSound uses them from the next CommitDeferredSettings on
   (SoundEngine::setListener). time 0: now. Only for a voice of start3D: the others have no buffer_3d,
   and that is not tested (see SoundEngine::setOutput). */
// PC 0x004090e0
void SoundPack::setPosition(int voice, D3DXVECTOR3 pos, LARGE_INTEGER time)
{
    LARGE_INTEGER now;
    __int64 passed;
    D3DXVECTOR3 speed;

    if (time.QuadPart == 0) QueryPerformanceCounter(&now);
    else now = time;

    passed = now.QuadPart - voices[voice].time.QuadPart;
    voices[voice].time = now;

    if (passed > 0) speed = (pos - voices[voice].pos) / (passed * seconds_per_tick);
    else speed.x = speed.y = speed.z = 0.0f;

    voices[voice].pos = pos;
    voices[voice].buffer_3d->SetPosition(pos.x, pos.y, pos.z, DS3D_DEFERRED);
    voices[voice].buffer_3d->SetVelocity(speed.x, speed.y, speed.z, DS3D_DEFERRED);
}

// PC 0x00409230
int SoundPack::setVolume3D(int voice, int volume)
{
    voices[voice].buffer->SetVolume(volumeHigher(volume));
    return 0;
}

// PC 0x004092a0
void SoundPack::setVolumePosition(int voice, int volume, D3DXVECTOR3 pos, LARGE_INTEGER time)
{
    setVolume3D(voice, volume);
    setPosition(voice, pos, time);
}

/* Loads seq?.pac; unlike sound.pac it is read here and now. Returns false if that fails. */
// PC 0x004092f0
bool SoundPack::loadSeq(int number)
{
    char name[100];
    PackHeader head;
    DWORD n;
    DWORD size;
    HANDLE file;

    strcpy(name, sfFilePathSoundData());
    strcat(name, seq_pack_names[number]);

    file = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return false;
    if (!ReadFile(file, &head, sizeof head, &n, NULL)) {
        CloseHandle(file);
        return false;
    }
    if (head.mark != PACK_MARK) {
        CloseHandle(file);
        return false;
    }
    if (!ReadFile(file, seq_sounds, head.n_sounds * sizeof(PackSound), &n, NULL)) {
        CloseHandle(file);
        return false;
    }

    size = SetFilePointer(file, 0, NULL, FILE_END);
    SetFilePointer(file, 0, NULL, FILE_BEGIN);
    seq_data = (u8 *)VirtualAlloc(NULL, size, MEM_COMMIT, PAGE_READWRITE);
    if (!seq_data) {
        CloseHandle(file);
        return false;
    }
    if (!ReadFile(file, seq_data, size, &n, NULL)) {
        CloseHandle(file);
        return false;
    }
    CloseHandle(file);
    return true;
}

// PC 0x00409450
void SoundPack::freeSeq()
{
    if (seq_data) VirtualFree(seq_data, 0, MEM_RELEASE);
    seq_data = NULL;
}

// PC 0x00409480
void SoundPack::release()
{
    int i;
    DWORD status;

    freeSeq();
    for (i = 0; i < PACK_VOICES; i++) {
        voices[i].used = 0;
        if (voices[i].buffer) {
            voices[i].buffer->GetStatus(&status);
            if (status & DSBSTATUS_PLAYING) voices[i].buffer->Stop();
            voices[i].buffer->Release();
            voices[i].buffer = NULL;
        }
        SAFE_RELEASE(voices[i].buffer_3d);
        SAFE_RELEASE(voices[i].reverb);
    }
    n_used = 0;
    if (data) VirtualFree(data, 0, MEM_RELEASE);
    data = NULL;
}

/* A sound without a place. loop: go back to the sound's loop point at its end. rate: samples per second, whatever the WAV file says; so one sound can
   serve for several effects of different pitch. play: begin at once, else `play` has to be called.
   Returns E_PENDING if no voice is free, else S_OK, and the voice's number in *voice. */
// PC 0x00409530
HRESULT SoundPack::start(int sound, int loop, int volume, int pan, int rate, int *voice, bool reverb, bool play)
{
    int v = findFreeVoice();
    int i;
    PackSound *s;
    IDirectSoundBuffer *buffer;
    DWORD to;
    DWORD size;
    DWORD result;

    if (v == -1) return E_PENDING;
    SAFE_RELEASE(voices[v].buffer);
    SAFE_RELEASE(voices[v].buffer_3d);
    SAFE_RELEASE(voices[v].reverb);

    DSBUFFERDESC desc;
    WAVEFORMATEX format;
    ZeroMemory(&desc, sizeof desc);
    desc.dwSize = sizeof desc;
    desc.dwFlags = reverb ? DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_CTRLFX : DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN;
    desc.dwBufferBytes = VOICE_BLOCKS * VOICE_BLOCK_SIZE;
    ZeroMemory(&format, sizeof format);
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = READ_U16(data + sounds[sound].start + WAV_CHANNELS);
    format.nSamplesPerSec = rate;
    format.nAvgBytesPerSec = format.nChannels * rate * 2;
    format.nBlockAlign = READ_U16(data + sounds[sound].start + WAV_FRAME_SIZE);
    format.wBitsPerSample = READ_U16(data + sounds[sound].start + WAV_BITS);
    s = &sounds[sound];
    desc.lpwfxFormat = &format;
    buffer = NULL;
    direct_sound->CreateSoundBuffer(&desc, &buffer, NULL);
    buffer->QueryInterface(IID_IDirectSoundBuffer8, (void **)&voices[v].buffer);
    buffer->Release();

    DSEFFECTDESC effect = { 0 };
    result = 0;
    if (reverb) {
        effect.dwSize = sizeof effect;
        effect.guidDSFXClass = GUID_DSFX_WAVES_REVERB;
        voices[v].buffer->SetFX(1, &effect, &result);
        if (!(result & (DSFXR_LOCHARDWARE | DSFXR_LOCSOFTWARE))) {
            voices[v].buffer->SetFX(0, NULL, NULL);
        } else {
            voices[v].buffer->GetObjectInPath(GUID_DSFX_WAVES_REVERB, 0, IID_IDirectSoundFXWavesReverb8, (void **)&voices[v].reverb);
            voices[v].reverb->SetAllParameters(&reverb_by_stage[reverb_stage]);
        }
    }

    voices[v].block = 0;
    voices[v].loop = loop;
    voices[v].loop_start = s->loop_start + s->start;
    voices[v].end = s->end + s->start;
    voices[v].read = s->start + WAV_DATA;
    voices[v].buffer->Lock(0, VOICE_BLOCKS * VOICE_BLOCK_SIZE, (void **)&to, &size, NULL, NULL, 0);
    for (i = 0; i < VOICE_BLOCKS; i++) FILL_BLOCK(v, i, data, to + i * VOICE_BLOCK_SIZE);
    voices[v].buffer->Unlock((void *)to, size, NULL, 0);
    setVolume(v, volume, pan);
    if (play) voices[v].buffer->Play(0, 0, DSBPLAY_LOOPING);
    voices[v].used = 1;
    n_used++;
    *voice = v;
    return S_OK;
}

/* A sound at a place; the rest as in `start`. Of distances only min and max are used. */
// PC 0x00409a30
HRESULT SoundPack::start3D(int sound, int loop, int volume, D3DXVECTOR3 pos, int rate, int *voice, SoundDistances distances, LARGE_INTEGER time, bool play)
{
    int v = findFreeVoice();
    int i;
    PackSound *s;
    IDirectSoundBuffer *buffer;
    DWORD to;
    DWORD size;
    DWORD result;

    if (v == -1) return E_PENDING;
    SAFE_RELEASE(voices[v].buffer);
    SAFE_RELEASE(voices[v].buffer_3d);
    SAFE_RELEASE(voices[v].reverb);

    DSBUFFERDESC desc;
    WAVEFORMATEX format;
    ZeroMemory(&desc, sizeof desc);
    desc.dwSize = sizeof desc;
    desc.dwFlags = cpu_class > 1 ? DSBCAPS_CTRLVOLUME | DSBCAPS_CTRL3D | DSBCAPS_CTRLFX : DSBCAPS_CTRLVOLUME | DSBCAPS_CTRL3D;
    desc.dwBufferBytes = VOICE_BLOCKS * VOICE_BLOCK_SIZE;
    desc.guid3DAlgorithm = DS3DALG_HRTF_LIGHT;
    ZeroMemory(&format, sizeof format);
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = READ_U16(data + sounds[sound].start + WAV_CHANNELS);
    format.nSamplesPerSec = rate;
    format.nAvgBytesPerSec = format.nChannels * rate * 2;
    format.nBlockAlign = READ_U16(data + sounds[sound].start + WAV_FRAME_SIZE);
    format.wBitsPerSample = READ_U16(data + sounds[sound].start + WAV_BITS);
    s = &sounds[sound];
    desc.lpwfxFormat = &format;
    buffer = NULL;
    direct_sound->CreateSoundBuffer(&desc, &buffer, NULL);
    buffer->QueryInterface(IID_IDirectSoundBuffer8, (void **)&voices[v].buffer);
    buffer->Release();
    voices[v].buffer->QueryInterface(IID_IDirectSound3DBuffer8, (void **)&voices[v].buffer_3d);
    voices[v].buffer_3d->SetMinDistance(distances.min, DS3D_DEFERRED);
    voices[v].buffer_3d->SetMaxDistance(distances.max, DS3D_DEFERRED);
    voices[v].buffer_3d->SetPosition(pos.x, pos.y, pos.z, DS3D_DEFERRED);
    voices[v].buffer_3d->SetVelocity(0.0f, 0.0f, 0.0f, DS3D_DEFERRED);

    DSEFFECTDESC effect = { 0 };
    result = 0;
    if (cpu_class > 1) {
        effect.dwSize = sizeof effect;
        effect.guidDSFXClass = GUID_DSFX_WAVES_REVERB;
        voices[v].buffer->SetFX(1, &effect, &result);
        if (!(result & (DSFXR_LOCHARDWARE | DSFXR_LOCSOFTWARE))) {
            voices[v].buffer->SetFX(0, NULL, NULL);
        } else {
            voices[v].buffer->GetObjectInPath(GUID_DSFX_WAVES_REVERB, 0, IID_IDirectSoundFXWavesReverb8, (void **)&voices[v].reverb);
            voices[v].reverb->SetAllParameters(&reverb_by_stage[reverb_stage]);
        }
    }

    if (time.QuadPart == 0) QueryPerformanceCounter(&voices[v].time);
    else voices[v].time = time;
    voices[v].pos = pos;
    voices[v].block = 0;
    voices[v].loop = loop;
    voices[v].loop_start = s->loop_start + s->start;
    voices[v].end = s->end + s->start;
    voices[v].read = s->start + WAV_DATA;
    voices[v].buffer->Lock(0, VOICE_BLOCKS * VOICE_BLOCK_SIZE, (void **)&to, &size, NULL, NULL, 0);
    for (i = 0; i < VOICE_BLOCKS; i++) FILL_BLOCK(v, i, data, to + i * VOICE_BLOCK_SIZE);
    voices[v].buffer->Unlock((void *)to, size, NULL, 0);
    setVolume3D(v, volume);
    if (play) voices[v].buffer->Play(0, 0, DSBPLAY_LOOPING);
    voices[v].used = 1;
    n_used++;
    *voice = v;
    return S_OK;
}

/* A part of the music in the stage's own pack: always without reverb, in the middle, at the rate of the WAV file, and it begins at once. */
// PC 0x0040a080
HRESULT SoundPack::startSeq(int sound, int loop, int volume, int *voice)
{
    int v = findFreeVoice();
    int i;
    PackSound *s;
    IDirectSoundBuffer *buffer;
    DWORD to;
    DWORD size;

    if (v == -1) return E_PENDING;
    SAFE_RELEASE(voices[v].buffer);
    SAFE_RELEASE(voices[v].buffer_3d);
    SAFE_RELEASE(voices[v].reverb);

    DSBUFFERDESC desc;
    WAVEFORMATEX format;
    ZeroMemory(&desc, sizeof desc);
    desc.dwSize = sizeof desc;
    desc.dwBufferBytes = VOICE_BLOCKS * VOICE_BLOCK_SIZE;
    desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN;
    ZeroMemory(&format, sizeof format);
    format.wFormatTag = WAVE_FORMAT_PCM;
    s = &seq_sounds[sound];
    format.nChannels = READ_U16(seq_data + s->start + WAV_CHANNELS);
    format.nSamplesPerSec = READ_U32(seq_data + s->start + WAV_RATE);
    format.nAvgBytesPerSec = format.nChannels * format.nSamplesPerSec * 2;
    format.nBlockAlign = READ_U16(seq_data + s->start + WAV_FRAME_SIZE);
    format.wBitsPerSample = READ_U16(seq_data + s->start + WAV_BITS);
    desc.lpwfxFormat = &format;
    buffer = NULL;
    direct_sound->CreateSoundBuffer(&desc, &buffer, NULL);
    buffer->QueryInterface(IID_IDirectSoundBuffer8, (void **)&voices[v].buffer);
    buffer->Release();

    voices[v].block = 0;
    voices[v].loop = loop;
    voices[v].loop_start = seq_sounds[sound].loop_start + seq_sounds[sound].start;
    voices[v].end = seq_sounds[sound].end + seq_sounds[sound].start;
    voices[v].read = seq_sounds[sound].start + WAV_DATA;
    voices[v].buffer->Lock(0, VOICE_BLOCKS * VOICE_BLOCK_SIZE, (void **)&to, &size, NULL, NULL, 0);
    for (i = 0; i < VOICE_BLOCKS; i++) FILL_BLOCK(v, i, seq_data, to + i * VOICE_BLOCK_SIZE);
    voices[v].buffer->Unlock((void *)to, size, NULL, 0);
    setVolume(v, volume, PAN_MIDDLE);
    voices[v].buffer->Play(0, 0, DSBPLAY_LOOPING);
    voices[v].used = 1;
    n_used++;
    *voice = v;
    return S_OK;
}

/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
