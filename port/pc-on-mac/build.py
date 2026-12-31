"""Builds the PC version as a 64-bit program for a Mac with Apple's chip. A trial: it draws nothing, plays nothing and takes no keys; it shows that the game's own code runs there.
  python3 -I port/pc-on-mac/build.py                                       makes a changed copy of the source (changes.py) and builds it: work/port/pc-on-mac/sh4-pc-on-mac
  python3 -I port/pc-on-mac/build.py --run "<the game's folder>"           and runs it: 1,500 frames of a new game in the subway (stage 2, scene 3)
  python3 -I port/pc-on-mac/build.py --run "<the game's folder>" --all     and runs a new game in each scene of the game's lists
  ... --jobs <n>      how many at once; 4 if nothing is said
It needs Apple's command line tools (xcode-select --install) and, to run, the folder of the GOG version that holds SILENT HILL 4.exe; it only reads there. No compiler of Microsoft's, no header of theirs.
How to start the program by hand: port/shared/start.c. Exit status: 0 built, and every start that was asked for ran to its end; 1 not; 2 the command was not understood."""
import sys, pathlib
HERE = pathlib.Path(__file__).resolve().parent; R = HERE.parents[1]; sys.path += [str(HERE), str(R / 'port/shared')]; import changes, trial
# Windows' side, answered by doors.c, picture.c, start.c and shared/system.c. save_data.cpp would compile, but it is built on save_file.cpp
LEFT_OUT = ['src/pc/' + n for n in 'd3d_device.c input.cpp main.c movie.cpp movie_graph.cpp resource_cache.cpp save_data.cpp save_file.cpp sound/sound.cpp sound/sound_engine.cpp sound/sound_pack.cpp sound/sound_stream.cpp'.split()]
if __name__ == '__main__': trial.main(__doc__, HERE, R, changes.make, LEFT_OUT, ['doors.c', 'picture.c', 'start.c'])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
