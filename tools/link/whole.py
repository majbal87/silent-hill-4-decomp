"""What a link of the WHOLE program file needs beyond the game's code and data, and how the linker's file becomes the game's file.
Used by reallink.py --whole and final.py; nothing to run here.

Before the link (cuts, regions, inputs):
  - /DEBUG makes the linker write the debug directory (28 bytes, first thing of the plain part of .rdata) and the debug record
    (.rdata$debug: 'RSDS', identifier, age, the .pdb's path). Those two stretches are cut out of the blobs.
    The linker's PDB writer asks Windows' RPCRT4.dll for a new identifier; wibo has no such function, so a stand-in RPCRT4.dll is built
    here (rpcrt4.c) that hands out the game's own identifier. The program is linked twice into the same .pdb, which gives the game's age 2.
    The record holds the .pdb's full path, so ours is written to a folder in /tmp whose name makes the path exactly as long as Konami's
    (43 letters): the record has the right length, and what stands behind it its right place. rebuild() puts Konami's path back (taken).
  - The import tables. With the original libraries (tools/link/libs.py) the linker makes them itself from Microsoft's import libraries;
    import_inputs() makes it meet the names in the game's order. Without them they stay the original's bytes, but under their real names
    (.idata$5 the address table, $2 the directory, $4 and $6 the names): the linker then puts them where it puts import tables, and
    writes their place into the header by itself.
  - .data1 (constants of D3DX; only without the libraries) and .rsrc (the texts of the fatal errors in six languages, ML_ERRMSG; the mouse pointer,
    the icon, the version, the manifest) are sections of their own, given as blobs.
After the link (rebuild): the header as the unpacking tool left it, 512-byte file alignment, the debug record's own facts, the changes by hand.
Every address here is seen in the game (docs/final-link.md)."""
import sys, re, struct, subprocess, pathlib, shutil, tempfile, atexit
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from model import *
from coff import BASE
from mkobj import write_obj, TEXT, DATA, RDATA, BSS
IAT = (0x5b7000, 0x5b7280)             # the import address table and 24 zero bytes: the plain part of .rdata starts on a 32-byte line
DEBUG_DIR = (0x5b7280, 0x5b729c)
RSDS = (0x5d2a8c, 0x5d2ad0)            # Konami's record: 24 bytes and the 44 of "c:\usr\work\SH4_WIN32\exe\sh4_eu_retail.pdb"
XDATA0 = 0x5d2b68                      # .xdata$x; between the record and it stands .rdata$r (type information of C++ classes)
IMPDIR = (0x5d3524, 0x5d3600); ILT = (0x5d3600, 0x5d3868); HINTS = (0x5d3868, 0x5b7000 + 0x1d302)
DATA1 = (0x13de000, 0x13de8d4); RSRC = (0x13df000, 0x13df000 + 0x3d4b)

class Failed(Exception): pass


_pdb = None
def pdb():
    """(the .pdb's path as the linker is told it, the file): in a folder of its own in /tmp, 43 letters like Konami's c:\\usr\\work\\SH4_WIN32\\exe\\sh4_eu_retail.pdb"""
    global _pdb
    if _pdb is None:
        d = pathlib.Path(tempfile.mkdtemp(prefix='sh4-link--', dir='/tmp')); atexit.register(shutil.rmtree, d, ignore_errors=True)
        _pdb = f'Z:\\tmp\\{d.name}\\sh4_eu_retail.pdb', d / 'sh4_eu_retail.pdb'
        if len(_pdb[0]) + 1 != RSDS[1] - RSDS[0] - 24: raise Failed(f'the .pdb\'s path has {len(_pdb[0])} letters, Konami\'s 43')
    return _pdb

def cuts(M, D):
    """what the linker makes by itself: left out of the blobs"""
    return [('debug directory', *DEBUG_DIR), ('debug record', *RSDS)] + ([('import address table', *IAT), ('import tables', IMPDIR[0], HINTS[1])] if M.L else [])

def regions(M, D):
    """stretches of blobs that carry a group name of their own: (group, from, to)"""
    return [('.idata$5', *IAT), ('.rdata$r', RSDS[1], XDATA0), ('.xdata$x', XDATA0, IMPDIR[0]), ('.idata$2', IMPDIR[0], IMPDIR[1] - 20), ('.idata$3', IMPDIR[1] - 20, IMPDIR[1]),
            ('.idata$4', *ILT), ('.idata$6', *HINTS)]

def import_names(M):
    """the names of the imports in the order in which the whole link meets them (libs.take: our objects, the removed ones, the samples, then
    the members of the libraries): ([the first time through the libraries], [later])"""
    import libs as LB; names = [[], []]
    for t in LB.take(LB.objects(M), M.L)[0]:
        if t.imp: names[t.turn > 0].append('__imp_' + t.imp[2])
    return names

LATER = '_later'          # in front of an import's name: the name under which the libraries' members ask for it here, see import_inputs
def import_inputs(M, D, names):
    """With the real libraries: the import libraries on the command line, and two small objects without a byte that name the imports in the
    order of import_names(). The second is the member of a library behind them, so the linker meets it when it has been through once. The
    members of the libraries, which stand among our objects here, ask for those names as LATER + name; the second object says what that is.
    The linker's own work follows from that order alone: the table of names stands in it, first what was named on the first time through the
    libraries, then the rest; and the address table is all of them sorted by DLL with a sort that is not stable (docs/final-link.md, "The
    import tables"). Returns (objects to put first, libraries to put last)."""
    import libs as LB
    use = [n for n in LB.ORDER if n not in ('libcmt.lib', 'd3dx8.lib', 'strmbase.lib', 'strmiids.lib', 'dxguid.lib', 'uuid.lib', 'oldnames.lib')]
    for n in use: shutil.copyfile(M.L[n], D / n)
    write_obj(D / 'imports1.obj', [], [(n, 0, 0, 2) for n in names[0] + ['_imports_of_the_libraries']])
    write_obj(D / 'imports2.obj', [dict(name='.text', flags=TEXT, align=1, data=b'\xc3', comdat=1)], [('_imports_of_the_libraries', 1, 0, 2)] + [(n, 0, 0, 2) for n in names[1]] + [(LATER + n, 0, n, 105) for n in names[1]])
    p = subprocess.run([R / 'toolchain/wibo/wibo', R / 'toolchain/msvc7.0/Bin/LIB.EXE', '/NOLOGO', '/OUT:imports2.lib', 'imports2.obj'], cwd=D, capture_output=True, text=True, errors='replace')
    if p.returncode or not (D / 'imports2.lib').exists(): raise Failed('LIB.EXE made no imports2.lib: ' + (p.stdout + p.stderr)[-300:])
    return ['imports1.obj'], use + ['imports2.lib']

def inputs(M, D, want, data1=True):
    """write the extra objects into D and return their names; `want`: addresses that objects of ours name (they get a name in the blob). data1: .data1 as well (not when D3DX's own objects are in the link)"""
    exe = M.exe; at = lambda a: f'_at_{a:08x}'
    # the resources go by the two names Microsoft's resource converter gives them (.rsrc$01 the lists, .rsrc$02 the contents): under
    # the plain name .rsrc the linker crashes (experiment). Where the lists end is not needed: the split is after the first 16 bytes.
    for f, secs, (a, b) in (('blob_data1.obj', [('.data1', DATA, 16, DATA1[0], DATA1[1])], DATA1), ('blob_rsrc.obj', [('.rsrc$01', RDATA, 4, RSRC[0], RSRC[0] + 16), ('.rsrc$02', RDATA, 1, RSRC[0] + 16, RSRC[1])], RSRC))[0 if data1 else 1:]:
        S = []
        for nm, fl, al, x, y in secs:
            d = exe.rd(x, y - x)
            if len(d) != y - x: raise Failed(f'the game has no bytes for {nm}')
            S.append(dict(name=nm, flags=fl, align=al, data=d))
        write_obj(D / f, S, [(at(a), 1, 0, 2)] + [(at(x), 1, x - a, 2) for x in want if a < x < b and len(secs) == 1])
    # the stand-in for RPCRT4.dll, with the identifier of the game's own debug record
    rec = exe.rd(*RSDS[:1], RSDS[1] - RSDS[0])
    if rec[:4] != b'RSDS': raise Failed('no debug record at 0x5d2a8c in the game')
    identifier(D, rec[4:20])
    return ['blob_data1.obj', 'blob_rsrc.obj'][0 if data1 else 1:]

def identifier(D, ident):
    """the stand-in for Windows' RPCRT4.dll, in D: hands these 16 bytes to the linker as the identifier of the program and its .pdb"""
    W = R / 'toolchain/wibo/wibo'; B = R / 'toolchain/msvc7.0/Bin'
    src = (pathlib.Path(__file__).resolve().parent / 'rpcrt4.c').read_text().replace('GAME_ID', ', '.join(f'0x{x:02x}' for x in ident))
    (D / 'rpcrt4.c').write_text(src)
    for cmd in ([W, next(p for p in B.iterdir() if p.name.lower() == 'cl.exe'), '/nologo', '/c', '/O1', 'rpcrt4.c'],
                [W, B / 'LINK.EXE', '/NOLOGO', '/DLL', '/NOENTRY', '/NODEFAULTLIB', '/EXPORT:UuidCreate=_UuidCreate@4', '/OUT:RPCRT4.dll', 'rpcrt4.obj']):
        p = subprocess.run(cmd, cwd=D, capture_output=True, text=True, errors='replace')
        if p.returncode: raise Failed('the stand-in RPCRT4.dll could not be built: ' + (p.stdout + p.stderr)[-400:])
    if not (D / 'RPCRT4.dll').exists(): raise Failed('the stand-in RPCRT4.dll could not be built')

# ---------------------------------------------------------------------------------------------------------------------------------
def rebuild(M, D):
    """The linker's program (D/out.exe) -> the game's file. Returns (bytes, how), `how` one letter per byte of the result:
         'L'  from the linker's file as it is (a section's bytes, or a header field copied over)
         'r'  made by rule from the linker's file (the section table's sizes and places, alignment)
         't'  taken: put in from the original because no link of ours can give it (see the list `notes` this function fills)
       and notes: [(what, number of bytes)]. The changes by hand are NOT in here: final.py puts them in as the last step."""
    exe = M.exe; g = exe.b; o = (D / 'out.exe').read_bytes(); u_ = struct.unpack_from; notes = []
    pe = u_('<I', o, 60)[0]; n = u_('<H', o, pe + 6)[0]; oh = pe + 24; so = oh + u_('<H', o, pe + 20)[0]
    S = [u_('<8s6I2HI', o, so + 40 * i) for i in range(n)]       # name, vsize, va, rawsize, rawptr, ...
    names = [s[0].rstrip(b'\0').decode() for s in S]
    if names != ['.text', '.rdata', '.data', '.data1', '.rsrc']: raise Failed(f'the linker\'s sections are {names}, not the game\'s five')
    out = bytearray(len(g)); how = bytearray(b't' * len(g))
    # 1. the DOS part: the unpacking tool's own 64 bytes ("Win32 only!"), in place of Microsoft's 192 with the 'Rich' record
    out[:0x40] = g[:0x40]; notes.append(('the DOS part of the header, written by the tool that unpacked the program', 0x40))
    # 2. the PE header: the linker's, 0x80 bytes earlier, with these fields as the tool left them
    H = bytearray(o[pe:pe + 24 + 224]); hw = bytearray(b'L' * len(H))
    def put(off, fmt, val, why):
        new = struct.pack(fmt, val)
        if H[off:off + len(new)] != new: H[off:off + len(new)] = new; hw[off:off + len(new)] = why.encode() * len(new)
    gh = 0x40; gv = lambda off, fmt: u_(fmt, g, gh + off)[0]
    put(8, '<I', gv(8, '<I'), 't')                 # the time of the link
    put(24 + 4, '<I', gv(24 + 4, '<I'), 't')       # SizeOfCode 0x280000, SizeOfInitializedData 0x1f9200, BaseOfData 0x281000: not the
    put(24 + 8, '<I', gv(24 + 8, '<I'), 't')       # linker's numbers for this program; left over from the packed file
    put(24 + 24, '<I', gv(24 + 24, '<I'), 't')
    put(24 + 36, '<I', 0x200, 'r')                 # file alignment 512
    put(24 + 60, '<I', 0x200, 'r')                 # size of the headers
    put(24 + 64, '<I', gv(24 + 64, '<I'), 't')     # the checksum the tool left (it is not this file's)
    for i in range(16):                            # of the 16 directories only imports and resources are kept
        a_ = 24 + 96 + 8 * i
        if i not in (1, 2) and H[a_:a_ + 8] != bytes(8): H[a_:a_ + 8] = bytes(8); hw[a_:a_ + 8] = b'r' * 8
    out[0x40:0x40 + len(H)] = H; how[0x40:0x40 + len(H)] = hw
    # 3. the section table and the file's layout: every section at the next 512-byte line; "size in memory" rounded up to 4096 and
    #    "size in the file" up to the last byte that is not zero and 4 more (all four sections obey, and so end with 4 zero bytes); .rsrc
    #    keeps the linker's kind of numbers
    st = 0x40 + len(H); pos = 0x200
    for i, (nm, vs, va, rs, ro, rp, lp, nr, nl, fl) in enumerate(S):
        name = names[i]; body = o[ro:ro + min(rs, vs)] + bytes(4); real = vs if name == '.rsrc' else len(body.rstrip(b'\0')) + 4
        if name == '.rsrc': nvs, nrs = vs, real + (-real % 0x200)
        else: nvs, nrs = vs + (-vs % 0x1000), real
        rec = struct.pack('<8s6I2HI', nm, nvs, va, nrs, pos, 0, 0, 0, 0, fl); old = o[so + 40 * i:so + 40 * i + 40]
        out[st + 40 * i:st + 40 * i + 40] = rec; how[st + 40 * i:st + 40 * i + 40] = bytes(ord('L') if x == y else ord('r') for x, y in zip(rec, old))
        body = body[:real]
        if len(body) != real: raise Failed(f'the linker\'s file has only {len(body)} of {real} bytes of {name}')
        out[pos:pos + real] = body; how[pos:pos + real] = b'L' * real
        end = pos + real; pos = end + (-end % 0x200); how[end:pos] = b'r' * (pos - end)       # zero bytes up to the next 512-byte line
    if pos != len(g): raise Failed(f'the rebuilt file has {pos} bytes, the game\'s has {len(g)}')
    notes.append(('header fields the tool left with numbers no link gives: time of the link, SizeOfCode, SizeOfInitializedData, BaseOfData, checksum', sum(1 for x in hw if x == ord('t'))))
    # 4. what Konami's link put into the debug directory and record, and ours cannot: the time, the size and text of the .pdb's path
    #    (and with our longer path, the bytes of the blob behind the record that had to wait)
    def take(a, b, what):
        fo = exe.off(a); out[fo:fo + b - a] = g[fo:fo + b - a]; how[fo:fo + b - a] = b't' * (b - a); notes.append((what, b - a))
    take(DEBUG_DIR[0] + 4, DEBUG_DIR[0] + 8, 'the time of the link in the debug directory')
    take(RSDS[0] + 4, RSDS[0] + 20, 'the identifier in the debug record (the stand-in RPCRT4.dll handed the game\'s own to the linker)')
    take(RSDS[0] + 24, RSDS[1], 'the .pdb\'s path in the debug record')
    return bytes(out), bytes(how), notes
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
