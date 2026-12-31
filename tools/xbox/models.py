#!/usr/bin/env python3
"""Compare the models of characters and things (parts of data/*.bin that begin with 0xffff0003) between the Xbox and the PC files.

Run:  python3 -I tools/xbox/models.py
Reads   original/xbox-us/data/*.bin, original/gog-v7/data/*.bin
Writes  work/xbox/models.tsv   one line for each model that is on both sides and differs
Prints  totals.

How it reads them. The PC side is read by the structures of the PC source (include/sg_renderer.h `Model`, include/pc_preload.h `pcFilePart`,
`pcFileMeshTable`, `pcFileMesh`): a model has a head with offsets, then "parts"; each part has meshes; each mesh has 16-bit indices and vertices.
The Xbox side has the same head and the same parts, but its own, shorter mesh record (XboxFileMesh in xbox/src/sglib/renderer/TErender/model3_vu1.c).
This script does not read by it: for each PC mesh it LOOKS for the PC's bytes inside the same Xbox part:
  indices   the PC's index bytes, searched as one piece
  vertices  the first vertex's first 32 bytes (place, normal, texture coordinates) searched; from there the block is compared float by float
It then says, for each of the 16 floats of a vertex, in how many vertices it differs.
Also compared: everything of the model in front of the first part (bones, matrices, texture positions, hit shapes), byte for byte,
leaving out the one head word that holds the offset of the second list of parts.
"""
import os, struct, sys
from collections import Counter
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import texlib as T

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XB = os.path.join(ROOT, "original", "xbox-us", "data"); PC = os.path.join(ROOT, "original", "gog-v7", "data")
OUT = os.path.join(ROOT, "work", "xbox", "models.tsv")
u = lambda b, o, n=1: struct.unpack_from("<%dI" % n, b, o)

def walk(b, off, n):
    out = []
    for _ in range(n):
        size, _, mt = u(b, off, 3)
        if size == 0 or off + size > len(b): raise ValueError("part walks out of the model")
        out.append((off, size, mt)); off += size
    return out

def main():
    names = sorted(n for n in set(os.listdir(XB)) & set(os.listdir(PC)) if n.endswith(".bin"))
    c = Counter(); slot = Counter(); rows = []; bone_pairs = Counter(); vsizes = Counter()
    for name in names:
        xs = T.split(open(os.path.join(XB, name), "rb").read()); ps = T.split(open(os.path.join(PC, name), "rb").read())
        if xs is None or ps is None or len(xs) != len(ps): continue
        for i, ((_, x), (_, p)) in enumerate(zip(xs, ps)):
            if len(x) < 0x80 or len(p) < 0x80 or u(x, 0)[0] != 0xffff0003 or u(p, 0)[0] != 0xffff0003: continue
            c["models on both sides"] += 1
            if x == p: c["models byte-equal (all are small, no mesh)"] += 1; continue
            hx = u(x, 0, 32); hp = u(p, 0, 32)
            r = dict(file=name, part=i, xbox_size=len(x), pc_size=len(p))
            headsame = all(a == b for k, (a, b) in enumerate(zip(hx, hp)) if k != 11)
            c["head equal but for the vu0 offset" if headsame else "head differs"] += 1
            first = min(o for o in (hx[9], hx[11]) if o) if (hx[8] or hx[10]) else len(x)
            firstp = min(o for o in (hp[9], hp[11]) if o) if (hp[8] or hp[10]) else len(p)
            pre = first == firstp and x[0x30:first] == p[0x30:first] and x[:0x2c] == p[:0x2c]
            c["everything in front of the parts equal" if pre else "something in front of the parts differs"] += 1
            r["front_equal"] = pre
            nm = ni_tot = nv_tot = idx_found = vtx_found = vtx_equal = 0
            try:
                xparts = walk(x, hx[9], hx[8]) + walk(x, hx[11], hx[10]); pparts = walk(p, hp[9], hp[8]) + walk(p, hp[11], hp[10])
            except Exception as e:
                c["models whose parts could not be walked"] += 1; r["note"] = repr(e); rows.append(r); continue
            if len(xparts) != len(pparts): c["part counts differ"] += 1
            for (xo, xsz, xm), (po, psz, pm) in zip(xparts, pparts):
                c["parts"] += 1
                if x[xo + 4:xo + xm] == p[po + 4:po + pm]: c["part heads equal (what stands before the meshes)"] += 1
                pt = po + pm
                n, _, mo = u(p, pt, 3)
                c["parts with %d mesh(es) on the Xbox and %d on the PC" % (u(x, xo + xm)[0], n)] += 1
                for k in range(n):
                    m = pt + mo + 0x5c * k
                    ni, nv, vs, nb, io, vo, bo = u(p, m + 0x40, 7)
                    nm += 1; ni_tot += ni; nv_tot += nv; vsizes[vs] += 1
                    idx = p[m + io:m + io + 2 * ni]; vtx = p[m + 0x20 + vo:m + 0x20 + vo + nv * vs]
                    if ni == 0 or x.find(idx, xo, xo + xsz) >= 0: idx_found += 1
                    f = x.find(vtx[:32], xo, xo + xsz) if nv else -1
                    if f >= 0:
                        vtx_found += 1
                        xv = x[f:f + nv * vs]
                        if xv == vtx: vtx_equal += 1
                        elif len(xv) == len(vtx) and vs % 4 == 0:
                            nf = vs // 4
                            A = struct.unpack("<%dI" % (nv * nf), xv); B = struct.unpack("<%dI" % (nv * nf), vtx)
                            for q in range(nv * nf):
                                if A[q] != B[q]:
                                    slot[q % nf] += 1
                                    if 8 <= q % nf < 12 and vs == 0x40:
                                        bone_pairs[(struct.unpack("<f", struct.pack("<I", A[q]))[0], struct.unpack("<f", struct.pack("<I", B[q]))[0])] += 1
                            c["vertices compared float by float"] += nv
            c["meshes"] += nm; c["indices"] += ni_tot; c["vertices"] += nv_tot
            c["meshes whose index bytes are in the Xbox part unchanged"] += idx_found
            c["meshes whose first vertex was found in the Xbox part"] += vtx_found
            c["meshes whose whole vertex block is byte-equal"] += vtx_equal
            r.update(meshes=nm, indices=ni_tot, vertices=nv_tot, idx_found=idx_found, vtx_found=vtx_found, vtx_equal=vtx_equal)
            rows.append(r)
    cols = ["file", "part", "xbox_size", "pc_size", "front_equal", "meshes", "indices", "vertices", "idx_found", "vtx_found", "vtx_equal", "note"]
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("\t".join(cols) + "\n")
        for r in rows: f.write("\t".join(str(r.get(k, "")) for k in cols) + "\n")
    for k in sorted(c): print("%-62s %10d" % (k, c[k]))
    print("vertex sizes on the PC (bytes: meshes):", dict(vsizes))
    print("float slots of a vertex that differ (slot: vertices):", dict(sorted(slot.items())))
    print("most common (xbox, pc) values in the bone slots 8..11:")
    for (a, b), n in bone_pairs.most_common(12): print("   xbox %8.1f  pc %8.1f   %d" % (a, b, n))
    # is the relation one rule?
    rule = Counter()
    for (a, b), n in bone_pairs.items():
        rule[round(b - a, 3)] += n
    print("pc minus xbox in those slots (difference: count):", dict(rule.most_common(8)))

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
