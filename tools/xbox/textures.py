#!/usr/bin/env python3
"""Count the pictures in every data/*.bin on both sides and say how each is stored. Heads only; no pixel is decoded here.

Run:  python3 -I tools/xbox/textures.py
Reads   original/xbox-us/data/*.bin, original/gog-v7/data/*.bin (files on both sides)
Writes  work/xbox/textures.tsv  one line for each picture with one palette (the unit the PC stores as one Direct3D texture)
Prints  counts: formats on each side, whether sizes agree, mip levels, bytes.
The layouts are described at the top of tools/xbox/texlib.py.
"""
import os, sys, struct
from collections import Counter
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import texlib as T

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XB = os.path.join(ROOT, "original", "xbox-us", "data"); PC = os.path.join(ROOT, "original", "gog-v7", "data")
OUT = os.path.join(ROOT, "work", "xbox", "textures.tsv")

def main():
    names = sorted(n for n in set(os.listdir(XB)) & set(os.listdir(PC)) if n.endswith(".bin"))
    rows = []; c = Counter(); odd = []
    for name in names:
        x = T.split(open(os.path.join(XB, name), "rb").read()); p = T.split(open(os.path.join(PC, name), "rb").read())
        if x is None or p is None or len(x) != len(p): continue
        for i, ((_, xp), (_, pp)) in enumerate(zip(x, p)):
            if not (T.is_texarc(xp) and T.is_texarc(pp)): continue
            if len(xp) <= 128 and xp == pp: c["tiny equal part (128 bytes, no picture data)"] += 1; continue
            xt, xc = T.heads(xp); pt, pc = T.heads(pp)
            c["texture parts"] += 1
            if (len(xt), len(xc)) != (len(pt), len(pc)): odd.append((name, i, "counts differ", len(xt), len(xc), len(pt), len(pc))); continue
            if len(xc) not in (0, len(xt)): odd.append((name, i, "n_cluts is neither 0 nor n_textures"))
            for k in range(len(xt)):
                a, b = xt[k], pt[k]
                c["pictures"] += 1
                if (a["w"], a["h"], a["psm"]) != (b["w"], b["h"], b["psm"]): odd.append((name, i, k, "PS2 head differs", a, b))
                c["PS2 format 0x%02x in the head" % a["psm"]] += 1
                c["xbox picture: offset_to_data %s" % ("set" if a["off"] else "0")] += 1
                c["pc picture: offset_to_data %s" % ("set" if b["off"] else "0")] += 1
                xr = T.xb_tex(xp, a["at"] + a["off"]) if a["off"] else None
                if xr:
                    c["xbox picture format %s" % T.XFMT.get(xr["fmt"], hex(xr["fmt"]))] += 1
                    c["xbox picture mip levels %d" % xr["levels"]] += 1
                    if (xr["w"], xr["h"]) != (a["w"], a["h"]) or (xr["d3d_w"], xr["d3d_h"]) != (a["w"], a["h"]) or xr["d3d_fmt"] != xr["fmt"]:
                        odd.append((name, i, k, "xbox record disagrees with head", a, xr))
                    c["xbox pixel bytes"] += xr["w"] * xr["h"] if xr["fmt"] == 0x0b else 0
                if b["off"]:
                    t = T.pc_tex(pp, b["at"] + b["off"])
                    c["pc picture's own texture: %s" % T.fmt_name(t["fmt"])] += 1
                npal_x = xc[k]["n"] if xc else 0; npal_p = pc[k]["n"] if pc else 0
                if npal_x != npal_p: odd.append((name, i, k, "palette counts differ", npal_x, npal_p))
                if xc:
                    c["cluts"] += 1
                    c["xbox clut offset_to_data %s" % ("set" if xc[k]["off"] else "0")] += 1
                    c["pc clut offset_to_data %s" % ("set" if pc[k]["off"] else "0")] += 1
                for j in range(npal_p):
                    c["picture-palette pairs"] += 1
                    pf = lv = pw = ph = pbytes = ""
                    if pc[k]["off"]:
                        t = T.pc_tex(pp, pc[k]["at"] + pc[k]["off"] + 0x70 * j)
                        pf = T.fmt_name(t["fmt"]); lv = t["levels"]; pw, ph = t["w"], t["h"]; pbytes = sum(t["sizes"][:lv]) if lv <= 8 else ""
                        c["pc texture format %s" % pf] += 1; c["pc texture mip levels %s" % lv] += 1
                        c["pc texture bytes, all levels"] += pbytes or 0; c["pc texture bytes, level 0"] += t["sizes"][0]
                        if (pw, ph) == (a["w"], a["h"]): c["pc texture: same width and height as the head"] += 1
                        else: c["pc texture: other width or height than the head"] += 1; odd.append((name, i, k, j, "pc size", a["w"], a["h"], pw, ph))
                    if xc and xc[k]["off"]:
                        pal = T.xb_pal(xp, xc[k]["at"] + xc[k]["off"] + 0x30 * j)
                        if pal["common"] != 0x00030001: odd.append((name, i, k, j, "xbox palette head", hex(pal["common"])))
                        c["xbox palettes (1024 bytes each)"] += 1
                    rows.append((name, i, k, j, a["w"], a["h"], "0x%02x" % a["psm"], T.XFMT.get(xr["fmt"], hex(xr["fmt"])) if xr else "", xr["levels"] if xr else "",
                                 a["w"] * a["h"] if xr else "", pf, lv, pbytes))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("file\tpart\tpicture\tpalette\tw\th\tps2_format\txbox_format\txbox_levels\txbox_pixel_bytes\tpc_format\tpc_levels\tpc_bytes_all_levels\n")
        for r in rows: f.write("\t".join(str(v) for v in r) + "\n")
    for k in sorted(c): print("%-60s %12d" % (k, c[k]))
    print("odd cases:", len(odd))
    for o in odd[:40]: print("  ", o)

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
