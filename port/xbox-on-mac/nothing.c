/* The console's functions that only answer 0 here; at its end the program names those that were asked for. What each should do: xbox/include/xbox_d3d.h, xbox_dsound.h, xbox_xapi.h, xbox_xmv.h, and docs/xbox/sound.md. */
#include "trial.h"

/* gamepads, saved games, films, the console's menu */
NOTHING(XInitDevices) NOTHING(XInputClose) NOTHING(XInputGetCapabilities) NOTHING(XInputSetState)
NOTHING(XFindNextSaveGame) NOTHING(XFindClose) NOTHING(XCalculateSignatureUpdate) NOTHING(XCalculateSignatureEnd) NOTHING(XLaunchNewImageA)
NOTHING(XMVDecoder_CloseDecoder) NOTHING(XMVDecoder_GetAudioDescriptor) NOTHING(XMVDecoder_EnableAudioStream)

/* sound */
NOTHING(DirectSoundDoWork) NOTHING(DirectSoundUseFullHRTF) NOTHING(XAudioDownloadEffectsImage)
NOTHING(IDirectSound_SynchPlayback) NOTHING(IDirectSound_CommitDeferredSettings) NOTHING(IDirectSound_SetDopplerFactor) NOTHING(IDirectSound_SetRolloffFactor) NOTHING(IDirectSound_SetOrientation)
NOTHING(IDirectSound_SetPosition) NOTHING(IDirectSound_SetVelocity) NOTHING(IDirectSound_SetI3DL2Listener)
NOTHING(IDirectSoundBuffer_Release) NOTHING(IDirectSoundBuffer_SetBufferData) NOTHING(IDirectSoundBuffer_SetFormat) NOTHING(IDirectSoundBuffer_SetPlayRegion) NOTHING(IDirectSoundBuffer_SetLoopRegion)
NOTHING(IDirectSoundBuffer_PlayEx) NOTHING(IDirectSoundBuffer_Stop) NOTHING(IDirectSoundBuffer_Pause) NOTHING(IDirectSoundBuffer_SetVolume) NOTHING(IDirectSoundBuffer_SetMixBins)
NOTHING(IDirectSoundBuffer_SetMixBinVolumes) NOTHING(IDirectSoundBuffer_SetPosition) NOTHING(IDirectSoundBuffer_SetVelocity) NOTHING(IDirectSoundBuffer_SetMinDistance) NOTHING(IDirectSoundBuffer_SetMaxDistance)
NOTHING(IDirectSoundBuffer_SetRolloffFactor) NOTHING(IDirectSoundBuffer_SetDopplerFactor)
NOTHING(IDirectSoundStream_SetVolume) NOTHING(IDirectSoundStream_SetMixBinVolumes) NOTHING(IDirectSoundStream_Pause) NOTHING(IDirectSoundStream_FlushEx)

/* Direct3D: the device's settings that change nothing in this picture */
NOTHING(Direct3D_SetPushBufferSize) NOTHING(Direct3D_CheckDeviceFormat) NOTHING(D3DDevice_Reset) NOTHING(D3DDevice_SetSoftDisplayFilter) NOTHING(D3DDevice_SetFlickerFilter) NOTHING(D3DDevice_KickPushBuffer)
NOTHING(D3DDevice_EnableOverlay) NOTHING(D3DDevice_SetShaderConstantMode) NOTHING(D3DDevice_SetRenderState_Simple) NOTHING(D3DResource_Release) NOTHING(D3DResource_IsBusy) NOTHING(D3DResource_BlockUntilNotBusy)
NOTHING(D3DXCreateTextureFromFileInMemoryEx)
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
