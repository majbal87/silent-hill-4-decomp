# The Xbox's Direct3D as this game uses it

For whoever reads the Xbox program's drawing code without Microsoft's kit.
Every number below has a public page behind it (address and the words on it, read in December 2026) or a command that shows it in the program.
For this page nothing of Microsoft's kit was downloaded. The pages are open emulators (Cxbx-Reloaded, xemu, PCSX2), an open toolkit (nxdk), a wiki, two papers and a chip's datasheet.

## Results

1. **The numbers are public.** On the Xbox a render state is not the PC's small number. The game hands the library the graphics chip's own command number and value
   (`0x40344`, `0x302`). xemu and nxdk publish these numbers with names, Cxbx-Reloaded publishes the Direct3D names and the order of the library's state table. Section 1.
2. **The blend numbers of the last drawing step** are named from three public tables, and they also agree, case by case, with the
   PlayStation 2 blend formula the game's own layer translates. Section 2.
3. **The last step multiplies by 0.75 and takes 8 away, but only where the picture's own alpha is full:** in the first step the strength of the blend is the alpha byte stored in the picture itself.
   The exact rule is `out = picture × (1 − A × 0.247) − 8/255`, with A the picture's alpha at that pixel (0 to 1). Where A is 1 it is `× 0.753 − 8/255`. What A is on screen was not measured. Section 3.
4. **Unchanged picture:** contrast value 0x80 and brightness value 0x80 (menu steps 7 and 6). Then step 1 multiplies by exactly 1, steps 2 and 3 are skipped. Section 3.
5. **The game turns the soften filter on and sets the flicker filter to 5, once, at start.** Both are settings of the video encoder chip, sent through the kernel. No menu changes them. Section 4.
6. **Soft shadows are made by the game, not by the chip:** the shadow picture is drawn three times, shifted by 2.5 pixels (the PC prepares five, shifted by 2, and draws two of them). Section 4.
7. **Shader formats are public and fit the program's tables.** 190 compiled vertex shaders stand in `.data` (0x2695c8 to 0x291300; 189 that the game uses, and one of four instructions in `place_mark.c` that nothing uses) and two pixel shader definitions at 0x2697d8 and 0x2698c8. Both decode cleanly. Section 5.

## 1. Where the numbers are published

"Raw" addresses are the plain files of public GitHub repositories.

| What | Page | Words on it |
|---|---|---|
| Chip command numbers and their values (xemu) | https://raw.githubusercontent.com/xemu-project/xemu/master/hw/xbox/nv2a/nv2a_regs.h | `NV097_SET_BLEND_FUNC_SFACTOR 0x00000344`, `..._V_SRC_ALPHA 0x0302`, `NV097_SET_BLEND_EQUATION_V_FUNC_REVERSE_SUBTRACT 0x800B` |
| The same, second source (nxdk) | https://raw.githubusercontent.com/XboxDev/nxdk/master/lib/pbkit/nv_regs.h | `NV097_SET_BLEND_EQUATION 0x00000350`, `NV097_SET_ALPHA_FUNC_V_ALWAYS 0x0207` |
| Direct3D names, order of the state table, texture stage states, formats (Cxbx-Reloaded) | https://raw.githubusercontent.com/Cxbx-Reloaded/Cxbx-Reloaded/master/src/core/hle/D3D8/XbD3D8Types.h | `X_D3DRS_ZFUNC = 57`, `X_D3DRS_SRCBLEND = 62`, `X_D3DRS_BLENDOP = 74`, `X_D3DTSS_COLOROP = 12`, `X_D3DTOP_MODULATE = 4` |
| Which state goes with which chip command (Cxbx-Reloaded) | https://raw.githubusercontent.com/Cxbx-Reloaded/Cxbx-Reloaded/master/src/core/hle/D3D8/XbConvert.cpp | `{ "D3DRS_SRCBLEND" /*= 62*/, 3424, xtD3DBLEND, NV2A_BLEND_FUNC_SRC, D3DRS_SRCBLEND }` |
| Xbox blend, compare, shade values turned into the PC's (Cxbx-Reloaded) | https://raw.githubusercontent.com/Cxbx-Reloaded/Cxbx-Reloaded/master/src/core/hle/D3D8/XbConvert.h | `case 0x302: return D3DBLEND_SRCALPHA;`, `case 0x800b: return D3DBLENDOP_REVSUBTRACT;`, `case 0x207: return D3DCMP_ALWAYS;` |
| PlayStation 2 registers (PCSX2) | https://raw.githubusercontent.com/PCSX2/pcsx2/master/pcsx2/GS/GSRegs.h | `REG64_(GIFReg, ALPHA) u32 A : 2; u32 B : 2; u32 C : 2; u32 D : 2; u32 _PAD1 : 24; u8 FIX;` |
| PlayStation 2 blend formula (ps2tek) | https://psi-rockin.github.io/ps2tek/ | `Output = (((A - B) * C) >> 7) + D` |

**How the Xbox differs from the PC** (shown by the program, section 2): the game does not call `SetRenderState(number, value)`.
For the simple states it calls one small function (0x181b50) with the chip's command in `ecx` and the value in `edx`, and writes the value into the library's table itself.
`ecx` is `0x40000 + command`: `0x40344` is command 0x344. Run `python3 -I tools/xbox/dis.py 0x181b50 0x20`: the function only stores the two numbers in the command buffer.

**The library's state table** starts at 0x18ff30 in this program: slot = (address − 0x18ff30) / 4.
- Shown locally: the game writes blend source to 0x190028 right after sending command 0x344. (0x190028 − 0x18ff30) / 4 = 62 = Cxbx's `X_D3DRS_SRCBLEND`. Every pair checked fits this way: 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 68 to 75, 92, 93, 143, 144, 145, 147, 148.
- **One disagreement, said by Cxbx itself:** its table is one too high after slot 154. Its words: `X_D3DRS_MULTISAMPLETYPE seems the only one that got removed, but it does need a slot, so the rest is increased by 1 compared to 5933`.
  This program agrees with the lower numbering: the library's shadow-compare function (0x181e90) stores its value at 0x1901a0 = slot 156, where Cxbx's list says 157. So for slots above 154 take Cxbx's number minus 1.

**The texture stage table** starts at 0x18fd30, 32 slots (0x80 bytes) per stage: stage 0 colour operation is 0x18fd30 + 12 × 4 = 0x18fd60. The word at 0x18fd28 is the library's "changed" flags; the game sets bits there after each write (meaning of the single bits not looked up).

## 2. The last drawing step, state by state

The function is 0x1577b0, the Xbox's `DrawToDisp`. `python3 -I tools/xbox/dis.py 0x1577b0 0x400`. It is called once per frame with the argument 0 (0x157b36, in `SwapFrameBuffer`).
It sets no Direct3D state itself. It hands PlayStation 2 register values to the game's own layer, and the layer sets the states:

| Called | What it is | Seen in |
|---|---|---|
| 0x12ad0 | copies the picture into a texture and returns it (the PC's `pcScreenCapture` stands at the same place in `work/xbox/map.tsv`) | `dis.py 0x12ad0 0x90` |
| 0x15fd30 | queues one rectangle: four corners of x, y, z, w, colour, u, v (28 bytes) | `dis.py 0x15fd30 0x80` |
| 0x15f810 | colour for a corner: every channel doubled and capped at 255, red and blue swapped | `dis.py 0x15f810 0x80` |
| 0x1600a0 | the draw (the PC's `pcPrimDraw` place). Arguments: PS2 blend register (low word, FIX), PS2 primitive register, PS2 test register, texture, filter flag, shader choice | `dis.py 0x1600a0 0x260` |
| 0x13420, 0x13550, 0x12bc0, 0x13060, 0x15f910 | the layer: primitive bits, blend, tests, clamp, texture function | `dis.py 0x12bc0 0xa60` |

### The three steps and their arguments

| Step | When | PS2 blend, FIX | PS2 primitive | PS2 test | Texture | Corner colour before doubling |
|---|---|---|---|---|---|---|
| 1 | always | 0x44, 0 | 0x15e | 0x31003 | the copied picture | alpha = whole part of (1 − blur) × 128, red = green = blue = contrast |
| 2 | contrast above 0x80 | 0x48, 0x80 | 0x15e | 0x31003 | the copied picture | same alpha, red = green = blue = contrast − 0x80 |
| 3 | brightness not 0x80 | 0x68 (above) or 0x62 (below), 0x80 | 0x4e | 0x31003 | none | alpha 0x80, red = green = blue = distance from 0x80 |

Blur, contrast and brightness are the three values at 0xf2a150, 0xf2a154, 0xf2a158 (set by 0x1576e0, 0x1576f0, 0x157720). The constants are 1.0 (0x1fcaac) and 128.0 (0x1fcc38).

### What each state is

Chip command and value names: xemu `nv2a_regs.h` (nxdk `nv_regs.h` has the same numbers; it calls 0x37c `NV097_SET_SHADE_MODEL`, and only nxdk names the values of the alpha test and the depth test). Direct3D names and slots: Cxbx `XbD3D8Types.h` and `XbConvert.cpp`. All links in section 1.
The two texture argument names (`X_D3DTA_...`) are from Cxbx https://raw.githubusercontent.com/Cxbx-Reloaded/Cxbx-Reloaded/master/src/core/hle/D3D8/XbPixelShader.cpp .

**Blend (0x13550).** A byte table at 0x14180 and a jump table at 0x140c4 pick the case for the PS2 value.

| PS2 value | PS2 meaning (PCSX2 layout, ps2tek formula) | Sent | Names |
|---|---|---|---|
| 0x44 | (source − screen) × source alpha + screen | 0x350 = 0x8006, 0x344 = 0x302, 0x348 = 0x303 | `BLENDOP` add, `SRCBLEND` source alpha, `DESTBLEND` one minus source alpha |
| 0x48 | source × source alpha + screen | 0x350 = 0x8006, 0x344 = 0x302, 0x348 = 1 | add, source alpha, one |
| 0x68 | source × FIX + screen | 0x34c = FIX doubled in all four bytes, 0x350 = 0x8006, 0x344 = 0x8003, 0x348 = 1 | `BLENDCOLOR`, add, constant alpha, one |
| 0x62 | screen − source × FIX | 0x34c as above, 0x350 = 0x800b, 0x344 = 0x8003, 0x348 = 1 | `BLENDCOLOR`, reverse subtract (screen minus source), constant alpha, one |
| 0xa8 (pause picture) | source × FIX | 0x34c as above, 0x350 = 0x8006, 0x344 = 0x8003, 0x348 = 0 | add, constant alpha, zero |

- Quotes: xemu `NV097_SET_BLEND_EQUATION_V_FUNC_ADD 0x8006`, `..._FUNC_REVERSE_SUBTRACT 0x800B`, `NV097_SET_BLEND_FUNC_SFACTOR_V_SRC_ALPHA 0x0302`, `..._ONE_MINUS_SRC_ALPHA 0x0303`, `..._CONSTANT_ALPHA 0x8003`, `NV097_SET_BLEND_COLOR 0x0000034C`.
- **How sure:** the right column comes from the public tables alone, the second column from the PS2 pages alone, and they say the same thing in all five rows.
  The same holds for the test tables below, value by value. Commands: `dis.py 0x138f7 0x1c`, `0x139b3 0x54`, `0x13ae4 0x54`, `0x13f24 0x7c`, `0x14074 0x50`, `0x1388e 0x35`, `0x13b66 0x20`.
- FIX 0x80 is doubled to 0xff, so "constant alpha" is exactly 1.
- **Sources disagree on one point:** ps2tek puts FIX in bits 8 to 15 of the PS2 register (`8-15 Alpha FIX`); PCSX2 puts it in the fifth byte (bits 32 to 39). The program passes FIX as the upper 32-bit half, which fits PCSX2.

**Primitive bits (0x13420).** PS2 layout from PCSX2: `PRIM : 3; IIP : 1; TME : 1; FGE : 1; ABE : 1; AA1 : 1; FST : 1`.

| PS2 bit | Sent | Name | In this step |
|---|---|---|---|
| 0x40 blend on | 0x304 = 1 or 0 | `ALPHABLENDENABLE` (xemu `NV097_SET_BLEND_ENABLE 0x00000304`) | 1 (0x15e and 0x4e both have it) |
| 0x20 fog | slot 92 = 1 or 0, slot 93 = 0 | `FOGENABLE`, `FOGTABLEMODE` | 0; 0x1600a0 sets slot 92 to 0 again |
| 0x08 smooth shading | 0x37c = 0x1d01 or 0x1d00 | `SHADEMODE` (xemu `NV097_SET_SHADE_MODE_V_SMOOTH 0x1D01`) | 0x1d01 |

**Tests (0x12bc0).** PS2 layout from PCSX2: `ATE : 1; ATST : 3; AREF : 8; AFAIL : 2; DATE : 1; DATM : 1; ZTE : 1; ZTST : 2`. 0x31003 is: alpha test on with "always", depth test on with "always".

| Sent | Name | In this step |
|---|---|---|
| 0x340 = reference doubled, capped at 255 | `ALPHAREF` | 0 |
| 0x300 = 1 | `ALPHATESTENABLE` | on |
| 0x33c = 0x207 | `ALPHAFUNC` always (nxdk `NV097_SET_ALPHA_FUNC_V_ALWAYS 0x0207`; xemu's page has only the command 0x33c) | passes everything |
| 0x182da0(1) | depth test on (the function writes command 0x30c, xemu `NV097_SET_DEPTH_TEST_ENABLE 0x0000030C`) | on |
| 0x35c = 1 | `ZWRITEENABLE` (xemu `NV097_SET_DEPTH_MASK 0x0000035C`) | on, unless the byte at 0xf80d4c is 1, then 0x1600a0 turns it off |
| 0x354 = 0x207 | `ZFUNC` always | passes everything |

The layer's whole tables fit the public names: PS2 alpha tests 1 to 7 (always, less, less or equal, equal, greater or equal, greater, not equal; PCSX2 `ATST_ALWAYS = 1` ... `ATST_NOTEQUAL = 7`)
go to 0x207, 0x201, 0x203, 0x202, 0x206, 0x204, 0x205, which are always, less, lequal, equal, gequal, greater, notequal. nxdk's `nv_regs.h` and Cxbx's `XbConvert.h` list these values. (PS2 "never" goes to 0x206: the layer's choice.)

**Texture and its function (0x13060, 0x15f910 → 0x13010 → 0x12e90; without a texture 0x15f8b0).**

| Written | Name (Cxbx) | Steps 1 and 2 | Step 3 |
|---|---|---|---|
| 0x18fd30, 0x18fd34 = 3 | `ADDRESSU`, `ADDRESSV` = `X_D3DTADDRESS_CLAMP = 3` | clamp | clamp |
| 0x18fd3c, 0x18fd40 = 2 | `MAGFILTER`, `MINFILTER` = `X_D3DTEXF_LINEAR = 2` | linear (the PC uses point here, `src/sh4/sys/env/raster.c`) | linear |
| 0x18fd60 | `COLOROP` | 4 = `X_D3DTOP_MODULATE`: texture × corner colour | 1 = `X_D3DTOP_DISABLE`: corner colour alone |
| 0x18fd70 | `ALPHAOP` | 4 = modulate: texture alpha × corner alpha (when the game's flag at 0x325294 is 1; if 0 it is 3 = `SELECTARG2`, corner alpha alone) | 1 = disable |
| 0x18fd68, 0x18fd78 = 2 | `COLORARG1`, `ALPHAARG1` = texture (Cxbx `"X_D3DTA_TEXTURE", // 2`) | texture | not used |
| 0x18fd6c, 0x18fd7c = 0 | `COLORARG2`, `ALPHAARG2` = diffuse (Cxbx `"X_D3DTA_DIFFUSE", // 0`) | corner colour | not used |

- The flag at 0x325294 starts as 1 (`.data`), and seven functions (0x161b00 and on) set it to 0 at their start and back to 1 at their end. `SwapFrameBuffer` sets it to 1 after this step (0x157bec). So 1 is the expected value here. *Fairly sure*: read from the code, not watched running.
- The copied texture has format 0x12 (0x183230 called with 0x12; Cxbx `X_D3DFMT_LIN_A8R8G8B8 = 0x12`). Its corners carry texture positions in pixels (0 to 640, 0 to 480), not 0 to 1.

**Other states of the draw (0x1600a0).**

| Sent | What | Source |
|---|---|---|
| 0x181f20(0) | culling off. The function writes command 0x308 = 0 | xemu `NV097_SET_CULL_FACE_ENABLE 0x00000308`; Cxbx `X_D3DCULL_NONE = 0` |
| 0x14410(0x10000001) | the game's choice of vertex shader for 2D (the PC's `shaderSetVertex` place); it calls 0x1845c0 with a handle | handles are made at run time |
| 0x184830(8, corners, address, 28) | draws the queue as a list of four-cornered shapes. The function writes command 0x17fc with the 8 | xemu `NV097_SET_BEGIN_END 0x000017FC`, `..._OP_QUADS 0x08`; Cxbx `X_D3DPT_QUADLIST = 8, // Xbox only` |

- **No pixel shader is active here.** The game has two (section 5) and chooses one only in the model drawing (0x2fb20); 0x30550 turns it off again after each such draw (`push 0x3; call 0x14270`). So the texture stage states above decide. *Fairly sure.*

### The PC twin

`python3 -I tools/show.py DrawToDisp` and `src/sh4/sys/env/raster.c`: the PC copies the picture, then draws it once through a pixel shader, with blending off and the point filter.
Its source comment gives the rule: `plain = texture + bright, strong = plain * contrast, result = strong * blur + plain * (1 - blur)`.
So the PC adds brightness first and multiplies after; the Xbox multiplies first and adds after. The PC's numbers are the PC's Direct3D 8 numbering (0x13 source blend and so on), not the Xbox's.

## 3. How much the last step darkens

**It depends on the picture's own alpha.**

Step 1 at the start values (contrast 0x60, brightness 0x7c, blur 0):
- Corner colour: 0x60 doubled = 0xc0 = 192 of 255 = 0.753 (not exactly 0.75). Corner alpha: 128 doubled = 256, capped at 255 = 1.
- Source colour = picture × 0.753. Source alpha = picture's alpha × 1 (alpha operation "modulate" with the texture's alpha).
- Blend: out = source × source alpha + screen × (1 − source alpha).
- The screen holds the same picture: the copy is taken from the surface the device gave as its render target at start (0x125dd stores it at 0x3310b0; 0x12ad0 copies from there), and nothing in this function changes the target.
- So **out = picture × (1 − A × 0.247)**, A = the alpha stored in the picture at that pixel.
  - A = 1: × 0.753. A = 0.5: × 0.877. A = 0: unchanged.
- The picture does have an alpha channel: the device is made with back buffer format 6 (0x1256d writes 6 at 0xfb92c8, the third word of the device's parameters, which Cxbx lists as `BackBufferFormat`; Cxbx `X_D3DFMT_A8R8G8B8 = 0x06`).

Step 2 is skipped (contrast is not above 0x80).

Step 3: brightness 0x7c is 4 below 0x80. Corner colour 4 doubled = 8, no texture, blend "screen − source × 1": **8 of 255 taken away**, everywhere, whatever the alpha.

**So:** `out = picture × (1 − A × 0.247) − 8/255`. With A = 1 it is "× 0.75 − 8".
- **Not known:** what A is on the real screen. Opaque things drawn with corner alpha 0x80 (the PS2's "one") are doubled to 255, which would give A = 1 there. Things drawn last with partial blending leave a lower A, and the picture is darkened less there. A capture with the alpha channel, or a run in an emulator, would settle it.
- The scene is not drawn brighter to make up for it: the rooms have the same light data as on the PC, and figures are about 7 % brighter ([xbox-against-pc.md](xbox-against-pc.md)).

**What leaves the picture unchanged:**
- Contrast value 0x80: corner colour 0x100 capped to 255, so step 1 multiplies by exactly 1 (then out = picture × A + picture × (1 − A) = picture), and step 2 is skipped (`cmp ebx, 0x80; jle`).
- Brightness value 0x80: step 3 is skipped (`jle` then `jge` at 0x1578e9 and 0x157909).
- These are menu step 7 for contrast and step 6 for brightness ([program-facts.md](program-facts.md), part 3). Calling the function with a non-zero argument forces both to 0x80 too (0x1577e2).
- One doubt left: step 1 uses the linear filter. If picture points and screen points do not fall exactly on each other, a redraw at factor 1 would still soften slightly. Not settled. One hint that they do fall together: Cxbx shifts Xbox screen positions by half a pixel for the PC (`Add D3D9 half-pixel offset (-0.5 given this offset is subtracted)`, in https://raw.githubusercontent.com/Cxbx-Reloaded/Cxbx-Reloaded/master/src/core/hle/D3D8/Direct3D9/Direct3D9.cpp ). One source, and an inference.

**Blur.** With blur above 0 the corner alpha drops below 1. Since the screen holds the same picture, this only weakens step 1; it cannot mix in the frame before. The PC source notes the same fault for the PC.

## 4. Soft shadows, flicker filter, soften filter

### Flicker filter and soften filter: the program sets both, once

- **Public description of the calls.** They are options sent to the video encoder through the kernel function with number 2.
  - nxdk, https://raw.githubusercontent.com/XboxDev/nxdk/master/lib/hal/video.h : `#define VIDEO_ENC_FLICKERFILTER 11`, `#define VIDEO_ENC_SOFTEN_FILTER 14`.
  - nxdk, https://raw.githubusercontent.com/XboxDev/nxdk/master/lib/hal/video.c : `AvSendTVEncoderOption((PVOID)VIDEO_BASE, VIDEO_ENC_FLICKERFILTER, (level & 0x07), NULL);` and `AvSendTVEncoderOption((PVOID)VIDEO_BASE, VIDEO_ENC_SOFTEN_FILTER, enable, NULL);`. Its own start values: `XVideoSetFlickerFilter(5); XVideoSetSoftenFilter(FALSE);`.
  - Cxbx-Reloaded, https://raw.githubusercontent.com/Cxbx-Reloaded/Cxbx-Reloaded/master/src/core/kernel/common/xbox.h : `#define AV_OPTION_FLICKER_FILTER 11`, `#define AV_OPTION_ENABLE_LUMA_FILTER 14`, `XBSYSAPI EXPORTNUM(2) void_xt NTAPI AvSendTVEncoderOption`.
  - Cxbx-Reloaded, https://raw.githubusercontent.com/Cxbx-Reloaded/Cxbx-Reloaded/master/src/core/kernel/exports/EmuKrnlAv.cpp : `case AV_OPTION_FLICKER_FILTER: // Test case: Is called from AvSetDisplayMode (kernel) and D3DDevice_SetFlickerFilter (D3D8) functions.` and `case AV_OPTION_ENABLE_LUMA_FILTER: // Test case: Is called from AvSetDisplayMode (kernel) and D3DDevice_SetSoftDisplayFilter (D3D8) functions.` The kernel's own start values there: flicker 5, luma filter off.
  - The wiki's kernel list, https://xboxdevwiki.net/Kernel : number 2 is `Kernel/AvSendTVEncoderOption` (its own page does not exist).
- **In this program** (`python3 -I tools/xbox/dis.py 0x180300 0xa0`, `python3 -I tools/xbox/refs.py 0x1fc7d4`):
  - 0x180300 calls kernel import 2 with option `push 0xb` (11) and its argument. By the public description this is `SetFlickerFilter`.
  - 0x180350 calls it with option `push 0xe` (14) and its argument. This is `SetSoftDisplayFilter`. The kernel gets the argument as it is; only the library's own record of it (0x18f0f4) is made 0 or 1.
  - The game calls each once, in the device setup 0x123b0: `push ebp; ... call 0x180350` with `ebp` = 1 (set at 0x12429, not changed until then), and `push 0x5; call 0x180300`.
  - **So: soften filter on, flicker filter 5, from start to end.** `python3 -I tools/xbox/calls.py --to 0x180350` and `--to 0x180300` show no other caller in the game's code.
    In the section D3D the library calls both itself at the end of making the device: `python3 -I tools/xbox/dis.py 0x18aa09 0x10` shows `push 0x5; call 0x180300; push 0x0; call 0x180350`, so flicker 5 and soften **off**. The game's own calls come after that and turn soften on. The library also sends option 11 with level 0 by itself in one case (0x17f2c7, when a bit of its display mode is set).
    "From start to end" holds as far as the code shows, with one condition: a device reset makes the library forget both settings (0x17f303), and the game does not set them again. The only resets (0x12390, called around films in 0x1f030) are skipped while the word at 0x269788 is not 0, and the only write to it found is the 1 at 0x1259e.
    *Sure* for the calls; what level 5 means on the scale is from nxdk's `level & 0x07` only.
- **What the filters do to the picture.** The first Xbox models carry the Conexant CX25871 (https://xboxdevwiki.net/Video_Encoder : v1.0 to 1.3 Conexant CX25871, v1.4 Focus FS454, v1.6 Xcalibur).
  Its datasheet (https://static.datasheets.com/doc/8651488-conexant-cx25871-ds.pdf , section 1.3.18): `The Conexant standard flicker-filter works by applying a mathematically weighted averaging algorithm to the incoming pixels of data from different lines.`
  and `Vertical resolution is therefore sacrificed and text clarity suffers`. The chip also has a `Luma Initial Horizontal Low Pass filter`.
  - **Not found on any page opened:** which chip setting the kernel changes for option 14, and how strong it is. "Luma filter" (Cxbx) and "soften filter" (nxdk) are the only public names.
- **Antialiasing is off:** the device is made with multisample type 0x11 (0x125b6; Cxbx `X_D3DMULTISAMPLE_NONE = 0x0011`). Dithering is turned off at start (command 0x310 = 0 at 0x12674; xemu `NV097_SET_DITHER_ENABLE 0x00000310`).

### Soft shadows

- **Public descriptions of the two usual ways on this chip family.**
  - Shadow maps filtered by the chip. NVIDIA, "Hardware Shadow Mapping" (Everitt, Rege, Cebenoyan), https://developer.download.nvidia.com/assets/gamedev/docs/shadow_mapping.pdf :
    `If linear filtering is enabled, the comparison is performed at the four neighboring shadow map samples, and the results are bilinearly filtered just as if they had been colors.` (written about the PC's GeForce3, the Xbox chip's relative.)
    The Xbox's library has a state for it: Cxbx `X_D3DRS_SHADOWFUNC = 157, // D3DCMPFUNC (Xbox extension)`; xemu `NV097_SET_SHADOW_DEPTH_FUNC 0x00001E6C`.
    Beyond3D (https://www.beyond3d.com/content/reviews/2/4): the filtering `has been popularised by its implementation within the original XBOX`.
  - Shadow volumes counted in the stencil buffer. Matt Godbolt on SWAT: Global Strike Team for the Xbox, https://old-dog.xania.org/201003/swat-xbox-renderer :
    `the original geometry of the shape was distorted and extruded away from the light into being the shadow volume of that object` (and elsewhere `In this instance we used shadow buffers`).
- **This program uses shadow volumes and blurs the result itself.** It does not use the chip's shadow compare: the library function that sends command 0x1e6c (0x181e90) has no direct caller in the game (`calls.py --to 0x181e90` prints nothing).
  - 0x15b340 stands at the PC's `ShadowDraw` place. `python3 -I tools/xbox/dis.py 0x15b340 0x420`.
  - It first draws the stencil result into one of the game's 640 × 480 work textures (0x12b60(1)), one rectangle (4 corners at 0x324da0) with the stencil test on.
    The darkness is a constant picked by a switch on the value at 0xf9bed0 (probably the stage; not checked): 0x16, 0x20, 0x15, 0x0a, 0x18, 0x08, 0x12, 0x30 or 0 of 255 in the alpha byte (pushed to 0x182010, which fills the constant colours, command 0xa60).
  - Then it draws that texture onto the picture **three times** (12 corners at 0x324de0, list of four-cornered shapes), with linear filter, source alpha / one minus source alpha:
    at (0, 0), at (−2.5, −2.5) and at (+2.5, +2.5) pixels. The corners are fixed data in the program; only this function names them (`refs.py 0x324de0`).
  - The PC prepares five copies, at (0, 0) and (±2, ±2), but draws only the first two: (0, 0) and (−2, −2) (`src/sh4/sys/geometry/sf_shadow.c`, `blur_offset`, `ShadowDraw`).
  - **So the Xbox's shadow edge is blurred along one diagonal only, with three copies; the PC's to one side only, with two.** *Sure* for the data and the calls; how it looks was not compared.

## 5. Pixel shaders and vertex shaders

### Pixel shader = a block of combiner settings

- **Layout** (Cxbx `XbD3D8Types.h`, `X_D3DPIXELSHADERDEF`): 60 words of 32 bits:
  `PSAlphaInputs[8]`, `PSFinalCombinerInputsABCD`, `PSFinalCombinerInputsEFG`, `PSConstant0[8]`, `PSConstant1[8]`, `PSAlphaOutputs[8]`, `PSRGBInputs[8]`, `PSCompareMode`,
  `PSFinalCombinerConstant0`, `PSFinalCombinerConstant1`, `PSRGBOutputs[8]`, `PSCombinerCount`, `PSTextureModes`, `PSDotMapping`, `PSInputTexture`, then three words the library uses for constants (`PSC0Mapping`, `PSC1Mapping`, `PSFinalCombinerConstants`).
- **Bits** (Cxbx https://raw.githubusercontent.com/Cxbx-Reloaded/Cxbx-Reloaded/master/src/core/hle/D3D8/XbPixelShader.h ; xemu https://raw.githubusercontent.com/xemu-project/xemu/master/hw/xbox/nv2a/pgraph/psh_regs.h has the same values):
  - An input word holds four inputs A, B, C, D, one byte each, A highest: `#define PS_COMBINERINPUTS(a,b,c,d) (((a)<<24)|((b)<<16)|((c)<<8)|(d))`.
  - A byte: low 4 bits register, bit 0x10 channel, top 3 bits mapping. Registers: `PS_REGISTER_ZERO= 0x00`, `C0= 0x01`, `C1= 0x02`, `FOG= 0x03`, `V0= 0x04`, `V1= 0x05`, `T0= 0x08` to `T3= 0x0b`, `R0= 0x0c`, `R1= 0x0d`, `V1R0_SUM= 0x0e`, `EF_PROD= 0x0f`.
    Mappings: `UNSIGNED_IDENTITY= 0x00`, `UNSIGNED_INVERT= 0x20`, `EXPAND_NORMAL= 0x40`, `EXPAND_NEGATE= 0x60`, `HALFBIAS_NORMAL= 0x80`, `HALFBIAS_NEGATE= 0xa0`, `SIGNED_IDENTITY= 0xc0`, `SIGNED_NEGATE= 0xe0`. `PS_CHANNEL_ALPHA= 0x10`.
  - An output word: `#define PS_COMBINEROUTPUTS(ab,cd,mux_sum,flags) (((flags)<<12)|((mux_sum)<<8)|((ab)<<4)|(cd))`.
  - `PSCombinerCount`: low 4 bits the number of stages, `PS_COMBINERCOUNT_MUX_MSB= 0x0001`, `UNIQUE_C0= 0x0010`, `UNIQUE_C1= 0x0100` in the next bytes (`(((flags)<<8)|(count))`).
  - `PSTextureModes`: 5 bits per stage (`(((t3)<<15)|((t2)<<10)|((t1)<<5)|(t0))`), `PS_TEXTUREMODES_NONE= 0x00`, `PROJECT2D= 0x01`, and so on up to 0x12.
  - What the chip does with them: the wiki, https://xboxdevwiki.net/NV2A/Pixel_Combiner : `On NV2A the DISCARD and ZERO register are the same index: writes are discarded / reads return zero.` and constants are `packed into a 32-bit ARGB value`. It points to OpenGL's NV_register_combiners for the arithmetic.
  - A caution: Cxbx's comments in that file read like the kit's own header. The values are confirmed by xemu's separate file.
- **In this program:** the game creates two (0x14230: 0x183720 called with 0x2697d8 and 0x2698c8, handles to 0x331128 and 0x33112c), and 0x14270 chooses: 0 the first, 1 the second, 3 none.
  - 0x183770 is the library's "set pixel shader": it copies 57 words to the state table from slot 0 (`mov ecx, 0x39; mov edi, 0x18ff30; rep movsd`) and word 54 to slot 136, as Cxbx's list says (slots 0 to 56, and `X_D3DRS_PSTEXTUREMODES = 136`).
  - Decoded with the layout above: the first has `PSCombinerCount` 0x11105 (5 stages, own constants per stage) and texture mode 1 on stage 0; the second 0x11103 (3 stages) and texture mode 1 on stages 0 and 1; registers and mappings come out as valid names throughout. What the two compute was not worked out here.

### Vertex shader = a small program of 16-byte instructions

- **Block layout** (Cxbx `XbD3D8Types.h`): `#define VERSION_XVS 0x2078 // 'x ' Xbox vertex shader`, then `typedef struct { uint16_t Version; uint16_t NumInst; } X_VSH_SHADER_HEADER;`, then `NumInst` instructions of four 32-bit words. `X_VSH_MAX_INSTRUCTION_COUNT 136`. xemu https://raw.githubusercontent.com/xemu-project/xemu/master/hw/xbox/nv2a/pgraph/vsh_regs.h : `#define VSH_VERSION_XVS 0x2078`.
- **Instruction fields** (wiki https://xboxdevwiki.net/NV2A/Vertex_Shader ; the same table in Cxbx https://raw.githubusercontent.com/Cxbx-Reloaded/Cxbx-Reloaded/master/src/core/hle/D3D8/XbVertexShader.cpp , lines `{ 1, 25, 3 }, // FLD_ILU` and on). Word, first bit, bits:

| Field | Word, bit, size | Field | Word, bit, size |
|---|---|---|---|
| second operation (ILU) | 1, 25, 3 | first operation (MAC) | 1, 21, 4 |
| constant number | 1, 13, 8 | input register v | 1, 9, 4 |
| A: negate, swizzle x y z w | 1: 8; 6, 4, 2, 0 (2 bits each) | A: temporary r, kind | 2, 28, 4 and 2, 26, 2 |
| B: negate, swizzle | 2: 25; 23, 21, 19, 17 | B: temporary r, kind | 2, 13, 4 and 2, 11, 2 |
| C: negate, swizzle | 2: 10; 8, 6, 4, 2 | C: temporary r (high, low), kind | 2, 0, 2 and 3, 30, 2; 3, 28, 2 |
| write mask for the first operation's result | 3, 24, 4 | temporary to write | 3, 20, 4 |
| write mask for the second operation's result | 3, 16, 4 | write mask for the output | 3, 12, 4 |
| output is a result register (1) or a constant (0) | 3, 11, 1 | output number | 3, 3, 8 |
| output takes the second operation (1) or the first (0) | 3, 2, 1 | constant number + a0.x | 3, 1, 1 |
| last instruction | 3, 0, 1 | word 0 | not used |

  - First operations (xemu `VshMAC`): NOP, MOV, MUL, ADD, MAD, DP3, DPH, DP4, DST, MIN, MAX, SLT, SGE, ARL = 0 to 13. Second (xemu `VshILU`): NOP, MOV, RCP, RCC, RSQ, EXP, LOG, LIT = 0 to 7.
  - Operand kinds (xemu `VshParameterType`): 1 temporary r, 2 input v, 3 constant c. Swizzle 0 x, 1 y, 2 z, 3 w.
  - Constants: 192, stored 0 to 191; Direct3D's c[−96] is stored as 96 less (xemu `#define VSH_D3DSCM_CORRECTION 96`; the wiki: 192 constant registers in two blocks of 96).
  - Outputs (wiki): position 0, colours 3 and 4, fog 5, point size 6, back colours 7 and 8, texture coordinates 9 to 12.
  - The wiki: `Word 0 is inused` (sic), 136 slots; behaviour as OpenGL's NV_vertex_program.
- **In this program:** searching every section for a 4-byte-aligned `78 20`, a count of 1 to 136, and the "last" bit set in the last instruction and in no earlier one gives **190 blocks, all in `.data`, 0x2695c8 to 0x291300**, 4 to 110 instructions long. Word 0 is zero in every instruction of all 190.
  - The first (0x2695c8, 4 instructions) decodes as: position = v0, colour 0 = v1, colour 1 = v2, texture coordinate 0 = v3. The one at 0x269aa8: position = v0, fog = c[−95], colour 0 = v1, texture 0 = v2 with w from c[−95].
  - The tables that 0x14410 indexes (0x269b84 and on, 0x27eea0, 0x27eeb0, 0x27fc90, 0x285640, 0x28b4a0; 16 bytes per entry) hold the handles, filled at run time (they are −1 in the file).

## 6. Library functions named here by what they do

Names are from the public descriptions above, judged by arguments and by what each writes. `tools/xbox/libnames.txt` has the names that the source uses, and how each is known.

| Address | Does | Likely name |
|---|---|---|
| 0x181b50 | stores command (`ecx`) and value (`edx`) in the command buffer | set a simple render state |
| 0x180300 / 0x180350 | kernel import 2 with option 11 / 14 | SetFlickerFilter / SetSoftDisplayFilter |
| 0x183720 / 0x183770 | makes a pixel shader from a 240-byte definition / copies 57 words to state slots 0 to 56 | CreatePixelShader / SetPixelShader |
| 0x1845c0 | takes a handle, called only by the game's vertex shader chooser | SetVertexShader |
| 0x184830 | writes command 0x17fc with the primitive type, then the corners | DrawVerticesUP |
| 0x181f20 | writes 0x308 and 0x39c, stores slot 147 | SetRenderState, cull mode |
| 0x182da0 | writes 0x30c, slot 143 | SetRenderState, depth test |
| 0x182e30 / 0x182ed0 | slots 144 / 145 | SetRenderState, stencil enable / stencil fail |
| 0x182010 | writes command 0xa60 sixteen times, slot 148 | SetRenderState, texture factor |
| 0x181e90 | writes 0x1e6c, slot 156 | SetRenderState, shadow function (never called directly by the game) |
| 0x180ee0 | (stage, texture) | SetTexture |
| 0x180670 | (surface, depth surface) | SetRenderTarget |
| 0x17fd70 | (0, 0, 0xf3, colour, depth, stencil); Cxbx `X_D3DCLEAR_ZBUFFER = 0x00000001` ... `TARGET_A = 0x00000080` | Clear |
| 0x180940 | (surface, rectangle, 1, surface, 0) in the picture copy | CopyRects |

## 7. Not known

- The alpha stored in the finished picture, which decides how much step 1 darkens (section 3).
- Whether the render target at the time of the last step is still the surface the copy is taken from. Nothing in the step changes it; other code was not followed.
- Whether the linear filter in step 1 softens the picture when the factor is 1 (pixel and texel centres).
- What exactly kernel option 14 switches in the encoder chip, and what flicker level 5 is in the chip's terms. The newer Xbox models have other encoder chips.
- What the two pixel shaders compute. The layout in section 5 is enough to print them.
- The meaning of the single bits in the library's "changed" word at 0x18fd28 (the game sets 0x1, 0x800, 0x2000 and others).

## 8. How to repeat

- Instructions: `python3 -I tools/xbox/dis.py <address> <bytes>`. Who calls an address: `python3 -I tools/xbox/calls.py --to <address>`. Who names an address: `python3 -I tools/xbox/refs.py <address>`.
- A jump table of the layer: read the byte table with `Xbe().rd(0x14180, 0xab)` and the addresses with `Xbe().rd(0x140c4, 4 * 47)` (class in `tools/xbox/xbe.py`); the PS2 value indexes the bytes, the byte indexes the addresses.
- The vertex shaders: search by exactly the rules written in section 5, with `tools/xbox/xbe.py`. Their instructions, written readably, are in `xbox/src/pc/shaders`.
