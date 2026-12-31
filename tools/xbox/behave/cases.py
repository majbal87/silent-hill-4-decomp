"""The inputs of the behaviour tests, one function after the other (behave.py runs them). A test lays out what its function reads, from the source's own
structures (Off asks the compiler for the places of the fields) and from the program's tables, and gives everything the function writes a junk value first.
Cases go from plain to random; the number of the case (c.i) and the seed decide everything, so a case can be run again."""
from behave import *

# ================================================================ pc/gs_state.c
@test('gsSetAlpha', 'pc/gs_state.c', n=1100)
def _(c):
    """every value of the lowest byte (the blend) four times, with the byte FIX 80, 0, ff and random; from case 512 on junk in the bytes that do not count"""
    c.d3d(); abcd = c.i % 256; fix = (0x80, 0, 0xff)[c.i // 256] if c.i < 768 else c.r.randrange(256)
    c.args = [(c.r.getrandbits(64) & ~0xff000000ff if c.i >= 512 else 0) | fix << 32 | abcd]

# ================================================================ pc/sound/sound_pack.cpp
SP = Off('pc/sound/sound_pack.cpp', used='offsetof(SoundVoice, used)', voices='offsetof(SoundPack, voices)', voice='sizeof(SoundVoice)', buffer='offsetof(SoundVoice, buffer)', pos='offsetof(SoundVoice, pos)', time='offsetof(SoundVoice, time)',
         set_bins='offsetof(SoundVoice, set_bins)', output='offsetof(SoundPack, output)', tick='offsetof(SoundPack, seconds_per_tick)', size='sizeof(SoundPack)', n='PACK_VOICES + PACK_SEQ_VOICES')
def sound_pack(c, a, output):
    m = c.m
    for v in range(SP.n): m.w32(a + SP.voices + v * SP.voice + SP.buffer, 0x5b000000 + v * 0x100); m.w8(a + SP.voices + v * SP.voice + SP.set_bins, c.r.randrange(2)); m.w8(a + SP.voices + v * SP.voice + SP.used, c.pick(1, 1, 1, 0))
    m.w32(a + SP.output, output); m.wf(a + SP.tick, c.pick(1 / 733333333.0, 1 / 733333333.0, 1e-6, 0.001))
@test('SoundPack::setVolume', 'pc/sound/sound_pack.cpp', n=3000)
def _(c):
    """all outputs and speaker counts; volumes 0 to -10000 and beyond, every pan"""
    a = c.new(SP.size); sound_pack(c, a, c.i % 3 if c.i < 2400 else c.r.randrange(-1, 5)); c.regs = {'ecx': a}
    vol = c.pick(0, -10000, -1, 100) if c.i % 7 == 0 else -c.r.randrange(10001); pan = 63 if c.i % 5 == 0 else c.i % 128 if c.i < 2800 else c.r.randrange(-200, 300)
    c.args = [c.r.randrange(SP.n), vol, pan, 4 if c.r.random() < 0.3 else c.r.randrange(7)]
def clock(*names):
    """an answer for QueryPerformanceCounter: a time that goes on with each call"""
    def f(m, raw, regs): t = m.clock = m.clock + m.clock_step; m.w(u32(raw), struct.pack('<q', t)); return 1
    return f
@test('SoundPack::setPosition', 'pc/sound/sound_pack.cpp', n=2000)
def _(c):
    """places within 100 meters, small and large steps since the last call, times from one tick to an hour, and time standing still (a division by 0)"""
    a = c.new(SP.size); sound_pack(c, a, c.r.randrange(3)); c.regs = {'ecx': a}; m = c.m; v = c.r.randrange(SP.n); q = a + SP.voices + v * SP.voice
    now = c.r.getrandbits(c.pick(20, 40, 50)); d = c.pick(1, 12222222, 12222222, 24444444, 733333333 * 3600, c.r.getrandbits(30)); m.clock, m.clock_step = now, d if c.i % 50 else 0
    m.w(q + SP.time, struct.pack('<q', now)); old = [c.r.uniform(-100, 100) for _ in range(3)]; m.wf(q + SP.pos, *old); s = c.pick(0.001, 0.1, 10, 200)
    new = [o + c.r.uniform(-s, s) if c.r.random() < 0.9 else o for o in old]; c.args = [v, struct.pack('<3f', *new)]; c.answers = {'QueryPerformanceCounter': clock()}

# ================================================================ sglib/renderer/EMrender/sg_emrender_vu1.c
def header_words(m, raw, regs):
    """XGSetIndexBufferHeader and XGSetVertexBufferHeader fill in the three words of the head: here with numbers that show it"""
    b = u32(raw, 16); m.w32(b, 0x00010001, 0x11223344, 0x55667788); return 0
@test('pcFileRoomPartGetBuffers', 'sglib/renderer/EMrender/sg_emrender_vu1.c', n=600, kinds='ppppp')
def _(c):
    """the part (in esi) with each of its three pointers empty, set to its own head, or set to something else; with and without the second buffer. Offsets of any size"""
    m = c.m; p = c.new(0x80); k = c.i % 27; heads = (0x1c, 0), (0x44, 0x28), (0x64, 0x48)
    for j, (at, head) in enumerate(heads): m.w32(p + at, (0, p + head, HEAP + 0x1000)[k // 3 ** j % 3])
    c.new(0x2000); m.w32(HEAP + 0x1000, 1, 2, 3)
    for at in (0x74, 0x78, 0x7c): m.w32(p + at, c.pick(c.r.getrandbits(32), c.r.randrange(0x20000)))
    if c.i % 2: m.w32(p + 0x7c, 0)
    out = c.new(20); c.regs = {'esi': p}; c.args = [out + 4 * j for j in range(5)]; c.answers = {'XGSetIndexBufferHeader': header_words, 'XGSetVertexBufferHeader': header_words}

# ================================================================ sglib/renderer/TErender/model3_vu1.c
T3 = 'sglib/renderer/TErender/model3_vu1.c'
def part_of(where):
    """the compiler hands the part over in another place for each of the four: a register, or the stack"""
    def make(name):
        s = Stop(name, '', 'v'); s.read = lambda m, raw, regs: [regs[where] if where != 'stack' else m.r32(regs['esp'] + 4)]; return s
    return make
@test('DrawPart', T3, n=300, kinds='', stops={'DrawPartNoLight': part_of('ebx'), 'DrawPartLit': part_of('stack'), 'DrawPartPhong': part_of('esi'), 'DrawPartBlinn': part_of('esi')},
      note='the four functions it calls are answered by the test')
def _(c):
    """every kind of part (a byte: 0 to 255), with and without the curse's texture"""
    c.d3d(); p = c.new(0x100); c.m.w8(p + 0x40, c.i % 256 if c.i >= 16 else c.i % 8); c.m.w32(0xb88674, c.pick(0, 1, 5)); c.regs = {'eax': p}

# ================================================================ sh4/game/event/playable_subtitle.c
PS = Off('sh4/game/event/playable_subtitle.c', dt='offsetof(_PlayableSubtitleHandler, msg_dt)', stat='offsetof(_PlayableSubtitleHandler, msg_stat)', size='sizeof(_PlayableSubtitleHandler)', d='sizeof(_SubtitleMessageData)',
         pack='offsetof(_SubtitleMessageData, pack_id)', time='offsetof(_SubtitleMessageData, time)')
@test('PlayableSubtitleMessageForceSetByTime', 'sh4/game/event/playable_subtitle.c', n=2000)
def _(c):
    """lists of 0 to 12 texts with times in seconds; the asked time before, on and behind each border, and random; no list; a list that is over; frames 30, 60 and others"""
    m = c.m; h = A('active_handler', 'sh4/game/event/playable_subtitle.c'); c.junk(h, PS.size); n = min(c.i // 20, 12) if c.i < 400 else c.r.randrange(13); L = c.new(PS.d * (n + 1)); m.w32(h + PS.stat, c.pick(0, 1, 2, 2, 1, 3) if c.i % 9 == 0 else 1)
    t = [c.pick(0.0, 0.5, 1.0, 2.5, 3.0, c.r.uniform(0, 10)) for _ in range(n)]
    for j, v in enumerate(t + [0.0]): m.w32(L + j * PS.d + PS.pack, -2 if j == n else c.pick(-1, 0, 1, c.r.randrange(500))); m.wf(L + j * PS.d + PS.time, v)
    m.w32(h + PS.dt, 0 if c.i % 37 == 5 else L); k = c.r.randrange(n + 1); c.args = [c.near(sum(t[:k])) if c.i % 2 else c.r.uniform(-1, sum(t) + 2)]

# ================================================================ sh4/game/event/water0/ev_water0_etc.c
OBJ = Off('sh4/game/event/water0/ev_water0_etc.c', work='offsetof(sfObj, work_pt0)', scene_work='offsetof(sfObj, scene_work)', step='offsetof(sfObj, step)', kind='offsetof(sfObj, kind)', size='sizeof(sfObj)', wscene='offsetof(PeepWork, scene)', wsize='sizeof(PeepWork)',
          flag='EVENT_ANDREW_ESCAPED')
@test('ev_water0_peep_draw', 'sh4/game/event/water0/ev_water0_etc.c', n=400, stops={'ev_water0_andrew_draw': ''})
def _(c):
    """with and without a work place; each cell; Andrew there or not (the event flag, in all its neighbours' company)"""
    o = c.new(OBJ.size); w = c.new(OBJ.wsize); c.m.w32(o + OBJ.work, 0 if c.i % 5 == 0 else w); c.m.w32(w + OBJ.wscene, c.pick(2, 2, c.r.randrange(24))); event_flags(c); c.args = [o]
def event_flags(c, p=0.5):
    """the game's event flags at random"""
    c.junk(A('event_flag'), GW.flags)
GW = Off('sh4/game/gamemain/game_demo.c', flags='sizeof(event_flag)', player='offsetof(_GAME_WORK, player)', stage='offsetof(_GAME_WORK, stage)', scene='offsetof(_GAME_WORK, scene)', gameover='offsetof(_GAME_WORK, gameover)', control='offsetof(_GAME_WORK, control)', size='sizeof(_GAME_WORK)')

# ================================================================ sh4/game/objs/game_obj.c
@test('GameObjGetPos', 'sh4/game/objs/game_obj.c', n=400)
def _(c):
    """no object, an object without a work place, one that does not exist, one that does; any numbers for the place, also ones that are no floats"""
    m = c.m; o = c.new(OBJ.size); s = c.new(0x100); m.w32(o + OBJ.scene_work, 0 if c.i % 7 == 1 else s); m.w8(s + 0xc, c.r.randrange(256)); c.args = [0 if c.i % 7 == 0 else o, c.new(16)]

# ================================================================ sh4/sys/apps/sf_allocatelist.c
@test('sfAllocateList2Allocate', 'sh4/sys/apps/sf_allocatelist.c', n=1200, stops={'sfMemorySmallAlloc': None})
def _(c):
    """lists of 0 to 4 blocks, each full or with some of its 32 places in use; nodes of 4 to 64 bytes; memory left or none"""
    m = c.m; size = 4 * c.r.randrange(1, 17); ls = size * 32 + 8; p = c.new(16); n = c.i % 5; b = [c.new(ls) for _ in range(n)]; fresh = c.new(ls)
    for j, a in enumerate(b): m.w32(a + ls - 8, c.pick(-1, -1, 0, 1, (1 << c.r.randrange(32)) - 1, ~(1 << c.r.randrange(32)), c.r.getrandbits(32)), b[j + 1] if j + 1 < n else 0)
    m.w32(p, b[0] if n else 0, size, ls, c.r.randrange(200)); c.args = [p]; c.answers = {'sfMemorySmallAlloc': 0 if c.i % 11 == 10 else fresh}

# ================================================================ sh4/sys/sound/adx_file.c
AX = Off('sh4/sys/sound/adx_file.c', inc=['sys_sound_index.h'], one='sizeof(PackedFile)', index='offsetof(PackedFile, index)')
ROWS = (261, 253, 51, 47, 109, 45, 34, 25, 23, 56, 182, 55)
@test('PackedFileGetInfo', 'sh4/sys/sound/adx_file.c', n=1500)
def _(c):
    """all twelve packed files of the program's own table with numbers from 0 to 265 (behind a shorter table's end stands the next one), numbers above it, names that are not in the
    list, that are too long by a letter or too short; sectors of 512, 2048 and 4096 bytes"""
    m = c.m; k = c.i % 14; t = A('packed_file', 'sh4/sys/sound/adx_file.c'); folder = b'd:\\demo\\'
    name = m.r(t + (k % 12) * 0x44, 64).split(b'\0')[0]; name = folder + name if k < 12 else name if k == 12 else folder + name[:-1] + c.pick(b'', b'5', b'44')
    a = c.new(100); m.w(a, name + b'\0'); num = c.pick(0, 1, 264, 265, 266, 100000) if c.i % 10 == 0 else c.r.randrange(266)
    out = c.new(8); c.args = [num, a, out, out + 4]; c.answers = {'XGetDiskSectorSizeA': c.pick(2048, 2048, 512, 4096)}

# ================================================================ sh4/sys/sound/sd_track.c
@test('sdGetBgmPage', 'sh4/sys/sound/sd_track.c', n=400)
def _(c):
    """a demo that plays or not, half or whole, with music pages of its own or not; an enemy near or not; every other field of the player and of the sound system random"""
    m = c.m; pl = c.new(0x1000); m.w32(A('gamew') + GW.player, pl)
    for o in range(0, 0x1000, 4): m.w32(pl + o, c.r.randrange(3))
    c.junk(A('ssd'), 0x40); demo(c)
DM = Off('sh4/game/gamemain/game_demo.c', play='offsetof(DemoWork, demo_play_flag)', id='offsetof(DemoWork, demo_id)', page='offsetof(DemoWork, demo_set_page)', half='offsetof(DemoWork, half_demo)', size='sizeof(DemoWork)')
def demo(c, ids=(0, 1, 67)):
    """the demo player's state: what DemoPlayFlag, DemoHalfDemo, DemoGetPageFlag and GetDemoID read"""
    d = A('demowork', 'sh4/game/gamemain/game_demo.c'); m = c.m; m.w32(d + DM.play, c.r.randrange(4)); m.w32(d + DM.id, c.pick(*ids)); m.w16(d + DM.page, c.r.randrange(2)); m.w32(d + DM.half, c.r.randrange(2))

# ================================================================ sh4/sys/sound/sf_sound_data.c
@test('sfSoundDataLoadSetEndCheck', 'sh4/sys/sound/sf_sound_data.c', n=1200, stops={'sfFileWait': None, 'sfFileArcGetAddress': None, 'sfIsSoundOn': None, 'sdLoadEntry': None, 'sdLoadStart': None, 'sdLoadCheckStatus': None, 'sfMemoryStackAlloc': None, 'sfMemoryStackSaveFree': None})
def _(c):
    """each step (0, 1, 2 and others), the program's own list of banks and lists of 0 to 6 banks, files there or not, sound on or off, files still being read, the free memory in its four states"""
    f = 'sh4/sys/sound/sf_sound_data.c'; m = c.m; m.w32(A('se_load_step', f), c.pick(1, 1, 1, 0, 2, 2, 3, -1)); m.w32(A('se_load_no', f), 0); n = c.r.randrange(7)
    if c.i % 4:
        L = c.new(8 * (n + 1)); m.w32(L, *sum(([0xf0000000 | c.r.randrange(1, 9) << 16 | c.r.randrange(1, 700), c.r.randrange(6)] for _ in range(n)), []), 0, 0); m.w32(A('sd_se_data', f), L)
    none = c.i % 6 == 0; c.answers = {'sfFileWait': c.pick(1, 1, 1, 0), 'sfFileArcGetAddress': [0 if none else c.pick(0, HEAP + 0x100 * k, HEAP + 0x200) for k in range(8)], 'sfIsSoundOn': [c.r.randrange(2) for _ in range(9)],
                                      'sdLoadEntry': 0, 'sdLoadStart': 0, 'sdLoadCheckStatus': c.pick(0, 0, 1), 'sfMemoryStackAlloc': HEAP + 0x5000}
    e = A('data_addr_check', f); m.w32(e, c.pick(0, HEAP + 0x4000, HEAP + 0x5000), c.pick(0, HEAP + 0x5000, HEAP + 0x5000, HEAP + 0x6000))

# ================================================================ pc/sound/sound_engine.cpp
_f = lambda t, *n: {f'{t}_{k}': f'offsetof({s}, {k})' for t, s in [(t, {'e': 'SoundEngine', 'x': 'SoundEffect', 't': 'SoundTrack'}[t])] for k in n}
SE = Off('pc/sound/sound_engine.cpp', size='sizeof(SoundEngine)', x_size='sizeof(SoundEffect)', t_size='sizeof(SoundTrack)', streams_to='offsetof(SoundEngine, tracks)', parts='EFFECT_PARTS',
         **_f('e', 'output', 'direct_sound', 'streams', 'tracks', 'n_tracks', 'stage', 'track_time', 'channel_volume', 'ticks_per_second', 'seconds_per_tick', 'listener_time', 'listener_pos', 'pack', 'effects', 'n_effects', 'quiet_scene'),
         **_f('x', 'state', 'voice', 'delay', 'time', 'paused', 'loop', 'volume', 'fade', 'channel', 'number', 'ctl_id', 'sound', 'n_parts', 'base_volume', 'pan', 'rate', 'real_pan', 'is_3d', 'pos', 'distances', 'follows'),
         **_f('t', 'state', 'stream', 'age', 'adx_track', 'part', 'file_id', 'number', 'timed', 'runs', 'frames', 'seconds', 'counting', 'since', 'wait'))
DOORS = (40080, 40085, 40101, 50601); LIFTS = (42103, 51203, 50204, 50205, 50202, 50301, 50304)      # the effects setListener moves with the camera (sys_sound.h; the numbers as the program compares them)
def effects(c, e, n, numbers, busy=0.7):
    """n effects in the engine's list: a few parts each, with all states, volumes and channels"""
    m = c.m; m.w32(e + SE.e_n_effects, n)
    for k in range(n):
        a = e + SE.e_effects + k * SE.x_size; c.junk(a, SE.x_size); parts = c.r.randrange(1, SE.parts + 1) if c.r.random() < 0.95 else 0; m.w8(a + SE.x_state, *(c.pick(1, 1, 3, 4, 0, 2, 5) for _ in range(SE.parts))); W = lambda f, *v: m.w32(a + f, *v)
        W(SE.x_voice, *(c.r.randrange(SP.n) for _ in range(SE.parts))); W(SE.x_delay, *(c.r.randrange(4) for _ in range(SE.parts))); W(SE.x_time, c.r.randrange(4)); W(SE.x_paused, c.pick(0, 0, 0, 1)); W(SE.x_loop, c.pick(0, 1))
        W(SE.x_volume, c.pick(0, 5, 10, 11, 64, 127)); W(SE.x_fade, *(c.pick(0, 1, 2, 30, 56, 59, 60, 120) for _ in range(SE.parts))); W(SE.x_channel, c.r.randrange(4)); W(SE.x_number, c.pick(*numbers) if c.r.random() < busy else c.r.randrange(30000, 60000)); W(SE.x_ctl_id, c.r.randrange(24))
        W(SE.x_sound, *(c.r.randrange(200) for _ in range(SE.parts))); W(SE.x_n_parts, parts); W(SE.x_base_volume, c.r.randrange(128)); W(SE.x_pan, *(c.r.randrange(128) for _ in range(SE.parts))); W(SE.x_rate, *(c.pick(22050, 44100) for _ in range(SE.parts)))
        W(SE.x_real_pan, *(c.r.randrange(128) for _ in range(SE.parts))); m.w8(a + SE.x_is_3d, c.r.randrange(2)); c.floats(a + SE.x_pos, 3, -30, 30); m.wf(a + SE.x_distances, 1.0, 20.0, 1.0, 1.0); W(SE.x_follows, c.r.randrange(5))
def engine(c, output):
    m = c.m; e = A('sound_engine'); m.w32(e + SE.e_output, output); m.w32(e + SE.e_direct_sound, 0x5a000000); m.w32(e + SE.e_channel_volume, *(c.pick(0, 64, 127, c.r.randrange(128)) for _ in range(6))); c.regs = {'ecx': e}
    m.w(e + SE.e_ticks_per_second, struct.pack('<q', 733333333)); m.wf(e + SE.e_seconds_per_tick, 1 / 733333333.0); sound_pack(c, e + SE.e_pack, c.r.randrange(3)); m.wf(e + SE.e_pack + SP.tick, 1 / 733333333.0); return e
@test('SoundEngine::setListener', 'pc/sound/sound_engine.cpp', n=3000)
def _(c):
    """in room 302 (stage 1) with the camera within a millimeter of the origin on 0 to 3 axes, and elsewhere; with none, one or many of the doors, lifts and ladders in the list; directions of length 1,
    0, on the border of 0.001 and longer; times since the last call from 0 to a minute"""
    m = c.m; e = engine(c, 2); m.w32(e + SE.e_stage, c.pick(1, 1, 2, 5)); d = c.pick(0, 1, 12222222, 24444444, 733333333 * 60, c.r.getrandbits(32)); now = c.r.getrandbits(c.pick(20, 40, 50)); m.clock, m.clock_step = now, d
    m.w(e + SE.e_listener_time, struct.pack('<q', now)); c.floats(e + SE.e_listener_pos, 3, -40, 40); effects(c, e, c.pick(0, 1, 2, 5, 12), DOORS + LIFTS + (30000,), c.pick(0.1, 0.6)); small = lambda: c.pick(0.0, 0.0005, -0.0005, c.near(0.001), -c.near(0.001), 0.5)
    pos = [small() if c.i % 3 == 0 else c.r.uniform(-40, 40) for _ in range(3)]; front = [c.r.uniform(-1, 1) for _ in range(3)] if c.i % 4 else [small() for _ in range(3)]
    if c.i % 4 == 1 and any(front): q = sum(v * v for v in front) ** 0.5; front = [v / q for v in front]
    c.args = [struct.pack('<3f', *pos), struct.pack('<3f', *front), struct.pack('<3f', *(c.r.uniform(-1, 1) for _ in range(3)))]; c.answers = {'QueryPerformanceCounter': clock()}
def status(m, raw, regs):
    """an answer for GetStatus: the next of the case's list"""
    m.w32(u32(raw, 4), m.states.pop() if m.states else 0); return 0
_m = lambda kinds, ret='i': ('<i' + kinds, ret, True)      # a method: `this` in ecx, the callee clears the stack
@test('SoundEngine::exec', 'pc/sound/sound_engine.cpp', n=4000, stops={'pcSoundSetReverbStage': '', 'pcSoundSetListener': '', 'SoundStreams::process': _m('i'), 'SoundStreams::play': _m('i'), 'SoundStreams::readNext': _m('i'), 'SoundStreams::pause': _m('i'),
      'SoundStreams::resume': _m('i'), 'SoundStreams::close': _m('ib'), 'sdTrgInitCtl': None, 'SoundPack::start': _m('iiiiipib'), 'SoundPack::start3D': _m('iiiv12ipv16b')},
      note='reading and decoding of streams and the start of a voice are answered by the test')
def _(c):
    """0 to 4 tracks in every state, also `timed` ones, which the game never has: at 300 frames with the clock ahead, behind and on the border of seven frames; streams that play, end, or are gone; the
    forest's two pieces of number 33 in both orders; 0 to 8 effects with parts in all states; voices that play, loop, pause or are over; the quiet scene with and without the sluice"""
    m = c.m; e = engine(c, c.pick(1, 2, 0)); c.junk(e + SE.e_track_time, 8); m.w32(e + SE.e_stage, c.pick(3, 3, 1, 7)); n = c.r.randrange(5); m.w32(e + SE.e_n_tracks, n); now = c.r.getrandbits(c.pick(33, 40, 50)); m.clock, m.clock_step = now, c.r.randrange(2000)
    for k in range(n):
        a = e + SE.e_tracks + k * SE.t_size; c.junk(a, SE.t_size); m.w8(a + SE.t_state, c.pick(1, 1, 0, 2)); m.w8(a + SE.t_stream, k); m.w32(a + SE.t_adx_track, c.r.randrange(2)); m.w32(a + SE.t_number, c.pick(33, 10033, 33, 10033, 35, 10001))
        m.w8(a + SE.t_timed, c.i % 2); m.w8(a + SE.t_runs, c.pick(1, 1, 1, 0)); f = c.pick(299, 299, 299, 599, 0, 298, c.r.randrange(2000)); m.w32(a + SE.t_frames, f); m.w32(a + SE.t_wait, c.pick(0, 0, 0, 0, 1, 2, 17)); had = c.pick(0.0, 0.0, 1.5, c.r.uniform(0, 5)); m.wf(a + SE.t_seconds, had)
        s = c.pick((f + 1 + 7) / 30.0 - had, (f + 1 + 7) / 30.0 - had, (f + c.r.randrange(8, 40)) / 30.0 - had, c.r.uniform(0, 30)); m.w(a + SE.t_since, struct.pack('<q', now - int(max(s, 0) * 733333333) + c.r.randrange(-40, 41)))
    effects(c, e, c.pick(0, 0, 1, 2, 4, 8), (51606, 30000, 51711, 40080, 42103), 0.6); m.w32(e + SE.e_quiet_scene, c.r.randrange(2)); m.states = [c.pick(0, 0, 1, 2, 4, 5) for _ in range(60)]
    c.answers = {'QueryPerformanceCounter': clock(), 'IDirectSoundBuffer_GetStatus': status, 'SoundStreams::process': [c.pick(0, 0, 1, 1, -1) for _ in range(6)], 'SoundStreams::play': [c.pick(0, 0, 0, 1, -1) for _ in range(6)]}

# ================================================================ sh4/game/event/building0/ev_building0_etc.c
EL_F = 'sh4/game/event/building0/ev_building0_etc.c'
EL = Off(EL_F, size='sizeof(_ElvWork)', bone='offsetof(_ElvWork, bone)', p='offsetof(_ElvWork, p)', speed='offsetof(_ElvWork, move_speed)', time='offsetof(_ElvWork, move_time)', timer='offsetof(_ElvWork, elv_timer)', slot='offsetof(_ElvWork, se_slot)',
         rate='offsetof(_ElvWork, door_tarance_rate)', dspeed='offsetof(_ElvWork, door_tarance_speed)', now='offsetof(_ElvWork, now_floor)', next='offsetof(_ElvWork, next_floor)', bones='sizeof(sgBone) * 5', pos='offsetof(_PLAYER_WORK, pos)', player='sizeof(_PLAYER_WORK)')
SOUND = {'sfSeCallEx': None, 'sfSeStop': None}
@test('ev_building0_bd12_elv_exec', EL_F, n=6000, stops=dict(SOUND, EileenEventBD12StandSet=''))
def _(c):
    """both lifts, every step (0 to 7, and 8), every floor to every floor; timers on the borders 1.0, move_time + 1 and + 2; the door's rate from 0 to 2 with its borders 0.15 and 1.85 and speeds that
    change their sign; the player on this lift's side, on the other's, and outside"""
    m = c.m; o = c.new(OBJ.size); w = c.new(EL.size); other = c.new(OBJ.size); w2 = c.new(EL.size); no = c.i % 2; spf = 1 / 30
    for a in (w, w2): m.w(a + EL.bone, bytes(EL.bones)); m.wf(a + EL.p, 800.0 * (no == (a != w)), c.r.uniform(-3300, 50), 0.0, 1.0)
    m.w32(o + OBJ.kind, no); m.w32(o + OBJ.work, w); m.w32(other + OBJ.work, w2); m.w32(A('elvobj', EL_F), *((o, other) if no == 0 else (other, o))); step = c.i // 2 % 9; m.w32(o + OBJ.step, step); a, b = c.r.randrange(3), c.r.randrange(3); m.w8(w + EL.now, a, b)
    move = c.pick(2.0, 5.333333, 4.333333, c.r.uniform(0, 12)); m.wf(w + EL.time, move); m.wf(w + EL.timer, c.pick(c.near(1.0 - spf), c.near(move + 1 - spf), c.near(move + 2 - spf), c.r.uniform(0, 14), 0.0)); m.wf(w + EL.speed, c.pick(300.0, -300.0, 0.0, c.r.uniform(-300, 300)))
    m.wf(w + EL.rate, c.pick(c.near(0.15), c.near(1.85), 0.0, 2.0, 1.0, c.r.uniform(0, 2), c.r.uniform(0, 0.2), c.r.uniform(1.8, 2.0))); m.wf(w + EL.dspeed, c.pick(0.0, 0.00666667, c.r.uniform(-0.01, 0.01), c.r.uniform(0, 0.08), 0.0066)); m.w32(w + EL.slot, c.r.randrange(24))
    c.floats(A('playerw') + EL.pos, 4); m.wf(A('playerw') + EL.pos, c.pick(800.0, 0.0, 700.0, 100.0, c.r.uniform(-600, 1500)), c.r.uniform(-3300, 100), c.r.uniform(-450, 450), 1.0); event_flags(c); c.args = [o]; c.answers = {'sfSeCallEx': c.r.randrange(-1, 24)}

# ================================================================ sh4/game/event/forest0/ev_forest0_demo.c
JA_F = 'sh4/game/event/forest0/ev_forest0_demo.c'
JA = Off(JA_F, size='sizeof(JasperWork)', id='offsetof(JasperWork, demo_id)', speeching='offsetof(JasperWork, speeching)', start='offsetof(JasperWork, half_demo_start)', next='offsetof(JasperWork, next_speech)', pause='offsetof(JasperWork, pause_enable)')
_demo = 'PlayerMoveNeckSetTarget DemoSet DemoSetHalfDemo DemoCharacterAddHalfDemo ev_demo_set_hit sfCharacterConstruct sfFileArcGetAddress sfCharacterSetShadowModel sfCharacterSetTrans DemoSetPlayHighSpeed DemoMain DemoPlayFlag PlayerUIMotionStart PlayerUIMotionStop ' \
        'sfFilterAutoFadeSetTarget sfFilterAutoFadeSetCurrent sfFilterAutoFadeCheckEnd DemoEventJustTime DemoGetMessageAlpha DemoEventDuringTime DemoSetMessageAlpha DemoSetMessageAlphaAndVolume DemoDestroy EventInstSetFadeflag DemoSetLightEffectPow DemoModeEnter DemoModeExit ' \
        'sfObjSetThread GameGuiDispOff PlayerSetLocalPos PlayerSetAngleY miscItemmenuEraseItemByKind DemoAutoFade'.split()
def jasper(c, steps):
    m = c.m; o = c.new(OBJ.size); w = c.new(JA.size); m.w32(o + OBJ.work, w); m.w32(o + OBJ.step, c.r.randrange(steps + 1) if c.i % 3 else 1); event_flags(c)
    m.w32(w + JA.id, c.pick(310, 311, 312, 313, 313, 313)); m.w32(w + JA.speeching, c.r.randrange(2)); m.w32(w + JA.start, c.r.randrange(2)); m.w32(w + JA.next, c.r.randrange(2)); m.w32(w + JA.pause, c.r.randrange(3)); m.w32(A('jasper_event_flag', JA_F), c.r.randrange(32) if c.i % 5 else c.r.getrandbits(32))
    m.w32(A('cant_hear_speech', JA_F), c.r.randrange(2)); c.args = [o]; yes = lambda p: int(c.r.random() < p)
    c.answers = {'sfFileArcGetAddress': [HEAP + 0x100000 + k * 64 for k in range(9)], 'DemoMain': yes(0.6), 'DemoPlayFlag': yes(0.6), 'sfFilterAutoFadeCheckEnd': yes(0.6), 'DemoEventJustTime': yes(0.7), 'DemoGetMessageAlpha': c.pick(0, 47, 48, 49, 128), 'DemoEventDuringTime': yes(0.6)}
@test('ev_forest0_fr09_024_exec', JA_F, n=4000, stops=dict.fromkeys(_demo), note='all game functions it calls are answered by the test, so its own logic is what is compared: which calls, in which order, with what')
def _(c):
    """steps 0 to 2; every flag of Jasper's event, of his work place and of the event flags at random; the demo ends, plays, is at the frame where he is heard; the text's strength around 48"""
    jasper(c, 2)
@test('ev_forest0_fr09_025_exec', JA_F, n=6000, stops=dict.fromkeys(_demo), note='all game functions it calls are answered by the test')
def _(c):
    """steps 0 to 6; the same choices"""
    jasper(c, 6)

# ================================================================ sh4/game/room/room_outside_demomob.c
MO_F = 'sh4/game/room/room_outside_demomob.c'
MO = Off(MO_F, size='sizeof(RoomMobWork)', group='offsetof(RoomMobWork, group_id)', action='offsetof(RoomMobWork, action_no)', g='sizeof(RoomGroup)')
def random_state(c):
    """the game's random numbers: other 624 words in each case; the counter says that they are used up, so the next call mixes them"""
    c.junk(0xb156b8, 624 * 4); c.m.w32(0x2a2ef4, 1)
@test('RoomOutSideDemoMob', MO_F, n=4000, stops={'sfFileArcGetAddress': None, 'sfCharacterConstruct': None, 'sfCharacterAnime': None, 'sgAnimeSetPlayData': None, 'sgAnimeProcess': None, 'sgAnimeIsPlayEnd': None, 'sgAnimeSetCurrentTime': None, 'sfCharacterDraw': None})
def _(c):
    """both steps and one more; every tenant's group of the program's table and one it does not have, in every action of its own list; the first of a couple's choice at random; random numbers from the game's generator"""
    m = c.m; o = c.new(OBJ.size); w = c.new(MO.size); m.w32(o + OBJ.work, w); m.w32(o + OBJ.step, (0, 1, 1, 1, 2)[c.i % 5]); t = A('group_room_action', MO_F); k = c.i // 5 % 21; g = m.r32(t + k * MO.g); m.w32(w + MO.group, g)
    if k < 20: a = m.r32(t + k * MO.g + 8); b = m.r32(t + (k + 1) * MO.g + 8) if k < 19 else a + 12; n = (b - a) // 12; m.w8(w + MO.action, c.r.randrange(n if 0 < n < 40 else 1))
    m.w16(A('couple_anm', MO_F), c.r.randrange(5)); random_state(c); c.args = [o]; c.answers = {'sfFileArcGetAddress': [HEAP + 0x100000 + 64 * j for j in range(4)], 'sfCharacterAnime': HEAP + 0x200000, 'sgAnimeIsPlayEnd': c.pick(1, 1, 1, 0)}

# ================================================================ what several drawing functions share: the list of points (sf_2d.c) and the camera's matrices
S2 = Off('sh4/sys/raster/sf_2d.c', lists='PRIM_LISTS', points='PRIM_POINTS', info='sizeof(pcPrimList)', used='offsetof(pcPrimList, used)', num='offsetof(pcPrimList, num)', kind='offsetof(pcPrimList, kind)', v='sizeof(pcVertex)')
def points(m):
    """every point the list of points holds, by kind of shape; in front the switch pcPrimNoZWrite, which pcPrimDraw asks too"""
    a, b = A('vertex_info', 'sh4/sys/raster/sf_2d.c'), A('vertex_array', 'sh4/sys/raster/sf_2d.c'); out = [m.r(A('pcPrimNoZWrite'), 1)[0]]
    for k in range(S2.lists):
        n = m.r32(a + k * S2.info + S2.num)
        if n: out.append((m.r32(a + k * S2.info + S2.kind), n, m.r(b + k * S2.points * S2.v, min(n, S2.points) * S2.v).hex()))
    return out
def prim_draw(name):
    """pcPrimDraw is answered; what is logged is all its arguments and the points it would draw"""
    s = Stop(name, 'qqqbpffpfbb', 'i'); read = s.read; s.read = lambda m, raw, regs: read(m, raw, regs) + points(m); return s
def matrix(m, a, rows): m.wf(a, *sum(rows, []))
def screen_matrix(c, f=None):
    """a camera's matrix from the world to the PS2's screen: the middle at 2048, 2048, the depth 16 million at 0.1 m; points are drawn before it, turned a little"""
    f = f or c.r.uniform(600, 1800); e = [c.r.uniform(-0.05, 0.05) for _ in range(4)]; g = f * c.r.uniform(0.8, 1.2)
    return [[f, e[0] * f, 0.0, e[1]], [e[2] * f, g, 0.0, e[3]], [2048.0, 2048.0, 1.0, 1.0], [c.r.uniform(-50, 50), c.r.uniform(-50, 50), 3.2e8, c.r.uniform(-5, 5)]]
def gives(rows):
    """an answer for a function that hands out a matrix through a pointer"""
    def f(m, raw, regs): matrix(m, u32(raw), rows); return 0
    return f

# ================================================================ sh4/game/effect/particle/game_tex_fog.c
TF = Off('sh4/game/effect/particle/game_tex_fog.c', **{k: f'offsetof(TexFogWork, FogPrm.{v})' for k, v in dict(alpha='PtclAlphaVal', rgb='AroundRGB', lo='MinLclXYZ', hi='MaxLclXYZ', radius='PtclRadius', height='PtclHeightRate').items()}, org='offsetof(TexFogWork, OrgDt.NowPos)', size='sizeof(TexFogWork)',
         pos='offsetof(PtclData, Pos)', s='offsetof(PtclData, CenterTexS)', t='offsetof(PtclData, CenterTexT)', roll='offsetof(PtclData, RollPolyAng)', rate='offsetof(PtclData, PosAlphaRate)', p='sizeof(PtclData)')
def fog_color(m, raw, regs): m.w32(u32(raw), m.fog); return 0
@test('draw_one_ptcl', 'sh4/game/effect/particle/game_tex_fog.c', n=6000, kinds='pp', stops={'sfSceneGetFogColor': 'o'})
def _(c):
    """a picture (ebx) in the fog's box (esi): in the middle, near a wall, beside the screen, behind the camera, near it (it fades from 0.3125 to 0.1625 of the radius); all colors and strengths"""
    m = c.m; p = c.new(TF.p); w = c.new(TF.size); a = c.new(64); b = c.new(64); box = [c.r.uniform(300, 3000), c.r.uniform(150, 1000), c.r.uniform(300, 3000)]; m.wf(w + TF.lo, *(-v for v in box)); m.wf(w + TF.hi, *box)
    m.wf(p + TF.pos, *(c.r.uniform(-v, v) if c.r.random() < 0.6 else c.pick(-1, 1) * (v - c.pick(c.r.uniform(0, 300), 260.0, 140.0)) for v in box)); r = c.pick(c.r.uniform(50, 800), 400.0, 2000.0); m.wf(w + TF.radius, r, c.pick(1.0, c.r.uniform(0.2, 2)))
    m.wf(w + TF.org, c.r.uniform(-50, 50), c.r.uniform(-50, 50), c.pick(box[2] + c.r.uniform(-r * 0.4, r * 0.4), c.r.uniform(0, 4000), box[2] + 500), 1.0); m.wf(w + TF.alpha, c.pick(c.r.uniform(0, 128), 128.0, 0.0)); m.w32(w + TF.rgb, c.r.getrandbits(32)); m.fog = c.r.getrandbits(32)
    m.wf(p + TF.s, c.r.uniform(-1, 1)); m.wf(p + TF.t, c.r.uniform(0, 2)); m.wf(p + TF.roll, c.r.uniform(-7, 7)); m.wf(p + TF.rate, c.pick(1.0, c.r.uniform(0, 1))); matrix(m, a, screen_matrix(c)); c.floats(b, 16, 100, 2000)
    if c.i % 4 == 3:      # exactly on the borders: a plain matrix, and numbers that a float holds; with 1024 as radius the alpha's two distances are 320 and 1024 * 0.1625
        z = c.pick(320.0, c.near(320.0), c.near(1024 * i2f(f2i(0.1625))), 256.0, c.near(60.0)); r = 1024.0 if z > 100 else c.pick(64.0, 128.0); m.wf(w + TF.radius, r, 1.0); matrix(m, a, [[z, 0.0, 0.0, 0.0], [0.0, z, 0.0, 0.0], [2048.0, 2048.0, 1.0, 1.0], [0.0, 0.0, 3.2e8, 0.0]])
        q = [c.pick(0.0, 0.0, 1792.0, -1792.0, c.near(1792.0), c.near(-1792.0), 100.0) for _ in range(2)] + [0.0]; m.wf(w + TF.org, q[0], q[1], z, 1.0); m.wf(p + TF.pos, 0.0, 0.0, 0.0, 1.0); e = lambda near: c.pick(near, near, near - 1, near + 1, 5000.0)
        lo, hi = [e(260.0), e(140.0), e(260.0)], [e(260.0), e(140.0), e(260.0)]; m.wf(w + TF.lo, *(-v for v in lo)); m.wf(w + TF.hi, *hi)
        if c.i % 8 == 7: k = c.pick(1792.0 / 64, 1792.0 / 128); matrix(m, b, [[k * z / 16, 0.0, 0.0, 0.0], [0.0, k * z / 16, 0.0, 0.0], [0.0] * 4, [0.0] * 4]); m.wf(w + TF.radius, 16.0 * c.pick(32, 64, 128)); m.wf(p + TF.roll, 0.0)
    c.call('pcPrimClear'); c.regs = {'ebx': p, 'esi': w}; c.args = [a, b]; c.answers = {'sfSceneGetFogColor': fog_color}

# ================================================================ sh4/game/gamemain/game_peep.c
def capture(m, raw, regs): m.wf(u32(raw), m.shot[0]); m.wf(u32(raw, 4), m.shot[1]); return 0x5c000000
@test('DrawLens', 'sh4/game/gamemain/game_peep.c', n=300, kinds='', stops={'pcScreenCapture': 'oo', 'pcPrimDraw': prim_draw})
def _(c):
    """the peephole at rest, shaken (y from -40 to 40) and scaled; the copied picture 640 x 480 and other sizes. Each case draws all 32 sectors with 16 rings"""
    a = A('peeping_work', 'sh4/game/gamemain/game_peep.c'); c.m.wf(a + PK.y, 0.0 if c.i == 0 else c.pick(-10.0, 10.0, c.r.uniform(-40, 40))); c.m.wf(a + PK.scale, 0.0 if c.i < 2 else c.r.uniform(-0.5, 0.5)); c.m.shot = (640.0, 480.0) if c.i < 100 else (c.r.uniform(100, 1300), c.r.uniform(100, 1000))
PK = Off('sh4/game/gamemain/game_peep.c', y='offsetof(PeepingWork, y)', scale='offsetof(PeepingWork, scale)')

# ================================================================ sh4/game/eileen/eil_sub.c
EC = Off('sh4/game/eileen/eil_sub.c', p='offsetof(EilCurseWork, points)', one='sizeof(EilCursePoint)', stat='offsetof(EilCursePoint, stat)', r='offsetof(EilCursePoint, r)', add='offsetof(EilCursePoint, add)', x='offsetof(EilCursePoint, x0)', y='offsetof(EilCursePoint, y0)',
         tx='offsetof(EilCursePoint, to_x)', ty='offsetof(EilCursePoint, to_y)', type='offsetof(EilCursePoint, type)', u='offsetof(EilCurseWork, base_u)', v='offsetof(EilCurseWork, base_v)', size='sizeof(EilCurseWork)')
def surface(m, raw, regs): return 0x5d000000
@test('EilMakeCursedTexture', 'sh4/game/eileen/eil_sub.c', n=2500, stops={'EilDataMisc': None, 'sgTexArcGetTexture': None, 'sgTexArcGetClut': None, 'pcTexSet': None, 'pcTexSetClut': None, 'pcPrimDraw': prim_draw}, ret='q')
def _(c):
    """curses from 0 to 1, on the borders of a quarter, and above; the four spots absent, growing, fading, on their borders, creeping; the clouds anywhere on their way and where it begins again;
    effects switched off"""
    m = c.m; a = A('ce_work', 'sh4/game/eileen/eil_sub.c'); c.d3d(); c.junk(a, EC.size); m.w32(A('pcNoEffects'), c.i % 50 == 49); random_state(c)
    for k in range(4):
        q = a + EC.p + k * EC.one; add = c.r.uniform(0.03, 0.05); m.w16(q + EC.stat, c.r.randrange(3)); m.wf(q + EC.add, add); m.wf(q + EC.r, c.pick(c.r.uniform(0, 1), c.near(1 - add), c.near(add), 1.0, 0.0))
        for f, v in ((EC.x, 16), (EC.y, 16), (EC.tx, 16), (EC.ty, 16), (EC.type, 3)): m.w16(q + f, c.r.randrange(v))
    m.wf(a + EC.u, c.pick(c.r.uniform(0, 3.1416), 3.141, 0.0)); m.wf(a + EC.v, c.pick(c.r.uniform(0, 3.1416), 3.1412, 1.5707964)); c.call('pcPrimClear')
    c.args = [c.pick(c.r.uniform(0, 1), c.near(0.25), c.near(0.5), 0.0, 1.0, 1.2)]; c.answers = {'EilDataMisc': HEAP + 0x9000 if c.i % 40 else 0, 'sgTexArcGetTexture': HEAP + 0x9100, 'sgTexArcGetClut': HEAP + 0x9200, 'D3DTexture_GetSurfaceLevel2': c.pick(0x5d000000, 0x5d000000, 0), 'D3DResource_IsBusy': c.r.randrange(2)}

# ================================================================ sh4/game/room/room_outside_car.c
CW = Off('sh4/game/room/room_outside_car.c', size='sizeof(CarWork)', amble='offsetof(CarWork, siren_amble)', timer='offsetof(CarWork, siren_timer)', root='offsetof(CarWork, character.root)', bone='sizeof(sgBone)')
@test('RoomOutSideCarDraw_Siren', 'sh4/game/room/room_outside_car.c', n=2500, stops={'sfFileArcGetAddress': None, 'sgAnmDataNth': None, 'sgTexArcGetClut': None, 'pcTexSet': None, 'pcTexSetClut': None, 'pcPrimDraw': prim_draw, 'sfCharacterBone': None,
      'sfCameraGetWorldScreenMatrix': 'o', 'sfCameraGetWorldViewMatrix': 'o', 'sfCameraGetViewScreenMatrix': 'o'})
def _(c):
    """ambulance and police car, with a model whose first bone stands anywhere and turned, or without one; each lamp in each of its eight pictures; before the camera, beside the picture (100 to 4000), too
    near and too far"""
    m = c.m; w = c.new(CW.size); m.w32(w + CW.amble, c.i % 2); m.w32(w + CW.timer, *(c.r.randrange(8) if c.i % 9 else c.r.getrandbits(32) for _ in range(4))); b = w + CW.root if c.i % 4 == 0 else c.new(CW.bone)
    for a in (w + CW.root, b): m.w(a, bytes(CW.bone)); c.call('sgBoneConstruct', a)
    q = [c.r.gauss(0, 1) for _ in range(4)]; n = sum(v * v for v in q) ** 0.5; t = c.new(16); m.wf(t, *(v / n for v in q)); c.call('sgBoneSetLocalRot', b, t); m.wf(t, c.r.uniform(-900, 900), c.r.uniform(-900, 900), c.pick(c.r.uniform(200, 3000), c.r.uniform(-200, 30000)), 1.0); c.call('sgBoneSetLocalTrans', b, t)
    c.args = [w]; c.answers = {'sfFileArcGetAddress': HEAP + 0x9000, 'sgAnmDataNth': HEAP + 0x9100, 'sgTexArcGetClut': HEAP + 0x9200, 'sfCharacterBone': 0 if c.i % 4 == 0 else b, 'sfCameraGetWorldScreenMatrix': gives(screen_matrix(c) if c.i % 3 else
            [[0.0] * 4, [0.0] * 4, [0.0] * 4, [c.pick(2000.0, 2000.0, c.near(100.0), c.near(4000.0)), c.pick(2000.0, 2000.0, c.near(100.0), c.near(4000.0)), c.pick(3e6, 3e6, c.near(i2f(0x4520009f)), c.near(15360233.0)), 1.0]]),
        'sfCameraGetWorldViewMatrix': gives([[1.0, 0.1, 0.0, 0.0], [0.0, 1.0, 0.1, 0.0], [0.1, 0.0, 1.0, 0.0], [c.r.uniform(-9, 9), 5.0, 7.0, 1.0]]), 'sfCameraGetViewScreenMatrix': gives(screen_matrix(c))}

# ================================================================ sglib/renderer/SVrender/sg_svrender_vd_vu1.c
SV_F = 'sglib/renderer/SVrender/sg_svrender_vd_vu1.c'
SV = Off(SV_F, size='sizeof(sgSVMesh)', bones='offsetof(sgSVMesh, bones_offset)', edges='offsetof(sgSVMesh, edges_offset)', n_edges='offsetof(sgSVMesh, n_edges)', polys='offsetof(sgSVMesh, polygons_offset)', n_polys='offsetof(sgSVMesh, n_polygons)', verts='offsetof(sgSVMesh, vertices_offset)',
         n_verts='offsetof(sgSVMesh, n_vertices)', vol='sizeof(SVVolume)', counts='offsetof(SVVolume, n_vertices)', mats='offsetof(sgSVRenderWork, matrices)', light='offsetof(sgSVRenderWork, current_light)', length='offsetof(sgSVRenderWork, volume_length)', type='offsetof(sgLight, type)',
         dir='offsetof(sgLight, direction)', pos='offsetof(sgLight, position)', lsize='sizeof(sgLight)')
def solid(c, n):
    """a closed body: a ring of n points between two tips, as points, triangles and the edges with the two triangles at each"""
    P = [(0.0, -1.5, 0.0), (0.0, 1.5, 0.0)]; import math; P += [(math.cos(6.2831853 * k / n), c.r.uniform(-0.2, 0.2), math.sin(6.2831853 * k / n)) for k in range(n)]
    T = [(0, 2 + k, 2 + (k + 1) % n) for k in range(n)] + [(1, 2 + (k + 1) % n, 2 + k) for k in range(n)]; E = {}
    for i, t in enumerate(T):
        for a, b in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])): E.setdefault(frozenset((a, b)), [(a, b)]).append(i)
    E = [(e[0], e[1], e[2]) for e in E.values()]; k = c.r.randrange(40)
    return ([], [], []) if k == 0 else (P, [], []) if k == 1 else (P, T, []) if k == 2 else (P, T, E)
@test('SendMeshVU1', SV_F, n=2500, kinds='')
def _(c):
    """closed bodies of 3 to 30 points round, and the mesh of two triangles that is taken for something else; one to four bones, turned and moved, some points on a bone that is not there; a light with a
    place, with a direction, and exactly along a face; meshes without points, triangles or edges; triangles that only count for the sides; the volume empty or with what earlier meshes left; the three demos without shadows"""
    m = c.m; two = c.i % 6 == 5; P, T, E = solid(c, 3 + (c.i // 6 if c.i < 120 else c.r.randrange(28)) % 28)
    if two: P, T, E = [(c.r.uniform(-1, 1), c.r.uniform(-1, 1), c.r.uniform(-1, 1)) for _ in range(4)], [tuple(c.r.randrange(4) for _ in range(3)) for _ in range(2)], [((c.r.randrange(4), c.r.randrange(4)), 0, 1)]
    a = c.new(SV.size + 0x3000); m.w(a, bytes(SV.size)); nb = c.r.randrange(1, 5); at = SV.size; scale = c.pick(1.0, 40.0)
    m.w32(a + SV.bones, at); m.w16(a + at, 0, *(0xffff if c.r.random() < 0.06 else k for k in range(nb))); at += 2 * (nb + 1) + 3 & ~3
    m.w32(a + SV.verts, at); m.w32(a + SV.n_verts, len(P))
    for p in P: m.wf(a + at, *(v * scale for v in p)); m.w16(a + at + 12, 4 * c.r.randrange(nb), c.r.getrandbits(16)); at += 16
    m.w32(a + SV.polys, at); m.w32(a + SV.n_polys, len(T))
    for t in T: m.w8(a + at, *t, 0 if c.r.random() < 0.8 else c.r.randrange(256)); at += 4
    m.w32(a + SV.edges, at); m.w32(a + SV.n_edges, len(E))
    for e, i, j in E: m.w8(a + at, *e, i, j); at += 4
    sv = A('sv_work'); L = c.new(SV.lsize); mats = c.new(64 * nb); m.w32(sv + SV.mats, mats); m.w32(sv + SV.light, L); m.wf(sv + SV.length, c.pick(1000.0, c.r.uniform(1, 5000))); m.w32(L + SV.type, 3 if c.i % 2 else c.pick(2, 2, 1, 4, 0)); d = [c.r.gauss(0, 1) for _ in range(3)] if c.i % 5 else c.pick([0.0, 1.0, 0.0], [1.0, 0.0, 0.0])
    q = sum(v * v for v in d) ** 0.5; m.wf(L + SV.dir, *(v / q for v in d), 0.0); m.wf(L + SV.pos, *(c.r.uniform(-600, 600) for _ in range(3)), 1.0)
    for k in range(nb): matrix(m, mats + 64 * k, [[c.r.uniform(-1, 1) if c.i % 5 else float(i == j) for j in range(3)] + [0.0] for i in range(3)] + [[c.r.uniform(-100, 100) for _ in range(3)] + [1.0]])
    v = A('shadow_volume', SV_F); c.junk(v, SV.vol); m.w16(v + SV.counts, *((0, 0, 0, 0) if c.i % 3 == 0 else (c.r.randrange(1900), c.r.randrange(8000), c.r.randrange(8000), c.r.randrange(3500))))
    demo(c, (1, 2, 3, 67, 47, 19)); c.regs = {'edi': a}

# ================================================================ sglib/renderer/TErender/model3_vu1.c, the part without light
MP = Off(T3, inc=['pc_preload.h'], part='sizeof(Part)', packet='offsetof(Part, packet_offset)', n_cl='offsetof(Part, n_cluster_data)', cl='offsetof(Part, cluster_data_offset)', n_sk='offsetof(Part, n_skeletons)', sk='offsetof(Part, skeletons_offset)', n_pr='offsetof(Part, n_skeleton_pairs)',
         pr='offsetof(Part, skeleton_pairs_offset)', tp='offsetof(Part, text_pos_indices_offset)', back='offsetof(Part, backclip)', mesh='sizeof(XboxFileMesh)', nv='offsetof(XboxFileMesh, n_vertices)', ni='offsetof(XboxFileMesh, n_indices)', nb='offsetof(XboxFileMesh, n_bones)',
         io='offsetof(XboxFileMesh, index_offset)', vo='offsetof(XboxFileMesh, vertex_offset)', vx='sizeof(PartVertex)', u='offsetof(PartVertex, u)', sm='offsetof(ModelCommonWork, skeleton_matrices)', em='offsetof(ModelCommonWork, envelope_matrices)', tps='offsetof(ModelCommonWork, text_pos_params)', work='sizeof(ModelCommonWork)',
         crop='offsetof(Model3TextPosParam, crop)', has='offsetof(Model3TextPosParam, has_crop)', tex='offsetof(Model3TextPosParam, texture)', clut='offsetof(Model3TextPosParam, clut)', clamp='offsetof(Model3TextPosParam, clamp)', one='sizeof(Model3TextPosParam)', nodes='offsetof(Model3Junk, cluster_nodes)')
def transpose(m, raw, regs):
    """D3DXMatrixTranspose, worked out here"""
    to, a = struct.unpack('<2I', raw[:8]); b = m.r(a, 64); m.w(to, b''.join(b[4 * (4 * i + j):4 * (4 * i + j) + 4] for j in range(4) for i in range(4))); return to
CROP = 0xb78610      # crop_vertices: its neighbours give two places, as the file still lacks variables of the three functions that are not written; this is the one directly in front of all_data, and the one the original function names
@test('DrawPartNoLight', T3, n=2500, kinds='', give={'crop_vertices': CROP}, note='the place of crop_vertices was read from the original function itself')
def _(c):
    """a part with 0 to 5 bones and pairs, 0 to 40 points, 0 to 60 corners, with and without clusters; a still texture, and an animated one with parts of the picture of any size and place, texture
    coordinates inside and far outside; seen from one side or both; the first and the second list of parts; the curse's texture on or off"""
    m = c.m; c.d3d(); w = A('model_common_work'); W = c.new(MP.work); m.w32(w, W); m.w32(A('drawing_vu0_parts', T3), c.r.randrange(2)); m.w32(A('n_crop_vertices', T3), 0); m.w32(A('eileen_special', T3), c.pick(0, 0, 1, 2, 7)); c.junk(CROP, 41 * 0x40)
    p = c.new(MP.part + 0x4000); at = MP.part; ns, np = c.r.randrange(6), c.r.randrange(6); m.w32(p + MP.n_sk, ns); m.w32(p + MP.sk, at); m.w16(p + at, *(c.r.randrange(30) for _ in range(8))); at += 16; m.w32(p + MP.n_pr, np); m.w32(p + MP.pr, at); m.w16(p + at, *(c.r.randrange(30) for _ in range(8))); at += 16
    c.floats(W + MP.sm, 16 * 30); c.floats(W + MP.em, 16 * 30); t = c.r.randrange(3); m.w32(p + MP.tp, at); m.w16(p + at, t); at += 4; q = W + MP.tps + t * MP.one; m.w32(q + MP.has, c.i % 2); crop = [c.r.uniform(0, 1), c.r.uniform(0, 1), c.pick(0.25, 0.5, 1.0, 0.3, c.r.uniform(0.05, 1)), c.pick(0.25, 0.5, 1.0, 0.3, c.r.uniform(0.05, 1))]
    m.wf(q + MP.crop, *crop); m.w32(q + MP.tex, c.pick(0, 0x5c000100)); m.w32(q + MP.clut, c.pick(0, 0x5c000200)); m.w32(q + MP.clamp, c.r.randrange(16), 0); m.w8(p + MP.back, c.r.randrange(2)); k = c.r.randrange(4) if c.i % 3 == 0 else 0; m.w32(p + MP.n_cl, k); m.w32(p + MP.cl, at); nv = 0 if c.i % 17 == 0 else c.r.randrange(1, 41)
    for _ in range(k): d = c.r.randrange(max(nv, 1)); m.w16(p + at, c.r.randrange(20), d, c.r.randrange(nv - d + 1)); at += 6
    nodes = c.new(16 * 64); c.floats(nodes, 4 * 64); m.w32(A('model3_junk') + MP.nodes, nodes); at = at + 15 & ~15; m.w32(p + MP.packet, at); h = p + at; m.w32(h + MP.nv, nv); m.w32(h + MP.ni, c.pick(0, 2, 3, c.r.randrange(61))); m.w32(h + MP.nb, c.r.randrange(4)); m.w32(h + MP.io, 0x3000); m.w32(h + MP.vo, MP.mesh); V = h + MP.mesh
    for j in range(nv): m.wf(V + j * MP.vx + MP.u, *(c.pick(c.r.uniform(-3, 3), n * c.r.randrange(-3, 4), c.r.uniform(0, n)) for n in crop[2:]))
    c.regs = {'ebx': p}; c.answers = {'D3DXMatrixTranspose': transpose, 'D3DVertexBuffer_Lock2': V}

# ================================================================ sh4/game/gamemain/camera/game_camera_another_engine.c
CE_F = 'sh4/game/gamemain/camera/game_camera_another_engine.c'
CE = Off(CE_F, size='sizeof(CameraEngineWork)', **{k: f'offsetof(CameraEngineWork, {k})' for k in 'BypassCamUseFlag BypassView2WldMat BypassViewAng View2WldMat ViewAng RollTgtAng RollOmega RollAng CameraHitRadius CeilingKeepDist FloorKeepDist CamMaxSpd CamAccelVal AdjCamTgtMvVecFunc CamInputTgtPos CamRealTgtPos CamPos CamSpd '
         'WatchTgtPos ViewVec ViewOmegaVec CamOmegaVec ViewDownVec ViewOrgAngX ViewOrgAngY ViewLimAngWidthX ViewLimAngWidthY ViewLimAngMvRateX ViewLimAngMvRateY ObstPolyNum'.split()})
def moves(m, raw, regs):
    """a function that moves the way of the camera's aim a little, as the game's own does"""
    a = u32(raw); v = struct.unpack('<3f', m.r(a, 12)); m.wf(a, v[0] * 0.5, v[1] + 0.25, v[2]); return 0
def near_walls(name):
    """shortMoveVecWhenInBgObstacle and adjustMoveVectorByBgObstacle, answered: what they are handed is logged, and they shorten the way"""
    def make(n):
        s = Stop(n, name, 'i')
        if not name: read = lambda m, raw, regs: [m.r(regs['edi'], 16).hex(), regs['esi']]; s.read = read; s.answer = lambda m, raw, regs: (m.wf(regs['edi'], m.rf(regs['edi']) * 0.75), 1)[1]
        else: s.answer = lambda m, raw, regs: (m.wf(u32(raw), m.rf(u32(raw)) * 0.875), 0)[1]
        return s
    return make
@test('CameraEngine_CalcCameraMatrix', CE_F, n=6000, stops={'shortMoveVecWhenInBgObstacle': near_walls(''), 'adjustMoveVectorByBgObstacle': near_walls('pifpfffp')}, note='the two functions that look for walls are answered by the test')
def _(c):
    """the camera anywhere within 50 meters, its aim near, far, and where it is; angles, widths and speeds as the game sets them and on the borders of the four ways to choose the middle of the view; leaning
    to both sides; with and without walls, with and without a function that changes the way, with and without the camera for one frame"""
    m = c.m; e = A('ceW', CE_F); V = lambda f, *v: m.wf(e + f, *v); c.junk(e, 4); m.w32(e + CE.BypassCamUseFlag, c.pick(0, 0, 0, 1)); rnd = lambda s: [c.r.uniform(-s, s) for _ in range(3)] + [1.0]
    c.floats(e + CE.BypassView2WldMat, 16, -1, 1); V(CE.BypassViewAng, c.r.uniform(0.3, 2)); c.floats(e + CE.View2WldMat, 16, -1, 1); V(CE.ViewAng, c.r.uniform(0.3, 2)); V(CE.RollTgtAng, c.pick(0.0, c.r.uniform(-7, 7), 0.1)); V(CE.RollOmega, c.pick(0.0, c.r.uniform(-1.2, 1.2))); V(CE.RollAng, c.pick(0.0, c.r.uniform(-7, 7), 0.1))
    V(CE.CameraHitRadius, c.pick(0.0, 0.0, 60.0, -1.0)); V(CE.CeilingKeepDist, 40.0); V(CE.FloorKeepDist, 50.0); V(CE.CamMaxSpd, c.pick(1000.0, c.r.uniform(10, 4000), 0.0)); V(CE.CamAccelVal, c.pick(1000.0, c.r.uniform(10, 4000))); m.w32(e + CE.AdjCamTgtMvVecFunc, 0 if c.i % 3 else STOPS + 0x800)
    p = rnd(c.pick(100, 10000)); V(CE.CamPos, *p[:3], c.pick(1.0, 7.0)); q = [a + b for a, b in zip(p, rnd(c.pick(1, 100, 1000)))][:3] + [1.0]; V(CE.CamRealTgtPos, *q[:3], c.pick(1.0, 7.0)); z = c.pick(0.0, 5.0, 500.0); V(CE.CamInputTgtPos, *([a + b * (z > 0) for a, b in zip(q, rnd(z))][:3] + [1.0])); V(CE.CamSpd, *(rnd(c.pick(0.0001, 300))[:3] + [0.0]))
    w = [a + b for a, b in zip(p, rnd(c.pick(50, 2000)))][:3]; w = [p[0], w[1], p[2]] if c.i % 25 == 1 else w; org = c.pick(0.0, c.r.uniform(-1.2, 1.2), 0.5, -0.5)
    if c.i % 4 == 0 and org: import math; h = math.hypot(w[0] - p[0], w[2] - p[2]); w[1] = p[1] - h * math.tan(org * c.pick(0.25, 1.0, 0.6, 0.249, 1.001))
    V(CE.WatchTgtPos, *w, 1.0); d = [c.r.gauss(0, 1) for _ in range(3)]; n = sum(v * v for v in d) ** 0.5; V(CE.ViewVec, *(v / n for v in d), 0.0); V(CE.ViewOmegaVec, *rnd(2)[:3], 0.0); c.floats(e + CE.CamOmegaVec, 4); c.floats(e + CE.ViewDownVec, 4)
    V(CE.ViewOrgAngX, org); V(CE.ViewOrgAngY, c.r.uniform(-7, 7)); V(CE.ViewLimAngWidthX, c.pick(0.5, 1.0, 0.0, c.r.uniform(0, 3))); V(CE.ViewLimAngWidthY, c.pick(1.5, c.r.uniform(0, 6.2))); V(CE.ViewLimAngMvRateX, c.r.uniform(0, 1)); V(CE.ViewLimAngMvRateY, c.r.uniform(0, 1)); m.w32(e + CE.ObstPolyNum, 0)
    m.stops[STOPS + 0x800] = Stop('AdjCamTgtMvVecFunc', 'pif', 'v', answer=moves); c.args = [c.r.randrange(2)]

# ================================================================ sh4/game/player/player_normal.c
PL_F = 'sh4/game/player/player_normal.c'
PL = Off(PL_F, inc=['player_battle.h'], size='sizeof(_PLAYER_WORK)', chara='sizeof(sfCharacter)', bone='sizeof(sgBone)', **{k: f'offsetof(_PLAYER_WORK, {k})' for k in 'ampule_time pos v_pos eyerot prev_pos rot v_rot obj battle_stat holy_stat damage hold target target_mode weapon_kind wp_chr wp_cld sword_stat last_neck cld_obj'.split()},
         ui='sizeof(PlayerUIWork)', **{'u_' + k: f'offsetof(PlayerUIWork, {k})' for k in 'move rot f_move f_dir f_push run'.split()}, retarget='offsetof(PlayerBattleWork, retarget_time)', enemy='GAME_OBJ_TYPE_ENEMY', scoop='ITEM_SCOOP', pick='ITEM_PICK_OF_DESPAIR', saw='ITEM_CHAIN_SAW', hospital='GAME_STAGE_HOSPITAL', subway='GAME_STAGE_SUBWAY')
_quiet = 'PlayerUISetDefaultCameraZ PlayerUISetPushCurrent PlayerAnotherGetUI PlayerUISet GameObjGetType PlayerRecover PlayerBattleSetUIMove PlayerMaphitSetPos PlayerMaphitFromMoves EnemyObjGetTargetPos PlayerWeaponAfterCancelTime PlayerWeaponIsHitStart PlayerSESetPan sfMaphitHybTestLineFrontHit ' \
         'sfMaphitPolygonIsNoLight sfCharacterSetLightingOff sfCharacterSetRot PlayerFootHeightGetCurrent sfCharacterSetTrans PlayerAnimeProceed PlayerSESetFoot PlayerBattleMain PlayerMoveNeck PlayerFootAddWalkTime PlayerInfoSetHenry sfCharacterBone PlayerHandSetCurrent PlayerFootSetPos PlayerHandSetPos ' \
         'PlayerBattleStungunEffectSet PlayerFootSetLastWork sfCldObjectUpdate PlayerStickSetEffect'.split()
def fills(*v):
    """an answer that writes numbers to where the last pointer leads"""
    def f(m, raw, regs): m.wf(u32(raw, len(raw) - 4), *v); return 0
    return f
@test('PlayerAnotherWorldNormalObj', PL_F, n=8000, stops=dict(dict.fromkeys(_quiet), sfMaphitHybTestLineFrontHit='p32', EnemyObjGetTargetPos='io', PlayerMaphitSetPos='p16p16o'), note='33 of the player\'s other functions are answered by the test; the mathematics, move_normal and move_battle run')
def _(c):
    """every state of the fight, damage, holy item, hold and sword; with a target ahead, behind, just at the border of one frame's turn, or none; the ampoule on its last second; stairs up and down by less
    and more than a step and half a meter; pushed by a floor or an enemy; the hospital's scene 8 and the subway's 13; heavy weapons in both hands; the head turned or straight"""
    import math; m = c.m; o = c.new(OBJ.size); m.w16(o + OBJ.step, c.pick(0, 1, 2, 2, 3)); p = c.new(PL.size); g = A('gamew'); m.w32(g + GW.player, p); m.w32(g + GW.control, c.pick(1, 1, 1, 0)); m.w32(g + GW.gameover, c.pick(0, 0, 0, 1)); st, sc = c.pick((PL.hospital, 8), (PL.hospital, 7), (PL.subway, 13), (PL.subway, 13), (PL.subway, 2), (3, 8), (3, 13)); m.w32(g + GW.stage, st); m.w32(g + GW.scene, sc)
    pos = [c.r.uniform(-3000, 3000), c.r.uniform(-300, 300), c.r.uniform(-3000, 3000), 1.0]; F = lambda f, *v: m.wf(p + f, *v); W = lambda f, *v: m.w32(p + f, *v); F(PL.pos, *pos); F(PL.v_pos, pos[0], pos[1] + c.pick(0.0, c.r.uniform(-8, 8), c.r.uniform(-25, 25), c.r.uniform(-150, 150), c.pick(-1, 1) * c.pick(9.333333, 9.34, 18.666666, 18.68, 20.0, 20.01, 30.0, 30.01, 99.95, c.near(100.0), 100.05)), pos[2], c.pick(1.0, 7.0))
    F(PL.eyerot, *((0.0, 0.0, 0.0, 0.0) if c.i % 2 else [c.r.uniform(-1, 1) for _ in range(3)] + [0.0])); F(PL.ampule_time, c.pick(0.0, 0.0, 0.02, 0.0333, 5.0)); yaw = c.r.uniform(-3.2, 3.2); turn = c.pick(0.0, 0.2, 0.26666668, 0.4, 0.6, c.r.uniform(-7, 7), c.r.uniform(-0.7, 0.7), -0.2, -0.4); F(PL.rot, c.pick(0.0, c.r.uniform(-1, 1)), yaw + turn, c.pick(0.0, c.r.uniform(-1, 1)), 0.0); F(PL.v_rot, c.pick(0.0, 0.3), yaw, c.pick(0.0, -0.2), 0.0)
    b = c.pick(0, 0, 1, 2, 2, 2, 3, 3, 4, 4, 5, 6, 0xa, 0x14, 0x15, 0x15, 0x4e, 0x58, 0x62, 0x64, 0x65); W(PL.battle_stat, b); W(PL.holy_stat, c.pick(0, 0, 0, 1)); W(PL.damage, c.pick(0, 0, 0, 1, 2)); W(PL.hold, c.pick(0, 0, 0, 1, 2)); W(PL.sword_stat, c.pick(0, 0, 0, 1)); tgt = c.new(16); W(PL.target, c.pick(0, tgt)); W(PL.target_mode, c.r.randrange(3)); W(PL.weapon_kind, c.pick(0, 1, PL.scoop, PL.pick, PL.saw, 3))
    chara, wchara = c.new(PL.chara), c.new(PL.chara); W(PL.obj, chara); W(PL.wp_chr, c.pick(wchara, wchara, 0)); W(PL.wp_cld, c.pick(0, HEAP + 0x700)); bones = [c.new(PL.bone) for _ in range(3)]
    for a in bones: m.w(a, bytes(PL.bone)); c.call('sgBoneConstruct', a); t = c.new(16); q = [c.r.gauss(0, 1) for _ in range(4)]; n = sum(v * v for v in q) ** 0.5; m.wf(t, *(v / n for v in q)); c.call('sgBoneSetLocalRot', a, t); m.wf(t, c.r.uniform(-90, 90), 3.0, 4.0, 1.0); c.call('sgBoneSetLocalTrans', a, t)
    ui = c.new(PL.ui); m.wf(ui + PL.u_move, c.pick(0.0, 1.0, c.r.uniform(0, 1), 0.9)); m.wf(ui + PL.u_rot, c.r.uniform(-4, 4)); m.wf(ui + PL.u_f_move, c.pick(0.0, 0.0, c.r.uniform(1, 400))); m.wf(ui + PL.u_f_dir, c.r.uniform(-4, 4)); m.wf(ui + PL.u_f_push, *((0.0,) * 4 if c.i % 3 else [c.r.uniform(-20, 20) for _ in range(3)] + [0.0])); m.wf(ui + PL.u_run, c.pick(0.0, 1.0))
    m.wf(A('player_battle_work') + PL.retarget, c.pick(0.0, 0.0, 0.02, 1.0)); a = yaw + c.pick(0.0, 0.1, 0.2, -0.2, 0.4, 3.0, c.r.uniform(-3, 3)); c.args = [o]; yes = lambda k: int(c.r.random() < k)
    c.answers = dict(PlayerUISet=ui, PlayerAnotherGetUI=ui, GameObjGetType=c.pick(PL.enemy, PL.enemy, PL.enemy, 1), PlayerMaphitSetPos=fills(pos[0] + c.r.uniform(-20, 20), pos[1] + c.pick(0.0, c.r.uniform(-20, 20), c.r.uniform(-150, 150)), pos[2] + c.r.uniform(-20, 20), 1.0), EnemyObjGetTargetPos=fills(pos[0] + 300 * math.sin(a), pos[1], pos[2] + 300 * math.cos(a), 1.0),
        PlayerWeaponAfterCancelTime=yes(0.4), PlayerWeaponIsHitStart=yes(0.6), sfMaphitHybTestLineFrontHit=c.pick(0, HEAP + 0x800), sfMaphitPolygonIsNoLight=yes(0.5), PlayerFootHeightGetCurrent=c.r.uniform(-10, 10), sfCharacterBone=[bones[0], bones[1], bones[2]])

# ================================================================ second tests of the functions that differ: is the known cause the only one?
def _(c):
    e = A('sound_engine')
    for k in range(4): c.m.w8(e + SE.e_tracks + k * SE.t_size + SE.t_timed, 0)
again('SoundEngine::exec (no `timed` track, as in the game)', 'SoundEngine::exec', _)
def _(c):
    e = A('sound_engine'); m = c.m; m.clock_step = max(m.clock_step, 1)
    for k in range(m.r32(e + SE.e_n_effects)): m.w32(e + SE.e_effects + k * SE.x_size + SE.x_number, 30000)
again('SoundEngine::setListener (time passes, no door or lift in the list)', 'SoundEngine::setListener', _)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
