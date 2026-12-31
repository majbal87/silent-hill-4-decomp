"""Put 16-byte alignment back into the Xbox tree where the Xbox program has it. What is proven and how: docs/xbox/alignment.md.
The tree was made with every `__declspec(align(16))` of the PC source taken out (tools/xbox/make_tree.py), and that is right for nearly all
of them: sgVec4 and sgMat4 are plain float arrays on the Xbox. This puts back the few that the Xbox program has:
  1. the lines in PLACES get `__declspec(align(16))` back, exactly as the PC source has them (the PC line is read from src/ or include/);
  2. the changes in EDITS: sgBone as a whole is aligned, five locals are aligned, and sfCldObject loses the gap the Xbox structure does not have.
It changes text only where the text is still as the tree was made; a line somebody rewrote is reported as NOT DONE and left alone.
Run twice it changes nothing the second time. It does not build or judge: run tools/xbox/match.py afterwards.
Usage: python3 -I tools/xbox/apply_alignment.py [--tree xbox] [--dry]
       --tree   another tree with src and include in it, for example a trial copy (default: xbox)
       --dry    say what would be changed, write nothing
Exit status: 0 everything is in (changed now or was in already); 1 something could not be done (the lines NOT DONE say what)."""
import sys, re, pathlib
R = pathlib.Path(__file__).resolve().parent.parent.parent
AL = re.compile(r'__declspec\(align\(16\)\)[ \t]*')

# 1. lines of the PC source whose alignment the Xbox program has too: (PC file, line number there)
PLACES = [
    ('include/sf_collision.h', 106),                # typedef struct __declspec(align(16)) sfCldPart
    ('include/sf_collision.h', 119),                # typedef struct __declspec(align(16)) sfCldObject
    ('include/scene_obj_data.h', 75),               # LIST_FIRST: the first list of each scene file
    ('src/sh4/game/enemy/en_collision.c', 56),      # typedef __declspec(align(16)) struct { ... } EnClPlayerPart
]
def cld_comments(body):
    """the fields behind the gap stand 4 bytes earlier: their offsets in the comments follow"""
    for old, new in (('/* 20  where', '/* 1c  where'), ('/* 24 */', '/* 20 */'), ('/* 3c */', '/* 38 */'), ('/* 40  for', '/* 3c  for')): body = body.replace(old, new)
    return body + '                                               /* 0x40 bytes; the PC has a gap of 4 bytes at 1c and so 0x50 */'
# 2. other changes: what -> (file, regular expression, replacement, how often it fits before, a test that says it is in already)
A16 = '__declspec(align(16)) '
EDITS = {
    'sgBone is aligned as a whole (0x70 bytes)': ('include/sg_bone.h', r'^typedef struct sgBone \{', 'typedef struct __declspec(align(16)) sgBone {', 1, lambda t: 'typedef struct __declspec(align(16)) sgBone {' in t),
    'sfCldObject has no gap at 0x1c (0x40 bytes on the Xbox)': ('include/sf_collision.h', r'^[ \t]*int pad1c;[^\n]*\n(.*?\} sfCldObject;)[^\n]*', lambda m: cld_comments(m[1]), 1, lambda t: 'int pad1c;' not in t),
    'the local of ktVu0ApplyMatrixXYZ1 and XYZ0 is aligned': ('include/sg_renderer.h', r'(__inline void ktVu0ApplyMatrixXYZ[01]\([^)]*\)\s*\{\s*)sgVec4 t;', r'\1' + A16 + 'sgVec4 t;', 2, lambda t: t.count(A16 + 'sgVec4 t;') >= 2),
    'the local matrix of sceVu0RotMatrixX, Y and Z is aligned': ('src/pc/libvu0.c', r'(void sceVu0RotMatrix[XYZ]\([^)]*\)\s*\{\s*)sgMat4 r;', r'\1' + A16 + 'sgMat4 r;', 3, lambda t: t.count(A16 + 'sgMat4 r;') >= 3),
}

def main():
    args = sys.argv[1:]; dry = '--dry' in args; tree = R / (args[args.index('--tree') + 1] if '--tree' in args else 'xbox')
    if not (tree / 'include').is_dir() or not (tree / 'src').is_dir(): print(f'{tree}: no tree there (it has no include and src)', file=sys.stderr); return 1
    text = {}; bad = 0; changed = 0
    def rd(f):
        if f not in text: text[f] = [(tree / f).read_text(errors='surrogateescape')] * 2
        return text[f][1]
    def wr(f, t): text[f][1] = t
    def say(state, what):
        nonlocal bad, changed
        bad += state == 'NOT DONE'; changed += state == 'changed'; print(f'{state:9} {what}')
    # 1. the PC's lines
    for f, n in PLACES:
        pc = (R / f).read_text(errors='surrogateescape').split('\n')
        if n > len(pc) or not AL.search(pc[n - 1]): say('NOT DONE', f'{f}:{n}: the PC source has no alignment in this line any more'); continue
        if not (tree / f).is_file(): say('NOT DONE', f'{f}: no such file in the tree'); continue
        line = pc[n - 1]; bare = AL.sub('', line); k = sum(1 for x in pc[:n - 1] if AL.sub('', x) == bare)      # which of the equal lines it is
        lines = rd(f).split('\n'); idx = [i for i, x in enumerate(lines) if AL.sub('', x) == bare]
        if k >= len(idx): say('NOT DONE', f'{f}:{n}: the line is not in the tree as the PC has it: {bare.strip()[:70]}'); continue
        if lines[idx[k]] == line: say('was in', f'{f}:{n}: {line.strip()[:80]}')
        else: lines[idx[k]] = line; wr(f, '\n'.join(lines)); say('changed', f'{f}:{n}: {line.strip()[:80]}')
    # 2. the other changes
    for what, (f, pat, rep, n, done) in EDITS.items():
        if not (tree / f).is_file(): say('NOT DONE', f'{f}: no such file ({what})'); continue
        t = rd(f); u, k = re.subn(pat, rep, t, flags=re.M | re.S)
        if k == n: wr(f, u); say('changed', f'{f}: {what}')
        elif k == 0 and done(t): say('was in', f'{f}: {what}')
        else: say('NOT DONE', f'{f}: {what}: the text fits {k} times, not {n}')
    for f, (old, new) in text.items():
        if new != old and not dry: (tree / f).write_text(new, errors='surrogateescape')
    print(f'{changed} changes' + (' (not written: --dry)' if dry else '') + (f'; {bad} NOT DONE' if bad else ''))
    return 1 if bad else 0

if __name__ == '__main__':
    if '-h' in sys.argv or '--help' in sys.argv: sys.exit(__doc__)
    sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
