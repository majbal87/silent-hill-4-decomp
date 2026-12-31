#!/usr/bin/env python3
"""Compare the files of the Xbox disc with the PC (GOG) game, file by file.

Run:  python3 -I tools/xbox/files.py
Reads   original/xbox-us/ and original/gog-v7/ (every file is read whole and hashed with SHA-256).
Writes  work/xbox/files.tsv, one line for each file of either side.

How a pair is made:
- the same path, compared without regard to capital letters (data/x.bin with data/x.bin);
- or a known other name for the same thing:
    movie/m_NN.xmv   with  movie/m_NN.pac      (films)
    movie/seqN.xwb   with  sound/seqN.pac      (level music)
    movie/sound.xwb  with  sound/sound.pac     (sound effects)
    default.xbe      with  SILENT HILL 4.exe   (the program)
  These are marked "other name" and are different formats; they are never byte-equal.

Column "result":
  equal          same size, same SHA-256
  same-size      same size, other bytes
  size-differs   other size
  xbox-only / pc-only
For same-size pairs the script also counts the bytes that differ and where the first one is.
"""
import hashlib, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XB = os.path.join(ROOT, "original", "xbox-us")
PC = os.path.join(ROOT, "original", "gog-v7")
OUT = os.path.join(ROOT, "work", "xbox", "files.tsv")

def walk(base):
    out = {}
    for d, _, fs in os.walk(base):
        for f in fs:
            if f == ".DS_Store":
                continue
            p = os.path.join(d, f)
            out[os.path.relpath(p, base).replace(os.sep, "/")] = p
    return out

def sha(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest()

def other_name(x):
    """The PC path for an Xbox path that has another name there, or None."""
    low = x.lower()
    if low.startswith("movie/m_") and low.endswith(".xmv"):
        return "movie/" + low[6:-4] + ".pac"
    if low.startswith("movie/seq") and low.endswith(".xwb"):
        return "sound/" + low[6:-4] + ".pac"
    if low == "movie/sound.xwb":
        return "sound/sound.pac"
    if low == "default.xbe":
        return "silent hill 4.exe"
    return None

def diff_bytes(a, b):
    n = 0
    first = -1
    pos = 0
    with open(a, "rb") as fa, open(b, "rb") as fb:
        while True:
            x = fa.read(1 << 20)
            y = fb.read(1 << 20)
            if not x:
                break
            if x != y:
                for i in range(len(x)):
                    if x[i] != y[i]:
                        n += 1
                        if first < 0:
                            first = pos + i
            pos += len(x)
    return n, first

def main():
    xb = walk(XB)
    pc = walk(PC)
    pc_low = {}
    for k in pc:
        pc_low.setdefault(k.lower(), []).append(k)
    rows = []
    used = set()
    for x in sorted(xb, key=str.lower):
        how = ""
        m = pc_low.get(x.lower())
        if m:
            how = "same name" if m[0] == x else "same name, other capitals"
        else:
            o = other_name(x)
            if o and o in pc_low:
                m = pc_low[o]
                how = "other name"
        xs = os.path.getsize(xb[x])
        xh = sha(xb[x])
        if not m:
            rows.append((x, "", "xbox-only", "", xs, "", xh, "", "", ""))
            continue
        p = m[0]
        used.add(p)
        ps = os.path.getsize(pc[p])
        ph = sha(pc[p])
        nd = first = ""
        if xs != ps:
            res = "size-differs"
        elif xh == ph:
            res = "equal"
        else:
            res = "same-size"
            nd, first = diff_bytes(xb[x], pc[p])
        rows.append((x, p, res, how, xs, ps, xh, ph, nd, first))
    for p in sorted(pc, key=str.lower):
        if p not in used:
            rows.append(("", p, "pc-only", "", "", os.path.getsize(pc[p]), "", sha(pc[p]), "", ""))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("xbox_path\tpc_path\tresult\tpaired_by\txbox_size\tpc_size\txbox_sha256\tpc_sha256\tbytes_that_differ\tfirst_differing_offset\n")
        for r in rows:
            f.write("\t".join(str(c) for c in r) + "\n")
    # counts
    from collections import Counter
    c = Counter()
    for r in rows:
        top = (r[0] or r[1]).split("/")[0] if "/" in (r[0] or r[1]) else "(top)"
        c[(top, r[2], r[3])] += 1
    for k in sorted(c):
        print("%-16s %-13s %-28s %5d" % (k[0], k[1], k[2], c[k]))
    print("xbox files", len(xb), "pc files", len(pc), "rows", len(rows))

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
