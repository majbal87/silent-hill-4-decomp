/* pc/sound/sound_stream.cpp: music, long noises, voices and the sound of demos, read from the packed files in demo\ while they play. SoundEngine starts
   them as tracks and calls checkBlock, process, readNext and play for each in every frame.

   The way of the data: a reading fills one half of raw[2], packed. decode unpacks it into pcm, four blocks that are used in turn (pcm_in), and
   sendBlocks hands each full block to the stream of DirectSound as a packet (pcm_out). DirectSound says in packet_status when it has played a
   packet; checkBlock then makes the block empty again. While one half is decoded, the other is read; a half lasts nearly 8 seconds with two
   channels at 48000 samples a second.

   A new stream begins with a reading of double length into `first`, which all streams share; if another stream is using that, with a normal one.

   The data are packed like CRI's ADX, which the PS2 version used: each sample is predicted from the two before it, and only the error is stored, in 4
   bits. A frame, 13 bytes, gives 16 samples of one channel; with two channels their frames take turns.

   XBOX: the class is the PC's without its DirectSound member, and a stream's `buffer` is a stream of DirectSound, where the PC fills a ring
   buffer. The functions stand in the Xbox program's order. */
#include <math.h>
#include <string.h>
#include "pc_sound.h"
extern "C" {
#include "sys_sound.h"
}

/* packed bytes that fill one block of pcm; twice as many if only one of two channels is put out */
#define BLOCK_PACKED (STREAM_BLOCK_SIZE / (FRAME_SAMPLES * 2) * FRAME_SIZE)

/* SoundStreams::first: behind the head, its first half holds 23630 whole pairs of frames, and some bytes of the next pair */
#define FIRST_HALF_DATA ((STREAM_READ_SIZE - STREAM_HEAD_SIZE) / (2 * FRAME_SIZE) * (2 * FRAME_SIZE))
#define FIRST_HALF_REST ((STREAM_READ_SIZE - STREAM_HEAD_SIZE) % (2 * FRAME_SIZE))

#define AGE_MAX 0x80                    /* SoundStream::age counts no further */
#define HALF_IN_FIRST 2                 /* SoundStream::half: the data are still in SoundStreams::first */

// XBOX 0x00017690 PC 0x0040a500
SoundStreams::SoundStreams()
{
    for (int i = 0; i < STREAMS; i++) {
        streams[i].used = 0;
        streams[i].age = AGE_MAX;
        streams[i].buffer = NULL;
    }
    first_busy = 0;
}

// XBOX 0x000176c0 PC 0x0040a530
void SoundStreams::setOutput(int output) { this->output = output; }
/* setDirectSound (PC 0x0040a540) is not in the Xbox program: the class has no DirectSound member there (find, at 0x176d0, has every field
   4 bytes lower), and setOutput at 0x176c0 is followed directly by find. */

/* Looks for a stream for this piece. Returns 1 if one still knows the piece (it has been closed with keep_number, or is even playing it), and gives
   it in n. Returns 0 if not; then n is the free stream that has not been used for the longest time, or STREAMS if none is free. */
// XBOX 0x000176d0 PC 0x0040a550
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

// XBOX 0x00017740 PC 0x0040a650
void SoundStreams::makeOlder()
{
    for (int i = 0; i < STREAMS; i++) {
        if (!streams[i].used && streams[i].age < AGE_MAX) streams[i].age++;
    }
}

/* Makes the stream of DirectSound for stream n: plain sound of 16 bits with the piece's channels and rate. With six speakers it goes to all
   six; else a piece of two channels goes to the front left and right, and one of one channel is left to the library's own choice. Returns -1
   if DirectSound does not make it, else 0. */
// XBOX 0x000177c0 PC 0x0040a6d0
int SoundStreams::createBuffer(char n)
{
    DsMixBins bins;
    DsMixBinVolume front[2];
    WAVEFORMATEX format;
    DsMixBinVolume six[6];

    XAudioCreatePcmFormat((WORD)streams[n].channels, streams[n].rate, 16, &format);
    DsStreamDesc desc = { 0 };
    desc.format = &format;
    desc.max_packets = 9;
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
    if (output == OUTPUT_SURROUND) {
        bins.count = 6;
        bins.pairs = six;
        desc.bins = &bins;
    } else if (streams[n].channels == 2) {
        bins.count = 2;
        bins.pairs = front;
        front[0].bin = DSMIXBIN_FRONT_LEFT;
        front[0].volume = 0;
        front[1].bin = DSMIXBIN_FRONT_RIGHT;
        front[1].volume = 0;
        desc.bins = &bins;
    }
    return FAILED(DirectSoundCreateStream(&desc, &streams[n].buffer)) ? -1 : 0;
}

/* The 12 bytes in front of each piece: channels (1 byte), samples per second (2), length of the packed data (4), 1 if it loops (1), where in the
   data the loop begins (4). Returns their number, which is where the data begin. */
// XBOX 0x000178e0 PC 0x0040a7c0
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
// XBOX 0x000179a0 PC 0x0040a880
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

/* Unpacks from raw[half] + pos on until no block is empty or the half is used up; in the second case it goes over to the other half if a reading into
   that has been ordered. A block is handed on as full even when the half ended in it; pcm_filled says how much it holds.

   Returns 0 if the other half may be read now (readNext looks whether it is empty), 1 if there is nothing to read: the other half is full already, or
   the piece has ended. XBOX: the PC's parts for mono output and for a block that is filled in two goes are not there, and the last block is not
   filled up with silence. */
// XBOX 0x00017a80 PC 0x0040a960
int SoundStreams::decode(int n, u32 pos)
{
    int i, to;
    u32 size;
    u8 left[FRAME_SAMPLES * 4];         /* a frame of each channel */
    u8 *right = left + FRAME_SAMPLES * 2;

    for (i = 0; i < STREAM_BLOCKS; i++) {
        if (streams[n].pcm_state[i] == PCM_EMPTY) break;
    }
    if (i == STREAM_BLOCKS) return 0;

    while (streams[n].pcm_state[streams[n].pcm_in] == PCM_EMPTY) {
        if (pos >= streams[n].filled[streams[n].half]) break;

        /* size: how many packed bytes to take, no more than fit into the block */
        if (pos + BLOCK_PACKED <= streams[n].filled[streams[n].half]) size = BLOCK_PACKED;
        else size = streams[n].filled[streams[n].half] - pos;
        to = streams[n].pcm_in * STREAM_BLOCK_SIZE;

        if (streams[n].channels == 1) {
            for (u32 k = 0; k < size; k += FRAME_SIZE) {
                decodeFrame(&streams[n].pcm[to], streams[n].raw[streams[n].half] + pos);
                to += FRAME_SAMPLES * 2;
                pos += FRAME_SIZE;
            }
        } else if (streams[n].channels == 2) {
            for (u32 k = 0; k < size; k += 2 * FRAME_SIZE) {
                decodeFrame(left, streams[n].raw[streams[n].half] + pos);
                decodeFrame(right, streams[n].raw[streams[n].half] + pos + FRAME_SIZE);
                for (int j = 0; j < FRAME_SAMPLES; j++) {
                    streams[n].pcm[to + j * 4] = left[j * 2];
                    streams[n].pcm[to + j * 4 + 1] = left[j * 2 + 1];
                    streams[n].pcm[to + j * 4 + 2] = right[j * 2];
                    streams[n].pcm[to + j * 4 + 3] = right[j * 2 + 1];
                }
                to += FRAME_SAMPLES * 4;
                pos += 2 * FRAME_SIZE;
            }
        }

        streams[n].pcm_filled[streams[n].pcm_in] = to - streams[n].pcm_in * STREAM_BLOCK_SIZE;
        streams[n].pcm_state[streams[n].pcm_in] = PCM_FULL;
        streams[n].pcm_in = (streams[n].pcm_in + 1) % STREAM_BLOCKS;
    }

    streams[n].start[streams[n].half] = pos;
    streams[n].step = STREAM_READ;
    if (pos >= streams[n].filled[streams[n].half]) {
        if (streams[n].ended == 1) return 1;

        /* The other half. `loaded` has been 1 since the first reading was done, so nobody makes sure that this half has arrived. As a rule there were
           nearly 8 seconds for it, but less if the half before was the short end of a piece that loops. */
        if (streams[n].filled[1 - streams[n].half] > 0 && streams[n].loaded) {
            streams[n].half = 1 - streams[n].half;
            streams[n].filled[1 - streams[n].half] = 0;
        }
    }
    if (!streams[n].ended && streams[n].filled[1 - streams[n].half] == 0) return 0;
    return 1;
}

/* Orders the next reading, into the half that is not being decoded, if that is empty. At the end of the data a piece that loops goes on at its loop
   point; for any other `ended` is set. Readings begin at whole sectors, so the first bytes of a half may be ones that are not needed: start[] skips
   them. XBOX: the sector's size is asked from the system each time, and each order is counted in adx_stream_reads (adx_file.c). */
// XBOX 0x00017d60 PC 0x0040ade0
void SoundStreams::readNext(int n)
{
    u32 rest, data, size;

    if (streams[n].filled[1 - streams[n].half] > 0) return;

    /* where to go on */
    data = streams[n].file_start + streams[n].head_size;
    if (streams[n].file_pos >= data + streams[n].length) {
        if (streams[n].loop == 1) {
            streams[n].file_pos = streams[n].head_size + streams[n].file_start + streams[n].loop_start;
            streams[n].start[1 - streams[n].half] = streams[n].file_pos % XGetDiskSectorSizeA("d:\\");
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
    rest = streams[n].file_pos % XGetDiskSectorSizeA("d:\\");
    streams[n].file_pos -= rest;
    streams[n].start[1 - streams[n].half] += rest;
    streams[n].filled[1 - streams[n].half] += rest;
    if (streams[n].filled[1 - streams[n].half] > STREAM_READ_SIZE) streams[n].filled[1 - streams[n].half] = STREAM_READ_SIZE;

    /* only whole pairs of frames are decoded */
    rest = (streams[n].filled[1 - streams[n].half] - streams[n].start[1 - streams[n].half]) % (2 * FRAME_SIZE);
    streams[n].over[1 - streams[n].half] = rest;
    streams[n].filled[1 - streams[n].half] -= rest;

    size = streams[n].filled[1 - streams[n].half];
    size = (size + XGetDiskSectorSizeA("d:\\") - 1) & ~(XGetDiskSectorSizeA("d:\\") - 1);
    adx_stream_reads++;
    adxFileReadWithCallback(streams[n].file_id, streams[n].name, streams[n].raw[1 - streams[n].half], size, adxFileStreamReadEnd, 1,
                            &streams[n].file_start, &streams[n].file_size, &streams[n].file_pos);
}

/* Hands all blocks that are full to DirectSound, each as a packet. Then asks DirectSound how the stream stands: if it has played all it was
   given, and the piece does not loop and has been read to its end, the stream is over. Returns 1 then, -1 if DirectSound does not take a
   packet, else 0. */
// XBOX 0x00017fe0 PC 0x0040b030
int SoundStreams::sendBlocks(int n)
{
    DsPacket packet;
    DWORD status;

    while (streams[n].pcm_state[streams[n].pcm_out] == PCM_FULL) {
        streams[n].packet_status[streams[n].pcm_out] = 0;
        ZeroMemory(&packet, sizeof(packet));
        packet.data = &streams[n].pcm[streams[n].pcm_out * STREAM_BLOCK_SIZE];
        packet.bytes = streams[n].pcm_filled[streams[n].pcm_out];
        packet.status = &streams[n].packet_status[streams[n].pcm_out];
        if (FAILED(streams[n].buffer->Process(&packet, NULL))) return -1;
        streams[n].pcm_state[streams[n].pcm_out] = PCM_PLAYS;
        streams[n].pcm_out = (streams[n].pcm_out + 1) % STREAM_BLOCKS;
        streams[n].state = STREAM_PLAYS;
    }

    streams[n].buffer->GetStatus(&status);
    if ((status & STREAM_STATUS_STARVED) && !streams[n].loop && streams[n].ended == 1) {
        streams[n].state = STREAM_OVER;
        return 1;
    }
    return 0;
}

/* A block that DirectSound has played is empty again. XBOX: the PC asks where its ring buffer is being played; here DirectSound has written
   into packet_status what became of each packet, and anything but "not yet" counts as played. */
// XBOX 0x00018140 PC 0x0040b1a0
void SoundStreams::checkBlock(int n)
{
    for (int i = 0; i < STREAM_BLOCKS; i++) {
        if (streams[n].pcm_state[i] == PCM_PLAYS && streams[n].packet_status[i] != PACKET_STATUS_PENDING) streams[n].pcm_state[i] = PCM_EMPTY;
    }
}

/* volume: hundredths of a decibel, 0 the loudest. applyVolume hands it to DirectSound. */
// XBOX 0x00018190 PC 0x0040b2d0
void SoundStreams::setVolume(int n, int volume)
{
    streams[n].changed = 1;
    streams[n].volume = volume;
}

/* -15 (left) to 15 (right) for each channel, but only `left` is used, for the whole stream. If one of them is anything else, like
   SD_PAN_AS_RECORDED, the balance stays as it is. */
// XBOX 0x000181b0 PC 0x0040b2f0
void SoundStreams::setPan(int n, int left, int right)
{
    streams[n].changed = 1;
    streams[n].pan_left = left;
    streams[n].pan_right = right;
}

// XBOX 0x000181e0 PC 0x0040b320
int SoundStreams::getState(int n) { return streams[n].state; }

/* Takes a stream for piece `number`, file_id of the packed file `name`, and orders its first reading. If a stream still knows the piece (find), its
   place in the file need not be looked up again. age: how long the stream counts as unused, always 0. Returns the stream, or -1 if none is free.

   BUG (original), hardly to be noticed: if a stream is closed before its data in `first` have been used (process), first_busy stays 1, and from then on
   every piece begins with a reading of normal length. */
// XBOX 0x00018200 PC 0x0040b340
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
        streams[n].start[streams[n].half] = streams[n].file_pos % XGetDiskSectorSizeA("d:\\");
        streams[n].file_pos -= streams[n].start[streams[n].half];
        streams[n].step = STREAM_AGAIN;
    }

    /* PIECE_FOREST_NOISE plays in the forest together with the music, see SoundEngine::exec; it leaves `first` to that */
    if (!first_busy && streams[n].number != PIECE_FOREST_NOISE) {
        streams[n].half = HALF_IN_FIRST;
        first_busy = 1;
        adx_stream_reads++;
        adxFileReadWithCallback(streams[n].file_id, streams[n].name, first, sizeof first, adxFileStreamReadEnd, 1,
                                &streams[n].file_start, &streams[n].file_size, &streams[n].file_pos);
    } else {
        adx_stream_reads++;
        adxFileReadWithCallback(streams[n].file_id, streams[n].name, streams[n].raw[streams[n].half], STREAM_READ_SIZE, adxFileStreamReadEnd, 1,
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

// XBOX 0x00018410 PC 0x0040b520
int SoundStreams::start(int number, char *name, int file_id, u8 age)
{
    int n = open(number, name, file_id, age);

    if (n == -1) return -1;
    return n;
}

/* XBOX only; the name is ours. How a piece is spread over six speakers (applyVolume), by its number among all files (PIECE_...):
   SPREAD_MUSIC the first 64 of bgm.sh4; SPREAD_VOICE the rest of bgm.sh4 and number 216 of se.sh4; SPREAD_DEMO the pieces of a stage's
   file from a number on that differs from file to file, which are the sound of its demos; SPREAD_RL55 number 55 of rl.sh4;
   SPREAD_FRONT number 78 of se.sh4; SPREAD_ALL everything else. What the pieces are is a guess from their places in the files.
   The ten ranges are those of bd, cm, fr, gt, hs, ie, ls, mz, rl and sb.sh4 (SoundEngine::stageFileBase). */
// XBOX 0x00018440
int SoundStreams::spreadOf(int number)
{
    if (number < PIECE_BGM(64)) return SPREAD_MUSIC;
    if (number < PIECE_SE(0)) return SPREAD_VOICE;
    if (number == PIECE_SE(216)) return SPREAD_VOICE;
    if (number == PIECE_RL(55)) return SPREAD_RL55;
    if (number > PIECE_BD(40) && number < PIECE_CM(0)) return SPREAD_DEMO;
    if (number > PIECE_CM(26) && number < PIECE_FR(0)) return SPREAD_DEMO;
    if (number > PIECE_FR(64) && number < PIECE_GT(0)) return SPREAD_DEMO;
    if (number > PIECE_GT(0) && number < PIECE_HS(0)) return SPREAD_DEMO;
    if (number > PIECE_HS(21) && number < PIECE_IE(0)) return SPREAD_DEMO;
    if (number > PIECE_IE(10) && number < PIECE_LS(0)) return SPREAD_DEMO;
    if (number > PIECE_LS(2) && number < PIECE_MZ(0)) return SPREAD_DEMO;
    if (number > PIECE_MZ(33) && number < PIECE_RL(0)) return SPREAD_DEMO;
    if (number > PIECE_RL(27) && number < PIECE_SB(0)) return SPREAD_DEMO;
    if (number > PIECE_SB(30) && number < PIECE_SB(10000)) return SPREAD_DEMO;
    if (number == PIECE_SE(78)) return SPREAD_FRONT;
    return SPREAD_ALL;
}

/* Data that do not come in time: all blocks are empty while the stream should play. */
// XBOX 0x00018520 PC 0x0040b630
void SoundStreams::checkRunsOut(int n)
{
    if (streams[n].state == STREAM_PLAYS) {
        char sum = 0;

        for (int i = 0; i < STREAM_BLOCKS; i++) sum += streams[n].pcm_state[i];
        if (sum == 0) streams[n].state = STREAM_RUNS_OUT;
    }
}

/* How much of the first reading can be decoded: all of a short piece, else whole pairs of frames. move: the next reading begins at what is left. */
// XBOX 0x00018570 PC 0x0040b680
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

/* Returns false if there is no stream of DirectSound yet: the piece has not begun to sound. */
// XBOX 0x00018670 PC 0x0040b120
bool SoundStreams::pause(int n)
{
    if (streams[n].buffer) {
        streams[n].buffer->Pause(1);
        return true;
    }
    return false;
}

// XBOX 0x000186a0 PC 0x0040b160
void SoundStreams::resume(int n)
{
    streams[n].buffer->Pause(0);
}

/* Stops a stream and sets it free. With keep_number it still knows its piece, and find gives it back when the same one is asked for again.
   XBOX: what DirectSound still holds is thrown away, and the game waits here, asking again and again, until DirectSound says it plays no more. */
// XBOX 0x000186c0 PC 0x0040b260
void SoundStreams::close(int n, char keep_number)
{
    DWORD status;

    if (streams[n].buffer) {
        streams[n].buffer->FlushEx(0, 1);
        do {
            streams[n].buffer->GetStatus(&status);
        } while (status & STREAM_STATUS_PLAYING);
        streams[n].buffer->Release();
        streams[n].buffer = NULL;
    }

    streams[n].used = 0;
    if (!keep_number) streams[n].number = -1;
}

/* Decodes what has been read. Returns 1 while the first reading is under way, else what decode returns: 0 if readNext is to be called. The -1 is never
   returned, as readHead always gives 12. */
// XBOX 0x00018740 PC 0x0040b780
int SoundStreams::process(int n)
{
    int pos;

    /* a new stream has to wait until none of the streams' readings is under way. XBOX: the PC waits for the game's own files too */
    if (adxFileStreamReadWaitAll(1)) streams[n].loaded = 1;
    else if (streams[n].step < STREAM_READ) return 1;

    /* From `first` into the two halves of raw. The second half goes back by the few bytes that the first could not use. */
    if (streams[n].half == HALF_IN_FIRST) {
        streams[n].half = 0;
        first_busy = 0;
        memcpy(streams[n].raw[0], first, STREAM_READ_SIZE);
        pos = readHead(n);
        if (pos == -1) return -1;
        setFilled(n, 0);
        streams[n].start[0] = pos;
        streams[n].step = STREAM_READ;
        if (streams[n].length - FIRST_HALF_DATA > 0) {
            memcpy(streams[n].raw[1], first + STREAM_READ_SIZE - FIRST_HALF_REST, STREAM_READ_SIZE);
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

/* Hands volume and balance to DirectSound. volume: hundredths of a decibel; pan_left: -15 (left) to 15 (right), 0 or SD_PAN_AS_RECORDED:
   the middle. v is the volume as a share of full volume; left and right get v less and more the fifteenth part of it for each step of pan_left,
   between a thousandth and 1.
   - Front left and right alone, unless there are six speakers; a piece of one channel then gets its volume without a balance.
   - Six speakers: by spreadOf. level[2] to level[7] are shares for the centre and the rear speakers: 0.15 of left and right together, of left,
     of right; 0.025 of both together; a fifth of left, of right. The subwoofer is silent for every piece that spreadOf gives a share of its
     own. For all others (SPREAD_ALL) the centre gets the louder side's level, and the subwoofer and the two rear speakers get two thirds
     of the decibels of the louder side, of left and of right: closer to 0, so louder than the front.

   PIECE_POLICEMEN, the policemen whom Henry hears through the hole in the wall (SD_EVENT_43 in ev_3ldk0_peeproom.c), is raised by 5 decibels each time.
   While it plays the game sets its volume again in every frame (adxVolumeControl), so it does not get louder and louder. */
// MATCH: SetMixBinVolumes at the end of both parts; once behind them, eleven instructions take other registers.
// XBOX 0x00018900 PC 0x0040b550
void SoundStreams::applyVolume(int n)
{
    DsMixBins bins;
    DsMixBinVolume front[2];
    float level[8];
    DsMixBinVolume six[6];
    int spread;
    float d;

    if (streams[n].number == PIECE_POLICEMEN) {
        streams[n].volume += 500;
        if (streams[n].volume > 0) streams[n].volume = 0;
    }
    streams[n].changed = 0;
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

    if (output == OUTPUT_SURROUND) {
        if (streams[n].pan_left == SD_PAN_AS_RECORDED || streams[n].pan_right == SD_PAN_AS_RECORDED ||
            (streams[n].pan_left == 0 && streams[n].pan_right == 0)) {
            streams[n].pan_right = 0;
            streams[n].pan_left = 0;
        }
        level[1] = powf(10.0f, streams[n].volume * 0.0005f);
        d = streams[n].pan_left * level[1] * (1.0f / 15.0f);
        level[0] = level[1] - d;
        level[1] = d + level[1];
        if (level[0] > 1.0f) level[0] = 1.0f;
        else if (level[0] < 0.001f) level[0] = 0.001f;
        if (level[1] > 1.0f) level[1] = 1.0f;
        else if (level[1] < 0.001f) level[1] = 0.001f;
        level[2] = (level[0] + level[1]) * 0.15f;
        level[3] = level[0] * 0.15f;
        level[4] = level[1] * 0.15f;
        level[5] = (level[0] + level[1]) * 0.025f;
        level[6] = level[0] * 0.2f;
        level[7] = level[1] * 0.2f;
        if (level[2] < 0.001f) level[2] = 0.001f;
        if (level[3] < 0.001f) level[3] = 0.001f;
        if (level[4] < 0.001f) level[4] = 0.001f;
        if (level[5] < 0.001f) level[5] = 0.001f;
        if (level[6] < 0.001f) level[6] = 0.001f;
        if (level[7] < 0.001f) level[7] = 0.001f;
        bins.pairs = six;
        bins.count = 6;
        level[0] = log10f(level[0]) * 2000.0f;
        level[1] = log10f(level[1]) * 2000.0f;

        spread = spreadOf(streams[n].number);
        if (spread == SPREAD_VOICE) {
            level[5] = log10f(level[5]) * 2000.0f;
            six[0].volume = (int)level[0];
            six[1].volume = (int)level[1];
            six[2].volume = level[0] > level[1] ? (int)level[0] : (int)level[1];
            six[3].volume = SILENCE;
            six[4].volume = (int)level[5];
            six[5].volume = (int)level[5];
        } else if (spread == SPREAD_DEMO) {
            level[2] = log10f(level[2]) * 2000.0f;
            level[3] = log10f(level[3]) * 2000.0f;
            level[4] = log10f(level[4]) * 2000.0f;
            six[0].volume = (int)level[0];
            six[1].volume = (int)level[1];
            six[2].volume = (int)level[2];
            six[3].volume = SILENCE;
            six[4].volume = (int)level[3];
            six[5].volume = (int)level[4];
        } else if (spread == SPREAD_RL55) {
            level[2] = log10f(level[2]) * 2000.0f;
            level[5] = log10f(level[5]) * 2000.0f;
            six[0].volume = (int)level[0];
            six[1].volume = (int)level[1];
            six[2].volume = (int)level[2];
            six[3].volume = SILENCE;
            six[4].volume = (int)level[5];
            six[5].volume = (int)level[5];
        } else if (spread == SPREAD_MUSIC) {
            level[5] = log10f(level[5]) * 2000.0f;
            level[6] = log10f(level[6]) * 2000.0f;
            level[7] = log10f(level[7]) * 2000.0f;
            six[0].volume = (int)level[0];
            six[1].volume = (int)level[1];
            six[2].volume = (int)level[5];
            six[3].volume = SILENCE;
            six[4].volume = (int)level[6];
            six[5].volume = (int)level[7];
        } else if (spread == SPREAD_FRONT) {
            six[0].volume = (int)level[0];
            six[1].volume = (int)level[1];
            six[2].volume = level[0] > level[1] ? (int)level[0] : (int)level[1];
            six[3].volume = SILENCE;
            six[4].volume = SILENCE;
            six[5].volume = SILENCE;
        } else {
            /* here the numbers are decibels already: two thirds of them is louder, not quieter */
            six[0].volume = (int)level[0];
            six[1].volume = (int)level[1];
            six[2].volume = level[0] > level[1] ? (int)level[0] : (int)level[1];
            six[3].volume = level[0] > level[1] ? (int)(level[0] * (2.0f / 3.0f)) : (int)(level[1] * (2.0f / 3.0f));
            six[4].volume = (int)(level[0] * (2.0f / 3.0f));
            six[5].volume = (int)(level[1] * (2.0f / 3.0f));
        }
        streams[n].buffer->SetMixBinVolumes(&bins);
    } else {
        if (streams[n].channels == 1) {
            streams[n].buffer->SetVolume(streams[n].volume);
            return;
        }
        level[0] = level[1] = powf(10.0f, streams[n].volume * 0.0005f);
        if (!(streams[n].pan_left == SD_PAN_AS_RECORDED || streams[n].pan_right == SD_PAN_AS_RECORDED ||
              (streams[n].pan_left == 0 && streams[n].pan_right == 0))) {
            d = streams[n].pan_left * level[1] * (1.0f / 15.0f);
            level[0] = level[1] - d;
            level[1] = d + level[1];
            if (level[0] > 1.0f) level[0] = 1.0f;
            else if (level[0] < 0.001f) level[0] = 0.001f;
            if (level[1] > 1.0f) level[1] = 1.0f;
            else if (level[1] < 0.001f) level[1] = 0.001f;
        }
        bins.count = 2;
        bins.pairs = front;
        front[0].bin = DSMIXBIN_FRONT_LEFT;
        level[0] = log10f(level[0]) * 2000.0f;
        level[1] = log10f(level[1]) * 2000.0f;
        front[0].volume = (int)level[0];
        front[1].bin = DSMIXBIN_FRONT_RIGHT;
        front[1].volume = (int)level[1];
        streams[n].buffer->SetMixBinVolumes(&bins);
    }
}

/* Once a frame for a stream that plays: makes the stream of DirectSound when the first data are decoded, hands on a changed volume, and sends
   what is decoded. Returns what sendBlocks returns, or -1 if there is no stream of DirectSound to be had; 0 while nothing has been decoded. */
// XBOX 0x00018ee0 PC 0x0040b930
int SoundStreams::play(int n)
{
    if (streams[n].step == STREAM_READ) {
        if (!streams[n].buffer) {
            if (createBuffer(n) == -1) return -1;
        }
        if (streams[n].changed) applyVolume(n);
        checkRunsOut(n);
        return sendBlocks(n);
    }
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
