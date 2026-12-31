"""The five programs of Konami beside the game: how each was compiled and linked. check.py and origin.py read this; nothing to run here.

  file      its name in the game's folder
  out       where Konami's linker wrote it; the .pdb's path stands in the file, so the link is made under the same path
  cl        which compiler: 7.0 is Visual Studio .NET 2002, 7.1 is Visual Studio .NET 2003 (folders toolchain/msvc7.0 and msvc7.1)
  sources   in the order in which the linker got them
  pch       True: stdafx.cpp makes a precompiled header and the others use it. The window programs and drc.dll show it: the small functions of Microsoft's
            headers stand behind the program's own code, in stdafx.obj. The other programs come out the same with and without
  flags     the compiler's options
  link      the linker's options besides the common ones (LINK in check.py)
  libs      the libraries on the command line, in order; more are named in the sources (#pragma comment)
  resources a resource script, if there is one
  needs     other programs of these five whose import library it is linked with; they are built first
  edits     places somebody changed after Konami had built the file: (address, Konami's bytes, today's bytes, what). check.py compares the
            functions with Konami's bytes and puts today's into the finished file, as tools/hand-edits.tsv does it for the game
The options are the ones that give the original's bytes. Where several would, those of the project wizard of that Visual Studio are named."""
WINDOWS = 'kernel32 user32 gdi32 winspool comdlg32 advapi32 shell32 ole32 oleaut32 uuid odbc32 odbccp32'.split()
PLUGINS = r'd:\WORK\sh4_win32\plugins' + '\\'
DLL = '/O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _USRDLL /D _WINDLL /D _MBCS /EHsc /MT /GS /W3'.split()
EXE = '/O2 /Zc:wchar_t /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /EHsc /MT /GS /W3'.split()

PROGRAMS = {
    'checkdx': dict(file='checkdx.dll', out=PLUGINS + r'sh4checkspec\checkdx\Release\checkdx.dll', cl='7.0', sources=['checkdx.cpp', 'stdafx.cpp'], flags=DLL, link=['/DLL'], libs=WINDOWS),
    'CheckSpec': dict(file='CheckSpec.dll', out=PLUGINS + r'sh4checkspec\CheckSpec\Release\CheckSpec.dll', cl='7.0', sources=['CheckSpec.cpp', 'stdafx.cpp'], flags=DLL, link=['/DLL'], libs=WINDOWS,
        edits=[(0x10001671, '51ff151c900010', '90' * 7, 'CheckCtrl: the call of FreeLibrary (push ecx; call) was taken out'), (0x100016cd, '50ff151c900010', '90' * 7, 'CheckSoundDevice: the same (push eax; call)')]),
    'sh4check': dict(file='sh4check.exe', out=PLUGINS + r'sh4checkspec\sh4check\Release\sh4check.exe', cl='7.0', sources=['sh4check.cpp', 'sh4checkDlg.cpp', 'stdafx.cpp'], flags=EXE, link=[], libs=[],
        needs=['CheckSpec'], pch=True, resources='sh4check.rc'),
    'SH4Config': dict(file='SH4Config.exe', out=r'c:\WORK\sh4_win32\plugins\SH4Config\Release\SH4Config.exe', cl='7.0',
        sources=['ChildView.cpp', 'DlgOP.cpp', 'Input.cpp', 'MainFrm.cpp', 'PageButton1.cpp', 'PageButton2.cpp', 'PageButton3.cpp', 'SH4Config.cpp', 'stdafx.cpp'], flags=EXE, link=[], libs=[], pch=True, resources='SH4Config.rc'),
    'drc': dict(file='drc.dll', out=r'd:\Work\sh4_win32\plugins\drc\Release\drc.dll', cl='7.1', sources=['drc.cpp', 'stdafx.cpp'], flags=DLL, link=['/DLL'], libs=WINDOWS, pch=True, resources='drc.rc'),
}
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
