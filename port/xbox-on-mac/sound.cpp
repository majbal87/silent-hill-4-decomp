/* The Xbox's sound without a sound: voices and streams can be made, and whatever is played is over at once. The game reads its songs and effects from the disc all the same. The other functions: nothing.c. */
#include "xbox_dsound.h"

struct SilentStream : IDirectSoundStream {
    ULONG AddRef() { return 1; }
    ULONG Release() { delete this; return 0; }
    HRESULT GetInfo(void *info) { return S_OK; }
    HRESULT GetStatus(DWORD *status) { *status = 0; return S_OK; }
    HRESULT Process(const DsPacket *in, const DsPacket *out) { if (in && in->status) *in->status = 0; return S_OK; }          /* played: the game may use the packet again */
    HRESULT Discontinuity() { return S_OK; }
    HRESULT Flush() { return S_OK; }
};
static int device, voice;
extern "C" {
HRESULT DirectSoundCreate(void *which, IDirectSound **sound, void *unused) { *sound = (IDirectSound *)&device; return S_OK; }
HRESULT DirectSoundCreateBuffer(const DsBufferDesc *desc, IDirectSoundBuffer **buffer) { *buffer = (IDirectSoundBuffer *)&voice; return S_OK; }
HRESULT DirectSoundCreateStream(const DsStreamDesc *desc, IDirectSoundStream **stream) { *stream = new SilentStream; return S_OK; }
HRESULT IDirectSoundBuffer_GetStatus(IDirectSoundBuffer *buffer, DWORD *status) { *status = 0; return S_OK; }
void XAudioCreatePcmFormat(WORD channels, DWORD per_second, WORD bits, WAVEFORMATEX *format)
{
    format->wFormatTag = WAVE_FORMAT_PCM; format->nChannels = channels; format->nSamplesPerSec = per_second; format->wBitsPerSample = bits; format->nBlockAlign = channels * bits / 8;
    format->nAvgBytesPerSec = per_second * format->nBlockAlign; format->cbSize = 0;
}
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
