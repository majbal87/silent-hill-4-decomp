#!/usr/bin/env python3
"""For the sound entries that sound.py could not lay over each other (snr below 10 dB): look for the place in the decoded Xbox entry where the
PC entry fits best. Tries every start from 0 to the end, on a piece of 2,000 samples taken from the middle of the PC entry, first channel only,
then measures the whole overlap at the best start.

Run:  python3 -I tools/xbox/sound_lag.py           (reads work/xbox/sound.tsv for the list)
Prints one line for each such entry: best start, what sound.py used, snr over the whole overlap at the best start.
"""
import math, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sound as S

def main():
    rows = [l.rstrip("\n").split("\t") for l in open(S.OUT)]
    h = rows[0]; rows = [dict(zip(h, r)) for r in rows[1:]]
    for r in rows:
        try: v = float(r["snr_db"])
        except ValueError: continue
        if v >= 10: continue
        X = S.xwb(os.path.join(S.XB, r["xbox_file"])); P = S.pac(os.path.join(S.PC, r["pc_file"]))
        x = X["entries"][int(r["entry"])]; p = P["entries"][int(r["entry"])]
        ch = x["channels"]
        if x["codec"] == "Xbox ADPCM": xs = S.decode(x["data"], ch)
        else:
            n = len(x["data"]) // 2; vv = struct.unpack("<%dh" % n, x["data"][:2 * n]); xs = [list(vv[c::ch]) for c in range(ch)]
        n = len(p["data"]) // 2; vv = struct.unpack("<%dh" % n, p["data"][:2 * n]); ps = [vv[c::ch] for c in range(ch)]
        a = xs[0]; b = ps[0]
        L = min(2000, len(b)); mid = (len(b) - L) // 2; piece = b[mid:mid + L]
        best = None
        for at in range(-mid, len(a) - L - mid + 1):
            if at + mid < 0: continue
            e = 0; seg = a[at + mid:at + mid + L]
            for u, w in zip(seg, piece):
                d = u - w; e += d * d
                if best is not None and e > best[0]: break
            if best is None or e < best[0]: best = (e, at)
        at = best[1]
        lo = max(0, -at); m = min(len(a) - at, len(b))
        e2 = s2 = 0
        for c in range(ch):
            for i in range(lo, m):
                d = xs[c][at + i] - ps[c][i]; e2 += d * d; s2 += ps[c][i] * ps[c][i]
        snr = 10 * math.log10(s2 / e2) if e2 and s2 else float("inf")
        print("%s entry %s: xbox %d samples (loop start at sample %d), pc %d samples; best start %d; sound.py used %s (snr %s); whole overlap at best start: %.1f dB over %d samples" % (
            r["xbox_file"], r["entry"], len(a), x["loop_start"] // (36 * ch) * 64 if x["codec"] == "Xbox ADPCM" else x["loop_start"] // (2 * ch), len(b), at, r["laid_at"], r["snr_db"], snr, m - lo), flush=True)

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
