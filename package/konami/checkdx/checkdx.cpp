/* checkdx.dll: makes the first object of DirectX 8 for whoever asks: Direct3D, DirectInput, or the identifier of the usual sound device.

   It is a library of its own because Windows refuses to load a program that names d3d8.dll or dinput8.dll in its imports when they are missing.
   CheckSpec.dll, which has to say whether DirectX is there, names neither. It loads this file with LoadLibrary, and where DirectX 8 is missing only
   that fails (createByCheckdx in CheckSpec.cpp). */
#include "stdafx.h"
#include <mmsystem.h>
#include <d3d8.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <dsound.h>

#pragma comment(lib, "d3d8.lib")
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dsound.lib")
#pragma comment(lib, "dxguid.lib")

#define EXPORT extern "C" __declspec(dllexport)

// PC 0x10001000
BOOL APIENTRY DllMain(HANDLE module, DWORD reason, LPVOID reserved)
{
    return TRUE;
}

/* Returns Direct3D 8, or NULL. The caller releases it. */
// PC 0x10001010
EXPORT IDirect3D8 *CreateD3D()
{
    return Direct3DCreate8(D3D_SDK_VERSION);
}

/* Returns DirectInput 8, or NULL. The caller releases it. */
// PC 0x10001020
EXPORT IDirectInput8 *CreateDI()
{
    IDirectInput8 *input = NULL;
    DirectInput8Create(GetModuleHandle(NULL), DIRECTINPUT_VERSION, IID_IDirectInput8, (void **)&input, NULL);
    return input;
}

/* Returns the identifier of the device that plays sound when no other is chosen. All zeros: there is none. It stands in this library's memory, so
   it is gone when the library is freed. */
// PC 0x10001050
EXPORT GUID *GetDSDeviceID()
{
    GUID usual = DSDEVID_DefaultPlayback;
    static GUID id = GUID_NULL;

    GetDeviceID(&usual, &id);
    return &id;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
