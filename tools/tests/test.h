/* What every test needs: see run.py. Included last, after the game's source file. */
#define CHECK(n, condition) if (!(condition)) return n
#define NEAR(a, b) ((a) - (b) < 0.0001f && (b) - (a) < 0.0001f)
#ifdef __cplusplus
extern "C" {
#endif
int _fltused = 0;                               /* the compiler asks for it as soon as a file uses floating point */
int test(void);
__declspec(dllimport) void __stdcall ExitProcess(unsigned int code);
void start(void) { ExitProcess(test()); }       /* the program begins here */
#pragma function(memset, memcpy)
void *__cdecl memset(void *dst, int c, unsigned int n) { char *d = (char *)dst; while (n--) *d++ = (char)c; return dst; }
void *__cdecl memcpy(void *dst, const void *src, unsigned int n) { char *d = (char *)dst; const char *s = (const char *)src; while (n--) *d++ = *s++; return dst; }
#ifdef __cplusplus
}
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
