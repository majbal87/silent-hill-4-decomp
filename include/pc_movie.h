/* The PC version's films (0x4129f0 to 0x413ba9), through DirectShow. The game calls moviePlay (misc_movie.c); it sees only the first two functions.
   movie.cpp plays a film as a loop of its own: the game stands still meanwhile. movie_graph.cpp below it builds DirectShow's chain of
   filters; its last filter is Konami's own and puts each picture into one of two textures. There is no prototype for either.
   Both files are C++: the game's movieGraphOpen has the exception frame only a C++ function gets, so its caller is C++ too. */
#ifndef PC_MOVIE_H
#define PC_MOVIE_H
#include <windows.h>

/* ---------------------------------------------------------------- movie.cpp */
#ifdef __cplusplus
extern "C" {
#endif
int moviePlay(int no);                          /* 0x412ef0 0 to 13; comes back when the film is over or the player has skipped it. Always returns 0 */
void movieSetVolume(int volume);                /* 0x4129f0 in tenths of a decibel, 0 and below */
#ifdef __cplusplus
}

/* ---------------------------------------------------------------- movie_graph.cpp
   The functions that give back a HRESULT follow COM's calling convention. Konami may have had them as functions of the class. */
struct MovieGraph;                              /* 0x30 bytes */
MovieGraph *movieGraphNew(void);                                        /* 0x413ac0 */
HRESULT __stdcall movieGraphOpen(MovieGraph *movie, const char *path);  /* 0x413880 */
HRESULT __stdcall movieGraphDelete(MovieGraph *movie);                  /* 0x413b10 releases everything and frees the object */
HRESULT __stdcall movieGraphRun(MovieGraph *movie);                     /* 0x413090 */
HRESULT __stdcall movieGraphStop(MovieGraph *movie);                    /* 0x4130a0 */
HRESULT __stdcall movieGraphGetEvent(MovieGraph *movie, long *code);    /* 0x4130b0 the graph's next message, 0 if none */
int __stdcall movieGraphIsOver(MovieGraph *movie);                      /* 0x413110 */
void movieGraphSetVolume(MovieGraph *movie, long volume);               /* 0x413130 in hundredths of a decibel */
double movieGraphGetTime(MovieGraph *movie);                            /* 0x413150 seconds */
int movieGraphGetPicture(MovieGraph *movie, int wait);                  /* 0x413170 0, 1: that texture has a new picture; -1: none yet. If wait
                                                                           is above 0, the old one is given instead of -1 */
void movieGraphSetPictures(MovieGraph *movie, BYTE *pictures[2]);       /* 0x4131c0 where the last filter writes */
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
