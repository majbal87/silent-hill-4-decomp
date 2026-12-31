"""Library files of our own for the PC program: the same as Microsoft's for the linker, but each member that has a right source is our object. tools/link/complete.py uses this; nothing to run here.
A library file is a row of members (object files, or records of functions in DLLs) behind a list that says which member defines which name.
  archive(members)          the bytes of a library file. members: [(name, bytes)] in their order
  imports(lines)            {library file: members} from the lines of libs/pc/imports.tsv: the import libraries (kernel32.lib and the others)
  with_names(b, asks, gives)   our object with the names of functions that we do not have because the linker left them out. asks: what they ask other files for. That decides the order in which the linker takes
                            members and functions of DLLs (docs/final-link.md, "Imports"). gives: what other code asks this member for, which the linker removes too; without it the link stops. For each of these a
                            piece of one byte, which the linker throws away again as it did with the real one. Not one byte of the program comes from here; if one did, the comparison would show it
  names_only(asks, gives)   the same without an object of ours: a member of which nothing is in the program
  mixed(...)                a member that is only partly right: Microsoft's object, in which our pieces stand in place of its own (see there)
What the form of these files is: Microsoft's public "PE and COFF Specification"."""
import struct, collections
from coff import Obj, crc, insert_pieces
from mkobj import obj_bytes, TEXT

IDATA = 0xC0000040          # the import tables can be written to: Windows puts the addresses in when the program starts

class Wrong(Exception): pass

def defines(b):
    """the names that a member brings with it, for the library's list -> (names it defines, names it only gives room: `int x;` in C)"""
    if b[:4] == b'\0\0\xff\xff': n = b[20:].split(b'\0')[0].decode('latin1'); return [n, '__imp_' + n], []          # a function of a DLL: called by its name through a jump that the linker makes, or through its entry in the address table
    S = [y for y in Obj('', b).symbols if y and (y.cls == 2 or y.cls == 105 and struct.unpack_from('<I', y.aux, 4)[0] == 3)]          # 105, 3: a second name for another function, from assembly
    return [y.name for y in S if y.cls == 105 or y.sec != 0], [y.name for y in S if y.cls == 2 and y.sec == 0 and y.value]

def archive(members):
    head = lambda name, size: f'{name:<16}{0:<12}{"":<6}{"":<6}{0:<8}{size:<10}`\n'.encode('latin1')
    long = bytearray(); field = []
    for name, b in members:
        if len(name) < 16: field.append(name + '/')
        else: field.append(f'/{len(long)}'); long += name.encode('latin1') + b'\0'
    names = {}; room = {}                               # a name that several members define belongs to the first of them; one that only gets room counts if nobody defines it
    for i, (name, b) in enumerate(members):
        for D, L in zip((names, room), defines(b)): [D.setdefault(n, i) for n in L]
    names = {**room, **names}
    pad = lambda n: n + (n & 1); text = b''.join(n.encode('latin1') + b'\0' for n in names); ordered = sorted(names, key=lambda n: n.encode('latin1'))
    one = 4 + 4 * len(names) + len(text); two = 4 + 4 * len(members) + 4 + 2 * len(names) + len(text)
    at = 8 + 60 + pad(one) + 60 + pad(two) + (60 + pad(len(long)) if long else 0); place = []
    for name, b in members: place.append(at); at += 60 + pad(len(b))
    out = bytearray(b'!<arch>\n')
    def put(name, b): out.extend(head(name, len(b)) + b + b'\n' * (len(b) & 1))
    put('/', struct.pack('>I', len(names)) + b''.join(struct.pack('>I', place[i]) for i in names.values()) + text)          # two lists: the old form, in the order of the members, and Microsoft's, sorted by name
    put('/', struct.pack(f'<I{len(members)}I', len(members), *place) + struct.pack('<I', len(names)) + b''.join(struct.pack('<H', names[n] + 1) for n in ordered) + b''.join(n.encode('latin1') + b'\0' for n in ordered))
    if long: put('//', bytes(long))
    for f, (name, b), p in zip(field, members, place):
        assert len(out) == p; put(f, b)
    return bytes(out)

def imports(lines):
    """lines: [(line number, [library file, DLL, the function's name there or '-', number or '-', the name that objects ask for])]"""
    out = collections.defaultdict(list); seen = {}; dll_of = {}
    for i, q in lines:
        if len(q) != 5 or not q[0].endswith('.lib') or not (q[3] == '-' or q[3].isdigit() and int(q[3]) < 65536) or q[2] == q[3] == '-': raise Wrong(f'line {i}: must be a library file, a DLL, the name in the DLL or -, a number or -, the name that objects ask for')
        lib, dll, name, number, asked = q
        if asked in seen: raise Wrong(f'line {i}: {asked} stands in line {seen[asked]} already')
        if dll_of.setdefault(lib, dll) != dll: raise Wrong(f'line {i}: {lib} is the library of {dll_of[lib]}')
        # how the linker gets the DLL's name for the function out of the name that objects ask for: not at all (0, by number), without the first sign (2), without it and what stands behind the @ (3)
        kind = 0 if name == '-' else 3 if '@' in asked[1:] else 2; made = asked[1:].split('@')[0]
        if name != '-' and made != name: raise Wrong(f'line {i}: objects ask for {asked}, so the function in the DLL must be {made}, not {name}')
        seen[asked] = i; text = asked.encode('latin1') + b'\0' + dll.encode('latin1') + b'\0'
        out[lib].append((dll, struct.pack('<HHHHIIHH', 0, 0xffff, 0, 0x14c, 0, len(text), 0 if number == '-' else int(number), kind << 2) + text))
    for lib, members in out.items():
        # and the three small objects from which the linker makes the DLL's line in the import directory: the line, the empty one at the directory's end, the zeros at the end of its two tables
        dll = dll_of[lib]; b = dll.encode('latin1') + b'\0'; b += b'\0' * (len(b) & 1); line, end = '__IMPORT_DESCRIPTOR_' + dll.rsplit('.', 1)[0], f'\x7f{dll.rsplit(".", 1)[0]}_NULL_THUNK_DATA'
        part = lambda name, data, align, relocs=(): dict(name=name, flags=IDATA, align=align, data=data, relocs=list(relocs))
        members[:0] = [(dll, obj_bytes([part('.idata$2', bytes(20), 4, [(12, '.idata$6', 7), (0, '.idata$4', 7), (16, '.idata$5', 7)]), part('.idata$6', b, 2)],
                                       [(line, 1, 0, 2), ('.idata$6', 2, 0, 3), ('.idata$4', 0, IDATA, 104), ('.idata$5', 0, IDATA, 104), ('__NULL_IMPORT_DESCRIPTOR', 0, 0, 2), (end, 0, 0, 2)])),
                       (dll, obj_bytes([part('.idata$3', bytes(20), 4)], [('__NULL_IMPORT_DESCRIPTOR', 1, 0, 2)])),
                       (dll, obj_bytes([part('.idata$5', bytes(4), 4), part('.idata$4', bytes(4), 4)], [(end, 1, 0, 2)]))]
    return dict(out)

STAND_IN = b'\xcc'           # int 3: a stand-in is never called

def with_names(b, asks, gives):
    if gives: b = insert_pieces(b, [(len(Obj('', b).sections) + 1, '.text', STAND_IN, n) for n in gives])
    mach, n, ts, sp, ns, opt, ch = struct.unpack_from('<HHIIIHH', b, 0); texts = bytearray(b[sp + 18 * ns:]); add = bytearray()
    for name in asks:
        e = name.encode('latin1')
        if len(e) <= 8: add += e.ljust(8, b'\0')
        else: add += struct.pack('<II', 0, len(texts)); texts += e + b'\0'
        add += struct.pack('<IhHBB', 0, 0, 0, 2, 0)
    out = bytearray(b[:sp + 18 * ns]) + add; struct.pack_into('<I', out, 12, ns + len(asks)); struct.pack_into('<I', texts, 0, len(texts)); return bytes(out + texts)

def names_only(asks, gives): return obj_bytes([dict(name='.text', flags=TEXT, align=1, data=STAND_IN, comdat=1) for _ in gives], [(n, i, 0, 2) for i, n in enumerate(gives, 1)] + [(n, 0, 0, 2) for n in asks])

def mixed(d, pieces):
    """d: the bytes of Microsoft's object. pieces {number of a section: (our bytes, [(place, number of a symbol of Microsoft's object, kind)])}. The bytes and what each link leads to are ours; the order of the
    pieces, the names and every piece that we do not have right are Microsoft's"""
    b = bytearray(d); o = Obj('', d); first = 20 + struct.unpack_from('<H', b, 16)[0]
    for num, (data, links) in pieces.items():
        x = o.sections[num - 1]; raw, rel = struct.unpack_from('<II', b, first + 40 * (num - 1) + 20)
        if (len(data), len(links)) != (x.size, len(x.relocs)): raise Wrong(f'section {num}: ours has {len(data)} bytes and {len(links)} links, Microsoft\'s {x.size} and {len(x.relocs)}')          # the judge has called them equal, so this cannot be
        b[raw:raw + x.size] = data; b[rel:rel + 10 * len(links)] = b''.join(struct.pack('<IIH', *l) for l in links)
        for y in o.symbols:                             # the section's own record holds a checksum of its bytes
            if y and y.cls == 3 and y.naux and y.sec == num and y.value == 0 and y.name == x.name and struct.unpack_from('<I', y.aux, 8)[0]: struct.pack_into('<I', b, struct.unpack_from('<I', b, 8)[0] + 18 * (y.idx + 1) + 8, crc(data))
    return bytes(b)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
