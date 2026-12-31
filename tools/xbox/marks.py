"""Which places of the Xbox source are worded for the bytes? Counts and lists the marks that the source itself carries, by function.
Usage: python3 -I tools/xbox/marks.py            the counts, and who uses a helper that is a trick
       python3 -I tools/xbox/marks.py -l         and every place with its note
       python3 -I tools/xbox/marks.py --tsv F    writes the list to F: kind, file, line, function or what stands there, has it a // XBOX line, the note
The marks (xbox/include/sh4.h says what each means), each a word in capitals in a comment:
  MATCH      the bytes need this form, odd as it may look; the comment gives the reason
  STAND-IN   the bytes are right, but what the developers wrote is not known
  ORDER      the name or the place of a variable is chosen so that it lies in memory where the program has it
  TIE        a line `// TIE: name`: the function's bytes depend on how many names stand in front of the file. Every function of the file that the note names counts
  unused     memory that no code uses: a variable that is called unused_..., so that the ones behind it stand where they must; and the one-line functions unused_...()
             that nobody calls and that only mention such a variable (tools/xbox/not-in-program.tsv, kind `helper`)
How it is counted:
  - A mark belongs to a function when its comment stands inside the function or directly above it or its
    declaration in the same file (nothing but comments and its // XBOX line between). Any other mark stands outside
    of functions: at a variable, a macro, a type, or for a whole file.
  - A function counts once for each kind, however many marks of that kind it has. Inline functions of headers count as functions, once, not once for each place they are used.
  - A word in `quotes like these` is no mark (the explanation at the top of sh4.h).
  - What has no mark is not found. The tool counts notes, it does not judge wording.
The list docs/xbox/forms-for-the-bytes.tsv sorts the places by kind. The tool counts its lines and, for the kind `trick`, the functions of the program:
  - those that hold a trick: a line of the list names them, and they have a // XBOX line (a function of a header that has a copy in three files counts three times);
  - those that only use a helper. A helper is a trick of the sort `forced or kept out` or `small function`: a macro or a small function that is put into its
    callers, or that changes them although it is called. Its users are the functions with a // XBOX line in whose text its name stands, directly or by way of a macro
    or of a function without such a line. For a helper of a .c file only that file is searched: other files see no more than its declaration.
    That a user's bytes need the helper is not said by this; docs/xbox/forms-for-the-bytes.md says for which ones it was tried.
Exit status: 0. 1 if a // TIE line names no function, or a line of the list names something that its file does not have."""
import sys, re, pathlib, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
import ctext
if any(a in ('-h', '--help') for a in sys.argv[1:]): sys.exit(__doc__)
TREE = R / 'xbox'; KINDS = ('MATCH', 'STAND-IN', 'ORDER', 'TIE'); WORD = re.compile(r'(?<![\w`-])(MATCH|STAND-IN|ORDER|TIE)(?![\w`-])')
COMMENT = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|(/\*.*?\*/|//[^\n]*(?:\n[ \t]*//(?!\s*(?:XBOX|TIE|FLAGS|PCT))[^\n]*)*)', re.S)
Mark = collections.namedtuple('Mark', 'kind file line what function lined note')
def marks():
    """-> ([Mark], [the names of unused variables: (file, line, name)], faults)"""
    out = []; memory = []; faults = []
    for f in sorted(q for d in ('src', 'include') for q in (TREE / d).rglob('*') if q.suffix in ('.c', '.cpp', '.h')):
        T = f.read_text(errors='replace'); F = ctext.split(T)[0]; rel = f.relative_to(R).as_posix(); q = ctext.quiet(T); lined = {m[1] for m in re.finditer(r'// XBOX 0x[^\n]*\n[^\n(]*?([\w:~]+)\s*\(', T)}
        for m in COMMENT.finditer(T):
            if not m[1]: continue
            K = list(dict.fromkeys(w[1] for w in WORD.finditer(m[1])))
            if not K: continue
            fn = next((x for x in F if x.start <= m.start() < x.end), None)
            if not fn:             # directly above a function: only comments, and no empty line, between
                g = next((x for x in F if x.start >= m.end()), None)
                if g and not q[m.end():g.start].strip() and '\n\n' not in re.sub(r'[ \t]+', '', T[m.end():g.start]) and '\n' in T[m.start():g.start]: fn = g
                h = re.match(r'\s*[\w\s*()]*?\b([\w:~]+)\s*\([^;{}]*\)\s*;', ctext._declspec.sub(' ', q[m.end():m.end() + 400])); fn = fn or h and next((x for x in F if x.name == h[1]), None)      # or above its declaration
            for k in K:
                at = m.start() + next(w.start() for w in WORD.finditer(m[1]) if w[1] == k); line = T.count('\n', 0, at) + 1; note = ' '.join(re.sub(r'\s*\*/\s*$', '', T[at:m.end()]).split())
                if k == 'TIE' and m[1].startswith('//'):
                    n = re.match(r'// TIE: (\w+)', m[1]); g = n and next((x for x in F if x.name == n[1]), None)
                    if not g: faults.append(f'{rel}:{line}: a // TIE line that names no function of the file'); continue
                    for x in {y.name for y in F} & set(re.findall(r'\w+', m[1])): out.append(Mark(k, rel, line, x, True, x in lined, note))      # the line names one; others that hang on the same count stand in its note
                    continue
                if fn: out.append(Mark(k, rel, line, fn.name, True, fn.name in lined, note)); continue
                a = T.rfind('\n', 0, m.start()) + 1; code = q[a:T.find('\n', m.end()) if T.find('\n', m.end()) > 0 else len(T)].strip() or next((l.strip() for l in q[m.end():].split('\n')[1:] if l.strip()), '')      # the code on the comment's own lines, else the next that comes
                out.append(Mark(k, rel, line, ' '.join(code.split())[:70] or 'the file', False, False, note))
        if f.suffix != '.h':       # variables of the file or of a function, no members of a structure
            depth = []; d = 0
            for c in q: d += (c == '{') - (c == '}'); depth.append(d)
            for m in re.finditer(r'\b(unused_\w+)\s*(?:\[[^\]\n]*\]\s*)*(?=[;,=])', q):
                if any(m.start() >= x.start and m.start() < x.end for x in F) or depth[m.start()]: continue
                a = max(q.rfind(c, 0, m.start()) for c in ';}') + 1; h = q[a:m.start()]
                if re.match(r'\s*(?:#[^\n]*\n\s*)*[A-Za-z_][\w ]*[\s*]', h) and '=' not in h: memory.append((rel, q.count('\n', 0, m.start()) + 1, m[1]))
    return out, memory, faults
LIST = R / 'docs/xbox/forms-for-the-bytes.tsv'; HELPER = ('forced or kept out', 'small function')
def the_list():
    """-> ([lines of the list], [lines of the functions that hold a trick], {helper: [lines of its users]}, faults). A line: (address, function, file)"""
    rows = [l.split('\t') for l in LIST.read_text().splitlines() if l and not l.startswith('#')]; faults = []; text = {}
    for f in sorted(q for d in ('src', 'include') for q in (TREE / d).rglob('*') if q.suffix in ('.c', '.cpp', '.h')):
        T = f.read_text(errors='replace'); F, _, macros = ctext.split(T); text[f.relative_to(TREE).as_posix()] = (F, macros, {m[2]: m[1] for m in re.finditer(r'// XBOX (0x\w+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(', T)}, set(re.findall(r'\w+', ctext.quiet(T))))
    for kind, sort, f, name, _ in rows:
        for n in [] if name.startswith('(') else re.findall(r'\w[\w:]*', re.split(r' and ', name)[0]):
            if f not in text or n.split('::')[-1] not in text[f][3]: faults.append(f'{LIST.name}: {f} has no {n}')
    line = lambda g, n: (text[g][2][n], n, g); T = [(q[1], q[2], q[3]) for q in rows if q[0] == 'trick' and q[2] in text]
    where = lambda f: [g for g in text if f.startswith('include/') or g == f]      # the files that see the text of what stands in f
    hold = sorted({line(g, n) for _, f, n in T for g in where(f) if n in text[g][2]}, key=lambda x: (x[2], x[0])); users = {}
    H = [(g, F, macros) for g, (F, macros, _, _) in text.items() if g.startswith('include/')]
    for sort, f, n in T:
        if sort not in HELPER: continue
        out = set(); names = {n}; todo = H if f.startswith('include/') else [(f, *text[f][:2])]; more = True
        def grow(todo, names):         # the macros and the functions without a line that use it
            while True:
                new = {m for _, _, macros in todo for m, t in macros.items() if m not in names and names & set(re.findall(r'\w+', t))} | {x.name for g, F, _ in todo for x in F if x.name not in names and x.name not in text[g][2] and names & set(re.findall(r'\w+', x.body))}
                if not new: return names
                names = names | new
        names = grow(todo, names)
        for g in where(f):
            k = grow([(g, *text[g][:2])], names); out |= {line(g, x.name) for x in text[g][0] if x.name in text[g][2] and x.name != n and k & set(re.findall(r'\w+', x.body))}
        users[n] = sorted(out, key=lambda x: (x[2], x[0]))
    return rows, hold, users, faults
def main():
    M, memory, faults = marks(); by = {k: {(m.file, m.what) for m in M if m.kind == k and m.function} for k in KINDS}; lined = {(m.file, m.what) for m in M if m.lined}; out = {k: sum(m.kind == k and not m.function for m in M) for k in KINDS}
    helpers = [l.split('\t')[1] for l in (R / 'tools/xbox/not-in-program.tsv').read_text().splitlines() if l.startswith('xbox/') and l.split('\t')[2] == 'helper']
    if '-l' in sys.argv:
        for k in KINDS:
            print(f'--- {k}')
            for m in M:
                if m.kind == k: print(f'{m.file}:{m.line}  {m.what}{"" if m.lined or not m.function else " (no line of its own)"}{"" if m.function else "   (outside of functions)"}\n      {m.note[:400]}')
        print('--- unused memory'); [print(f'{f}:{l}  {n}') for f, l, n in memory]; print()
    if '--tsv' in sys.argv:
        p = pathlib.Path(sys.argv[sys.argv.index('--tsv') + 1]); p.write_text('kind\tfile\tline\tfunction or place\tstands in\tnote\n' + ''.join(f'{m.kind}\t{m.file}\t{m.line}\t{m.what}\t{"a function with a // XBOX line" if m.lined else "a function without one" if m.function else "no function"}\t{m.note}\n' for m in M) + ''.join(f'unused\t{f}\t{l}\t{n}\tno function\t\n' for f, l, n in memory))
    print(f'{"mark":10} {"notes":>5}  {"functions":>9}  {"with a // XBOX line":>19}  {"notes outside of functions":>26}')
    for k in KINDS: print(f'{k:10} {sum(m.kind == k for m in M):5}  {len(by[k]):9}  {len(by[k] & lined):19}  {out[k]:26}')
    any_ = by['MATCH'] | by['STAND-IN'] | by['TIE']; every = any_ | by['ORDER']
    print(f'functions with a mark MATCH, STAND-IN or TIE, each counted once: {len(any_)}, {len(any_ & lined)} of them with a // XBOX line; with ORDER too: {len(every)}, {len(every & lined)}')
    size = {}; T = R / 'build/xbox/tree'; sys.path.insert(1, str(R / 'tools/link'))
    from coff import Obj, plain
    for f, _, n in memory:         # how large they are: from the objects of the judge's last run
        o = (T / pathlib.Path(f).relative_to('xbox')).with_suffix('.obj'); o = o.exists() and Obj(o)
        for y in o.symbols if o else ():
            if y and plain(y.name) == n: size[(f, n)] = y.value if not y.sec else min([z.value for z in o.symbols if z and z.sec == y.sec and z.value > y.value] + [o.sections[y.sec - 1].size]) - y.value
    print(f'unused memory: {len(memory)} variables called unused_... in {len({f for f, _, _ in memory})} files, and {len(helpers)} one-line functions that nobody calls and that only give variables their place' + (f'. {len(size)} of the variables take {sum(size.values())} bytes; of the other {len(memory) - len(size)} the compiler\'s object files do not say the size' if size else '. (Their sizes: after a run of tools/xbox/match.py)'))
    rows, hold, users, wrong = the_list(); faults += wrong; ok = {tuple(l.split()) for l in (R / 'tools/xbox/matched.txt').read_text().splitlines()}; ok_ = lambda L: sum((a, n) in ok for a, n, _ in L)
    k = collections.Counter(q[0] for q in rows); only = sorted({u for U in users.values() for u in U} - set(hold), key=lambda x: (x[2], x[0])); trick = [q for q in rows if q[0] == 'trick']
    print(f'the list {LIST.name}: {len(rows)} lines: ' + ', '.join(f'{v} {n}' for n, v in k.items()))
    print(f'tricks: {len(trick)} lines, {len(users)} of them helpers. Functions with a // XBOX line that hold one: {len(hold)}, {ok_(hold)} of them match. That hold none and use a helper: {len(only)}, {ok_(only)} of them match. In all {len(hold) + len(only)}, {ok_(hold) + ok_(only)} of them match')
    for n, U in users.items(): print(f'  {n}, used by {len(U)}: ' + ', '.join(u[1] + ('' if u in only else ' (holds one itself)') + ('' if (u[0], u[1]) in ok else ' (open)') for u in U))
    for x in faults: print('WRONG  ' + x)
    return bool(faults)
if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
