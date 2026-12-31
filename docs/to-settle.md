# Small open questions

- 4095.0 (0x5b7aec) and its neighbors 65536, 6, 32768, 80, 1/128, -1000, 160 belong to a file before en_packet.c: they stand right before
  model3_vu1.c's first constant, and 1/128 is used by no other file near: most likely model3_vu1.c's own, from functions at its start that the
  linker removed (dead on the PC, so unwritten). The complete link lists 20 such constants with the files they can belong to: list 7 of
  work/link/konami.txt after `python3 -I tools/link/konami.py`. 460.0 (0x5b7ea8) is game_light_fog.c's last, candlestick_fire.c's,
  cut_particle.c's or drop_liquid.c's first; 16.0, 1/16 and -1.0 (0x5b72a0) are libvu0.c's or one of the eight files behind it
  (likely libvu0.c's: [docs/final-link.md](final-link.md)).
- Variables of which only the space they fill is known: 46 places hold a placeholder `unused_<address>`, seven more are of a known kind without a name. What was
  examined for each: [docs/final-link.md](final-link.md#the-rooms), "The rooms". Only a build of the PC version with names could tell more.
- gamePrevStage and gamePrevScene (src/pc/options.c) may be functions of a header, as misc_option.h's fifteen behind them are: then options.c was
  not a file of its own, only the start of main.c.
- libvu0.h leads the calls to the `pfn_sceVu0...` pointers by macros; they could be called directly.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
