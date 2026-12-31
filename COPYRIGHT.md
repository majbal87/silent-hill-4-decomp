# Copyright and credit

Silent Hill 4: The Room, decompilation of the PC and Xbox versions.
What is mine in it: Copyright (C) 2026 Majbal87.

Made by Majbal87 ([github.com/majbal87](https://github.com/majbal87)). Its home is https://github.com/majbal87/silent-hill-4-decomp.

## Who holds what

- **Silent Hill 4: The Room is Konami's**: the game, its name, its program and everything in its files. The code in `src/`, `include/`, `xbox/`, `names/` and `package/konami/` was worked out from
  Konami's programs and follows them closely. No copyright is claimed on what is Konami's, and no licence is given for it: nobody here can give one.
- **Parts go back to others**: `src/pc/libvu0.c` and the names `sce...` to Sony; the names `ADX...` to CRI; `src/pc/movie_graph.cpp` and `include/pc_dshow_base.h` to Microsoft (sample Texture3D, DirectShow
  base classes, ATL; the base classes are under the MIT license, whose notice stands in that header, and for the ATL part there is no such licence), and in `src/pc/input.cpp` the lines that set the range of
  an axis, make and change the vibration and get a lost mouse back (DirectInput samples Joystick, FFConst and Mouse of the DirectX 8.1 SDK); `src/pc/md5.cpp` to Colin Plumb's public domain program.
- **What is mine**: the tools (`tools/`, `package/tools/`), the trials in `port/`, the pages (`README.md`, `START-HERE.md`, `docs/`, `xbox/README.md`, `package/README.md`), the comments, the names listed in `docs/our-names.tsv` and `tools/xbox/our-names.tsv`, and the
  work of putting it together. Copyright (C) 2026 Majbal87.
- **The picture at the top of the README** (`docs/banner.png`) shows the door of room 302, from the art that comes with GOG's release, cut, darkened and with the title added. It is Konami's. No copyright is claimed on it and no
  licence is given for it.
- **The second repository**, [silent-hill-4-needed](https://github.com/majbal87/silent-hill-4-needed), holds files of Microsoft and of GOG and three public libraries; none of these is mine. Its folder `libs/` holds the source of Microsoft's
  library code inside the two programs. It was worked out from the programs and from Microsoft's library files and follows them closely; what else its text rests on is said file by file in that folder's README.md; no copyright is claimed on what is Microsoft's. Mine there are the tools in
  `libs/tools/` and `libs/pc-by-behaviour/tools/`, the lists, the pages, the comments and my own names, and the repository's README and lists.

## The licence

For what is mine: the GNU General Public License, version 3 (the file `LICENSE`).

Additional permission under section 7 of the licence: you may pass on my part, changed or not, together with the code worked out from Konami's programs and the parts that go back to others.
That code need not be under this licence.

## If you use this work

As far as it is mine, you are welcome to read it, change it and share it. That covers the tools, the pages, the comments and my own names. It does not cover the code worked out from Konami's
programs, though my comments stand in the same files: for that code I can give no permission, and the file `LICENSE` does not change this. Please do not pass on a program built from it.

If you pass on a copy or a changed version of my part, the licence requires you to keep the notices, to say that you changed it and when, and to give your source under the same licence. What you
change for yourself you need not share.

One request beyond the licence: if you fork this or build something on it, a port, a mod or another decompilation, please say that it is built on this decompilation, keep my name on it and
link back to its home.
