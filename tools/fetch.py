"""Downloads what the project needs from the second repository (tools/needed.txt: its address and the checksums of its lists). Not run by itself:
  python3 -I tools/setup.py --fetch                      from the address in tools/needed.txt
  python3 -I tools/setup.py --fetch <folder or address>  from there: a clone of the second repository on this computer, or another web address (written as in tools/needed.txt)
It has three lists (LISTS), and only what is asked for is loaded: files.tsv for the PC version, files-xbox.tsv for the Xbox version, files-libraries.tsv for a build with the library source.
A list says for each file: path, bytes, sha256, owner, from, needed for, goes to. It is used only if it has the checksum of
tools/needed.txt, and a file is put into its place only if it has the size and the checksum of the list. So nothing gets in that this
project does not know, whoever keeps the second repository. Nothing is started or unpacked here; setup.py does that afterwards.
If many files are missing, all of them come in one archive (GitHub stops whoever asks for many single files); else, or if that fails, one by one. A file that the archive
lacks, or has in another form, is also asked for alone.
What is here already is not loaded again, and nothing of yours is overwritten: another file in the place of one of these is named and left. In libs/, the library source, that is no error:
it is there to be changed."""
import csv, hashlib, io, os, pathlib, re, ssl, tarfile, tempfile, urllib.error, urllib.parse, urllib.request
R = pathlib.Path(__file__).resolve().parent.parent
PLACE = R / 'tools/needed.txt'
LISTS = {'list': 'files.tsv', 'xbox': 'files-xbox.tsv', 'libraries': 'files-libraries.tsv'}          # the line of tools/needed.txt with its checksum, its name in the second repository
COLUMNS = ['path', 'bytes', 'sha256', 'owner', 'from', 'needed for', 'goes to']
ELSE = 'If only the connection failed, run the same command again. Without the second repository: take the compiler and the libraries from the places that docs/setting-up.md and docs/libraries.md name, and GOG\'s files from your own copy of the game, and run the command without --fetch.'

class Stop(Exception): pass          # nothing more can be loaded; the text is for the person
class Bad(Exception): pass           # this one file is not to be had

def settings(which, address):
    """-> (address without the / at its end, {list: its checksum}). which: the lists that are wanted; address: in the place of that in tools/needed.txt, or None"""
    try: t = PLACE.read_text()
    except OSError: raise Stop('tools/needed.txt, which holds the address of the second repository, is not there')
    v = dict(re.findall(r'^(\w+)[ \t]*=[ \t]*(.*?)[ \t]*$', t, re.M)); base = v.get('base', ''); digests = {w: v.get(w, '').lower() for w in which}
    if address and not re.match(r'\w+://', address):
        d = pathlib.Path(address).expanduser().resolve()
        if not d.is_dir(): raise Stop(f'there is no folder {address} (--fetch takes the folder of a clone of the second repository, or its address, or nothing)')
        address = d.as_uri()
    base = address or base
    if not base or base[0] == '<': raise Stop('the address of the second repository is not set yet (the line "base = ..." in tools/needed.txt)')
    if not re.match(r'(https?|file)://', base): raise Stop(f'the address of the second repository must begin with https:// or file://, and it is "{base}"')
    for w, digest in digests.items():
        if not re.fullmatch('[0-9a-f]{64}', digest): raise Stop(f'tools/needed.txt has no SHA-256 for {LISTS[w]} of the second repository (the line "{w} = ..."), so nothing from there can be checked')
    return base.rstrip('/'), digests

def load(base, path, size, digest, out):
    """one file, written to out. It is right when this returns; else Bad or Stop, and what out holds is not to be used"""
    h = hashlib.sha256(); n = 0
    try:
        with urllib.request.urlopen(urllib.request.Request(f'{base}/{urllib.parse.quote(path)}', headers={'User-Agent': 'setup.py'}), timeout=60) as r:
            while n <= size and (b := r.read(1 << 16)): out.write(b); h.update(b); n += len(b)          # not more than the list says
    except urllib.error.HTTPError as e:
        if e.code in (404, 410): raise Bad(f'it is not in the second repository (the answer was {e.code})')
        if e.code == 429: raise Stop('the second repository gives no more files for the moment; run the same command again later, what has arrived is kept')
        raise Stop(f'the second repository refuses (the answer was {e.code})')
    except (OSError, EOFError, ValueError) as e:
        why = getattr(e, 'reason', e)
        if isinstance(why, ssl.SSLError): raise Stop(f'this Python cannot make a safe connection ({why}); on a Mac /usr/bin/python3 can')
        if base.startswith('file:') and os.path.isdir(urllib.request.url2pathname(urllib.parse.urlsplit(base).path)): raise Bad('it is not in the folder of the second repository')
        raise Stop(f'the second repository cannot be reached ({why})')
    except Exception as e: raise Stop(f'the connection to the second repository broke off ({e or type(e).__name__})')          # http.client's own errors
    if n > size: raise Bad(f'it is longer than the {size:,} bytes it should have, so it was not used')
    if n < size: raise Bad(f'only {n:,} of its {size:,} bytes came, so it was not used')
    if h.hexdigest() != digest: raise Bad(f'it is another file than the one wanted and was not used. SHA-256 {h.hexdigest()}, wanted {digest}')

def the_lists(base, digests):
    """the rows of all lists that are wanted; a file that two of them name counts once"""
    return list({r['path']: r for w, digest in digests.items() for r in the_list(base, LISTS[w], digest)}.values())

def the_list(base, name, digest):
    o = io.BytesIO()
    try: load(base, name, 1 << 22, digest, o)
    except Bad as e:
        if hashlib.sha256(o.getvalue()).hexdigest() != digest:
            raise Stop(f'the list of the second repository, {name}, is not the one tools/needed.txt names; nothing was taken from there. SHA-256 {hashlib.sha256(o.getvalue()).hexdigest()}, wanted {digest}' if o.tell() else f'there is no list at {base}/{name}, so the second repository is gone or its address is wrong')
    L = list(csv.DictReader(io.StringIO(o.getvalue().decode()), delimiter='\t', quoting=3))
    for r in L:
        to = r.get('goes to') or ''
        if list(r) != COLUMNS or not to.startswith(('toolchain/', 'libs/')) or '..' in to.split('/') or not r['bytes'].isdigit(): raise Stop(f'the list of the second repository has a line this tool does not understand: {r.get("path")}')
    return L

def archive(base, folder):
    """the whole second repository in one download, laid into folder -> the folder as an address, or None: then the files come one by one"""
    m = re.fullmatch(r'https://raw\.githubusercontent\.com/([^/]+/[^/]+)/(.+)', base)
    if not m: return None
    try:
        with tempfile.TemporaryFile() as f:
            with urllib.request.urlopen(urllib.request.Request(f'https://github.com/{m[1]}/archive/{m[2]}.tar.gz', headers={'User-Agent': 'setup.py'}), timeout=60) as a:
                while b := a.read(1 << 16): f.write(b)
            f.seek(0)
            with tarfile.open(fileobj=f, mode='r:gz') as t:
                for e in t:
                    parts = e.name.split('/')[1:]          # the first is GitHub's folder around everything
                    if not e.isreg() or not parts or not all(parts) or '..' in parts: continue
                    to = pathlib.Path(folder, *parts); to.parent.mkdir(parents=True, exist_ok=True); to.write_bytes(t.extractfile(e).read())
    except Exception: return None
    return pathlib.Path(folder).resolve().as_uri()

def right(p, r): return p.is_file() and p.stat().st_size == int(r['bytes']) and hashlib.sha256(p.read_bytes()).hexdigest() == r['sha256']

def elsewhere(L):
    """the files that need not come, because a whole product was brought in another way and lies in a folder of its own (docs/libraries.md)"""
    import sys; sys.path.append(str(R / 'tools/link')); import libs
    out = set(); Rt = libs.roots()
    for prod, place in ((libs.VS, 'toolchain/downloads/msvc700/'), (libs.DX, 'toolchain/downloads/dx81sdk/sdk/DXF/DXSDK/')):
        rows = [r for r in L if r['goes to'].startswith(place)]
        if prod in Rt and Rt[prod] != R / place.rstrip('/') and all(right(Rt[prod] / r['goes to'][len(place):], r) for r in rows): out |= {r['path'] for r in rows}
    return out

def fetch(which=('list',), address=None):
    """which: the lists that are wanted -> [(state, what)], the last one the result; True or False: all of it is here"""
    with tempfile.TemporaryDirectory() as folder: return fetch_with(folder, which, address)

def fetch_with(folder, which, address):
    try:
        base, digests = settings(which, address); L = no = None; bases = [base]          # where the files are asked for, in this order
        try: L = the_lists(base, digests)
        except Stop as e: no = e
        if no or len({r['path'] for r in L if not right(R / r['goes to'], r)} - elsewhere(L)) > 20:
            whole = archive(base, folder)
            if whole:
                try: L = the_lists(whole, digests); bases = [whole] if no else [whole, base]
                except Stop:
                    if no: raise no          # the first answer tells more
                    print('         the archive came without the right lists; loading the files one by one', flush=True)
            elif no: raise no
            elif base.startswith('https://raw.githubusercontent.com/'): print('         the archive did not come; loading the files one by one', flush=True)
    except Stop as e: return [('WRONG', f'{e}. {ELSE}')], False
    there = elsewhere(L); say = []; yours = []; new = old = size = 0; lost = False
    for r in L:
        to = R / r['goes to']
        if r['path'] in there or right(to, r): old += 1; continue
        if to.exists() and r['goes to'].startswith('libs/'): yours.append(r['goes to']); continue
        if to.exists(): say.append(('WRONG', f'{r["goes to"]}: another file lies there already, and it was left as it is. If you do not need it, delete it and run this again')); continue
        part = to.with_name(to.name + '.part')
        try:
            to.parent.mkdir(parents=True, exist_ok=True)
            for b in bases:
                try:
                    with open(part, 'wb') as o: load(b, r['path'], int(r['bytes']), r['sha256'], o)
                    break
                except Bad:
                    if b == bases[-1]: raise
            os.replace(part, to); new += 1; size += int(r['bytes'])
        except Bad as e: say.append(('WRONG', f'{r["path"]}: {e}')); lost = True
        except Stop as e: say.append(('WRONG', f'{e}. {ELSE}')); return say, False
        finally: part.unlink(missing_ok=True)
    kept = [('kept', f'{len(yours)} files of libs/ are other ones than in the second repository (changed here, or of another day) and were left as they are: {", ".join(yours[:3])}{" ..." * (len(yours) > 3)}. For its own: move libs/ away and run this again')] * bool(yours)
    if say: return kept + say + [('MISSING', f'{len(say)} of {len(L)} files, named above; the others are here.' + f' {ELSE}' * lost)], False
    return kept + [('ok', f'the second repository: {"both" if len(L) == 2 else f"all {len(L)}"} files are here ({new} loaded now, {size:,} bytes; {old + len(yours)} here already)')], True
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
