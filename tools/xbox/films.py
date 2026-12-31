#!/usr/bin/env python3
"""The films of both sides, from their heads: movie/m_NN.xmv (Xbox) and movie/m_NN.pac (PC).

Run:  python3 -I tools/xbox/films.py
Writes  work/xbox/films.tsv
Two readings for each file, side by side, so that one checks the other:
  own     this script reads the head itself.
          Xbox .xmv: "xobX" at 0x0c, version at 0x10, width 0x14, height 0x18, length in milliseconds 0x1c, number of sound streams 0x20, then for
            each 12 bytes: Windows format tag, channels, samples per second, bits per sample, flags. The film has no rate in its head: each picture carries how long it
            stays, in milliseconds. The script walks all packets and pictures and counts those times (layout in the code).
          PC .pac: an MPEG program stream (starts 00 00 01 BA). The script finds the first video sequence head (00 00 01 B3: width and height
            12 bits each, then 4 bits shape, 4 bits rate code) and the first MPEG audio frame head in the first sound packet (00 00 01 C0).
  ffprobe the program ffprobe (FFmpeg), if it is installed, asked for the same things. It reads only the local file.
"""
import json, os, struct, subprocess, sys, shutil
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XB = os.path.join(ROOT, "original", "xbox-us", "movie"); PC = os.path.join(ROOT, "original", "gog-v7", "movie")
OUT = os.path.join(ROOT, "work", "xbox", "films.tsv")
RATES = {1: "23.976", 2: "24", 3: "25", 4: "29.97", 5: "30", 6: "50", 7: "59.94", 8: "60"}

def xmv(path):
    with open(path, "rb") as f:
        size = os.path.getsize(path)
        h = f.read(0x24)
        nxt, this, mx = struct.unpack_from("<3I", h, 0)
        if h[12:16] != b"xobX": raise SystemExit(path + ": not an XMV film")
        ver, w, hgt, ms, na = struct.unpack_from("<5I", h, 16)
        aud = []
        for i in range(na):
            tag, ch, rate, bits, flags = struct.unpack("<HHIHH", f.read(12))
            aud.append((tag, ch, rate, bits, flags))
        # Walk the packets. The file head (0x24 + 12 for each sound stream) lies inside the first packet. Each packet: 4 bytes size of the NEXT
        # packet; 8 bytes video head (low 23 bits: size of the video data, next 8 bits: number of pictures, top bit: 4 extra bytes come first);
        # 4 bytes for each sound stream; then the pictures, each with a 4-byte head: low 17 bits (size / 4 - 1), high 15 bits how long the
        # picture stays, in milliseconds. (Layout as FFmpeg's xmv reader has it; checked here by the walk ending exactly at the file's end
        # and the times adding up to the length in the head.)
        from collections import Counter
        pos = 0; psize = this; frames = 0; packets = 0; first = True; dur = Counter(); total_ms = 0; bad = 0; vbytes = 0
        while pos < size and psize:
            start = pos + (0x24 + 12 * na if first else 0)
            f.seek(start); nxt, v, _ = struct.unpack("<3I", f.read(12))
            n = (v >> 23) & 0xff; vsize = v & 0x7fffff
            q = start + 12 + 4 * na
            if v >> 31: q += 4; vsize -= 4
            for _ in range(n):
                f.seek(q); fh = struct.unpack("<I", f.read(4))[0]
                fs = (fh & 0x1ffff) * 4 + 4; ms_ = fh >> 17
                dur[ms_] += 1; total_ms += ms_; q += 4 + fs; vsize -= 4 + fs
            if vsize < 0: bad += 1
            frames += n; packets += 1; first = False; vbytes += v & 0x7fffff
            pos += psize; psize = nxt
    return dict(size=size, version=ver, w=w, h=hgt, seconds=ms / 1000.0, audio=aud, packets=packets, frames=frames, end=pos, dur=dur, total_ms=total_ms, bad=bad, vbytes=vbytes)

def mpeg(path):
    size = os.path.getsize(path)
    with open(path, "rb") as f: d = f.read(4 << 20)
    r = dict(size=size, pack="MPEG-1" if d[:4] == b"\0\0\1\xba" and d[4] >> 4 == 2 else ("MPEG-2" if d[:4] == b"\0\0\1\xba" and d[4] >> 6 == 1 else "?"))
    i = d.find(b"\0\0\1\xb3")
    if i >= 0:
        b = d[i + 4:i + 12]
        r.update(w=(b[0] << 4) | (b[1] >> 4), h=((b[1] & 15) << 8) | b[2], shape=b[3] >> 4, rate=RATES.get(b[3] & 15, "code %d" % (b[3] & 15)),
                 bitrate=(((b[4] << 10) | (b[5] << 2) | (b[6] >> 6)) * 400))
        r["mpeg2_video"] = d.find(b"\0\0\1\xb5", i, i + 200) >= 0
    j = d.find(b"\0\0\1\xc0")
    r["audio_streams"] = sorted(set(d[k + 3] for k in range(len(d) - 4) if d[k] == 0 and d[k + 1] == 0 and d[k + 2] == 1 and 0xc0 <= d[k + 3] <= 0xdf))
    r["private_streams"] = d.count(b"\0\0\1\xbd")
    if j >= 0:
        k = d.find(b"\xff", j + 6, j + 64)
        while k >= 0 and k < j + 64:
            if d[k + 1] & 0xe0 == 0xe0:
                ver = (d[k + 1] >> 3) & 3; layer = (d[k + 1] >> 1) & 3; br = d[k + 2] >> 4; sr = (d[k + 2] >> 2) & 3; mode = d[k + 3] >> 6
                r["audio"] = "MPEG-%s layer %d, %s Hz, %s, bitrate index %d" % ({3: "1", 2: "2", 0: "2.5"}.get(ver, "?"), 4 - layer,
                                                                             {3: [44100, 48000, 32000], 2: [22050, 24000, 16000]}.get(ver, [0, 0, 0, 0])[sr] if sr < 3 else "?",
                                                                             ["stereo", "joint stereo", "two channels", "mono"][mode], br)
                if ver == 3 and layer == 2: r["audio"] += " = %d kbit/s" % [0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 0][br]
                if ver == 3 and layer == 3: r["audio"] += " = %d kbit/s" % [0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448, 0][br]
                break
            k = d.find(b"\xff", k + 1, j + 64)
    return r

def ffprobe(path):
    if not shutil.which("ffprobe"): return {}
    try:
        o = subprocess.run(["ffprobe", "-v", "error", "-print_format", "json", "-show_format", "-show_streams", path], capture_output=True, timeout=120).stdout
        j = json.loads(o)
    except Exception as e:
        return {"error": repr(e)}
    out = {"seconds": j.get("format", {}).get("duration", ""), "container": j.get("format", {}).get("format_name", "")}
    for s in j.get("streams", []):
        if s.get("codec_type") == "video" and "video" not in out:
            out["video"] = "%s %sx%s %s fps" % (s.get("codec_name"), s.get("width"), s.get("height"), s.get("r_frame_rate"))
        if s.get("codec_type") == "audio":
            out.setdefault("audio", []).append("%s %s Hz %s ch %s" % (s.get("codec_name"), s.get("sample_rate"), s.get("channels"), s.get("bit_rate", "")))
    return out

def main():
    xs = sorted(n for n in os.listdir(XB) if n.endswith(".xmv")); ps = sorted(n for n in os.listdir(PC) if n.endswith(".pac"))
    print("xbox films:", len(xs), " pc films:", len(ps))
    cols = ["film", "xbox_bytes", "xbox_own", "xbox_ffprobe", "pc_bytes", "pc_own", "pc_ffprobe"]
    tx = tp = 0
    with open(OUT, "w") as f:
        f.write("\t".join(cols) + "\n")
        for n in sorted(set(x[:-4] for x in xs) | set(p[:-4] for p in ps)):
            row = [n]
            xp = os.path.join(XB, n + ".xmv"); pp = os.path.join(PC, n + ".pac")
            if os.path.exists(xp):
                x = xmv(xp); fx = ffprobe(xp); tx += x["size"]
                top = x["dur"].most_common(4)
                own = "version %d, %dx%d, %.3f s in the head, %d pictures in %d packets, their times add up to %.3f s; how long a picture stays (ms: pictures): %s, longest %d ms; sound: %s; packets end at byte %d of %d; packets that did not add up: %d; video data %d bytes = %.0f kbit/s" % (
                    x["version"], x["w"], x["h"], x["seconds"], x["frames"], x["packets"], x["total_ms"] / 1000.0, dict(top), max(x["dur"]) if x["dur"] else 0,
                    "; ".join("tag %d, %d ch, %d Hz, %d bit, flags %d" % a for a in x["audio"]), x["end"], x["size"], x["bad"], x["vbytes"], x["vbytes"] * 8 / 1000.0 / x["seconds"])
                row += [x["size"], own, "%s; %s; %s s" % (fx.get("video"), fx.get("audio"), fx.get("seconds"))]
            else: row += ["", "", ""]
            if os.path.exists(pp):
                p = mpeg(pp); fp = ffprobe(pp); tp += p["size"]
                own = "%s program stream, video %sx%s, %s pictures a second, shape code %s, %s bit/s in the head%s; sound streams %s: %s; private packets in the first 4 MB: %d" % (
                    p["pack"], p.get("w"), p.get("h"), p.get("rate"), p.get("shape"), p.get("bitrate"), ", MPEG-2 video" if p.get("mpeg2_video") else ", MPEG-1 video",
                    ["0x%x" % a for a in p["audio_streams"]], p.get("audio"), p["private_streams"])
                row += [p["size"], own, "%s; %s; %s s" % (fp.get("video"), fp.get("audio"), fp.get("seconds"))]
            else: row += ["", "", ""]
            f.write("\t".join(str(v) for v in row) + "\n")
            print(n); print("   xbox", row[1], "|", row[2]); print("        ffprobe:", row[3]); print("   pc  ", row[4], "|", row[5]); print("        ffprobe:", row[6])
    print("total bytes: xbox %d, pc %d" % (tx, tp)); print("wrote", OUT)

if __name__ == "__main__":
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
