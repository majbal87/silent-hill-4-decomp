"""resources.py <SILENT HILL 4.exe> <out.obj>: copies the resources of the player's own program (the texts of fatal errors, the mouse pointer, the icon, the version) into an object file
that the linker takes. build.py starts it with work/sh4.exe. The object holds Konami's data: it stays in work/ and is not passed on."""
import sys, struct
u = struct.unpack_from; b = open(sys.argv[1], 'rb').read()
pe, = u('<I', b, 60); n_sections, = u('<H', b, pe + 6); optional, = u('<H', b, pe + 20); rva, size = u('<II', b, pe + 24 + 96 + 2 * 8)          # the third of the header's 16 tables is the resources'
if not size: sys.exit(f'{sys.argv[1]} has no resources')
for i in range(n_sections):
    vsize, va, rsize, raw = u('<4I', b, pe + 24 + optional + 40 * i + 8)
    if va <= rva < va + max(vsize, rsize): d = bytearray(b[raw + rva - va:raw + rva - va + size])
leaves = []          # places of the entries that hold the address of a piece of data
def walk(at):
    named, numbered = u('<HH', d, at + 12)
    for i in range(named + numbered):
        to, = u('<I', d, at + 16 + 8 * i + 4)
        if to >> 31: walk(to & 0x7fffffff)
        else: leaves.append(to)
walk(0); first = min(u('<I', d, l)[0] for l in leaves) - rva          # the tree stands in front, the data behind it
for l in leaves: struct.pack_into('<I', d, l, u('<I', d, l)[0] - rva - first)
tree, data = bytes(d[:first]), bytes(d[first:])
# a COFF object with two sections, .rsrc$01 (the tree) and .rsrc$02 (the data), and a link of kind 7 (an address relative to the program's) for each leaf
links = b''.join(struct.pack('<IIH', l, 0, 7) for l in leaves); at = 20 + 2 * 40
def section(name, body, place, links_at, n): return struct.pack('<8s6I2HI', name, 0, 0, len(body), place, links_at, 0, n, 0, 0x40300040)
out = struct.pack('<HHIIIHH', 0x14c, 2, 0, at + len(tree) + len(links) + len(data), 1, 0, 0)
out += section(b'.rsrc$01', tree, at, at + len(tree), len(leaves)) + section(b'.rsrc$02', data, at + len(tree) + len(links), 0, 0) + tree + links + data
out += struct.pack('<8sIhHBB', b'_resourc', 0, 2, 0, 2, 0) + struct.pack('<I', 4)
open(sys.argv[2], 'wb').write(out); print(f'resources of your copy of the game: {len(leaves)} pieces, {len(d):,} bytes')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
