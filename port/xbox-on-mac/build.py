"""Builds the Xbox version as a 64-bit program for a Mac with Apple's chip. A trial: no sound, no films, no saved games, no keys, and pictures only of frames that are asked for.
  python3 -I port/xbox-on-mac/build.py                                    makes a changed copy of the source (changes.py) and builds it: work/port/xbox-on-mac/sh4-xbox-on-mac
  python3 -I port/xbox-on-mac/build.py --run "<the disc's folder>"        and runs it: 1,500 frames of a new game in the subway (stage 2, scene 3)
  python3 -I port/xbox-on-mac/build.py --run "<the disc's folder>" --all  and runs a new game in each scene of the game's lists
  ... --jobs <n>      how many at once; 4 if nothing is said
It needs Apple's command line tools (xcode-select --install) and, to run, a folder with the files of the American disc (default.xbe with data, movie and demo beside it); it only reads there.
No compiler of Microsoft's, no header of theirs. How to start the program by hand: port/shared/start.c; how to get a picture: port/xbox-on-mac/picture.cpp.
Exit status: 0 built, and every start that was asked for ran to its end; 1 not; 2 the command was not understood."""
import sys, pathlib
HERE = pathlib.Path(__file__).resolve().parent; R = HERE.parents[1]; sys.path += [str(HERE), str(R / 'port/shared')]; import changes, trial
FLAGS = ['-include', str(R / 'port/shared/include/windows.h'), '-Dmain=sh4_main']
if __name__ == '__main__': trial.main(__doc__, HERE, R / 'xbox', changes.make, [], ['console.cpp', 'nothing.c', 'picture.cpp', 'sound.cpp'], FLAGS)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
