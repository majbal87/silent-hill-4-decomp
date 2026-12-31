"""Makes the changed copy of the source for the two 64-bit trials (port/pc-on-mac, port/xbox-on-mac). The project's own source is only read.
Each change looks for a text by its form, not by its line. If a text is gone, or stands there more or less often than when this was written, the script stops and names file, change and text: then the source
has moved on, and somebody has to look at the place and correct the change here.
This file has the changes that both versions need, because most of the game's code is the same in both; each trial's own changes.py has the rest. What they are for, kind by kind, with counts: docs/porting.md,
section 1."""
import re, sys, shutil, pathlib, collections

class Gone(SystemExit): pass          # a text is not there; the message is for the person

class Copy:
    def __init__(self, tree, out):
        """a fresh copy of the folders src and include of `tree` at `out`"""
        self.out = pathlib.Path(out); self.count = collections.Counter(); self.files = collections.defaultdict(set); shutil.rmtree(self.out, ignore_errors=True)
        for d in ('src', 'include'): shutil.copytree(pathlib.Path(tree) / d, self.out / d)
    def read(self, f): return (self.out / f).read_text(encoding='latin-1')
    def write(self, f, t, kind, n): (self.out / f).write_text(t, encoding='latin-1'); self.count[kind] += n; self.files[kind].add(f)
    def all(self, *suffixes): return sorted(str(p.relative_to(self.out)) for p in self.out.rglob('*') if p.suffix in suffixes)
    def change(self, f, old, new, kind, n=1):
        """in file f, n times: the text of the form `old` becomes `new`. n = None: once or more"""
        if not (self.out / f).is_file(): raise Gone(f'STOPPED: {f} is not in the source any more. The change "{kind}" in {caller()} looks for it')
        t, k = re.subn(old, new, self.read(f), flags=re.M | re.S)
        if k == 0 or n is not None and k != n:
            raise Gone(f'STOPPED: the source has changed. In {f} the change "{kind}" looks for the text below, {"" if n is None else f"{n} times, "}and found it {k} times. Look at the place and correct {caller()}.\n   {old}')
        self.write(f, t, kind, k)
    def report(self):
        for k, n in self.count.items(): print(f'  {n:5} places in {len(self.files[k]):3} files: {k}')
def caller():
    """port/.../changes.py, line n: where the change that failed is written"""
    f = sys._getframe(2)
    while f and f.f_code.co_name in ('change', 'pointer'): f = f.f_back
    p = pathlib.Path(f.f_code.co_filename); return f'port/{p.parent.name}/{p.name}, line {f.f_lineno}'

# ---------------------------------------------------------------- the compiler
def x87(c, single):
    """the inline assembly that both versions have in sh4.h. single: the processor calculates with 24 bits, as Direct3D 8 sets it on the PC; the Xbox calculates with 53"""
    K = 'assembly written as C'
    c.change('include/sh4.h', r'(float sgSqrt\(float f\)) \{ float r; __asm .*?return r; \}', r'\1 { return __builtin_sqrtf(f); }', K)
    c.change('include/sh4.h', r'(int ftoi\(float f\)) \{ int r; __asm .*?return r; \}', r'\1 { return (int)__builtin_lrintf(f - ftoi_ofs); }' if single else r'\1 { return (int)__builtin_lrint((double)f - (double)ftoi_ofs); }', K)
    c.change('include/sh4.h', r'(float floatExp\(float f\)\n\{).*?\n\}', r'\1\n    return (float)__builtin_exp((double)f);\n}', K)          # nothing calls it
    for name, args, text in (('SinF', 'float r', '__builtin_sin((double)r)'), ('CosF', 'float r', '__builtin_cos((double)r)'), ('Atan2F', 'float y, float x', '__builtin_atan2((double)y, (double)x)'), ('TanF', 'float r', '__builtin_tan((double)r)')):
        c.change('include/sg_math.h', r'(float sgMath' + name + r'\(' + args + r'\)) \{ float \w+(?:, one)?; __asm [^\n]*?return \w+; \}', r'\1 { return (float)' + text + '; }', K)
def static_inline(c):
    """An inline function of a header becomes one of its own in each file. Microsoft's linker keeps one of the many copies, others call them "defined twice"."""
    K = 'inline functions made static'
    for f in c.all('.c', '.cpp', '.h'):
        t, n = re.subn(r'^(?:extern )?(__inline|__forceinline)\b(?![^\n]*::)', r'static \1', c.read(f), flags=re.M)
        if n: c.write(f, t, K, n)

# ---------------------------------------------------------------- addresses in tables of numbers
def message_programs(c):
    """every array that holds MCD_ or MSG_ words, and its declarations"""
    names = set(); F = c.all('.c', '.cpp', '.h'); K = 'message programs: words 8 bytes wide'
    for f in F:
        for m in re.finditer(r'^(?:static )?unsigned int (\w+)\[\d*\] *= *(MSG_|\{)((?:/\*.*?\*/|[^;])*);', c.read(f), re.M | re.S):
            if m[2] == 'MSG_' or re.search(r'\bMCD_|\bMSG_', m[3]): names.add(m[1])
    if len(names) < 700: raise Gone(f'STOPPED: the source has changed. Only {len(names)} message programs were found, and there were 761 (docs/porting.md): are they written in another form now? See message_programs in port/shared/port64.py')
    for f in F:
        n = 0
        def wide(m):
            nonlocal n
            if not set(re.findall(r'\w+(?=\[)', m[0].split('=')[0])) & names: return m[0]
            n += 1; return m[0].replace('unsigned int', 'mcd_t', 1)
        t = re.sub(r'^(?:static |extern )?unsigned int \w+\[\d*\](?:/\*.*?\*/|[^;])*;', wide, c.read(f), flags=re.M | re.S)
        if n: c.write(f, t, K, n)
        t, k = re.subn(r'\(unsigned int\)(?=MessageCtrlDtDisp\w+|\w+_func\w*|msg_callse_window|ev_forest0_fr23_180_MoveExecute|f_13_phone202_on|MsgSpiral0_st07_OpenKey_se)', '(mcd_t)', t)
        if k: c.write(f, t, 'message programs: addresses in them', k)
    # Whatever is missed here would be read wrongly without a word from the compiler, so: is there any row of such words left whose type is another?
    for f in F:
        for m in re.finditer(r'([\w \t]+?)\s+(\w+)\s*\[[^\]]*\]\s*=\s*([^;]*);', re.sub(r'/\*.*?\*/|//[^\n]*', ' ', c.read(f), flags=re.S)):
            if re.search(r'\bMCD_|\bMSG_', m[3]) and not re.search(r'\b(?:mcd_t|McdData|sfWork)\b', m[1]) and m[2] != 'unused_dt':          # that one nobody uses (misc_option.c)
                raise Gone(f'STOPPED: {f} has a message program that message_programs in port/shared/port64.py did not recognise, because it is written in another form: {m[1].strip()} {m[2]}[]. Its words must be mcd_t')
def event_tables(c):
    """(int)address in the table of an event or of a door: the pointer of the union that is meant (sfWork)"""
    K = 'tables of events and doors: addresses'; n = 0
    for f in c.all('.c', '.h'):
        t, k = re.subn(r'\(int\)(\(msg\)|(?:Msg|msg|radio_|damage_|break_|cant_|phenom_)\w+|\w+_msg)(?=\s*[,}])', r'{ .pt = (void *)\1 }', c.read(f))
        if k: c.write(f, t, K, k); n += k
    if n < 380: raise Gone(f'STOPPED: the source has changed. Only {n} addresses in tables of events were found, and there were 406. See event_tables in port/shared/port64.py')
    c.change('include/game_event.h', r'\(\(\(unsigned int\)\(p\) & 0x4fffffff\) == 0\)', '((p) == 0)', 'is it a pointer? asked of the whole address')

# ---------------------------------------------------------------- the lists of the scenes
def scene_lists(c):
    """Each entry was a variable of its own, and game_objset.c reads them as one row. Here a list is one array of sfWork (8 bytes, as wide as a pointer), and the reader goes over such words."""
    H = 'include/scene_obj_data.h'; K = 'lists of the scenes: arrays'
    c.change(H, r'#define OBJSET_ENTRY\(.*?(?=#define SCENE\(n\))', """#define OBJSET_HEAD(kind, words) { .ui = OBJSET_##kind | (words) << 16 },
#define OBJSET_AS_ObjsetInt(v) { .ui = (v) }
#define OBJSET_AS_ObjsetFloat(v) { .f = (v) }
#define OBJSET_AS_ObjsetFunc(v) { .pt = (void *)(v) }
#define OBJSET_AS_ObjsetPtr(v) { .pt = (void *)(v) }
#define OBJSET_ENTRY(type, kind, words, v) OBJSET_HEAD(kind, words) OBJSET_AS_##type(v),
#define OBJSET_ENTRY2(type, kind, words, a, b) OBJSET_HEAD(kind, words) { .f = a }, { .f = b },
#define OBJSET_ENTRY3(type, kind, words, a, b, c) OBJSET_HEAD(kind, words) { .f = a }, { .f = b }, { .f = c },
#define OBJSET_ENTRY4(type, kind, words, a, b, c, d) OBJSET_HEAD(kind, words) { .f = a }, { .f = b }, { .f = c }, { .f = d },
#define LIST(name, n) sfWork name[] = { OBJSET_HEAD(SCENE, 1) { .ui = (n) },
#define LIST_FIRST(name, n) LIST(name, n)
#define LIST_END { .ui = OBJSET_END } };
""", K)
    G = 'src/sh4/game/objs/game_objset.c'; K = 'lists of the scenes: their reader'
    c.change(G, r'= \(void \(\*\)\(sfObj \*\)\)\*d;', '= (void (*)(sfObj *))d->pt;', K, 4)
    c.change(G, r'(HIT_CHECK|_EVENT|CAM_CHECK)\]\.si = \*d;', r'\1].pt = d->pt;', K, 3)
    c.change(G, r'memcpy\(&tmp_data.func, \(void \*\)\*d, 16\)', 'memcpy(&tmp_data.func, d->pt, 4 * sizeof(void *))', K)
    c.change(G, r'(?<!int )\*d\b', 'd->ui', K, None)
    c.change(G, r'^extern unsigned int scene_obj_data_start', 'extern sfWork scene_obj_data_start', K)
    c.change(G, r'^unsigned int \*obj_datas', 'sfWork *obj_datas', K, 2)
    c.change(G, r'unsigned int \*scene_addr_tbl', 'sfWork *scene_addr_tbl', K)
    c.change(G, r'^    unsigned int \*d;', '    sfWork *d;', K, None)
    c.change(G, r'set_sdata\(int type, unsigned int \*d\)', 'set_sdata(int type, sfWork *d)', K)
    c.change(G, r'memcpy\(&tmp_data.x, d, 12\)', 'tmp_data.x = d[0].f; tmp_data.y = d[1].f; tmp_data.z = d[2].f', K)
    c.change(G, r'memcpy\(&tmp_data.id1, d, 16\)', 'tmp_data.id1 = d[0].si; tmp_data.id2 = d[1].si; tmp_data.id3 = d[2].si; tmp_data.id4 = d[3].si', K)
    c.change(G, r'(memcpy\(&tmp_data.dmy\[\w+\], d, )(\d+)\)', lambda m: f'{m[1]}{int(m[2]) // 4} * sizeof(sfWork))', K, None)
    c.change(G, r'scene_addr_tbl\[d\[1\]\]', 'scene_addr_tbl[d[1].ui]', K)
    # an object's own memory: from x to id4 the words stay 4 bytes wide, dmy[] grows. GameObjEnemyData and the others give dmy[] other names, so there each of its words has to begin at a multiple of 8
    c.change(G, r'memcpy\(&idata\[1\], &data->x, 31 \* sizeof\(sfWork\)\);', 'memcpy((char *)idata + 4, &data->x, 8 * 4); memcpy((char *)idata + 40, data->dmy, 23 * sizeof(sfWork));', K)
    c.change('include/game_objs.h', r'^    int (eventdata|flagcheck|flagoffcheck);', r'    __declspec(align(8)) int \1;', K, 5)
    c.change('include/game_objs.h', r'^    float vx, vy, vz;', '    __declspec(align(8)) float vx; __declspec(align(8)) float vy; __declspec(align(8)) float vz;', K)
    c.change('src/sh4/game/gamemain/game_get_item.c', r'memcpy\(&objdata.dmy\[OBJ_DMY_HIT_SIZE\], &enforce_hitdt->u, sizeof\(enforce_hitdt->u\)\);',
             '{ int k; for (k = 0; k < 3; k++) objdata.dmy[OBJ_DMY_HIT_SIZE + k].f = ((float *)&enforce_hitdt->u)[k]; }', K)

# ---------------------------------------------------------------- addresses that go through a 32-bit word
def pointer(c, f, cast, word, n=1, kind='a 32-bit word made an address'):
    """(cast)word becomes (cast)PTR32(word)"""
    c.change(f, f'({cast})({word})', lambda m: f'{m[1]}PTR32{m[2]}' if m[2][0] == '(' else f'{m[1]}PTR32({m[2]})', kind, n)
def words(c):
    A = 'src/sh4/sys/apps/'; E = 'src/sh4/game/enemy/'
    # an address that is only rounded up: with all of its bits
    for f, what, to, n in (('src/sglib/animation/sg_animework.c', 'addr', '15', 2), (E + 'en_packet.c', r'[\w.]+', '63', 2), (E + 'texture/en_tex_earthworm.c', 'earthworm_tex_work', '0x3f', 1), (A + 'sf_memorystack.c', 'work->buffer_top', '127', 1),
                           (A + 'sf_message.c', r'\(p\)', '1', 1), (A + 'sf_obj.c', 'obj->work', '15', 1), (A + 'sf_ot.c', 'addr', '15', 1), ('src/sglib/renderer/EMrender/sg_emrender_ot.c', r'\(single_buffer_top \+ size', r'15', 1)):
        c.change(f, r'\((?:u32|int|unsigned int)\)(' + what + r')( \+ ' + to + r'\) & )~' + to + r'\)', r'(size_t)\1\2~(size_t)' + to + ')', 'an address rounded up', n)
    c.change('src/sh4/sys/sound/sd/sd_heap.c', r'\(char \*\)\(\(\(u32\)addr \+ vsdHeapSystem.align - 1\)', '(char *)(((size_t)addr + vsdHeapSystem.align - 1)', 'an address rounded up')
    # an address that was kept in a word
    pointer(c, 'src/sglib/sort/OT/sg_sot.c', r'\(sgSotTag \*\)', r'tmpadr|\(tmpadr & 0xfffffff\)', 2)
    pointer(c, 'src/sglib/texture/EHtexture/sg_texarc.c', r'\(_ClutData \*\)', 'cbp')
    pointer(c, E + 'en_common.c', r'\((?:char|void) \*\)', r'\(\*pnext & ~WL_USED\)|pnext|\(WL_NEXT\(pwl, s\) & ~WL_USED\)', 5)
    pointer(c, 'src/sh4/sys/sound/sd/sd_load.c', r'\(char \*\)', r'vsdLoadBinData\[vsdLoadDma.type\].ofs')
    # the first address of an enemy's list of pieces is a real pointer; the others are words
    c.change('src/sh4/game/enemy/en_common.c', r'^    \*pnext \|= \(u32\)pwl;', '    if (pnext == (u32 *)&psl->work_top) psl->work_top = pwl;\n    else *pnext |= (u32)pwl;', 'a 32-bit word made an address', 2)

# ---------------------------------------------------------------- places where a pointer was counted as 4 bytes
def sizes(c):
    A = 'src/sh4/sys/apps/'; K = 'room for pointers of 8 bytes'
    c.change(A + 'sf_obj.c', r'\(size \+ 3\) / 4;', '(size + (int)sizeof(sfWork) - 1) / (int)sizeof(sfWork);', K, 2)
    c.change('src/sglib/sort/OT/sg_sot.c', r'sgQzero\(ot_work->ot_top, \(ot_work->ot_size \+ 3\) \* 4\)', 'sgQzero(ot_work->ot_top, (ot_work->ot_size + 3) * sizeof(*ot_work->ot_top))', K)
    c.change(A + 'sf_ot.c', r'static char envbuff\[512\];', 'static __declspec(align(16)) char envbuff[1024];', K)
    c.change('src/sh4/game/player/battle/player_battle_holy.c', r'sfObjWorkAllocate\(obj, 0x100\)', 'sfObjWorkAllocate(obj, sizeof(HolyCandleWork))', K, 2)
    # A block of the second kind of list ends with a word of bits and the address of the next block, 8 bytes in all, which may lie in the last node's filling. Here they need 16 and always stand behind it.
    f = A + 'sf_allocatelist.c'; t = c.read(f); at = t.find('32 nodes to a block')
    if at < 0: raise Gone(f'STOPPED: the source has changed. {f} has no part "32 nodes to a block" any more. See sizes in port/shared/port64.py')
    first, t, n = t[:at], t[at:], 0
    for old, new in ((r'if \(n == 0 \|\| n > 8\) pal->lsize \+= 16;', 'pal->lsize += 16;'), (r'(tpwl|pwl) \+ s - 8\)', r'\1 + s - 16)'), (r'(tpwl|pwl) \+ s - 4\)', r'\1 + s - 8)'), (r's -= 8;', 's -= 16;'), (r'pal->lsize - 4;', 'pal->lsize - 8;'),
                     (r's2 = s - 4;', 's2 = s - 8;')):
        t, k = re.subn(old, new, t); n += k
        if not k: raise Gone(f'STOPPED: the source has changed. In {f}, behind "32 nodes to a block", this text is gone:\n   {old}\nSee sizes in port/shared/port64.py')
    c.write(f, first + t, K, n)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
