#!/usr/bin/env python3
"""Read the heads of the Xbox wave banks (movie/seq?.xwb, movie/sound.xwb) and of the PC's packs (sound/seq?.pac, sound/sound.pac),
entry by entry, and compare the sound itself by decoding the Xbox side.

Run:  python3 -I tools/xbox/sound.py
Writes  work/xbox/sound.tsv   one line for each entry of each pair of files
Prints  a summary for each pair.

The formats, as read here:
  Xbox .xwb   "WBND", version 1 (the first Xbox wave bank). Count of entries at 0x0c, the bank's name at 0x10, entries of 20 bytes from 0x50:
              format word, offset of the data (from the end of the entry table), size in bytes, loop start, loop length.
              Format word (Microsoft's WAVEBANKMINIWAVEFORMAT of that version): bit 0: 1 = Xbox ADPCM, 0 = PCM; bits 1-3 channels;
              bits 4-30 samples per second; bit 31: 16 bit (PCM only).
              Xbox ADPCM: blocks of 36 bytes per channel; each block gives 64 samples (4 bits a sample after the first).
              This layout is not from the game's source; it is checked below by decoding and landing on the PC's samples.
  PC .pac     "SDPA", count, then for each entry: offset, size, offset of the samples inside it (PC source: src/pc/sound/sound_pack.cpp).
              Each entry is a whole WAV file ("RIFF"), read here by its own head: channels at 0x16, rate at 0x18, bits at 0x22.

Comparing the sound: each Xbox ADPCM entry is decoded to 16-bit samples here (standard IMA ADPCM steps) and laid over the PC entry's samples.
  laid_at      where in the Xbox entry the PC entry was laid, in samples: tried at 0 and at the Xbox entry's loop start, the closer fit is kept
  equal        how many of the overlapping samples are exactly equal
  max, mean    the largest and the mean absolute difference of the others (16-bit units, full scale 32768)
  snr_db       10*log10(sum of the PC samples squared / sum of the differences squared): how far the PC's sound stands above the difference.
               Above about 20 dB the two are the same recording, one of them through a lossy coder; near 0 or below they are unrelated or shifted.
"""
import os, struct, sys
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XB = os.path.join(ROOT, "original", "xbox-us", "movie"); PC = os.path.join(ROOT, "original", "gog-v7", "sound")
OUT = os.path.join(ROOT, "work", "xbox", "sound.tsv")

STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230,
        253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024,
        3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086,
        29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8]

def xwb(path):
    d = open(path, "rb").read()
    if d[:4] != b"WBND": raise SystemExit(path + ": not a wave bank")
    ver, flags, n = struct.unpack_from("<3I", d, 4)
    name = d[0x10:0x20].split(b"\0")[0].decode("latin1")
    base = 0x50 + 20 * n
    out = []
    for i in range(n):
        fmt, off, size, ls, ll = struct.unpack_from("<5I", d, 0x50 + 20 * i)
        out.append(dict(codec="Xbox ADPCM" if fmt & 1 else "PCM", channels=(fmt >> 1) & 7, rate=(fmt >> 4) & 0x7ffffff, bits16=fmt >> 31,
                        offset=base + off, size=size, loop_start=ls, loop_len=ll, data=d[base + off:base + off + size]))
    return dict(version=ver, flags=flags, name=name, entries=out, size=len(d), end=max(e["offset"] + e["size"] for e in out) if out else base)

def pac(path):
    d = open(path, "rb").read()
    if d[:4] != b"SDPA": raise SystemExit(path + ": not a pack")
    n = struct.unpack_from("<I", d, 4)[0]
    out = []
    for i in range(n):
        off, size, data_at = struct.unpack_from("<3I", d, 8 + 12 * i)
        w = d[off:off + size]
        e = dict(offset=off, size=size, data_at=data_at, riff=w[:4] == b"RIFF" and w[8:16] == b"WAVEfmt ")
        if e["riff"]:
            tag, ch, rate, _, frame, bits = struct.unpack_from("<HHIIHH", w, 0x14)
            e.update(codec="PCM" if tag == 1 else "tag %d" % tag, channels=ch, rate=rate, bits=bits, frame=frame, data=w[data_at:],
                     data_size_in_head=struct.unpack_from("<I", w, data_at - 4)[0] if w[data_at - 8:data_at - 4] == b"data" else -1)
        out.append(e)
    return dict(entries=out, size=len(d))

def decode(data, ch):
    """Xbox ADPCM to a list of 16-bit samples for each channel. 64 samples a block: the head's sample, then 63 steps; the 64th step is dropped
    (that is how the Xbox codec counts: 64 samples per 36-byte block)."""
    out = [[] for _ in range(ch)]
    bs = 36 * ch
    for b in range(len(data) // bs):
        blk = data[b * bs:(b + 1) * bs]
        for c in range(ch):
            s, idx = struct.unpack_from("<hB", blk, 4 * c)
            idx = min(idx, 88)
            o = out[c]; o.append(s)
            n = 0
            for g in range(8):
                word = struct.unpack_from("<I", blk, 4 * ch + g * 4 * ch + 4 * c)[0]
                for k in range(8):
                    if n == 63: break
                    nib = (word >> (4 * k)) & 15
                    st = STEP[idx]; diff = st >> 3
                    if nib & 1: diff += st >> 2
                    if nib & 2: diff += st >> 1
                    if nib & 4: diff += st
                    s = s - diff if nib & 8 else s + diff
                    s = max(-32768, min(32767, s))
                    idx = max(0, min(88, idx + IDX[nib]))
                    o.append(s); n += 1
    return out

def compare(x, p):
    """Lay the decoded Xbox entry over the PC entry, twice: from the Xbox entry's first sample, and from its loop start. Keeps the better fit."""
    import math
    ch = x["channels"]
    if x["codec"] == "Xbox ADPCM":
        xs = decode(x["data"], ch); start = x["loop_start"] // (36 * ch) * 64
    else:
        n = len(x["data"]) // 2; v = struct.unpack("<%dh" % n, x["data"][:2 * n]); xs = [list(v[c::ch]) for c in range(ch)]; start = x["loop_start"] // (2 * ch)
    if p["bits"] != 16: return dict(note="pc is not 16 bit")
    n = len(p["data"]) // 2; v = struct.unpack("<%dh" % n, p["data"][:2 * n]); ps = [v[c::p["channels"]] for c in range(p["channels"])]
    if p["channels"] != ch: return dict(note="channel counts differ", xbox_samples=len(xs[0]), pc_samples=len(ps[0]))
    best = None
    for at in sorted(set((0, start))):
        m = min(len(xs[0]) - at, len(ps[0]))
        if m <= 0: continue
        eq = tot = 0; mx = 0; sm = 0; e2 = 0; s2 = 0
        for c in range(ch):
            a = xs[c]; b = ps[c]
            for i in range(m):
                q = b[i]; d = a[at + i] - q; s2 += q * q
                if d == 0: eq += 1
                else:
                    e2 += d * d
                    if d < 0: d = -d
                    sm += d
                    if d > mx: mx = d
            tot += m
        r = dict(xbox_samples=len(xs[0]), pc_samples=len(ps[0]), laid_at=at, overlap=m, equal=eq, compared=tot, max=mx,
                 mean_of_unequal="%.1f" % (sm / (tot - eq)) if tot > eq else "0", _e2=e2, _s2=s2,
                 snr_db="inf" if e2 == 0 else ("%.1f" % (10 * math.log10(s2 / e2)) if s2 else "-inf"))
        if best is None or r["_e2"] < best["_e2"]: best = r
    return best or dict(note="no overlap")

def main():
    pairs = [("seq%d.xwb" % i, "seq%d.pac" % i) for i in (0, 1, 2, 4, 5, 6)] + [("sound.xwb", "sound.pac")]
    cols = ["xbox_file", "pc_file", "entry", "xbox_codec", "xbox_channels", "xbox_rate", "xbox_bytes", "xbox_loop_start", "xbox_loop_len", "xbox_seconds",
            "pc_codec", "pc_channels", "pc_rate", "pc_bits", "pc_bytes", "pc_seconds", "xbox_samples", "pc_samples", "laid_at", "overlap", "equal", "compared", "max", "mean_of_unequal", "snr_db", "note"]
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("\t".join(cols) + "\n")
        for xn, pn in pairs:
            X = xwb(os.path.join(XB, xn)); P = pac(os.path.join(PC, pn))
            print("== %s (version %d, name %r, %d entries, %d bytes, data ends at %d)  |  %s (%d entries, %d bytes)" %
                  (xn, X["version"], X["name"], len(X["entries"]), X["size"], X["end"], pn, len(P["entries"]), P["size"]))
            from collections import Counter
            kinds = Counter(); allsame = 0; teq = tcmp = 0; worst = 0; lens = Counter(); xsec = psec = 0.0; snrs = []; at0 = atl = 0; e2 = s2 = 0; lead = 0.0
            for i in range(max(len(X["entries"]), len(P["entries"]))):
                x = X["entries"][i] if i < len(X["entries"]) else None; p = P["entries"][i] if i < len(P["entries"]) else None
                r = dict(xbox_file=xn, pc_file=pn, entry=i)
                if x:
                    spb = 64 if x["codec"] == "Xbox ADPCM" else None
                    xsamp = len(x["data"]) // (36 * x["channels"]) * 64 if spb else len(x["data"]) // (2 * x["channels"])
                    r.update(xbox_codec=x["codec"], xbox_channels=x["channels"], xbox_rate=x["rate"], xbox_bytes=x["size"], xbox_loop_start=x["loop_start"],
                             xbox_loop_len=x["loop_len"], xbox_seconds="%.3f" % (xsamp / x["rate"]))
                    xsec += xsamp / x["rate"]
                if p and p["riff"]:
                    r.update(pc_codec=p["codec"], pc_channels=p["channels"], pc_rate=p["rate"], pc_bits=p["bits"], pc_bytes=len(p["data"]),
                             pc_seconds="%.3f" % (len(p["data"]) / p["frame"] / p["rate"]))
                    psec += len(p["data"]) / p["frame"] / p["rate"]
                if x and p and p["riff"]:
                    kinds[(x["codec"], x["channels"], x["rate"], p["codec"], p["channels"], p["rate"], p["bits"])] += 1
                    c = compare(x, p); r.update(c)
                    if "equal" in c:
                        teq += c["equal"]; tcmp += c["compared"]; worst = max(worst, c["max"])
                        if c["equal"] == c["compared"]: allsame += 1
                        lens[c["pc_samples"] - c["xbox_samples"]] += 1
                        e2 += c["_e2"]; s2 += c["_s2"]
                        if c["snr_db"] not in ("inf", "-inf"): snrs.append((float(c["snr_db"]), i))
                        if c["laid_at"]: atl += 1; lead += c["laid_at"] / x["rate"]
                        else: at0 += 1
                f.write("\t".join(str(r.get(k, "")) for k in cols) + "\n")
                if xn.startswith("seq"):
                    print("   %2d  xbox %s %dch %d Hz %7d bytes %7.3f s loop %d+%d | pc %s %dch %d Hz %d bit %8d bytes %7.3f s | equal %s of %s, max %s" % (
                        i, r.get("xbox_codec"), r.get("xbox_channels"), r.get("xbox_rate"), r.get("xbox_bytes"), float(r.get("xbox_seconds", 0)),
                        r.get("xbox_loop_start"), r.get("xbox_loop_len"), r.get("pc_codec"), r.get("pc_channels"), r.get("pc_rate"), r.get("pc_bits"),
                        r.get("pc_bytes"), float(r.get("pc_seconds", 0)), r.get("equal"), r.get("compared"), r.get("max")) + ", laid at sample %s, snr %s dB" % (r.get("laid_at"), r.get("snr_db")))
            for k, v in sorted(kinds.items(), key=lambda kv: -kv[1]): print("   %4d entries: xbox %s %d ch %d Hz | pc %s %d ch %d Hz %d bit" % ((v,) + k))
            print("   entries whose every overlapping sample is equal: %d;  samples equal %d of %d (%.4f%%);  largest difference %d" %
                  (allsame, teq, tcmp, 100.0 * teq / tcmp if tcmp else 0, worst))
            print("   pc samples minus xbox samples (difference: entries):", dict(sorted(lens.items())[:12]), "...")
            print("   total length: xbox %.1f s, pc %.1f s" % (xsec, psec))
            import math
            snrs.sort()
            print("   laid at the start: %d entries; laid at the Xbox loop start: %d entries (what stands before it on the Xbox: %.1f s in all)" % (at0, atl, lead))
            if snrs:
                print("   snr dB: lowest %.1f (entry %d), median %.1f, highest %.1f; entries below 10 dB: %s; all samples together: %.1f dB" % (
                    snrs[0][0], snrs[0][1], snrs[len(snrs) // 2][0], snrs[-1][0], [i for v, i in snrs if v < 10], 10 * math.log10(s2 / e2) if e2 else float("inf")))
    print("wrote", OUT)

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
