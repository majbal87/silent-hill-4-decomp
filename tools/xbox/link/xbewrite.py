"""Write an Xbox program file (default.xbe) from its sections. The step that Microsoft's kit does after the link, as a tool of ours.
  carried(original bytes) -> dict     everything that cannot come out of a link or a rule and is taken from the owner's own program file
  write(sections, c, entry, kernel_table, tls, debug_record, placed=False) -> (file bytes, marks)
      sections: list of dict(name, size (in memory), data (its bytes from the start; zeros at the end may be left out), flags), in the file's order.
                With keep=True too: its zeros go into the file
      placed: each section stands at its own `va`, and there may be room between them (free.py). Without it the writer finds the addresses, and a `va` that is given must be the same
      c: what carried() gave        entry, kernel_table, tls, debug_record: addresses, from the link
      marks: list of (file offset, end, 'rule' | 'carried' | 'section'): where each byte of the header region came from
What is computed by rule (each rule holds for the owner's file; docs/xbox/whole-file.md lists them):
  every address and size in the header, the section table with its SHA-1 values, the page counters, the section names, where the library
  table, the file name, the path and the logo stand, the scrambled entry point and kernel table address, the size of the headers and of the image.
What is carried: the 256 signature bytes, the certificate, the logo picture, both times, the flags, the stack and heap sizes, the four numbers
  left from the linker's lost file (its base, size, checksum, time), the library names and versions, the debug path, and each section's flags.
Usage as a program:  python3 -I tools/xbox/link/xbewrite.py [default.xbe]
  the test of the writer alone: cuts the sections out of the owner's file, writes the file anew and compares. Exit status 0: equal in every byte."""
import sys, struct, hashlib, pathlib
R = pathlib.Path(__file__).resolve().parent.parent.parent.parent
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
ENTRY_KEY, THUNK_KEY = 0xA8FC57AB, 0x5B6D40B6      # the shop version's keys (public: the format's description gives both pairs)
up = lambda v, a: (v + a - 1) // a * a

def sections_of(d):
    """the owner's file cut into its sections: list of dict(name, va, size, data, flags)"""
    base = u(d, 'I', 0x104)[0]; n, at = u(d, 'II', 0x11c); out = []
    for i in range(n):
        fl, va, vs, ra, rs, na = u(d, '6I', at - base + 0x38 * i)
        out.append(dict(name=d[na - base:d.index(b'\0', na - base)].decode('latin1'), va=va, size=vs, data=d[ra:ra + rs], flags=fl))
    return out

def carried(d):
    base = u(d, 'I', 0x104)[0]; cert = u(d, 'I', 0x118)[0] - base; nlib, libs = u(d, 'II', 0x160); z = lambda a: d[a - base:d.index(b'\0', a - base)]
    logo, logosz = u(d, 'II', 0x170); uname = u(d, 'I', 0x154)[0] - base; e = uname
    while d[e:e + 2] != b'\0\0': e += 2
    return dict(signature=d[4:0x104], base=base, time=u(d, 'I', 0x114)[0], flags=u(d, 'I', 0x124)[0], stack=u(d, 'I', 0x130)[0],
                heap=u(d, 'II', 0x134), pe=u(d, '4I', 0x13c),      # the linker's lost file: its place in memory, its size, checksum and time
                certificate=d[cert:cert + u(d, 'I', cert)[0]], libraries=d[libs - base:libs - base + 16 * nlib],
                path=z(u(d, 'I', 0x14c)[0]), file_name_16=d[uname:e], logo=d[logo - base:logo - base + logosz],
                section_flags={s['name']: s['flags'] for s in sections_of(d)})

def write(sections, c, entry, kernel_table, tls, debug_record, placed=False):
    base = c['base']; n = len(sections); marks = []
    HEAD = 0x184                                                    # the size of the fixed header in this kit (5849); the certificate follows
    cert = HEAD; sec_at = cert + len(c['certificate']); cnt_at = sec_at + 0x38 * n; names_at = cnt_at + 2 * n
    names = b''.join(s['name'].encode('latin1') + b'\0' for s in sections)
    libs_at = up(names_at + len(names), 4); nlib = len(c['libraries']) // 16
    lib_names = [c['libraries'][16 * i:16 * i + 8].rstrip(b'\0') for i in range(nlib)]
    uname_at = libs_at + 16 * nlib; path_at = uname_at + len(c['file_name_16']) + 2
    logo_at = up(path_at + len(c['path']) + 1, 4); headers = up(logo_at + len(c['logo']), 4)
    # where the sections stand: in memory packed at 32 bytes behind the headers' 4 KB, in the file each at the next 4 KB line
    va = base + up(headers, 0x1000); ra = up(headers, 0x1000); lay = []
    for s in sections:
        d = bytes(s['data']); assert len(d) <= s['size'], s['name']
        if not s['flags'] & 8 and not s.get('keep'): d = d.rstrip(b'\0'); d += bytes(-len(d) % 4); d = d[:s['size']] if len(d) > s['size'] else d      # a file put in whole keeps its zeros
        if placed: va = s['va']
        if 'va' in s and s['va'] != va: raise SystemExit(f"{s['name']}: the rule puts it at {va:#x}, it is given at {s['va']:#x}")
        lay.append((s, va, ra, d)); va = up(va + s['size'], 32); ra = up(ra + len(d), 0x1000)
    image = va - base; out = bytearray(ra)
    def put(o, b, kind): out[o:o + len(b)] = b; marks.append((o, o + len(b), kind))
    put(0, b'XBEH', 'rule'); put(4, c['signature'], 'carried')
    w = lambda o, v, kind='rule': put(o, struct.pack('<I', v & 0xffffffff), kind)
    w(0x104, base, 'carried'); w(0x108, headers); w(0x10c, image); w(0x110, HEAD); w(0x114, c['time'], 'carried'); w(0x118, base + cert); w(0x11c, n); w(0x120, base + sec_at)
    w(0x124, c['flags'], 'carried'); w(0x128, entry ^ ENTRY_KEY, 'carried'); w(0x12c, tls, 'carried'); w(0x130, c['stack'], 'carried'); w(0x134, c['heap'][0], 'carried'); w(0x138, c['heap'][1], 'carried')
    for i, v in enumerate(c['pe']): w(0x13c + 4 * i, v, 'carried')
    w(0x14c, base + path_at); w(0x150, base + path_at + c['path'].rfind(b'\\') + 1); w(0x154, base + uname_at); w(0x158, kernel_table ^ THUNK_KEY); w(0x15c, 0)
    w(0x160, nlib); w(0x164, base + libs_at); w(0x168, base + libs_at + 16 * lib_names.index(b'XBOXKRNL')); w(0x16c, base + libs_at + 16 * lib_names.index(b'XAPILIB'))
    w(0x170, base + logo_at); w(0x174, len(c['logo'])); put(0x178, bytes(8), 'rule'); w(0x180, debug_record, 'carried')
    put(cert, c['certificate'], 'carried')
    no = names_at
    for i, (s, a, r, d) in enumerate(lay):
        # the two page counters: a section's last page is the next one's first, so they share a counter; the last section has one for both
        head = cnt_at + 2 * i; tail = cnt_at + 2 * min(i + 1, n - 1); o = sec_at + 0x38 * i
        put(o, struct.pack('<I', s['flags']), 'carried'); put(o + 4, struct.pack('<8I', a, s['size'], r, len(d), base + no, 0, base + head, base + tail), 'rule')
        put(o + 36, hashlib.sha1(struct.pack('<I', len(d)) + d).digest(), 'rule'); no += len(s['name']) + 1
        out[r:r + len(d)] = d; marks.append((r, r + len(d), 'section'))
    put(cnt_at, bytes(2 * n), 'rule'); put(names_at, names + bytes(libs_at - names_at - len(names)), 'rule'); put(libs_at, c['libraries'], 'carried')
    put(uname_at, c['file_name_16'] + b'\0\0', 'carried'); put(path_at, c['path'] + bytes(logo_at - path_at - len(c['path'])), 'carried'); put(logo_at, c['logo'], 'carried')
    return bytes(out), marks, [(s['name'], a, r, len(d)) for s, a, r, d in lay]

def count(marks, upto):
    k = {}
    for a, b, kind in marks:
        if a < upto: k[kind] = k.get(kind, 0) + min(b, upto) - a
    return k

if __name__ == '__main__':
    p = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else R / 'original/xbox-us/default.xbe'
    if not p.is_file(): sys.exit(__doc__)
    d = p.read_bytes(); c = carried(d); S = sections_of(d); base = c['base']
    for s in S:
        s.pop('va')                                                 # the writer must find every address itself
        s['data'] = s['data'] + bytes(s['size'] - len(s['data']))   # and how many bytes go into the file: it gets each section as it is in memory
    entry = u(d, 'I', 0x128)[0] ^ ENTRY_KEY; thunk = u(d, 'I', 0x158)[0] ^ THUNK_KEY
    out, marks, lay = write(S, c, entry, thunk, u(d, 'I', 0x12c)[0], u(d, 'I', 0x180)[0])
    hdr = u(d, 'I', 0x108)[0]; k = count(marks, hdr); same = out == d
    print(f'{p.name}: {len(d)} bytes, SHA-1 {hashlib.sha1(d).hexdigest()}')
    print(f'written anew from its {len(S)} sections: {len(out)} bytes, SHA-1 {hashlib.sha1(out).hexdigest()}: ' + ('EQUAL in every byte' if same else 'DIFFERENT'))
    if not same:
        bad = [i for i in range(min(len(out), len(d))) if out[i] != d[i]]; print(f'  {len(bad)} bytes differ, first at file offset {bad[0]:#x}' if bad else '  the lengths differ')
    print(f'the headers ({hdr:#x} bytes): {k.get("rule", 0)} bytes by rule, {k.get("carried", 0)} carried from the file, {hdr - k.get("rule", 0) - k.get("carried", 0)} zero filler')
    print('given to the writer as addresses, which a link gives: entry point, kernel table, thread-local storage table, debug record (16 bytes of the header)')
    sys.exit(0 if same else 1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
