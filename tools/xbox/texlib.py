"""Read the texture parts of the game's data files, Xbox and PC, and decode pictures to RGBA. Used by textures.py and texcmp.py.

Both sides keep the PS2's layout (PC source: src/sglib/texture/EHtexture/sg_texarc.c):
  a texture part = n_textures (16 bit), n_cluts (16 bit), 12 empty bytes, then offsets: the pictures, then the color tables ("cluts")
  picture head, 16 bytes: w (16 bit) at 0, h at 4, the PS2's pixel format at 8, load format at 9, version at 11, offset_to_data at 12
  clut head, 16 bytes:    psm at 0, version at 2, number of palettes at 4, offset_to_data at 12

What follows the heads differs:
  PC    picture.offset_to_data is 0 or leads to one pcFileTexture (include/pc_preload.h);
        clut.offset_to_data leads to one pcFileTexture for each palette: the picture already coloured with that palette, as a Direct3D texture
        (w, h at 0x20, Direct3D format at 0x28, number of mip levels at 0x2c, 8 sizes at 0x30, 8 offsets at 0x50).
  Xbox  picture.offset_to_data leads to a 0x30-byte record: an Xbox Direct3D texture head (Common, Data, Lock, Format, Size) at 0,
        then w at 0x20, h at 0x24, Xbox format number at 0x28, offset of the pixels at 0x2c (from the record).
        clut.offset_to_data leads to one 0x30-byte record for each palette: an Xbox Direct3D palette head (Common 0x00030001) at 0 and the
        offset of 256 colours of 4 bytes (blue, green, red, alpha) at 0x2c.
  This Xbox layout is not from any source: it was read from the files here and checked by decoding (see docs/xbox/data-files.md).
"""
import struct

def split(d):
    """The parts of a container file: list of (offset, bytes), or None."""
    if len(d) < 8: return None
    n = struct.unpack_from("<I", d, 0)[0]
    if n == 0 or n > 512 or 4 + 4 * n > len(d): return None
    offs = list(struct.unpack_from("<%dI" % n, d, 4))
    if offs[0] < 4 + 4 * n or offs[-1] > len(d): return None
    if any(b < a for a, b in zip(offs, offs[1:])): return None
    return [(o, d[o:e]) for o, e in zip(offs, offs[1:] + [len(d)])]

def is_texarc(p):
    if len(p) < 0x20: return False
    w = struct.unpack_from("<4I", p, 0); h = struct.unpack_from("<2H", p, 0)
    if not (w[1] == 0 and w[2] == 0 and w[3] == 0 and h[0] != 0 and (h[0] == h[1] or h[1] == 0)): return False
    n = h[0] + h[1]
    if 16 + 4 * n > len(p): return False
    offs = struct.unpack_from("<%dI" % n, p, 16)
    return all(16 + 4 * n <= o <= len(p) - 16 for o in offs)

def heads(p):
    """(pictures, cluts): pictures = list of dict(at, w, h, psm, load_psm, version, off); cluts = list of dict(at, psm, version, n, off)."""
    nt, nc = struct.unpack_from("<2H", p, 0)
    offs = struct.unpack_from("<%dI" % (nt + nc), p, 16)
    pics, cluts = [], []
    for o in offs[:nt]:
        w, _, h, _, psm, lpsm, _, ver, off = struct.unpack_from("<4H4BI", p, o)
        pics.append(dict(at=o, w=w, h=h, psm=psm, load_psm=lpsm, version=ver, off=off))
    for o in offs[nt:]:
        psm, ver, n, _, off = struct.unpack_from("<2h3I", p, o)
        cluts.append(dict(at=o, psm=psm, version=ver, n=n, off=off))
    return pics, cluts

# ---------------------------------------------------------------- PC
def pc_tex(p, at):
    """A pcFileTexture at `at`: dict(w, h, fmt, levels, sizes, offsets, at)."""
    w, h, fmt, n = struct.unpack_from("<4I", p, at + 0x20)
    sizes = struct.unpack_from("<8I", p, at + 0x30); offs = struct.unpack_from("<8I", p, at + 0x50)
    return dict(at=at, w=w, h=h, fmt=fmt, levels=n, sizes=sizes[:n] if n <= 8 else sizes, offsets=offs[:n] if n <= 8 else offs)

def fmt_name(f):
    names = {20: "R8G8B8", 21: "A8R8G8B8", 22: "X8R8G8B8", 23: "R5G6B5", 24: "X1R5G5B5", 25: "A1R5G5B5", 26: "A4R4G4B4", 28: "A8", 41: "P8", 50: "L8"}
    if f in names: return names[f]
    b = struct.pack("<I", f)
    return b.decode("latin1") if all(32 < c < 127 for c in b) else "0x%x" % f

def _c565(c):
    r = c >> 11; g = (c >> 5) & 63; b = c & 31
    return ((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2))

def _dxt_colors(c0, c1, four):
    a = _c565(c0); b = _c565(c1)
    if four or c0 > c1:
        return (a + (255,), b + (255,), tuple((2 * x + y) // 3 for x, y in zip(a, b)) + (255,), tuple((x + 2 * y) // 3 for x, y in zip(a, b)) + (255,))
    return (a + (255,), b + (255,), tuple((x + y) // 2 for x, y in zip(a, b)) + (255,), (0, 0, 0, 0))

def pc_decode(p, t, level=0):
    """RGBA bytes (w*h*4) of one level of a PC texture. Knows DXT1, DXT3, DXT5, A8R8G8B8, X8R8G8B8."""
    w = max(1, t["w"] >> level); h = max(1, t["h"] >> level)
    d = p[t["at"] + t["offsets"][level]: t["at"] + t["offsets"][level] + t["sizes"][level]]
    out = bytearray(w * h * 4)
    name = fmt_name(t["fmt"])
    if name in ("A8R8G8B8", "X8R8G8B8"):
        for i in range(w * h):
            b, g, r, a = d[4 * i:4 * i + 4]
            out[4 * i:4 * i + 4] = bytes((r, g, b, a if name[0] == "A" else 255))
        return w, h, bytes(out)
    if name not in ("DXT1", "DXT3", "DXT5"):
        raise ValueError("format " + name)
    bs = 8 if name == "DXT1" else 16
    bw = (w + 3) // 4; bh = (h + 3) // 4
    for by in range(bh):
        for bx in range(bw):
            o = (by * bw + bx) * bs
            alpha = None
            if name == "DXT3":
                av = int.from_bytes(d[o:o + 8], "little"); alpha = [((av >> (4 * i)) & 15) * 17 for i in range(16)]; o += 8
            elif name == "DXT5":
                a0, a1 = d[o], d[o + 1]; bits = int.from_bytes(d[o + 2:o + 8], "little")
                if a0 > a1: tab = [a0, a1] + [((7 - i) * a0 + i * a1) // 7 for i in range(1, 7)]
                else: tab = [a0, a1] + [((5 - i) * a0 + i * a1) // 5 for i in range(1, 5)] + [0, 255]
                alpha = [tab[(bits >> (3 * i)) & 7] for i in range(16)]; o += 8
            c0, c1, idx = struct.unpack_from("<HHI", d, o)
            cols = _dxt_colors(c0, c1, name != "DXT1")
            for j in range(16):
                x = bx * 4 + (j & 3); y = by * 4 + (j >> 2)
                if x >= w or y >= h: continue
                c = cols[(idx >> (2 * j)) & 3]
                q = (y * w + x) * 4
                out[q] = c[0]; out[q + 1] = c[1]; out[q + 2] = c[2]; out[q + 3] = c[3] if alpha is None else alpha[j]
    return w, h, bytes(out)

# ---------------------------------------------------------------- Xbox
XFMT = {0x00: "L8", 0x01: "AL8", 0x02: "A1R5G5B5", 0x03: "X1R5G5B5", 0x04: "A4R4G4B4", 0x05: "R5G6B5", 0x06: "A8R8G8B8", 0x07: "X8R8G8B8",
        0x0b: "P8", 0x0c: "DXT1", 0x0e: "DXT3", 0x0f: "DXT5", 0x12: "LIN_A8R8G8B8", 0x1e: "LIN_X8R8G8B8", 0x19: "A8"}

def xb_tex(p, at):
    """The Xbox record of a picture at `at`."""
    common, data, lock, fmtw, size = struct.unpack_from("<5I", p, at)
    w, h, fmt, off = struct.unpack_from("<4I", p, at + 0x20)
    return dict(at=at, common=common, data=data, format_word=fmtw, size_word=size, w=w, h=h, fmt=fmt, off=off,
                d3d_fmt=(fmtw >> 8) & 0xff, levels=(fmtw >> 16) & 0xf, d3d_w=1 << ((fmtw >> 20) & 0xf), d3d_h=1 << ((fmtw >> 24) & 0xf))

def xb_pal(p, at):
    common, data = struct.unpack_from("<2I", p, at)
    off = struct.unpack_from("<I", p, at + 0x2c)[0]
    return dict(at=at, common=common, data=data, off=off)

def _unswizzle_table(w, h):
    mx = my = 0; i = 1; j = 1
    while i < w or i < h:
        if i < w: mx |= j; j <<= 1
        if i < h: my |= j; j <<= 1
        i <<= 1
    xs = []; s = 0
    for _ in range(w): xs.append(s); s = (s - mx) & mx
    ys = []; s = 0
    for _ in range(h): ys.append(s); s = (s - my) & my
    return xs, ys

def xb_indices(p, t, swizzled=True):
    """The palette indices of an Xbox P8 picture, row by row (w*h bytes)."""
    w, h = t["w"], t["h"]
    d = p[t["at"] + t["off"]: t["at"] + t["off"] + w * h]
    if not swizzled: return d
    xs, ys = _unswizzle_table(w, h)
    out = bytearray(w * h)
    for y in range(h):
        base = ys[y]; row = y * w
        for x in range(w):
            out[row + x] = d[base + xs[x]]
    return bytes(out)

def xb_palette(p, pal):
    """256 colours as a list of (r, g, b, a)."""
    d = p[pal["at"] + pal["off"]: pal["at"] + pal["off"] + 1024]
    return [(d[4 * i + 2], d[4 * i + 1], d[4 * i], d[4 * i + 3]) for i in range(256)]

def xb_decode(p, t, pal, swizzled=True):
    idx = xb_indices(p, t, swizzled)
    colors = [bytes(c) for c in xb_palette(p, pal)]
    return t["w"], t["h"], b"".join(colors[i] for i in idx)

# ---------------------------------------------------------------- PNG
def png(path, w, h, rgba):
    import zlib
    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
    raw = b"".join(b"\0" + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
