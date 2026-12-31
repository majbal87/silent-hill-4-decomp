#!/usr/bin/env python3
"""Decode the same picture from the Xbox file and from the PC file and measure how far the pixels are apart.

Run:  python3 -I tools/xbox/texcmp.py --dozen          the twelve named below; also writes PNGs (Xbox | PC | difference x8) to work/xbox/textures/
      python3 -I tools/xbox/texcmp.py --all [-j 8]     every picture-palette pair listed in work/xbox/textures.tsv (run textures.py first)
      python3 -I tools/xbox/texcmp.py file.bin:part:picture:palette ...
Writes  work/xbox/texcmp-dozen.tsv or work/xbox/texcmp-all.tsv

What is compared, for one line:
  Xbox  the picture's 8-bit palette indices (un-swizzled: the Xbox stores P8 pictures in Morton order) looked up in palette number `palette`
        of the color table with the same number as the picture. One level only; that is all the file has.
  PC    level 0 (the full-size level) of the Direct3D texture the PC file stores for that picture and that palette, decoded here (DXT1, DXT3 or
        plain A8R8G8B8).
Numbers (colour channels red, green, blue, each 0..255):
  mean   mean absolute difference per channel value
  psnr   20*log10(255/rmse), in dB; "inf" when all three channels are equal everywhere. Higher is closer; 30 to 40 is typical for DXT.
  max    the largest single difference
  equal  share of pixels whose red, green and blue are all equal
  alpha_mean, alpha_max  the same for alpha, raw values as stored
  alpha2_mean, alpha2_max  the same with the Xbox alpha taken as min(255, 2*a)... only printed to see whether the two sides use another scale
  colours  how many different palette entries the Xbox picture uses
"""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import texlib as T

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XB = os.path.join(ROOT, "original", "xbox-us", "data"); PC = os.path.join(ROOT, "original", "gog-v7", "data")
W = os.path.join(ROOT, "work", "xbox")

DOZEN = [  # file, part, picture, palette: chosen before any result was seen, to cover kinds of pictures
    "and.bin:2:0:0",        # a person in the story (model file and.bin), 512x512
    "eil.bin:-1:0:0",       # Eileen
    "henry01.bin:-1:0:0",   # Henry (the PC stores his pictures uncompressed)
    "enemy_twins.bin:-1:0:0",
    "bd01.bin:-1:0:0",      # rooms: building world
    "sb01.bin:-1:0:0",      # subway
    "fr01.bin:-1:0:0",      # forest
    "hs01.bin:-1:1:0",      # hospital
    "rl00a.bin:-1:0:0",     # room 302
    "rl00a.bin:-1:5:0",
    "item_model.bin:-1:0:0",
    "snap_title.bin:-1:0:0",  # a full-screen picture
]

_cache = {}
def load(name):
    if name not in _cache:
        _cache.clear()
        _cache[name] = (T.split(open(os.path.join(XB, name), "rb").read()), T.split(open(os.path.join(PC, name), "rb").read()))
    return _cache[name]

def compare(name, part, pic, pal, want_png=False):
    xs, ps = load(name)
    if part < 0:
        part = next(i for i, (_, b) in enumerate(xs) if T.is_texarc(b) and len(b) > 128)
    xp = xs[part][1]; pp = ps[part][1]
    xt, xc = T.heads(xp); pt, pc = T.heads(pp)
    a = xt[pic]
    xr = T.xb_tex(xp, a["at"] + a["off"])
    if xr["fmt"] != 0x0b: raise ValueError("xbox picture is not P8")
    xpal = T.xb_pal(xp, xc[pic]["at"] + xc[pic]["off"] + 0x30 * pal)
    idx = T.xb_indices(xp, xr)
    colors = T.xb_palette(xp, xpal)
    t = T.pc_tex(pp, pc[pic]["at"] + pc[pic]["off"] + 0x70 * pal)
    w, h, prgba = T.pc_decode(pp, t)
    assert (w, h) == (xr["w"], xr["h"])
    cb = [bytes(c) for c in colors]
    xrgba = b"".join(cb[i] for i in idx)
    n = w * h
    # differences
    s1 = s2 = mx = 0; sa = ma = sa2 = ma2 = 0; eq = 0
    hist = [0] * 256
    xr_, xg, xb_, xa = xrgba[0::4], xrgba[1::4], xrgba[2::4], xrgba[3::4]
    pr, pg, pb, pa = prgba[0::4], prgba[1::4], prgba[2::4], prgba[3::4]
    for u, v in ((xr_, pr), (xg, pg), (xb_, pb)):
        for p_, q_ in zip(u, v):
            hist[abs(p_ - q_)] += 1
    for d_, c_ in enumerate(hist):
        s1 += d_ * c_; s2 += d_ * d_ * c_
        if c_: mx = d_
    eq = sum(1 for i in range(n) if xrgba[4 * i:4 * i + 3] == prgba[4 * i:4 * i + 3])
    for p_, q_ in zip(xa, pa):
        d_ = abs(p_ - q_); sa += d_
        if d_ > ma: ma = d_
        d2 = abs(min(255, 2 * p_) - q_); sa2 += d2
        if d2 > ma2: ma2 = d2
    rmse = math.sqrt(s2 / (3.0 * n))
    res = dict(file=name, part=part, picture=pic, palette=pal, w=w, h=h, pc_format=T.fmt_name(t["fmt"]), pc_levels=t["levels"],
               mean="%.3f" % (s1 / (3.0 * n)), psnr="inf" if s2 == 0 else "%.2f" % (20 * math.log10(255 / rmse)), max=mx, equal="%.4f" % (eq / n),
               alpha_mean="%.3f" % (sa / n), alpha_max=ma, alpha2_mean="%.3f" % (sa2 / n), alpha2_max=ma2, colours=len(set(idx)),
               xbox_alpha_values=len(set(xa)), pc_alpha_values=len(set(pa)))
    if want_png:
        # the same comparison with the Xbox pixels NOT un-swizzled: a check that the order of pixels is understood
        raw = T.xb_indices(xp, xr, swizzled=False); s2r = 0
        for i in range(n):
            c = colors[raw[i]]; q = 4 * i
            s2r += (c[0] - prgba[q]) ** 2 + (c[1] - prgba[q + 1]) ** 2 + (c[2] - prgba[q + 2]) ** 2
        res["psnr_if_not_unswizzled"] = "inf" if s2r == 0 else "%.2f" % (20 * math.log10(255 / math.sqrt(s2r / (3.0 * n))))
        os.makedirs(os.path.join(W, "textures"), exist_ok=True)
        out = bytearray()
        for y in range(h):
            xrow = bytearray(xrgba[y * w * 4:(y + 1) * w * 4]); prow = bytearray(prgba[y * w * 4:(y + 1) * w * 4]); drow = bytearray(w * 4)
            for x in range(w):
                q = 4 * x
                for k in range(3): drow[q + k] = min(255, 8 * abs(xrow[q + k] - prow[q + k]))
                drow[q + 3] = 255; xrow[q + 3] = 255; prow[q + 3] = 255     # alpha is left out of the PNG so that everything is visible
            out += xrow + prow + drow
        T.png(os.path.join(W, "textures", "%s-p%d-t%d-c%d.png" % (name[:-4], part, pic, pal)), 3 * w, h, bytes(out))
    return res

COLS = ["file", "part", "picture", "palette", "w", "h", "pc_format", "pc_levels", "mean", "psnr", "max", "equal", "alpha_mean", "alpha_max",
        "alpha2_mean", "alpha2_max", "colours", "xbox_alpha_values", "pc_alpha_values", "psnr_if_not_unswizzled"]

def work(args):
    try:
        return compare(*args)
    except Exception as e:
        return dict(file=args[0], part=args[1], picture=args[2], palette=args[3], mean="ERROR %r" % (e,))

def main():
    a = sys.argv[1:]
    if not a: sys.exit(__doc__)
    if a[0] == "--all":
        jobs = int(a[2]) if len(a) > 2 and a[1] == "-j" else 4
        todo = []
        with open(os.path.join(W, "textures.tsv")) as f:
            next(f)
            for line in f:
                c = line.rstrip("\n").split("\t")
                if c[7] == "P8": todo.append((c[0], int(c[1]), int(c[2]), int(c[3])))
        import multiprocessing
        out = os.path.join(W, "texcmp-all.tsv")
        with multiprocessing.Pool(jobs) as pool, open(out, "w") as f:
            f.write("\t".join(COLS[:-1]) + "\n")
            for k, r in enumerate(pool.imap(work, todo, chunksize=8)):
                f.write("\t".join(str(r.get(c, "")) for c in COLS[:-1]) + "\n")
                if k % 200 == 0: f.flush(); print(k, "of", len(todo), flush=True)
        print("wrote", out)
        return
    picks = DOZEN if a[0] == "--dozen" else a
    out = os.path.join(W, "texcmp-dozen.tsv" if a[0] == "--dozen" else "texcmp-picked.tsv")
    with open(out, "w") as f:
        f.write("\t".join(COLS) + "\n")
        for s in picks:
            n, p, t, c = s.split(":")
            r = compare(n, int(p), int(t), int(c), want_png=True)
            f.write("\t".join(str(r.get(c, "")) for c in COLS) + "\n")
            print(" ".join("%s=%s" % (k, r[k]) for k in COLS if k in r), flush=True)
    print("wrote", out)

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
