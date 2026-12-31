#!/usr/bin/env python3
"""List the sound streams inside demo/*.sh4 of both sides: channels, rate, length.

Run:  python3 -I tools/xbox/streams.py
Writes  work/xbox/streams.tsv  one line for each entry of each .sh4 of the Xbox side, with whether the PC's entry has the same bytes
Prints  counts for each file and in all.

A .sh4 file, as read here: "SH4\\0", count of entries; then for each entry offset and size (two 32-bit numbers). An entry may be empty (size 0).
An entry is counted as a stream when its first 12 bytes read as the PC source reads a stream's head (src/pc/sound/sound_stream.cpp, readHead):
channels (1 byte, 1 or 2), samples per second (2 bytes), length of the packed data (4 bytes) which must be the entry's size minus 12,
loop flag (1 byte), loop start (4 bytes). Packed data: 13 bytes give 16 samples of one channel (same source).
Everything else in a .sh4 is listed as "other" (in the files looked at these are the small entries that go with a scene's stream).
"""
import hashlib, os, struct, sys
from collections import Counter
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XB = os.path.join(ROOT, "original", "xbox-us", "demo"); PC = os.path.join(ROOT, "original", "gog-v7", "demo")
OUT = os.path.join(ROOT, "work", "xbox", "streams.tsv")

def entries(path):
    with open(path, "rb") as f:
        h = f.read(8)
        if h[:4] != b"SH4\0": raise SystemExit(path + ": not a .sh4")
        n = struct.unpack_from("<I", h, 4)[0]; align = 0
        tab = f.read(8 * n)
        out = []
        for i in range(n):
            off, size = struct.unpack_from("<2I", tab, 8 * i)
            f.seek(off); d = f.read(size)
            e = dict(i=i, offset=off, size=size, sha=hashlib.sha256(d).hexdigest()[:16], kind="other")
            if size >= 12:
                ch, rate, length, loop, ls = struct.unpack_from("<BHIBI", d, 0)
                if ch in (1, 2) and length == size - 12 and rate:
                    e.update(kind="stream", channels=ch, rate=rate, loop=loop, loop_start=ls if loop else "", seconds=length / 13.0 * 16 / ch / rate)
            out.append(e)
        return n, align, out

def main():
    names = sorted(n for n in os.listdir(XB) if n.endswith(".sh4"))
    tot = Counter(); secs = 0.0
    with open(OUT, "w") as f:
        f.write("file\tentry\toffset\tsize\tkind\tchannels\trate\tloop\tloop_start\tseconds\txbox_sha256_16\tpc_entry_equal\n")
        for name in names:
            n, align, ex = entries(os.path.join(XB, name))
            pn, _, ep = entries(os.path.join(PC, name)) if os.path.exists(os.path.join(PC, name)) else (0, 0, [])
            c = Counter(); s = 0.0; same = 0
            for k, e in enumerate(ex):
                eq = k < len(ep) and ep[k]["sha"] == e["sha"] and ep[k]["size"] == e["size"]
                same += eq
                if e["kind"] == "stream":
                    c[(e["channels"], e["rate"])] += 1; s += e["seconds"]; tot[(e["channels"], e["rate"])] += 1
                    if e["loop"]: tot["looping"] += 1
                else: c["other"] += 1; tot["other"] += 1
                f.write("\t".join(str(v) for v in (name, e["i"], e["offset"], e["size"], e["kind"], e.get("channels", ""), e.get("rate", ""), e.get("loop", ""),
                                                   e.get("loop_start", ""), "%.2f" % e["seconds"] if "seconds" in e else "", e["sha"], eq)) + "\n")
            secs += s; tot["entries"] += n; tot["entries equal on the PC"] += same
            print("%-8s %4d entries (pc %4d, equal %4d)  streams by (channels, rate): %s  other: %d  stream time %.0f s" % (
                name, n, pn, same, {k: v for k, v in c.items() if k != "other"}, c["other"], s))
    print("all:", {str(k): v for k, v in tot.items()}, " stream time %.0f s = %.1f min" % (secs, secs / 60))
    print("wrote", OUT)

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
