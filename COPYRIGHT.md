# Copyright and credit

**Silent Hill 4 PC and Xbox decompilation by [Majbal87](https://github.com/majbal87).**

Majbal87 created and led the project to reconstruct the PC and Xbox programs of *Silent Hill 4: The Room* in C and C++ and verify the rebuilt files byte for byte against the originals.

Copyright (C) 2026 Majbal87 for the original contributions identified below.

## Required attribution

Under [GNU GPL version 3](LICENSE), section 7(b), the following additional term applies to the original copyrightable contributions in this repository that Majbal87 has authority to license. It applies to copies released with this term.

When you distribute those contributions, with or without modifications, you must preserve this attribution in the covered material or in the Appropriate Legal Notices displayed by a work containing it.

> Silent Hill 4 PC and Xbox decompilation by Majbal87.<br>
> https://github.com/majbal87/silent-hill-4-decomp

This includes forks, ports and mods that distribute covered contributions. The credit is for the decompilation project. It implies no endorsement of your changes. You may identify your own work separately.

The requirement applies only to Majbal87's covered contributions, including where they appear alongside third-party material. It does not apply to independently written code or to material belonging to Konami, Microsoft or other parties. It does not change the terms of copies previously released without this requirement.

## Who holds what

- **Silent Hill 4: The Room is Konami's**: the game, its name, its program and everything in its files. The code in `src/`, `include/`, `xbox/`, `names/` and `package/konami/` was worked out from
  Konami's programs and follows them closely. No copyright is claimed on what is Konami's, and no licence is given for it: nobody here can give one.
- **Parts go back to others**: `src/pc/libvu0.c` and the names `sce...` to Sony; the names `ADX...` to CRI; `src/pc/movie_graph.cpp` and `include/pc_dshow_base.h` to Microsoft (sample Texture3D, DirectShow
  base classes, ATL; the base classes are under the MIT license, whose notice stands in that header, and for the ATL part there is no such licence), and in `src/pc/input.cpp` the lines that set the range of
  an axis, make and change the vibration and get a lost mouse back (DirectInput samples Joystick, FFConst and Mouse of the DirectX 8.1 SDK); `src/pc/md5.cpp` to Colin Plumb's public domain program.
- **What is mine**: my original contributions to the decompilation, including original code and commentary, the reconstruction and verification tools in `tools/` and `package/tools/`, the experiments in `port/`, the documentation and the selection and arrangement of project material, including `docs/our-names.tsv` and `tools/xbox/our-names.tsv`. This covers only my copyrightable contributions, including those in files that also contain third-party work.
- **The picture at the top of the README** (`docs/banner.png`) shows the door of room 302, from the art that comes with GOG's release, cut, darkened and with the title added. It is Konami's. No copyright is claimed on it and no
  licence is given for it.
- **The second repository**, [silent-hill-4-needed](https://github.com/majbal87/silent-hill-4-needed), holds files of Microsoft and of GOG and three public libraries; none of these is mine. Its folder `libs/` holds the source of Microsoft's
  library code inside the two programs. It was worked out from the programs and from Microsoft's library files and follows them closely; what else its text rests on is said file by file in that folder's README.md; no copyright is claimed on what is Microsoft's. Mine there are the tools in
  `libs/tools/` and `libs/pc-by-behaviour/tools/`, the lists, the pages, the comments and my own names, and the repository's README and lists.

## Licence and additional permission

I license my original contributions under the [GNU General Public License, version 3](LICENSE), with the [attribution requirement above](#required-attribution).

Under GPLv3 section 7, I also give permission to distribute my contributions, modified or unmodified, alongside the code reconstructed from Konami's programs and other third-party material without requiring that material to be licensed under the GPL. This permission covers only my contributions. You must obtain any rights you need from the other rights holders.

When sharing covered work, follow the GPL's requirements for notices, marking and dating changes, and providing corresponding source where applicable. Private changes need not be published. Please do not redistribute a rebuilt game executable.
