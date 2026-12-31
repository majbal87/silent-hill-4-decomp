#!/usr/bin/env python3
"""The few pictures that have no palette (PS2 format 0x00 in the head): compare the Xbox pixels with the PC's.

Run:  python3 -I tools/xbox/texcmp32.py
Xbox  the picture's record says format A8R8G8B8 (Xbox number 6, stored in Morton order): 4 bytes a pixel, un-swizzled here.
PC    the texture that the picture's own head leads to (not a color table's): A8R8G8B8 or DXT1, level 0, decoded by texlib.
Prints for each: file, part, picture, size, PC format, share of pixels with equal red/green/blue, largest difference, psnr (see texcmp.py), and
the same for alpha.
"""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import texlib as T
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XB = os.path.join(ROOT, "original", "xbox-us", "data"); PC = os.path.join(ROOT, "original", "gog-v7", "data")

def main():
    names = sorted(n for n in set(os.listdir(XB)) & set(os.listdir(PC)) if n.endswith(".bin"))
    n_all = 0
    for name in names:
        x = T.split(open(os.path.join(XB, name), "rb").read()); p = T.split(open(os.path.join(PC, name), "rb").read())
        if x is None or p is None or len(x) != len(p): continue
        for i, ((_, xp), (_, pp)) in enumerate(zip(x, p)):
            if not (T.is_texarc(xp) and T.is_texarc(pp)) or len(xp) <= 128: continue
            xt, _ = T.heads(xp); pt, _ = T.heads(pp)
            if len(xt) != len(pt): continue
            for k, (a, b) in enumerate(zip(xt, pt)):
                if a["psm"] != 0: continue
                n_all += 1
                xr = T.xb_tex(xp, a["at"] + a["off"])
                if xr["fmt"] != 6 or not b["off"]: print(name, i, k, "not handled: xbox format", xr["fmt"], "pc offset", b["off"]); continue
                w, h = xr["w"], xr["h"]
                d = xp[xr["at"] + xr["off"]: xr["at"] + xr["off"] + 4 * w * h]
                xs, ys = T._unswizzle_table(w, h)
                out = bytearray(4 * w * h)
                for yy in range(h):
                    for xx in range(w):
                        s = 4 * (ys[yy] + xs[xx]); q = 4 * (yy * w + xx)
                        out[q] = d[s + 2]; out[q + 1] = d[s + 1]; out[q + 2] = d[s]; out[q + 3] = d[s + 3]
                t = T.pc_tex(pp, b["at"] + b["off"])
                pw, ph, prgba = T.pc_decode(pp, t)
                if (pw, ph) != (w, h): print(name, i, k, "sizes differ", w, h, pw, ph); continue
                n = w * h; s2 = 0; mx = 0; eq = 0; amx = 0; aeq = 0
                for j in range(n):
                    q = 4 * j; e = 0
                    for c in range(3):
                        dd = abs(out[q + c] - prgba[q + c]); s2 += dd * dd; e |= dd
                        if dd > mx: mx = dd
                    eq += e == 0
                    da = abs(out[q + 3] - prgba[q + 3]); aeq += da == 0
                    if da > amx: amx = da
                psnr = "inf" if s2 == 0 else "%.2f" % (20 * math.log10(255 / math.sqrt(s2 / (3.0 * n))))
                print("%s part %d picture %d  %dx%d  pc %s, %d level(s)  colour equal %.4f, largest difference %d, psnr %s;  alpha equal %.4f, largest %d" % (
                    name, i, k, w, h, T.fmt_name(t["fmt"]), t["levels"], eq / n, mx, psnr, aeq / n, amx), flush=True)
    print("pictures without a palette:", n_all)

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
