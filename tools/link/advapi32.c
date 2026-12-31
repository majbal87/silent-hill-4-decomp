/* A stand-in for the part of Windows' ADVAPI32.dll that Microsoft's C++ compiler asks for when it writes a precompiled header, and that wibo
   does not have: a random number, by which the header is known again. Any number does; it leaves no trace in what is compiled.
   tools/link/libs.py builds it with the project's own compiler, in the folder where it builds strmbase.lib. */
int __stdcall CryptAcquireContextA(unsigned *provider, const char *container, const char *name, unsigned type, unsigned flags) { *provider = 1; return 1; }
int __stdcall CryptGenRandom(unsigned provider, unsigned length, unsigned char *buffer) { while (length) buffer[--length] = 0x5a; return 1; }
int __stdcall CryptReleaseContext(unsigned provider, unsigned flags) { return 1; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
