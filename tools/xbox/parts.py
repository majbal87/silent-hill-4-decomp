#!/usr/bin/env python3
"""Open every data/*.bin that is on both sides and compare the parts inside, part by part.

Run:  python3 -I tools/xbox/parts.py
Reads   original/xbox-us/data/*.bin and original/gog-v7/data/*.bin
Writes  work/xbox/parts.tsv   one line for each part of each container that exists on both sides
        prints counts by kind of part.

A container (the PC source reads it in src/pc/preload.c, preloadFile) begins with a 32-bit count n and n 32-bit offsets.
Part i is taken here as the bytes from offset i to offset i+1 (the last one to the end of the file), so it includes padding.
The kind of a part is told from its first words the way the PC's preloadKind does it (same constants), plus a few marks
this script adds for parts the PC leaves as "unknown".
A file that does not begin like a container (count 0 or > 512, offsets not rising or outside the file) is listed as one part of kind "not-a-container".

result:  equal (same bytes)  same-size (same length, other bytes)  size-differs  xbox-only / pc-only (other count of parts)
"""
import hashlib, os, struct, sys
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XB = os.path.join(ROOT, "original", "xbox-us", "data")
PC = os.path.join(ROOT, "original", "gog-v7", "data")
OUT = os.path.join(ROOT, "work", "xbox", "parts.tsv")

def split(d):
    """List of (offset, bytes) or None if d is not a container."""
    if len(d) < 8:
        return None
    n = struct.unpack_from("<I", d, 0)[0]
    if n == 0 or n > 512 or 4 + 4 * n > len(d):
        return None
    offs = list(struct.unpack_from("<%dI" % n, d, 4))
    if offs[0] < 4 + 4 * n:
        return None
    for a, b in zip(offs, offs[1:]):
        if b < a:
            return None
    if offs[-1] > len(d):
        return None
    ends = offs[1:] + [len(d)]
    return [(o, d[o:e]) for o, e in zip(offs, ends)]

def kind(p):
    if len(p) < 16:
        return "empty" if not p.strip(b"\0") else "tiny"
    w = struct.unpack_from("<4I", p, 0)
    h = struct.unpack_from("<2H", p, 0)
    if w[0] == 0xff010001: return "anime"
    if w[0] == 0xff010003: return "bone-connects"
    if w[0] == 0xff010002: return "key-frames"
    if h[0] == 0xff11: return "maphit"
    if w[0] == 0xfc030001: return "room-model"
    if w[0] == 0xffff0003: return "model"
    if w[0] == 0x0fc07000: return "shadow-model"
    if p[:4] == b"SLGT": return "lights"
    if w[1] == 0 and w[2] == 0 and w[3] == 0 and h[0] != 0 and (h[0] == h[1] or h[1] == 0): return "textures"
    return "other:%08x" % w[0]

def sha(b):
    return hashlib.sha256(b).hexdigest()[:16]

def main():
    names = sorted(set(os.listdir(XB)) & set(os.listdir(PC)))
    names = [n for n in names if n.endswith(".bin")]
    rows = []
    bykind = Counter()
    byfile = Counter()
    sizes = Counter()
    for name in names:
        x = open(os.path.join(XB, name), "rb").read()
        p = open(os.path.join(PC, name), "rb").read()
        sx, sp = split(x), split(p)
        if sx is None or sp is None:
            res = "equal" if x == p else ("same-size" if len(x) == len(p) else "size-differs")
            rows.append((name, 0, "not-a-container", "not-a-container", len(x), len(p), res, sha(x), sha(p)))
            bykind[("not-a-container", res)] += 1
            continue
        whole = "file-equal" if x == p else "file-differs"
        for i in range(max(len(sx), len(sp))):
            a = sx[i][1] if i < len(sx) else None
            b = sp[i][1] if i < len(sp) else None
            ka = kind(a) if a is not None else ""
            kb = kind(b) if b is not None else ""
            if a is None: res = "pc-only"
            elif b is None: res = "xbox-only"
            elif a == b: res = "equal"
            elif len(a) == len(b): res = "same-size"
            else: res = "size-differs"
            rows.append((name, i, ka, kb, len(a) if a is not None else "", len(b) if b is not None else "", res,
                         sha(a) if a is not None else "", sha(b) if b is not None else ""))
            k = ka if ka == kb else "%s|%s" % (ka, kb)
            if k.startswith("other:"): k = "other"
            bykind[(k, res)] += 1
            if a is not None and b is not None:
                sizes[(k, "xbox")] += len(a); sizes[(k, "pc")] += len(b)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("file\tpart\txbox_kind\tpc_kind\txbox_size\tpc_size\tresult\txbox_sha256_16\tpc_sha256_16\n")
        for r in rows:
            f.write("\t".join(str(c) for c in r) + "\n")
    print("files on both sides:", len(names), " part rows:", len(rows))
    kinds = sorted(set(k for k, _ in bykind))
    cols = ["equal", "same-size", "size-differs", "xbox-only", "pc-only"]
    print("%-28s" % "kind" + "".join("%13s" % c for c in cols) + "%14s%14s" % ("xbox bytes", "pc bytes"))
    for k in kinds:
        print("%-28s" % k + "".join("%13d" % bykind[(k, c)] for c in cols) + "%14d%14d" % (sizes[(k, "xbox")], sizes[(k, "pc")]))

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
