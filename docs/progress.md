# Progress

Made by `tools/progress.py` from the output of `tools/match.py`. The game's code is every byte from 0x401000 to the libraries at 0x575de0 except the padding
between functions: 1,469,423 bytes.

| | Places in the program | Bytes | Share of the code |
|---|---|---|---|
| In the source, with a `// PC` line | 7,778 | 1,463,651 | 99.61% |
| of these: every byte and link right | 7,778 | 1,463,651 | 99.61% |
| Made by the compiler from templates (two C++ files), right | 61 | 5,724 | 0.39% |
| **Right, together** | 7,839 | 1,469,375 | 99.99% |
| Written by the compiler itself, compared by `tools/link/final.py` (0x408a90, the compiler's helper that constructs an array; it comes from src/pc/sound/sound_pack.cpp) | 1 | 48 | 0.00% |

**Places and functions.** The linker keeps one copy of functions with the same code, so 7,937 functions of the source stand at 7,778 places. `match.py` counts
functions: 7,937 of 7,937.

**Not counted here:** 66 functions in `src/` that are not in the program, because nothing there uses them. Most are the prototype's, and several are here because they hold
a variable, a table or a number that the program has. 18 more, named `unused_...`, are ours and only keep a variable in its place. No check proves any of them.

**Assembly.** 25 small functions (1,978 bytes, 0.13% of the game's code) are inline assembly, most likely as in the original.
Not counted: the inline functions and macros of a few instructions each that other functions use (RoundF, floatExp, ftoi, sgMathAtan2F, sgMathCosF, sgMathSinF, sgMathTanF, sgSqrt).

Among the right ones, not proven like the rest:
- ties, whose bytes depend on how many declarations the headers in front of them hold and not on their own text; match.py builds them with filler in front, and they count as
  open (docs/open-functions.md): sgEMRenderOtPacketBufferFix, EnemyTwinsControlEscape, EventObjConstruct, sfOtPacketBufferFix. Without them match.py counts 7,933 functions that are right by their own text alone.
- compared with bytes that somebody changed after Konami and that we put back by inference, not knowledge (docs/hand-edits.md): d3dListModes (2 of 280 bytes), screenSizeApply (48 of 284 bytes), sgScreenWindowAspect (22 of 23 bytes), GamePlay (3 of 176 bytes), optionNScreenSizes (7 of 96 bytes), sfCameraInit (5 of 221 bytes).

## Not right yet

Nothing but the 4 ties above, which count as open.

What is known about the open functions: docs/open-functions.md.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
