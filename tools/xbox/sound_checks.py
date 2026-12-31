#!/usr/bin/env python3
"""The checks behind docs/xbox/sound.md. It only reads; it writes nothing.

Run:  python3 -I tools/xbox/sound_checks.py [presets] [fx] [dolby] [xwb] [xmv]      (no word: all five)
  presets  the game's twelve echo settings (table at 0x2a1ab8) against the I3DL2 standard's 30 example presets.
           The table below is typed from the standard's own header 3DL2HELP.H, printed in the guideline
           (IASIG, "Interactive 3D Audio Rendering Guidelines Level 2.0", revision 1.0a, September 20, 1999, pages 23-24).
  fx       movie/dsstdfx.bin walked by the layout the open emulator Cxbx-Reloaded describes (DirectSound.cpp, CDirectSound_DownloadEffectsImage).
  dolby    the program's DOLBY section: are all its 4-byte words 24-bit numbers, and who points at it.
  xwb      the wave banks: block heads, loop fields, and a trial of 64 against 65 samples a block and of the two step formulas
           (add: vgmstream and xemu; mul: FFmpeg), measured against the PC's uncompressed copy of the same sound.
  xmv      the films: head fields FFmpeg reads differently from tools/xbox/films.py, and the word FFmpeg skips.
"""
import math, os, struct, sys
from collections import Counter
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(R, 'tools', 'xbox'))
MOVIE = os.path.join(R, 'original', 'xbox-us', 'movie')
FIELDS = ['room', 'room HF', 'rolloff', 'decay', 'decay HF', 'reflections', 'refl. delay', 'reverb', 'reverb delay', 'diffusion', 'density', 'HF ref.']
STD = {  # the standard's table; every row ends 5000.0 (HF reference)
    'DEFAULT': (-10000, 0, 0, 1.00, 0.50, -10000, 0.020, -10000, 0.040, 100, 100), 'GENERIC': (-1000, -100, 0, 1.49, 0.83, -2602, 0.007, 200, 0.011, 100, 100),
    'PADDEDCELL': (-1000, -6000, 0, 0.17, 0.10, -1204, 0.001, 207, 0.002, 100, 100), 'ROOM': (-1000, -454, 0, 0.40, 0.83, -1646, 0.002, 53, 0.003, 100, 100),
    'BATHROOM': (-1000, -1200, 0, 1.49, 0.54, -370, 0.007, 1030, 0.011, 100, 60), 'LIVINGROOM': (-1000, -6000, 0, 0.50, 0.10, -1376, 0.003, -1104, 0.004, 100, 100),
    'STONEROOM': (-1000, -300, 0, 2.31, 0.64, -711, 0.012, 83, 0.017, 100, 100), 'AUDITORIUM': (-1000, -476, 0, 4.32, 0.59, -789, 0.020, -289, 0.030, 100, 100),
    'CONCERTHALL': (-1000, -500, 0, 3.92, 0.70, -1230, 0.020, -2, 0.029, 100, 100), 'CAVE': (-1000, 0, 0, 2.91, 1.30, -602, 0.015, -302, 0.022, 100, 100),
    'ARENA': (-1000, -698, 0, 7.24, 0.33, -1166, 0.020, 16, 0.030, 100, 100), 'HANGAR': (-1000, -1000, 0, 10.05, 0.23, -602, 0.020, 198, 0.030, 100, 100),
    'CARPETEDHALLWAY': (-1000, -4000, 0, 0.30, 0.10, -1831, 0.002, -1630, 0.030, 100, 100), 'HALLWAY': (-1000, -300, 0, 1.49, 0.59, -1219, 0.007, 441, 0.011, 100, 100),
    'STONECORRIDOR': (-1000, -237, 0, 2.70, 0.79, -1214, 0.013, 395, 0.020, 100, 100), 'ALLEY': (-1000, -270, 0, 1.49, 0.86, -1204, 0.007, -4, 0.011, 100, 100),
    'FOREST': (-1000, -3300, 0, 1.49, 0.54, -2560, 0.162, -613, 0.088, 79, 100), 'CITY': (-1000, -800, 0, 1.49, 0.67, -2273, 0.007, -2217, 0.011, 50, 100),
    'MOUNTAINS': (-1000, -2500, 0, 1.49, 0.21, -2780, 0.300, -2014, 0.100, 27, 100), 'QUARRY': (-1000, -1000, 0, 1.49, 0.83, -10000, 0.061, 500, 0.025, 100, 100),
    'PLAIN': (-1000, -2000, 0, 1.49, 0.50, -2466, 0.179, -2514, 0.100, 21, 100), 'PARKINGLOT': (-1000, 0, 0, 1.65, 1.50, -1363, 0.008, -1153, 0.012, 100, 100),
    'SEWERPIPE': (-1000, -1000, 0, 2.81, 0.14, 429, 0.014, 648, 0.021, 80, 60), 'UNDERWATER': (-1000, -4000, 0, 1.49, 0.10, -449, 0.007, 1700, 0.011, 100, 100),
    'SMALLROOM': (-1000, -600, 0, 1.10, 0.83, -400, 0.005, 500, 0.010, 100, 100), 'MEDIUMROOM': (-1000, -600, 0, 1.30, 0.83, -1000, 0.010, -200, 0.020, 100, 100),
    'LARGEROOM': (-1000, -600, 0, 1.50, 0.83, -1600, 0.020, -1000, 0.040, 100, 100), 'MEDIUMHALL': (-1000, -600, 0, 1.80, 0.70, -1300, 0.015, -800, 0.030, 100, 100),
    'LARGEHALL': (-1000, -600, 0, 1.80, 0.70, -2000, 0.030, -1400, 0.060, 100, 100), 'PLATE': (-1000, -200, 0, 1.30, 0.90, 0, 0.002, 0, 0.010, 100, 75)}
STAGES = ['dummy', 'flat (3LDK)', 'subway', 'forest', 'water', 'building', 'home', 'hospital', 'past home', 'last', 'tunnel', 'spiral']   # include/gamemain.h

def xbe():
    from xbe import Xbe
    return Xbe()
def at(x, a, n):
    for nm, va, vs, ra, rs, fl in x.sec:
        if va <= a < va + rs: return x.b[ra + a - va:ra + a - va + n]

def presets():
    x = xbe()
    def name(v):
        v = [round(float(q), 6) for q in v]
        for n, p in STD.items():
            if all(abs(a - b) < 1e-5 for a, b in zip(v, p + (5000.0,))): return 'equal to ' + n
        n, p = min(STD.items(), key=lambda kv: sum(abs(a - b) > 1e-5 for a, b in zip(v, kv[1] + (5000.0,))))
        return 'no preset; nearest %s, differing in %s' % (n, ', '.join('%s (game %g, standard %g)' % (FIELDS[k], v[k], (p + (5000.0,))[k]) for k in range(12) if abs(v[k] - (p + (5000.0,))[k]) > 1e-5))
    for i in range(12): print('setting %2d, stage "%s": %s' % (i, STAGES[i], name(struct.unpack('<iifffififfff', at(x, 0x2a1ab8 + 48 * i, 48)))))
    print('the library\'s own built-in setting at 0x1cddc0:', name(struct.unpack('<iifffififfff', at(x, 0x1cddc0, 48))))

def fx():
    d = open(os.path.join(MOVIE, 'dsstdfx.bin'), 'rb').read()
    ent = lambda b: -sum(v / len(b) * math.log2(v / len(b)) for v in Counter(b).values())
    n1, n2 = struct.unpack_from('<I', d, 0x804)[0], struct.unpack_from('<I', d, 0x80c)[0]
    code = d[0x818:0x818 + 4 * n1]; state = d[0x818 + 4 * n1:0x818 + 4 * (n1 + n2)]; p = 0x818 + 4 * (n1 + n2)
    cnt, scr = struct.unpack_from('<2I', d, p)
    print('%d bytes; the first 0x800 are zero: %s; head at 0x800: %s' % (len(d), d[:0x800] == bytes(0x800), struct.unpack_from('<6I', d, 0x800)))
    print('code: %d words, %.2f bits of entropy a byte, words with a zero top byte: %d' % (n1, ent(code), sum(1 for i in range(n1) if code[4 * i + 3] == 0)))
    print('state: %d words, %.2f bits of entropy a byte, words with a zero top byte: %d' % (n2, ent(state), sum(1 for i in range(n2) if state[4 * i + 3] == 0)))
    print('table at %#x: %d effects, scratch %d bytes in all' % (p, cnt, scr))
    for i in range(cnt):
        c, cs, s, ss, y, ys, sc, scs = struct.unpack_from('<8I', d, p + 8 + 32 * i)
        print('  effect %d: code at %#x, %d bytes; state at %#x, %d bytes; scratch at %#x, %d bytes' % (i, c, cs, s, ss, sc, scs))
    print('after the table: %d bytes = %d for each effect' % (len(d) - (p + 8 + 32 * cnt), (len(d) - (p + 8 + 32 * cnt)) // cnt))

def dolby():
    x = xbe()
    for nm, va, vs, ra, rs, fl in x.sec:
        if nm != 'DOLBY': continue
        d = x.b[ra:ra + rs]; n = len(d) // 4
        print('DOLBY at %#x, %d bytes: %d of %d words have a zero top byte' % (va, rs, sum(1 for i in range(n) if d[4 * i + 3] == 0), n))
        for nm2, va2, vs2, ra2, rs2, fl2 in x.sec:
            d2 = x.b[ra2:ra2 + rs2]; i = d2.find(struct.pack('<I', va))
            while i >= 0: print('  its address stands in %s at %#x' % (nm2, va2 + i)); i = d2.find(struct.pack('<I', va), i + 1)

def xwb():
    import sound
    def decode(data, ch, keep, mul):
        out = [[] for _ in range(ch)]; bs = 36 * ch
        for b in range(len(data) // bs):
            blk = data[b * bs:(b + 1) * bs]
            for c in range(ch):
                s, idx = struct.unpack_from('<hB', blk, 4 * c); o = out[c]; o.append(s); n = 0
                for g in range(8):
                    word = struct.unpack_from('<I', blk, 4 * ch + g * 4 * ch + 4 * c)[0]
                    for k in range(8):
                        if n == keep - 1: break
                        nib = (word >> (4 * k)) & 15; st = sound.STEP[idx]
                        if mul: diff = ((2 * (nib & 7) + 1) * st) >> 3
                        else: diff = (st >> 3) + ((st >> 2) if nib & 1 else 0) + ((st >> 1) if nib & 2 else 0) + (st if nib & 4 else 0)
                        s = max(-32768, min(32767, s - diff if nib & 8 else s + diff)); idx = max(0, min(88, idx + sound.IDX[nib])); o.append(s); n += 1
        return out
    def snr(xs, ps, a):
        m = min(len(xs) - a, len(ps)); e2 = sum((xs[a + i] - ps[i]) ** 2 for i in range(m)); s2 = sum(ps[i] ** 2 for i in range(m))
        return 10 * math.log10(s2 / e2) if e2 else float('inf')
    for n in ['seq0', 'seq1', 'seq2', 'seq4', 'seq5', 'seq6', 'sound']:
        X = sound.xwb(os.path.join(sound.XB, n + '.xwb')); kinds = Counter(); res = Counter(); bad = 0; mod = Counter(); gap = Counter(); end = 0x50 + 20 * len(X['entries'])
        for e in X['entries']:
            kinds[(e['codec'], e['channels'], e['rate'], 'bit 31: %d' % e['bits16'])] += 1; gap[e['offset'] - end] += 1; end = e['offset'] + e['size']
            if e['codec'] == 'Xbox ADPCM':
                bs = 36 * e['channels']; mod[(e['size'] % bs, e['loop_start'] % bs, e['loop_len'] % bs)] += 1
                for b in range(e['size'] // bs):
                    for c in range(e['channels']):
                        s, idx, r = struct.unpack_from('<hBB', e['data'], b * bs + 4 * c); res[r] += 1; bad += idx > 88
        print('%s: version %d, flags %d, %s; bytes between entries %s; bytes after the last %d; (size, loop start, loop length) modulo the block %s; fourth byte of block heads %s; step numbers above 88: %d; entries with loop length 0: %d' % (
            n, X['version'], X['flags'], dict(kinds), dict(gap), X['size'] - X['end'], dict(mod), dict(res), bad, sum(1 for e in X['entries'] if not e['loop_len'])))
    for n, idxs in (('seq0', range(6)), ('sound', (0, 2, 3, 10))):
        X = sound.xwb(os.path.join(sound.XB, n + '.xwb')); P = sound.pac(os.path.join(sound.PC, n + '.pac'))
        for i in idxs:
            x = X['entries'][i]; p = P['entries'][i]; ch = x['channels']; m = len(p['data']) // 2; ps = struct.unpack('<%dh' % m, p['data'][:2 * m])[0::ch]; row = []
            for keep in (64, 65):
                for mul in (0, 1):
                    xs = decode(x['data'], ch, keep, mul)[0]
                    row.append('%d a block, %s: %.1f dB' % (keep, 'mul' if mul else 'add', max(snr(xs, ps, a) for a in {0, x['loop_start'] // (36 * ch) * keep})))
            print('  %s entry %d against the PC: %s' % (n, i, '; '.join(row)))

def xmv():
    tot = ok = 0
    for fn in sorted(f for f in os.listdir(MOVIE) if f.endswith('.xmv')):
        p = os.path.join(MOVIE, fn); f = open(p, 'rb'); size = os.path.getsize(p); h = f.read(0x30)
        this = struct.unpack_from('<I', h, 4)[0]; ver = struct.unpack_from('<I', h, 16)[0]; na, pad = struct.unpack_from('<2H', h, 0x20); tag, ch, rate, bits, flags = struct.unpack_from('<HHIHH', h, 0x24)
        pos = 0; psize = this; first = True; n = good = 0; first_ms = None
        while pos < size and psize:
            start = pos + (0x24 + 12 * na if first else 0); f.seek(start); nxt, v, v2, a = struct.unpack('<4I', f.read(16))
            if first:
                f.seek(start + 12 + 4 * na + (4 if v >> 31 else 0)); first_ms = struct.unpack('<I', f.read(4))[0] >> 17
            n += 1; good += abs((a & 0x7fffff) / (ch * bits // 8) / (rate / 1000.0) - v2) < 1.0; first = False; pos += psize; psize = nxt
        tot += n; ok += good
        print('%s: version %d; sound streams %d, the two bytes after that count: %d; sound tag %d, %d channels, %d Hz, %d bits, flags %d; time value of the first picture: %d ms; packets whose second head word is the sound\'s length in ms: %d of %d' % (
            fn, ver, na, pad, tag, ch, rate, bits, flags, first_ms, good, n))
    print('all films: %d of %d packets' % (ok, tot))

if __name__ == '__main__':
    todo = sys.argv[1:] or ['presets', 'fx', 'dolby', 'xwb', 'xmv']
    for t in todo:
        print('== ' + t); {'presets': presets, 'fx': fx, 'dolby': dolby, 'xwb': xwb, 'xmv': xmv}[t]()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
