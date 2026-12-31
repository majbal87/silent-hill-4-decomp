"""Splits the text of a C or C++ file of the Xbox tree into its functions and the rest, without a compiler. For tools/xbox/match.py and link/own.py (which functions does nothing use?)
and tools/xbox/marks.py (in which function does a mark stand?).
  split(text)   -> (functions, outside, macros)
       functions  [Fn]: .name, .head (what stands between the end of the thing before and the name: `static int`), .body (from { to }), .start and .end (places in the text, of the
                  first character of the head and behind the last }), .line (of the name, from 1)
       outside    the text between the functions, without the declarations of functions: a declaration is no use of the function it names
       macros     {name: what it stands for}. The lines of the preprocessor are taken out before anything else, so a function behind a macro does not get the macro's name
  used(words, macros)   the words, and those that the macros among them bring in
  idle(bodies, outside, macros, done)   -> (the names in bodies, {name: [text]}, that nothing in `done` uses, nor what stands outside of functions; every word that is used)
In .body, .head and outside comments, texts in quotes and the preprocessor's lines are blanks, so a place in them is no place in the text; .start, .end and .line are.
Where #if and #else both stand in the text, both are read."""
import re, collections
Fn = collections.namedtuple('Fn', 'name head body start end line')
ROUND = r'\((?:[^();{}]|\((?:[^();{}]|\((?:[^();{}]|\([^();{}]*\))*\))*\))*\)'      # a pair of brackets with up to three pairs inside each other
KEY = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'defined', '__declspec', '__asm'}
_quiet = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S); _line = re.compile(r'(?m)^[ \t]*#(?:[^\n\\]|\\.|\\\n)*')
blank = lambda t: re.sub(r'[^\n]', ' ', t)
_declspec = re.compile(r'__declspec\s*' + ROUND)
_name = re.compile(r'([A-Za-z_~][\w:~]*)\s*' + ROUND + r'\s*(?:const\s*)?(?::[^;{}]*)?$')
_decl = re.compile(r'(?<=[;{}])((?:\s|[\w*&:~])*[\w*&]\s*[\s*&]\s*[\w:~]+\s*' + ROUND + r'(?:\s*const)?(?:\s*=\s*0)?(?:\s*,[\s*]*\w+\s*' + ROUND + r')*\s*)(?=;)')
def quiet(t):
    """comments and texts in quotes as blanks, every line kept"""
    return _quiet.sub(lambda m: blank(m[0]), t)
def split(text):
    c = quiet(text); macros = {}
    for m in _line.finditer(c):
        d = re.match(r'\s*#\s*define\s+(\w+)(.*)', m[0], re.S)
        if d: macros[d[1]] = macros.get(d[1], '') + ' ' + d[2]
    c = _line.sub(lambda m: blank(m[0]), c); c = _declspec.sub(lambda m: blank(m[0]), c); F = []; out = []; depth = 0; last = 0
    for m in re.finditer(r'[{}]', c):
        if m[0] == '{':
            if depth == 0:
                start = m.start()
                if re.search(r'extern\s*$', c[last:start]) and text[last:start].rstrip().endswith('"C"'): out.append(c[last:start]); last = m.end(); continue      # extern "C" {: its inside is read like the rest
            depth += 1
        elif depth:
            depth -= 1
            if depth: continue
            head = c[last:start]; h = _name.search(head)
            while h and h[1] in KEY: h = _name.search(head, h.end(1))
            if h and not re.search(r'=\s*$', head):
                i = max(head.rfind(';', 0, h.start()), head.rfind('}', 0, h.start())) + 1; i += len(head[i:]) - len(head[i:].lstrip())
                F.append(Fn(h[1], head[i:h.start()].strip(), c[start:m.end()], last + i, m.end(), c.count('\n', 0, last + h.start(1)) + 1)); out.append(head[:i] + ';')
            else: out.append(head + c[start:m.end()])
            last = m.end()
    out.append(c[last:]); return F, _decl.sub(' ', ';' + ' '.join(out)), macros
def used(words, macros):
    words = set(words); todo = [w for w in words if w in macros]; glue = set()
    while todo:
        while todo:
            m = macros[todo.pop()]; glue |= set(re.findall(r'(\w+)\s*##\s*\w+', m))
            for w in re.findall(r'\w+', m):
                if w not in words: words.add(w); todo += [w] if w in macros else []
        for g in glue:             # XSET_##state: the macros whose names are made that way
            new = [n for n in macros if n not in words and n.startswith(g) and n[len(g):] in words]; words |= set(new); todo += new
    return words
def idle(bodies, outside, macros, done):
    words = used(re.findall(r'\w+', outside + ' '.join(b for n in done for b in bodies.get(n, []))), macros); todo = [n for n in bodies if n not in done]; more = True
    while more:
        more = False
        for n in todo[:]:
            if n.split('::')[-1] in words: words |= used(re.findall(r'\w+', ' '.join(bodies[n])), macros); todo.remove(n); more = True
    return todo, words
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
