/* pc/frame_time.c: what is left of a time limit for a frame in the PC version, where it has no effect. It is not in the Xbox program, so this
   file has no function here.

   Taken out (the PC source has it, src/pc/frame_time.c): frameSetLimit (PC 0x413bb0), with its variables ticks_per_second and frame_limit.
   How it is known: its only caller is WinMain (pc/main.c), which has no place in the Xbox program either, and tools/xbox/map.py, which looks
   for each PC function among the Xbox program's functions by its instructions, finds none like it (work/xbox/map.tsv: NO PLACE). In the PC
   program it stands between the film code and the options; in the Xbox program the film code is followed at once by sg_anime.c (0x1f930). */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
