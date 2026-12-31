"""Reads tools/xbox/places.tsv: where the Xbox program has what the finished tree names. link/own.py, behave/ours.py and the judge's LOOK lines take every place from there and not from the
tree or from the judge's last run, because both can hold a change: a list that follows the change says that the change is right.
Only `python3 -I tools/xbox/match.py --accept` writes the file, and only from a run over the whole tree in which nothing is wrong but the open functions (tools/xbox/open.txt).
Its columns: kind, address, bytes, file, name, and how the place is known.
  function   a function that other files can call   static   one that its file keeps to itself   inline   a copy of a header's inline function, one line for each file that has a copy
             how: `line` its // XBOX line, `compiler` tools/xbox/generated.tsv, else the function (or table) of ours that calls it: it has no line of its own.
             bytes: as our compiler makes it, which is what the program has. For the open functions what the program has
  name       a variable, or a function of Microsoft's library. file: `-`, or the file that keeps the variable to itself. how: the first function or table of ours that names it
  inside     a function without a place that something compared names: the compiler has put it into its users (or dropped it: tools/xbox/dropped.py). It has no address
  header     a header of ours; in place of an address a checksum of its text without comments and spaces (essence). So a changed header shows, and a changed comment does not
only_xbox()   for a tool that knows xbox/ only: stops it where SH4_XBOX_TREE names a copy
Places() -> .at {address: {(file, name): Row}} the functions   .fn {(file, name): Row}   .pub {name: address} the functions that other files can call
            .syms {name, or 'file name': address} the variables, Microsoft's functions and the functions without a line   .seen {the same: how it is known}   .headers {file: checksum}
            .inside {(file, name)}
A place that a function has lost is not lost here: --accept keeps the row of a function that is gone from the tree, with the kind `gone`, so that nothing is written into its room."""
import sys, os, re, hashlib, pathlib, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent; LIST = R / 'tools/xbox/places.tsv'
Row = collections.namedtuple('Row', 'kind address bytes file name how')
HEAD = '''# Where the Xbox program has what xbox/ names: functions, variables, Microsoft's functions; and a checksum of every header. Made by tools/xbox/match.py --accept from a run without a fault.
# tools/xbox/known.py says what the columns mean and who reads them.
# kind	address	bytes	file	name	how
'''
_word = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|/\*.*?\*/|//(?:[^\n\\]|\\.|\\\n)*', re.S)
def essence(text):
    """a checksum of a header's text without comments, spaces at the ends of lines and empty lines"""
    t = _word.sub(lambda m: m[0] if m[0][0] in '"\'' else ' ', text.replace('\r\n', '\n')); return hashlib.sha1('\n'.join(l for l in (' '.join(l.split()) for l in t.split('\n')) if l).encode()).hexdigest()
def only_xbox():
    """for a tool that looks at xbox/ and at no copy of it: it stops where SH4_XBOX_TREE names another folder, so that nobody takes its answer for one about the copy"""
    t = os.environ.get('SH4_XBOX_TREE')
    if t and (R / t).resolve() != R / 'xbox': print(f'SH4_XBOX_TREE={t}: this tool looks at xbox/ only. A copy of the tree can be given to match.py, link/final.py, link/whole.py, link/free.py, link/own.py, offsets.py and unwritten.py', file=sys.stderr); sys.exit(2)
def headers(tree):
    """{'xbox/include/x.h': checksum} of a tree (a folder with src and include)"""
    return {'xbox/' + p.relative_to(tree).as_posix(): essence(p.read_text(errors='replace')) for d in ('include', 'src') for p in sorted((tree / d).rglob('*.h'))}
def write(rows, sums, inside):
    F = sorted({r for r in rows if r.kind != 'name'}, key=lambda r: (r.address, r.file, r.name)); N = sorted({r for r in rows if r.kind == 'name'}, key=lambda r: (r.address, r.file, r.name)); short = lambda h: h[9:] if h.startswith('xbox/src/') else h
    LIST.write_text(HEAD + ''.join(f'{r.kind}\t{r.address:#010x}\t{r.bytes}\t{r.file}\t{r.name}\t{short(r.how)}\n' for r in F + N) + ''.join(f'inside\t-\t-\t{f}\t{n}\t-\n' for f, n in sorted(inside)) + ''.join(f'header\t{s}\t-\t{f}\t-\t-\n' for f, s in sorted(sums.items())))
class Places:
    def __init__(s):
        s.at = collections.defaultdict(dict); s.fn = {}; s.pub = {}; s.syms = {}; s.seen = {}; s.headers = {}; s.inside = set(); s.rows = []
        for l in LIST.read_text().splitlines() if LIST.exists() else []:
            q = l.split('\t')
            if l[:1] == '#' or len(q) != 6: continue
            if q[0] == 'header': s.headers[q[3]] = q[1]; continue
            if q[0] == 'inside': s.inside.add((q[3], q[4])); continue
            r = Row(q[0], int(q[1], 16), int(q[2]) if q[2] != '-' else '-', q[3], q[4], q[5] if q[5] in ('-', 'line', 'compiler') else 'xbox/src/' + q[5]); s.rows.append(r)
            if r.kind == 'name': k = r.name if r.file == '-' else f'{r.file} {r.name}'; s.syms[k] = r.address; s.seen[k] = r.how; continue
            s.at[r.address][(r.file, r.name)] = r; s.fn[(r.file, r.name)] = r
            if r.kind in ('function', 'inline'): s.pub.setdefault(r.name, r.address)
            if r.how not in ('line', 'compiler') and r.kind != 'gone': k = f'{r.file} {r.name}' if r.kind == 'static' else r.name; s.syms.setdefault(k, r.address); s.seen.setdefault(k, r.how)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
