/* Stand-in: the description of a sound, which xbox_dsound.h asks for */
#ifndef STANDIN_MMSYSTEM_H
#define STANDIN_MMSYSTEM_H
#include <windows.h>
#pragma pack(push, 1)
typedef struct { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign, wBitsPerSample, cbSize; } WAVEFORMATEX;
#pragma pack(pop)
#define WAVE_FORMAT_PCM 1
#endif
