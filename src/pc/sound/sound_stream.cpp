/* pc/sound/sound_stream.cpp: music, long noises, voices and the sound of demos, read from the packed files in demo\ while they play. SoundEngine starts
   them as tracks and calls checkBlock, process, readNext and play for each in every frame.

   The way of the data: a reading fills one half of raw[2], packed. decode unpacks it into pcm, a ring of four blocks (pcm_in), and sendBlocks copies
   full blocks to the same places of the DirectSound buffer (pcm_out), which plays round and round. When a block has been played, it is empty again.
   While one half is decoded, the other is read; a half lasts nearly 8 seconds with two channels at 48000 samples a second, as nine in ten pieces have.

   A new stream begins with a reading of double length into `first`, which all streams share; if another stream is using that, with a normal one.

   The data are packed like CRI's ADX, which the PS2 version used: each sample is predicted from the two before it, and only the error is stored, in 4
   bits. A frame, 13 bytes, gives 16 samples of one channel; with two channels their frames take turns. */
#include <math.h>
#include <string.h>
#include "pc_sound.h"
extern "C" {
#include "pc_preload.h"
#include "sys_sound.h"
}

/* packed bytes that fill one block of pcm; twice as many if only one of two channels is put out */
#define BLOCK_PACKED (STREAM_BLOCK_SIZE / (FRAME_SAMPLES * 2) * FRAME_SIZE)

/* SoundStreams::first: behind the head, its first half holds 23630 whole pairs of frames, and some bytes of the next pair */
#define FIRST_HALF_DATA ((STREAM_READ_SIZE - STREAM_HEAD_SIZE) / (2 * FRAME_SIZE) * (2 * FRAME_SIZE))
#define FIRST_HALF_REST ((STREAM_READ_SIZE - STREAM_HEAD_SIZE) % (2 * FRAME_SIZE))

#define AGE_MAX 0x80                    /* SoundStream::age counts no further */
#define HALF_IN_FIRST 2                 /* SoundStream::half: the data are still in SoundStreams::first */

// PC 0x0040a500
SoundStreams::SoundStreams()
{
    for (int i = 0; i < STREAMS; i++) {
        streams[i].used = 0;
        streams[i].age = AGE_MAX;
        streams[i].buffer = NULL;
    }
    first_busy = 0;
}

// PC 0x0040a530
void SoundStreams::setOutput(int output) { this->output = output; }
// PC 0x0040a540
void SoundStreams::setDirectSound(IDirectSound8 *direct_sound) { this->direct_sound = direct_sound; }

/* Looks for a stream for this piece. Returns 1 if one still knows the piece (it has been closed with keep_number, or is even playing it), and gives
   it in n. Returns 0 if not; then n is the free stream that has not been used for the longest time, or STREAMS if none is free. */
// PC 0x0040a550
int SoundStreams::find(int *n, int number)
{
    int i;
    u8 oldest = 0;


    *n = STREAMS;
    for (i = 0; i < STREAMS; i++) {
        if (streams[i].number == number && streams[i].step == STREAM_READ) break;
        if (!streams[i].used && streams[i].age >= oldest) {
            oldest = streams[i].age;
            *n = i;
        }
    }

    if (i == STREAMS) return 0;
    *n = i;
    return 1;
}

// PC 0x0040a650
void SoundStreams::makeOlder()
{
    for (int i = 0; i < STREAMS; i++) {
        if (!streams[i].used && streams[i].age < AGE_MAX) streams[i].age++;
    }
}

/* The DirectSound buffer, as large as pcm. */
// PC 0x0040a6d0
int SoundStreams::createBuffer(char n)
{
    DSBUFFERDESC desc;
    WAVEFORMATEX format;
    u16 channels;                       /* never used */

    ZeroMemory(&desc, sizeof desc);
    ZeroMemory(&format, sizeof format);

    desc.dwSize = sizeof desc;
    desc.dwBufferBytes = STREAM_BLOCKS * STREAM_BLOCK_SIZE;
    desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN;

    format.wFormatTag = WAVE_FORMAT_PCM;
    if (output == OUTPUT_MONO) format.nChannels = 1;
    else format.nChannels = streams[n].channels;
    format.nSamplesPerSec = streams[n].rate;
    format.nAvgBytesPerSec = format.nChannels * format.nSamplesPerSec * 2;
    format.nBlockAlign = format.nChannels * 2;
    format.wBitsPerSample = 16;

    desc.lpwfxFormat = &format;
    direct_sound->CreateSoundBuffer(&desc, &streams[n].buffer, NULL);
    return 0;
}

/* The 12 bytes in front of each piece: channels (1 byte), samples per second (2), length of the packed data (4), 1 if it loops (1), where in the
   data the loop begins (4). Returns their number, which is where the data begin. */
// PC 0x0040a7c0
int SoundStreams::readHead(int n)
{
    streams[n].channels = streams[n].raw[streams[n].half][0];
    streams[n].rate = READ_U16(streams[n].raw[streams[n].half] + 1);
    streams[n].head_size = STREAM_HEAD_SIZE;
    streams[n].length = READ_U32(streams[n].raw[streams[n].half] + 3);
    streams[n].loop = streams[n].raw[streams[n].half][7];
    streams[n].loop_start = READ_U32(streams[n].raw[streams[n].half] + 8);
    return STREAM_HEAD_SIZE;
}

/* One frame, 13 bytes, becomes 16 samples of 16 bits. The first two stand in it as they are, then comes a factor (2 bytes), then 14 errors of 4 bits,
   the low half of each byte first: sample = (error * factor * 0x4000 + last * 0x7298 - one before * 0x3350) >> 14.
   Konami's own assembly. The last two samples are kept on the stack, the older one on top. */
// PC 0x0040a880
void SoundStreams::decodeFrame(u8 *to, u8 *from)
{
    int factor;
    char count;

    __asm {
        mov count, 7
        mov eax, from
        mov ebx, to
        mov cl, [eax]
        mov [ebx], cl
        inc eax
        inc ebx
        mov ch, [eax]
        mov [ebx], ch
        inc eax
        inc ebx
        mov dl, [eax]
        mov [ebx], dl
        inc eax
        inc ebx
        mov dh, [eax]
        mov [ebx], dh
        inc eax
        inc ebx
        push dx
        push cx
        mov ecx, 0
        mov cx, word ptr [eax]
        add eax, 2
        shl ecx, 14
        mov factor, ecx
    again:
        mov ecx, factor             /* the low 4 bits */
        mov dl, [eax]
        shl edx, 28
        sar edx, 28
        imul ecx, edx
        pop dx
        shl edx, 16
        sar edx, 16
        imul edx, 0x3350
        sub ecx, edx
        pop dx
        push dx
        shl edx, 16
        sar edx, 16
        imul edx, 0x7298
        add ecx, edx
        sar ecx, 14
        mov [ebx], cl
        inc ebx
        mov [ebx], ch
        inc ebx
        pop dx
        push cx
        push dx
        mov ecx, factor             /* the high 4 bits */
        mov dl, [eax]
        shl edx, 24
        sar edx, 28
        imul ecx, edx
        inc eax
        pop dx
        shl edx, 16
        sar edx, 16
        imul edx, 0x3350
        sub ecx, edx
        pop dx
        push dx
        shl edx, 16
        sar edx, 16
        imul edx, 0x7298
        add ecx, edx
        sar ecx, 14
        mov [ebx], cl
        inc ebx
        mov [ebx], ch
        inc ebx
        pop dx
        push cx
        push dx
        dec count
        jne again
        pop dx
        pop dx
    }
}

/* The piece is over: fills what is free of the block that is decoded to with silence and marks it as the last one. Does nothing if that block is full or
   still plays. */
__forceinline void SoundStreams::endWithSilence(int n)
{
    if (streams[n].pcm_state[streams[n].pcm_in] == PCM_EMPTY) {
        streams[n].pcm_filled[streams[n].pcm_in] = STREAM_BLOCK_SIZE;
        memset(&streams[n].pcm[streams[n].pcm_in * STREAM_BLOCK_SIZE], 0, STREAM_BLOCK_SIZE);
        streams[n].pcm_state[streams[n].pcm_in] = PCM_LAST_FULL;
        streams[n].pcm_in = (streams[n].pcm_in + 1) % STREAM_BLOCKS;
    } else if (streams[n].pcm_state[streams[n].pcm_in] == PCM_PART) {
        memset(&streams[n].pcm[streams[n].pcm_in * STREAM_BLOCK_SIZE + streams[n].pcm_filled[streams[n].pcm_in]], 0,
               STREAM_BLOCK_SIZE - streams[n].pcm_filled[streams[n].pcm_in]);
        streams[n].pcm_filled[streams[n].pcm_in] = STREAM_BLOCK_SIZE;
        streams[n].pcm_state[streams[n].pcm_in] = PCM_LAST_FULL;
        streams[n].pcm_in = (streams[n].pcm_in + 1) % STREAM_BLOCKS;
    }
}

/* Unpacks from raw[half] + pos on until no block is empty or the half is used up; in the second case it goes over to the other half if a reading into
   that has been ordered. With mono sound only the left channel of a pair of frames is used.

   Returns 0 if the other half may be read now (readNext looks whether it is empty), 1 if there is nothing to read: the other half is full already, or
   the piece has ended. At the end the last block is filled up with silence. */
// PC 0x0040a960
int SoundStreams::decode(int n, u32 pos)
{
    int i, block, to;
    u32 size, room;
    char state;
    u8 left[FRAME_SAMPLES * 4];         /* a frame of each channel */
    u8 *right = left + FRAME_SAMPLES * 2;

    for (i = 0; i < STREAM_BLOCKS; i++) {
        if (streams[n].pcm_state[i] == PCM_EMPTY || streams[n].pcm_state[i] == PCM_PART) break;
    }
    if (i == STREAM_BLOCKS) return 0;

    while (1) {
        state = streams[n].pcm_state[streams[n].pcm_in];
        block = streams[n].pcm_in;
        if (state != PCM_EMPTY && state != PCM_PART) break;
        if (pos >= streams[n].filled[streams[n].half]) break;

        /* size: how many packed bytes to take, no more than fit into the block */
        if (output == OUTPUT_MONO && streams[n].channels == 2) {
            if (pos + 2 * BLOCK_PACKED <= streams[n].filled[streams[n].half]) size = 2 * BLOCK_PACKED;
            else size = streams[n].filled[streams[n].half] - pos;
        } else {
            if (pos + BLOCK_PACKED <= streams[n].filled[streams[n].half]) size = BLOCK_PACKED;
            else size = streams[n].filled[streams[n].half] - pos;
        }
        to = block * STREAM_BLOCK_SIZE;
        if (state == PCM_PART) {
            to += streams[n].pcm_filled[block];
            if (output == OUTPUT_MONO && streams[n].channels == 2) room = (u32)((STREAM_BLOCK_SIZE - streams[n].pcm_filled[block]) * (2 * FRAME_SIZE)) / 32;
            else room = (u32)((STREAM_BLOCK_SIZE - streams[n].pcm_filled[block]) * FRAME_SIZE) / 32;
            if (size > room) size = room;
        }

        if (streams[n].channels == 1) {
            for (u32 k = 0; k < size; k += FRAME_SIZE) {
                decodeFrame(&streams[n].pcm[to], streams[n].raw[streams[n].half] + pos);
                to += FRAME_SAMPLES * 2;
                pos += FRAME_SIZE;
            }
        } else if (streams[n].channels == 2) {
            while (size > 0) {
                decodeFrame(left, streams[n].raw[streams[n].half] + pos);
                if (output == OUTPUT_MONO) {
                    for (int j = 0; j < FRAME_SAMPLES; j++) {
                        streams[n].pcm[to + j * 2] = left[j * 2];
                        streams[n].pcm[to + j * 2 + 1] = left[j * 2 + 1];
                    }
                    to += FRAME_SAMPLES * 2;
                    pos += 2 * FRAME_SIZE;
                    size -= 2 * FRAME_SIZE;
                } else {
                    decodeFrame(right, streams[n].raw[streams[n].half] + pos + FRAME_SIZE);
                    for (int j = 0; j < FRAME_SAMPLES; j++) {
                        streams[n].pcm[to + j * 4] = left[j * 2];
                        streams[n].pcm[to + j * 4 + 1] = left[j * 2 + 1];
                        streams[n].pcm[to + j * 4 + 2] = right[j * 2];
                        streams[n].pcm[to + j * 4 + 3] = right[j * 2 + 1];
                    }
                    to += FRAME_SAMPLES * 4;
                    pos += 2 * FRAME_SIZE;
                    size -= 2 * FRAME_SIZE;
                }
            }
        }

        streams[n].pcm_filled[streams[n].pcm_in] = to - streams[n].pcm_in * STREAM_BLOCK_SIZE;
        if (streams[n].pcm_filled[streams[n].pcm_in] == STREAM_BLOCK_SIZE) {
            streams[n].pcm_state[streams[n].pcm_in] = PCM_FULL;
            streams[n].pcm_in = (streams[n].pcm_in + 1) % STREAM_BLOCKS;
        } else {
            streams[n].pcm_state[streams[n].pcm_in] = PCM_PART;
        }
    }

    streams[n].start[streams[n].half] = pos;
    streams[n].step = STREAM_READ;
    if (pos >= streams[n].filled[streams[n].half]) {
        if (streams[n].ended == 1) {
            endWithSilence(n);
            return 1;
        }

        /* The other half. `loaded` has been 1 since the first reading was done, so nobody makes sure that this half has arrived. As a rule there were
           nearly 8 seconds for it, but less if the half before was the short end of a piece that loops. */
        if (streams[n].filled[1 - streams[n].half] > 0 && streams[n].loaded) {
            streams[n].half = 1 - streams[n].half;
            streams[n].filled[1 - streams[n].half] = 0;
        }
    }
    if (!streams[n].ended && streams[n].filled[1 - streams[n].half] == 0) return 0;
    endWithSilence(n);
    return 1;
}

/* Orders the next reading, into the half that is not being decoded, if that is empty. At the end of the data a piece that loops goes on at its loop
   point; for any other `ended` is set. Readings begin at whole sectors, so the first bytes of a half may be ones that are not needed: start[] skips
   them. */
// PC 0x0040ade0
void SoundStreams::readNext(int n)
{
    u32 rest, data;

    if (streams[n].filled[1 - streams[n].half] > 0) return;

    /* where to go on */
    data = streams[n].file_start + streams[n].head_size;
    if (streams[n].file_pos >= data + streams[n].length) {
        if (streams[n].loop == 1) {
            streams[n].file_pos = streams[n].head_size + streams[n].file_start + streams[n].loop_start;
            streams[n].start[1 - streams[n].half] = streams[n].file_pos & (SECTOR_SIZE - 1);
            streams[n].file_pos -= streams[n].start[1 - streams[n].half];
        } else {
            streams[n].ended = 1;
            return;
        }
    } else {
        streams[n].file_pos -= streams[n].over[streams[n].half];                /* the frames that the last reading cut in two */
        streams[n].start[1 - streams[n].half] = 0;
    }

    /* how much: a whole half, or what is left of the piece */
    streams[n].filled[1 - streams[n].half] = STREAM_READ_SIZE;
    if (streams[n].head_size + (streams[n].file_start - streams[n].file_pos) + streams[n].length < streams[n].filled[1 - streams[n].half])
        streams[n].filled[1 - streams[n].half] = streams[n].head_size + (streams[n].file_start - streams[n].file_pos) + streams[n].length;

    /* back to the beginning of the sector */
    rest = streams[n].file_pos & (SECTOR_SIZE - 1);
    streams[n].file_pos -= rest;
    streams[n].start[1 - streams[n].half] += rest;
    streams[n].filled[1 - streams[n].half] += rest;
    if (streams[n].filled[1 - streams[n].half] > STREAM_READ_SIZE) streams[n].filled[1 - streams[n].half] = STREAM_READ_SIZE;

    /* only whole pairs of frames are decoded */
    rest = (streams[n].filled[1 - streams[n].half] - streams[n].start[1 - streams[n].half]) % (2 * FRAME_SIZE);
    streams[n].over[1 - streams[n].half] = rest;
    streams[n].filled[1 - streams[n].half] -= rest;

    adxFileReadWithCallback(streams[n].file_id, streams[n].name, streams[n].raw[1 - streams[n].half],
                            (streams[n].filled[1 - streams[n].half] + SECTOR_SIZE - 1) & ~(SECTOR_SIZE - 1), NULL, 1,
                            &streams[n].file_start, &streams[n].file_size, &streams[n].file_pos);
}

/* Copies all blocks that are full to DirectSound. Always returns 0. */
// PC 0x0040b030
int SoundStreams::sendBlocks(int n)
{
    void *to;
    DWORD size;

    while (streams[n].pcm_state[streams[n].pcm_out] == PCM_FULL || streams[n].pcm_state[streams[n].pcm_out] == PCM_LAST_FULL) {
        streams[n].buffer->Lock(streams[n].pcm_out * STREAM_BLOCK_SIZE, STREAM_BLOCK_SIZE, &to, &size, NULL, NULL, 0);
        memCopyFast(to, &streams[n].pcm[streams[n].pcm_out * STREAM_BLOCK_SIZE], STREAM_BLOCK_SIZE);
        streams[n].buffer->Unlock(to, size, NULL, 0);
        streams[n].pcm_state[streams[n].pcm_out]++;                             /* PCM_PLAYS or PCM_LAST_PLAYS */
        streams[n].pcm_out = (streams[n].pcm_out + 1) % STREAM_BLOCKS;
        streams[n].state = STREAM_PLAYS;
    }
    return 0;
}

/* Returns false if there is no buffer yet: the piece has not begun to sound. */
// PC 0x0040b120
bool SoundStreams::pause(int n)
{
    DWORD status;

    if (streams[n].buffer) {
        streams[n].buffer->GetStatus(&status);
        if (status & DSBSTATUS_PLAYING) streams[n].buffer->Stop();
        return true;
    }
    return false;
}

// PC 0x0040b160
void SoundStreams::resume(int n)
{
    DWORD status;

    streams[n].buffer->GetStatus(&status);
    if (!(status & DSBSTATUS_PLAYING)) streams[n].buffer->Play(0, 0, DSBPLAY_LOOPING);
}

/* Has the block that went to DirectSound longest ago been played? Then it is empty again; if it was the last one of the piece, the stream is over, and
   STREAM_ENDED is returned. In all other cases 0.
   DirectSound must be neither reading in the block nor have it between its play and its write position (what lies there is already on its way out). side:
   where the play position is, 1 behind the block, -1 before it. */
// PC 0x0040b1a0
int SoundStreams::checkBlock(int n)
{
    int block = streams[n].pcm_out;
    int side = 1;
    DWORD play, write;

    if (streams[n].pcm_state[block] == PCM_PLAYS || streams[n].pcm_state[block] == PCM_LAST_PLAYS) {
        streams[n].buffer->GetCurrentPosition(&play, &write);
        if (play <= (block + 1) * STREAM_BLOCK_SIZE) side = play < block * STREAM_BLOCK_SIZE ? -1 : 0;
        if (write <= (block + 1) * STREAM_BLOCK_SIZE) {
            if (write >= block * STREAM_BLOCK_SIZE) return 0;
            side = -side;
        }

        if (side == 1 || (side == -1 && play > write)) {
            if (streams[n].pcm_state[block] == PCM_PLAYS) {
                streams[n].pcm_state[block] = PCM_EMPTY;
            } else {
                streams[n].state = STREAM_OVER;
                return STREAM_ENDED;
            }
        }
    }
    return 0;
}

/* Stops a stream and sets it free. With keep_number it still knows its piece, and find gives it back when the same one is asked for again. */
// PC 0x0040b260
void SoundStreams::close(int n, char keep_number)
{
    DWORD status;

    if (streams[n].buffer) {
        streams[n].buffer->GetStatus(&status);
        if (status & DSBSTATUS_PLAYING) streams[n].buffer->Stop();
        streams[n].buffer->Release();
        streams[n].buffer = NULL;
    }

    streams[n].used = 0;
    if (!keep_number) streams[n].number = -1;
}

/* volume: hundredths of a decibel, 0 the loudest. applyVolume hands it to DirectSound. */
// PC 0x0040b2d0
void SoundStreams::setVolume(int n, int volume)
{
    streams[n].changed = 1;
    streams[n].volume = volume;
}

/* -15 (left) to 15 (right) for each channel, but only `left` is used, for the whole stream. If one of them is anything else, like
   SD_PAN_AS_RECORDED, the balance stays as it is. */
// PC 0x0040b2f0
void SoundStreams::setPan(int n, int left, int right)
{
    streams[n].changed = 1;
    streams[n].pan_left = left;
    streams[n].pan_right = right;
}

// PC 0x0040b320
int SoundStreams::getState(int n) { return streams[n].state; }

/* Takes a stream for piece `number`, file_id of the packed file `name`, and orders its first reading. If a stream still knows the piece (find), its
   place in the file need not be looked up again. age: how long the stream counts as unused, always 0. Returns the stream, or -1 if none is free.

   BUG (original), hardly to be noticed: if a stream is closed before its data in `first` have been used (process), first_busy stays 1, and from then on
   every piece begins with a reading of normal length. */
// PC 0x0040b340
int SoundStreams::open(int number, char *name, int file_id, u8 age)
{
    int n;
    int again = find(&n, number);

    if (n == STREAMS) return -1;

    streams[n].half = 0;
    if (!again) {
        streams[n].file_pos = 0;
        strcpy(streams[n].name, name);
        streams[n].file_id = file_id;
        streams[n].step = STREAM_NEW;
        streams[n].number = number;
    } else {
        streams[n].file_pos = streams[n].file_start + streams[n].head_size;
        streams[n].start[streams[n].half] = streams[n].file_pos & (SECTOR_SIZE - 1);
        streams[n].file_pos -= streams[n].start[streams[n].half];
        streams[n].step = STREAM_AGAIN;
    }

    /* PIECE_FOREST_NOISE plays in the forest together with the music, see SoundEngine::exec; it leaves `first` to that */
    if (!first_busy && streams[n].number != PIECE_FOREST_NOISE) {
        streams[n].half = HALF_IN_FIRST;
        first_busy = 1;
        adxFileReadWithCallback(streams[n].file_id, streams[n].name, first, sizeof first, NULL, 1,
                                &streams[n].file_start, &streams[n].file_size, &streams[n].file_pos);
    } else {
        adxFileReadWithCallback(streams[n].file_id, streams[n].name, streams[n].raw[streams[n].half], STREAM_READ_SIZE, NULL, 1,
                                &streams[n].file_start, &streams[n].file_size, &streams[n].file_pos);
    }

    streams[n].loaded = 0;
    streams[n].used = 1;
    streams[n].age = age;
    for (int i = 0; i < STREAM_BLOCKS; i++) streams[n].pcm_state[i] = PCM_EMPTY;
    streams[n].filled[0] = STREAM_READ_SIZE;
    streams[n].filled[1] = 0;
    streams[n].pcm_in = 0;
    streams[n].pcm_out = 0;
    streams[n].changed = 1;
    streams[n].volume = 0;
    streams[n].pan_left = 0;
    streams[n].pan_right = 0;
    streams[n].ended = 0;
    streams[n].over[0] = streams[n].over[1] = 0;
    streams[n].state = STREAM_PLAYS;
    makeOlder();
    return n;
}

// PC 0x0040b520
int SoundStreams::start(int number, char *name, int file_id, u8 age)
{
    int n = open(number, name, file_id, age);

    if (n == -1) return -1;
    return n;
}

/* Hands volume and balance to DirectSound. `changed` is never set back to 0, so play calls this in every frame.

   PIECE_POLICEMEN, the policemen whom Henry hears through the hole in the wall (SD_EVENT_43 in ev_3ldk0_peeproom.c), is raised by 5 decibels each time.
   While it plays the game sets its volume again in every frame (adxVolumeControl), so it does not get louder and louder.

   Changed by hand after Konami's build, like SoundPack::setVolume: the jump behind `output == OUTPUT_3D` (0x40b59c) was replaced by two empty
   instructions. This is Konami's version. */
// PC-EDITED 0x0040b550
void SoundStreams::applyVolume(int n)
{
    int volume;

    if (streams[n].number == PIECE_POLICEMEN) {
        streams[n].volume += 500;
        if (streams[n].volume > 0) streams[n].volume = 0;
    }

    volume = streams[n].volume;
#ifdef GOG_EDITS                        /* a fifth as loud, whatever the output is set to */
    volume = volumeLower(volume);
#else
    if (output == OUTPUT_3D) volume = volumeLower(volume);
#endif
    streams[n].buffer->SetVolume(volume);

    if (output) {
        if (streams[n].pan_left >= -15 && streams[n].pan_left <= 15 && streams[n].pan_right >= -15 && streams[n].pan_right <= 15)
            streams[n].buffer->SetPan(streams[n].pan_left * 666);
    }
}

/* Meant for data that do not come in time: all blocks are empty. That never happens: checkBlock empties only the block at pcm_out, and pcm_out does not
   go on before that one is full again. DirectSound plays the old blocks once more then. */
// PC 0x0040b630
void SoundStreams::checkRunsOut(int n)
{
    if (streams[n].state == STREAM_PLAYS) {
        char sum = 0;

        for (int i = 0; i < STREAM_BLOCKS; i++) sum += streams[n].pcm_state[i];
        if (sum == 0) streams[n].state = STREAM_RUNS_OUT;
    }
}

/* How much of the first reading can be decoded: all of a short piece, else whole pairs of frames. move: the next reading begins at what is left. */
// PC 0x0040b680
void SoundStreams::setFilled(int n, char move)
{
    u32 size = streams[n].length + STREAM_HEAD_SIZE;

    if (streams[n].step == STREAM_NEW) {
        if (size < STREAM_READ_SIZE) {
            streams[n].filled[streams[n].half] = size;
        } else {
            streams[n].filled[streams[n].half] = STREAM_READ_SIZE - (STREAM_READ_SIZE - streams[n].head_size) % (2 * FRAME_SIZE);
            if (move) streams[n].file_pos -= (STREAM_READ_SIZE - streams[n].head_size) % (2 * FRAME_SIZE);
        }
    } else {
        if (size < STREAM_READ_SIZE) {
            streams[n].filled[streams[n].half] = size;
        } else {
            streams[n].filled[streams[n].half] = STREAM_READ_SIZE - (STREAM_READ_SIZE - streams[n].start[streams[n].half]) % (2 * FRAME_SIZE);
            if (move) streams[n].file_pos -= (STREAM_READ_SIZE - streams[n].start[streams[n].half]) % (2 * FRAME_SIZE);
        }
    }
}

/* Decodes what has been read. Returns 1 while the first reading is under way, else what decode returns: 0 if readNext is to be called. The -1 is never
   returned, as readHead always gives 12. */
// PC 0x0040b780
int SoundStreams::process(int n)
{
    int pos;

    /* a new stream has to wait until nothing at all is being read, the game's own files too */
    if (adxFileReadWaitAll(1)) streams[n].loaded = 1;
    else if (streams[n].step < STREAM_READ) return 1;

    /* From `first` into the two halves of raw. The second half goes back by the few bytes that the first could not use. */
    if (streams[n].half == HALF_IN_FIRST) {
        streams[n].half = 0;
        first_busy = 0;
        memCopyFast(streams[n].raw[0], first, STREAM_READ_SIZE);
        pos = readHead(n);
        if (pos == -1) return -1;
        setFilled(n, 0);
        streams[n].start[0] = pos;
        streams[n].step = STREAM_READ;
        if (streams[n].length - FIRST_HALF_DATA > 0) {
            memCopyFast(streams[n].raw[1], first + STREAM_READ_SIZE - FIRST_HALF_REST, STREAM_READ_SIZE);
            streams[n].start[1] = 0;
            if (streams[n].length - FIRST_HALF_DATA >= STREAM_READ_SIZE) {
                streams[n].filled[1] = FIRST_HALF_DATA;                         /* as many pairs again */
                streams[n].file_pos -= FIRST_HALF_REST + (STREAM_READ_SIZE - FIRST_HALF_DATA);      /* 28 bytes are left over */
            } else {
                streams[n].filled[1] = streams[n].length - FIRST_HALF_DATA;
            }
        }
    }

    if (streams[n].filled[streams[n].half] > 0) {
        if (streams[n].step == STREAM_NEW) {
            pos = readHead(n);
            if (pos == -1) return -1;
            setFilled(n, 1);
            return decode(n, pos);
        }
        if (streams[n].step < STREAM_READ) setFilled(n, 1);
        return decode(n, streams[n].start[streams[n].half]);
    }
    return 0;
}

/* Sends what is decoded to DirectSound and lets it play. Always returns 0, as createBuffer and sendBlocks do. */
// PC 0x0040b930
int SoundStreams::play(int n)
{
    int result;
    DWORD status;

    if (streams[n].step == STREAM_READ) {
        if (!streams[n].buffer) {
            result = createBuffer(n);
            if (result == -1) return result;
        }

        if (streams[n].changed) applyVolume(n);
        checkRunsOut(n);
        result = sendBlocks(n);

        streams[n].buffer->GetStatus(&status);
        if (!(status & DSBSTATUS_PLAYING)) streams[n].buffer->Play(0, 0, DSBPLAY_LOOPING);
        return result;
    }
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
