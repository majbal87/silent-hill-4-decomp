"""Write a compiler-style object file (COFF, i386) from Python. Used for the pieces our source cannot give yet: bytes taken from the
original program, fixed addresses of things outside a test link, and filler that puts a stretch at its real address.
  write_obj(path, sections, symbols)          obj_bytes(sections, symbols) gives the file's bytes instead
    sections: list of dict(name, data=bytes or None, size=int (for uninitialised), flags=int, align=1..8192, relocs=[(offset, symbol name, type)],
                           comdat=0 or a selection number (1 no duplicates, 2 any))
    symbols : list of (name, section index starting at 1 | 0 undefined | -1 absolute, value, storage class 2 external / 3 static)
              or (name, 0, another name, 105): a second name of that one, which stands before it in the list
  Flags: TEXT, DATA, RDATA, BSS below."""
import struct
TEXT = 0x60000020; DATA = 0xC0000040; RDATA = 0x40000040; BSS = 0xC0000080
def write_obj(path, sections, symbols): open(path, 'wb').write(obj_bytes(sections, symbols))
def obj_bytes(sections, symbols):
    strtab = bytearray(b'\0\0\0\0')
    def nm8(n):
        b = n.encode('latin1')
        if len(b) <= 8: return b.ljust(8, b'\0')
        o = len(strtab); strtab.extend(b + b'\0'); return struct.pack('<II', 0, o)
    symidx = {}; symrec = bytearray(); k = 0
    for i, s in enumerate(sections):       # one record per section first, with the COMDAT facts in its auxiliary record
        size = len(s['data']) if s.get('data') is not None else s.get('size', 0)
        symrec += nm8(s['name']) + struct.pack('<IhHBB', 0, i + 1, 0, 3, 1)
        symrec += struct.pack('<IHHIHB3x', size, len(s.get('relocs', [])), 0, 0, 0, s.get('comdat', 0)); k += 2
    for n, sec, val, cls in symbols:
        if cls == 105: symidx[n] = k; symrec += nm8(n) + struct.pack('<IhHBB', 0, 0, 0, 105, 1) + struct.pack('<II10x', symidx[val], 3); k += 2; continue
        symidx[n] = k; symrec += nm8(n) + struct.pack('<IhHBB', val & 0xffffffff, sec, 0x20 if (sec > 0 and sections[sec - 1]['flags'] & 0x20) else 0, cls, 0); k += 1
    hdr = 20 + 40 * len(sections); pos = hdr; body = bytearray(); sh = bytearray()
    for s in sections:
        data = s.get('data'); size = len(data) if data is not None else s.get('size', 0)
        al = s.get('align', 1).bit_length() << 20; fl = s['flags'] | al | (0x1000 if s.get('comdat') else 0)
        rel = s.get('relocs', []); ro = pos if data is not None else 0
        if data is not None: body += data; pos += len(data)
        rp = pos if rel else 0
        for off, name, typ in rel: body += struct.pack('<IIH', off, symidx[name], typ)
        pos += 10 * len(rel)
        sh += nm8(s['name']) if len(s['name']) <= 8 else (('/%d' % (len(strtab))).encode().ljust(8, b'\0'), strtab.extend(s['name'].encode() + b'\0'))[0]
        sh += struct.pack('<IIIIIIHHI', 0, 0, size, ro, rp, 0, len(rel), 0, fl)
    struct.pack_into('<I', strtab, 0, len(strtab))
    return struct.pack('<HHIIIHH', 0x14c, len(sections), 0, pos, k, 0, 0) + sh + body + symrec + strtab
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
