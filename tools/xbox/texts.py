"""List the readable texts in the Xbox program and in the PC program, and say which stand on one side only.
A text is a run of at least --min printable ASCII bytes that ends with a zero byte (or the same in 16-bit characters, marked u:).
Texts are looked for in every section; the list says the section and the address. Japanese texts (Shift-JIS, at least three two-byte characters,
marked j:) are looked for in the data sections only. Much of what is found is no text at all (pictures of letters, tables): the last column says
"word" when a text holds a run of four letters with three different ones and no single character fills 45 % of it; the counts are given both ways.
Usage: python3 -I tools/xbox/texts.py [--min 5]
Writes work/xbox/texts-xbox.tsv, texts-pc.tsv (address, section, text), texts-only-xbox.tsv, texts-only-pc.tsv, texts-both.tsv and prints the counts."""
import sys, re, struct, pathlib, argparse, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
ap = argparse.ArgumentParser(); ap.add_argument('--min', type=int, default=5); A = ap.parse_args()
def pe_sections(b):
    pe = struct.unpack_from('<I', b, 0x3c)[0]; n = struct.unpack_from('<H', b, pe + 6)[0]; opt = struct.unpack_from('<H', b, pe + 20)[0]; base = struct.unpack_from('<I', b, pe + 52)[0]; o = pe + 24 + opt; S = []
    for i in range(n):
        nm, vs, va, rs, ra = struct.unpack_from('<8sIIII', b, o + 40 * i); S.append((nm.rstrip(b'\0').decode(), base + va, vs, ra, rs))
    return S
def texts(b, secs):
    out = []
    for nm, va, vs, ra, rs in secs:
        d = b[ra:ra + rs]
        for m in re.finditer(rb'[\x20-\x7e\t\r\n]{%d,}(?=\x00)' % A.min, d): out.append((va + m.start(), nm, m[0].decode('ascii')))
        for m in re.finditer(rb'(?:[\x20-\x7e]\x00){%d,}(?=\x00\x00)' % A.min, d): out.append((va + m.start(), nm, 'u:' + m[0].decode('utf-16le')))
        if nm in ('.rdata', '.data'):
            for m in re.finditer(rb'(?:[\x81-\x9f\xe0-\xea][\x40-\x7e\x80-\xfc]|[\x20-\x7e]){3,}(?=\x00)', d):
                if len(re.findall(rb'[\x81-\x9f\xe0-\xea][\x40-\x7e\x80-\xfc]', m[0])) >= 3:
                    try: out.append((va + m.start(), nm, 'j:' + m[0].decode('cp932')))
                    except UnicodeDecodeError: pass
    return out
x = Xbe(); X = texts(x.b, [s[:5] for s in x.sec])
pb = (R / 'work/sh4.exe').read_bytes(); P = texts(pb, pe_sections(pb))
out = R / 'work/xbox'; out.mkdir(parents=True, exist_ok=True); esc = lambda t: t.replace('\\', '\\\\').replace('\t', '\\t').replace('\n', '\\n').replace('\r', '\\r')
def word(t):
    if t[:2] == 'j:': return True
    return collections.Counter(t).most_common(1)[0][1] <= len(t) * 0.45 and any(len(set(w.lower())) >= 3 for w in re.findall(r'[A-Za-z_]{4,}', t))
def write(name, L): (out / name).write_text('address\tsection\ttext\tkind\n' + ''.join(f'{a:#x}\t{nm}\t{esc(t)}\t{"word" if word(t) else ""}\n' for a, nm, t in L), encoding='utf-8')
write('texts-xbox.tsv', X); write('texts-pc.tsv', P)
sx, sp = {t for _, _, t in X}, {t for _, _, t in P}
write('texts-only-xbox.tsv', [r for r in X if r[2] not in sp]); write('texts-only-pc.tsv', [r for r in P if r[2] not in sx])
write('texts-both.tsv', [r for r in X if r[2] in sp])
print(f'Xbox: {len(X)} texts, {len(sx)} different. PC: {len(P)} texts, {len(sp)} different. In both: {len(sx & sp)}. Only Xbox: {len(sx - sp)}. Only PC: {len(sp - sx)}.')
wx, wp = {t for t in sx if word(t)}, {t for t in sp if word(t)}
print(f'Of these with a word in them: Xbox {len(wx)}, PC {len(wp)}, in both {len(wx & wp)}, only Xbox {len(wx - sp)}, only PC {len(wp - sx)}.')
print(f'Japanese texts: Xbox {sum(t[:2] == "j:" for t in sx)}, PC {sum(t[:2] == "j:" for t in sp)}, in both {sum(t[:2] == "j:" for t in sx & sp)}.')
for who, L, other in (('Xbox', X, sp), ('PC', P, sx)):
    c = collections.Counter(nm for _, nm, t in L); o = collections.Counter(nm for _, nm, t in L if t not in other)
    print(f'  {who} by section (all / only here): ' + ', '.join(f'{k} {v}/{o[k]}' for k, v in c.most_common()))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
