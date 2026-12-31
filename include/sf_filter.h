/* sh4/sys/raster: the filters laid over the finished picture: fades, blur, noise, depth of field. Each function draws once, over what is on the
   screen, so it is called in every frame in which it is to be seen. The files draw with sf_2d.h. What asks for them in play, the curse and the noise, is in
   game_filter.h. On the PC some do nothing: contrast, the painted look, gray and sepia.
   Names are the developers' unless docs/our-names.tsv lists them. */
#ifndef SF_FILTER_H
#define SF_FILTER_H
#include "sh4.h"

/* the PS2's RGBAQ register, a color of 8 bits each (128: unchanged); Sony's macro */
#define SCE_GS_SET_RGBAQ(r, g, b, a, q) ((u64)(r) | ((u64)(g) << 8) | ((u64)(b) << 16) | ((u64)(a) << 24) | ((u64)(q) << 32))

/* ---------------------------------------------------------------- sf_filter.c: what the game calls
   depth: how strong, 0 to 128. sfFilterFadeRed is full at 64; the two EdgeBL draw a second time above 64. */

void sfFilterInit(void);
void sfFilterFadeBlack(int depth);
void sfFilterFadeWhite(int depth);
void sfFilterFadeRed(int depth);
void sfFilterFlash(int depth);                              /* a white flicker */
void sfFilterContrast(int depth);                           /* empty on the PC */
void sfFilterBloodEdgeBL(int depth);
void sfFilterColorEdgeBL(int r, int g, int b, int depth);
void sfFilterIllustrate(int r, int g, int b, int depth);    /* empty on the PC */
void sfFilterBlur(int depth);
void sfFilterBlurBL(int size, int depth);                   /* size 1 to 16: so many times smaller the picture is made in between; 4 counts as 2 */
void sfFilterSharp(int depth);
void sfFilterGrayscale(int depth);                          /* empty on the PC, like the next */
void sfFilterSepia(int depth);

/* ---------------------------------------------------------------- sf_filter_auto.c: a fade to black that goes on by itself
   0: the picture is clear, FADE_MAX: black. */

#define FADE_MAX 0x80                           /* a screen that is all dark */
void sfFilterAutoFadeSetCurrent(int depth);
void sfFilterAutoFadeSetTarget(int target, int speed);      /* speed: added in each frame */
void sfFilterAutoFade(void);                                /* one step; draws it */
int sfFilterAutoFadeCheckEnd(void);
int sfFilterAutoFadeCheckFadeNone(void);
int sfFilterAutoFadeCheckFadeMax(void);

/* ---------------------------------------------------------------- the files that draw
   sf_filter_blur.c, _contrast, _edge, _fade, _grayscale8, _illustrate, _mosaic, _noise, _sharp
   rgbaq: a color, made with SCE_GS_SET_RGBAQ; its alpha says how strong the filter is. */

typedef struct { u32 enable, op, src, dst; } pcBlend;       /* Direct3D's blending states (D3DRS_ALPHABLENDENABLE, BLENDOP, SRCBLEND, DESTBLEND) */
void sfFilterBlurPlus(u64 rgbaq);
void sfFilterEdgeBLLow(u64 rgbaq);
void sfFilterFadeColor(u64 alpha, u64 rgbaq);               /* alpha: ALPHA_... */
void sfFilterFadeColorWithBelt(pcBlend *blend, u32 color);  /* the same with Direct3D's own numbers: in color 0xff is full */
void sfFilterMosaicPlus(int size, u64 rgbaq, int mode);
typedef enum { SF_NOISE_FILM, SF_NOISE_WHITE } sfFilterNoiseType;
void sfFilterNoiseInit(void);
void sfFilterNoiseSet(int type, int depth);                 /* draws it, in spite of its name. depth: 0 to 255 */
void sfFilterNoiseSetState(void);                           /* PC only: sets the noise's drawing states and draws nothing */
void sfFilterSharpLow(u64 rgbaq);
void sfFilterContrastUp(u64 rgbaq);                         /* these three are empty on the PC */
void sfFilterIllustrateColor(u64 rgbaq, int depth);
void sfFilterGrayscaleLow8(u32 *clut, int depth);

/* ---------------------------------------------------------------- sf_filter_focus.c: blurs what is nearer or farther than the focus. Only demos use it */

typedef enum { GRADATE_NONE, GRADATE_NEAR, GRADATE_FAR, GRADATE_BOTH } sfFilterFocusType;
void sfFilterFocusSetType(sfFilterFocusType type);
void sfFilterFocusSetLevel(unsigned int level);             /* 0..2 steps on each side; 0: off */
void sfFilterFocusSetFocusRange(float r);                   /* counts from the next sfFilterFocusSetDepth on */
void sfFilterFocusSetDepth(float d);                        /* the distance of the focus from the camera */
void sfFilterFocusSetIntensity(float intensity);
u64 sfFilterFocus(void);                                    /* draws; returns 0 if it is off, else 1 */

/* ---------------------------------------------------------------- sf_filter_slide.c: the picture slides like a film that does not run well */

void sfFilterSlide(void);

/* ---------------------------------------------------------------- sf_filter_grayclut.c: the color tables of the gray and the sepia picture */

extern u32 sf_filter_grayclut[];
extern u32 sf_filter_sepiaclut[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
