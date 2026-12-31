/* rooms_watch: does the running game touch the 53 places of its memory that nothing seems to use?

   HOW TO USE IT (Windows, or Wine on another system)
   1. Copy rooms_watch.exe into the folder of the game, beside "SILENT HILL 4.exe". It must be the GOG version; the program checks that.
   2. Double-click rooms_watch.exe. It asks which of two tests you want:
        Yes: the first test. Every one of the 53 places is filled with a mark before the game begins, and once a second the program looks
             whether all marks still stand. Begin with this one.
        No:  the second test. The processor itself is told to stop when a certain place is read or written. It can watch only four small places at
             a time, so the program goes on to the next four every five seconds. All small places are done after about three and a half minutes, every place
             completely after about an hour and a half. Then it begins again.
   3. The game starts. Play as you like: the more different things you do, the more the test is worth. Worth doing: the start, a new game, a
      film, the flat, a level, a fight, the item menu, the map, the notes, the options, changing the screen size, saving, loading, the end of a
      game, the result.
   4. Leave the game in the normal way. A window says what was found, and in the same folder there is a new text file, rooms_watch-<date>.txt.
      It holds what was found, and nothing about you or your computer.
   To take it away again, delete rooms_watch.exe and the text files. No file of the game is changed: only the memory of the running game is.

   WHAT A RESULT MEANS
   - "A place changed" or "was touched": the place is used. The first test says which place, when, and the old and the new value; the second also
     says which instruction did it. That is certain, and it is what we are looking for.
   - Nothing changed: in what you played, and only there, nothing WROTE to a place. It does not prove that nothing ever does.
   - The first test does not see that a place is READ. If the game crashes in it but not without it, that is a hint of reading: the text file then
     says whether the game had one of our marks in hand.
   - The second test sees reading and writing, but only by the game's own instructions, not when Windows writes there for it (the first test sees that).
   - A few places may be changed by a fault of the game that does no harm. That would explain nothing about what stood there, but it is worth knowing.

   For programmers. Built by tools/run-test/build.py with Microsoft C 13.00.9466 (no C runtime). Other ways to start it:
        rooms_watch.exe /marks                 the first test, without the question
        rooms_watch.exe /break                 the second test, without the question
        rooms_watch.exe /hold 107c138 13d29f8  the second test with up to four addresses that stay for the whole time
        rooms_watch.exe /list                  only prints the places
   The table of places is the same as in tools/link/room_reach.py (docs/final-link.md, "The rooms"). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef struct { DWORD at; int bytes; const char *where; } Room;
static const Room rooms[] = {
    { 0x6a7d80, 8, "start of the memory, place_mark.c" }, { 0x6e8dbc, 8, "d3d_device.c, screen_tex.c" }, { 0x6e8dcc, 4, "screen_tex.c" },
    { 0x6e8dd4, 12, "screen_tex.c" }, { 0x6e8dec, 4, "screen_tex.c" }, { 0x6e8e58, 28, "d3d_pshader.c, d3d_vshader.c" },
    { 0x6e8e78, 16, "d3d_vshader.c, wait_screen.c" }, { 0x6e8e8c, 12, "wait_screen.c, input.cpp" }, { 0xecb19c, 4, "movie.cpp" },
    { 0xecb1b8, 24, "movie.cpp, frame_time.c" }, { 0xecb1d8, 8, "frame_time.c" }, { 0xecb1e8, 24, "frame_time.c, main.c" }, { 0xecb214, 4, "main.c" },
    { 0xed7508, 16, "sg_polygon.c, sg_polypool.c" }, { 0xf28f50, 32, "sg_emrender_vu1.c, sg_svrender.c" }, { 0xfce6a4, 4, "eileen.c" }, { 0xfce6ac, 4, "eileen.c" },
    { 0xfce6b8, 8, "eileen.c, eileen_event.c" }, { 0xfd1980, 4, "event_main.c" }, { 0xfd1988, 4, "event_main.c" }, { 0xfd5c80, 3600, "game_3ldk.c, game_anotherworld.c" },
    { 0xfd6b28, 88, "game_anotherworld.c, game_common.c" }, { 0x1076c90, 12, "game_demo.c" }, { 0x1076cd0, 16, "game_demo.c" }, { 0x107a090, 264, "game_item.c, game_misc.c" },
    { 0x107be44, 4, "game_pad.c" }, { 0x107c078, 4, "game_peep.c, game_result.c" }, { 0x107c138, 24, "game_water.c, playing_info.c" },
    { 0x1084a50, 20, "game_camera_base.c, demo_event_bd.c" }, { 0x1084a80, 120, "demo_event_fr.c, demo_event_ie.c" }, { 0x1084b78, 4, "demo_event_ie.c, demo_event_rl.c" },
    { 0x108d010, 1720, "message_load.c, misc_frame.c" }, { 0x108eb50, 8, "misc_itembox.c" }, { 0x108f974, 12, "misc_keyconf.c" }, { 0x1090bdc, 4, "misc_memo.c" },
    { 0x1092250, 16, "misc_option.c, misc_result.c" }, { 0x1092318, 120, "misc_result.c" }, { 0x1092398, 120, "misc_result.c" },
    { 0x10a18f0, 16, "player_3ldk_ui.c, player_another_ui.c" }, { 0x10a3340, 16, "player_battle_general.c, player_battle_hit.c" }, { 0x1236d88, 120, "sf_step.c, font_dic.c" },
    { 0x137fa28, 8, "sf_filter_grayclut.c, sf_filter_noise.c" }, { 0x13cce20, 16, "adx_main.c" }, { 0x13cd668, 100, "adx_main.c" }, { 0x13cdc2c, 20, "sf_sound_data.c, sound.c" },
    { 0x13cdd40, 4, "sound.c" }, { 0x13d1a1c, 4, "save_main.c" }, { 0x13d1a58, 4, "save_main.c" }, { 0x13d1a70, 4, "save_main.c" }, { 0x13d1aa8, 4, "save_main.c" },
    { 0x13d1ae8, 8, "save_main.c, sf_filepath.c" }, { 0x13d29f8, 8476, "sf_fileread.c, kt_libpad.c" }, { 0x13d4b38, 1520, "behind kt_libpad.c, the last file" }
};
#define N_ROOMS (sizeof(rooms) / sizeof(rooms[0]))
#define ALL_WORDS 4176                  /* the 16,704 bytes in words of four */
#define GAME "SILENT HILL 4.exe"
#define CODE_START 0x401000             /* the game's own code, for guessing who called */
#define CODE_END 0x5b6294
#define MARK 0xc5000000                 /* our mark: this, plus the word's number. As a pointer it leads nowhere, as a number it is far too large */
#define IS_MARK(v) ((v) >= MARK && (v) < MARK + ALL_WORDS)
#define LARGE_ROOM 32                   /* bytes; of a larger room only both ends belong to the first round of the second test */
#define ROUND_MS 5000                   /* so long the processor watches the same four words */
#define MAX_THREADS 256
#define MAX_SPOTS 512
#define SPOT_LINES 3                    /* so many touches by the same instruction are written down in full */
#define SPOT_LIMIT 200                  /* after so many the word is not watched any more, or the game would crawl */
#define MAX_CHANGES 20                  /* so many changes of one room are written down in full */

/* Some of the game's instructions near rooms, to be sure that it is the version these addresses belong to */
static const struct { DWORD at; BYTE code[5]; } check[] = {
    { 0x555bf8, { 0xbf, 0x48, 0x6d, 0x23, 0x01 } },     /* sfStepInit: mov edi, 1236d48h */
    { 0x4fb4ce, { 0xbb, 0x18, 0xc1, 0x07, 0x01 } },     /* GameWaterEffectFallWaterFromCeiling: mov ebx, 107c118h */
    { 0x40345f, { 0xbe, 0xc4, 0x8d, 0x6e, 0x00 } }      /* screenCreateTargets: mov esi, 6e8dc4h */
};

typedef struct { DWORD id; HANDLE handle; } Thread;
typedef struct { DWORD eip, word; int count; } Spot;     /* an instruction that touched a word */

static HANDLE log_file = INVALID_HANDLE_VALUE;
static HANDLE game;                             /* the running game */
static DWORD start_time;
static DWORD words[ALL_WORDS];                  /* the address of each word */
static DWORD order[ALL_WORDS];                  /* the numbers of the words, small rooms first */
static BYTE word_off[ALL_WORDS];                /* 1: touched so often that it is not watched any more */
static int first_round;                         /* how many of `order` belong to the first round */
static DWORD now_there[ALL_WORDS];              /* what stood in each word when we last looked */
static int changes[N_ROOMS], touches[N_ROOMS];
static Thread threads[MAX_THREADS];
static int n_threads;
static Spot spots[MAX_SPOTS];
static int n_spots;
static DWORD watch[4];                          /* the four addresses in the processor's registers; 0: none */
static int next_word, rounds_done, next_free;
static int breaking;                            /* 1: the second test */
static int held;                                /* 1: the four addresses stay */
static int mark_seen;
static char line[1024];

/* Nothing of the C runtime is linked in, so what the compiler may ask for stands here */
#pragma function(memset, memcpy)
void *__cdecl memset(void *to, int value, size_t n) { char *p = to; while (n--) *p++ = (char)value; return to; }
void *__cdecl memcpy(void *to, const void *from, size_t n) { char *p = to; const char *q = from; while (n--) *p++ = *q++; return to; }

/* as sprintf, but only %s %d %u %x with a width, a 0 in front of it and l; so the program needs nothing but Windows' own two libraries */
static void Format(char *to, const char *f, ...)
{
    const char **arg = (const char **)(&f + 1);
    char digits[12];
    for (; *f; f++) {
        int width = 0, n = 0, base = 10;
        char fill = ' ';
        DWORD v;
        if (*f != '%') { *to++ = *f; continue; }
        f++;
        if (*f == '0') fill = '0';
        while (*f >= '0' && *f <= '9') width = width * 10 + *f++ - '0';
        if (*f == 'l') f++;
        if (*f == 's') {
            const char *s = *arg++;
            while (*s) *to++ = *s++;
            continue;
        }
        v = (DWORD)*arg++;
        if (*f == 'd' && (int)v < 0) { *to++ = '-'; v = 0 - v; }
        if (*f == 'x') base = 16;
        do digits[n++] = "0123456789abcdef"[v % base]; while ((v /= base) != 0);
        for (; width > n; width--) *to++ = fill;
        while (n) *to++ = digits[--n];
    }
    *to = 0;
}

/* ---------------------------------------------------------------- the text file */
static void Put(const char *text)
{
    DWORD n;
    if (log_file != INVALID_HANDLE_VALUE) WriteFile(log_file, text, lstrlenA(text), &n, 0);
}
static const char *Clock(void)          /* minutes and seconds since the start */
{
    static char text[32];
    DWORD s = (GetTickCount() - start_time) / 1000;
    Format(text, "%3lu:%02lu", s / 60, s % 60);
    return text;
}
static int RoomOf(DWORD at)
{
    int i;
    for (i = 0; i < N_ROOMS; i++) if (at >= rooms[i].at && at < rooms[i].at + rooms[i].bytes) return i;
    return -1;
}

/* ---------------------------------------------------------------- the places */
static void ListWords(void)
{
    int i, k, n = 0, m = 0, pass;
    for (i = 0; i < N_ROOMS; i++)
        for (k = 0; k < rooms[i].bytes; k += 4) words[n++] = rooms[i].at + k;
    for (pass = 0; pass < 2; pass++) {
        n = 0;
        for (i = 0; i < N_ROOMS; i++)
            for (k = 0; k < rooms[i].bytes; k += 4, n++) {
                int first = rooms[i].bytes <= LARGE_ROOM || k < 8 || k >= rooms[i].bytes - 8;
                if (first == !pass) order[m++] = n;
            }
        if (!pass) first_round = m;
    }
}
static int ReadGame(DWORD at, void *to, int n)
{
    DWORD done = 0;
    return ReadProcessMemory(game, (void *)at, to, n, &done) && done == (DWORD)n;
}
static int RightVersion(void)
{
    int i, k;
    BYTE code[5];
    for (i = 0; i < sizeof(check) / sizeof(check[0]); i++) {
        if (!ReadGame(check[i].at, code, 5)) return 0;
        for (k = 0; k < 5; k++) if (code[k] != check[i].code[k]) return 0;
    }
    return 1;
}
/* before the game's first instruction: is everything 0, as it should be? Then our marks, in the first test */
static int Prepare(void)
{
    int i;
    DWORD done, v;
    for (i = 0; i < ALL_WORDS; i++) {
        if (!ReadGame(words[i], &v, 4)) return 0;
        if (v) { Format(line, "Already before the start %08lx holds %08lx, not 0.\r\n", words[i], v); Put(line); }
        if (!breaking) {
            v = MARK + i;
            if (!WriteProcessMemory(game, (void *)words[i], &v, 4, &done) || done != 4) return 0;
        }
        now_there[i] = v;
    }
    return 1;
}

/* ---------------------------------------------------------------- the processor's four registers for watching */
static int SetThread(HANDLE thread)
{
    CONTEXT c;
    int i;
    memset(&c, 0, sizeof c);
    c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    c.Dr0 = watch[0]; c.Dr1 = watch[1]; c.Dr2 = watch[2]; c.Dr3 = watch[3];
    c.Dr7 = 0x100;
    for (i = 0; i < 4; i++) if (watch[i]) c.Dr7 |= 1 << (2 * i) | 0xf << (16 + 4 * i);         /* on; four bytes, read or written */
    return SetThreadContext(thread, &c);
}
/* running: the threads are running and must stand still for it */
static void SetAll(int running)
{
    int i;
    for (i = 0; i < n_threads; i++) {
        if (running && SuspendThread(threads[i].handle) == (DWORD)-1) continue;
        SetThread(threads[i].handle);
        if (running) ResumeThread(threads[i].handle);
    }
}
/* some systems forget the registers while a thread begins: look, and set them again */
static void CheckRegisters(void)
{
    int i;
    CONTEXT c;
    for (i = 0; i < n_threads; i++) {
        if (SuspendThread(threads[i].handle) == (DWORD)-1) continue;
        memset(&c, 0, sizeof c);
        c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (GetThreadContext(threads[i].handle, &c) && (c.Dr0 != watch[0] || c.Dr1 != watch[1] || c.Dr2 != watch[2] || c.Dr3 != watch[3])) {
            static int told;
            if (!SetThread(threads[i].handle) && !told++) Put("The processor's registers could not be set: the second test does not work on this system.\r\n");
        }
        ResumeThread(threads[i].handle);
    }
}
static void NextFour(int running)
{
    int i, n = 0;
    for (i = 0; i < 4; i++) watch[i] = 0;
    for (i = 0; i < ALL_WORDS && n < 4; i++) {
        int w = order[next_word++];
        if (next_word == first_round && !rounds_done) { Format(line, "%s  the small places and the ends of the large ones have each been watched for five seconds\r\n", Clock()); Put(line); }
        if (next_word == ALL_WORDS) {
            next_word = 0;
            rounds_done++;
            Format(line, "%s  every place has been watched for five seconds, %d times now\r\n", Clock(), rounds_done);
            Put(line);
        }
        if (!word_off[w]) watch[n++] = words[w];
    }
    SetAll(running);
}
/* in the first test the registers are free: they go to words that changed, so that the next time the instruction is known */
static void WatchToo(DWORD at)
{
    int i;
    for (i = 0; i < 4; i++) if (watch[i] == at) return;
    watch[next_free++ & 3] = at;
    SetAll(1);
}

/* ---------------------------------------------------------------- what happened */
static void Look(void)                  /* once a second: is everything as it was? */
{
    int i, r, w = 0, n;
    static DWORD now[ALL_WORDS];
    for (r = 0; r < N_ROOMS; r++) {
        n = rooms[r].bytes / 4;
        if (ReadGame(rooms[r].at, now + w, rooms[r].bytes)) {
            int seen = 0;
            for (i = w; i < w + n; i++) {
                if (now[i] == now_there[i]) continue;
                if (!seen++) {
                    changes[r]++;
                    if (changes[r] <= MAX_CHANGES) { Format(line, "%s  CHANGED: the place %lx (%d bytes; %s)\r\n", Clock(), rooms[r].at, rooms[r].bytes, rooms[r].where); Put(line); }
                    if (!breaking) WatchToo(words[i]);
                }
                if (changes[r] <= MAX_CHANGES && seen <= 16) { Format(line, "           %lx (+%ld): %08lx is now %08lx\r\n", words[i], words[i] - rooms[r].at, now_there[i], now[i]); Put(line); }
                now_there[i] = now[i];
            }
            if (seen > 16 && changes[r] <= MAX_CHANGES) { Format(line, "           and %d more words of it\r\n", seen - 16); Put(line); }
        }
        w += n;
    }
}
static void Registers(const CONTEXT *c)
{
    int i, n = 0;
    DWORD v;
    BYTE code[24];
    Format(line, "           eax %08lx ebx %08lx ecx %08lx edx %08lx esi %08lx edi %08lx ebp %08lx esp %08lx\r\n", c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    Put(line);
    if (ReadGame(c->Eip - 16, code, 24)) {
        Put("           bytes from 16 before it on:");
        for (i = 0; i < 24; i++) { Format(line, i == 16 ? " | %02x" : " %02x", code[i]); Put(line); }
        Put("\r\n");
    }
    Put("           on the stack, perhaps who called:");
    for (i = 0; i < 256 && n < 10; i++)
        if (ReadGame(c->Esp + 4 * i, &v, 4) && v >= CODE_START && v < CODE_END) { Format(line, " %lx", v); Put(line); n++; }
    Put("\r\n");
}
static HANDLE HandleOf(DWORD id)
{
    int i;
    for (i = 0; i < n_threads; i++) if (threads[i].id == id) return threads[i].handle;
    return 0;
}
/* the processor stopped: 1 if it was for one of our four words */
static int Touched(DWORD thread_id)
{
    CONTEXT c;
    HANDLE thread = HandleOf(thread_id);
    int i, k, r;
    DWORD hit;
    if (!thread) return 0;
    memset(&c, 0, sizeof c);
    c.ContextFlags = CONTEXT_FULL | CONTEXT_DEBUG_REGISTERS;
    if (!GetThreadContext(thread, &c)) return 0;
    hit = c.Dr6 & 0xf;
    if (!hit) return 0;
    for (i = 0; i < 4; i++) {
        if (!(hit & 1 << i) || !watch[i]) continue;
        for (k = 0; k < n_spots; k++) if (spots[k].eip == c.Eip && spots[k].word == watch[i]) break;
        if (k == n_spots) {
            if (n_spots == MAX_SPOTS) continue;
            spots[k].eip = c.Eip;
            spots[k].word = watch[i];
            n_spots++;
        }
        spots[k].count++;
        r = RoomOf(watch[i]);
        if (r >= 0) touches[r]++;
        if (spots[k].count <= SPOT_LINES) {
            DWORD v = 0;
            ReadGame(watch[i], &v, 4);
            Format(line, "%s  TOUCHED: %lx (%s) by the instruction that ends at %lx; it holds %08lx now\r\n", Clock(), watch[i], r >= 0 ? rooms[r].where : "no room", c.Eip, v);
            Put(line);
            Registers(&c);
        }
        if (spots[k].count == SPOT_LIMIT && !held) {
            int w;
            for (w = 0; w < ALL_WORDS; w++) if (words[w] == watch[i]) word_off[w] = 1;
            Format(line, "%s  %lx was touched %d times by the same instruction and is not watched any more\r\n", Clock(), watch[i], SPOT_LIMIT);
            Put(line);
            watch[i] = 0;
            SetAll(0);
        }
    }
    c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    GetThreadContext(thread, &c);
    c.Dr6 = 0;
    c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    SetThreadContext(thread, &c);
    return 1;
}
/* the game fails. Has it one of our marks in hand? Then it has read a place */
static void Crash(const EXCEPTION_DEBUG_INFO *e, DWORD thread_id)
{
    CONTEXT c;
    HANDLE thread = HandleOf(thread_id);
    DWORD v[6];
    int i;
    Format(line, "%s  the game %s: fault %08lx at %lx\r\n", Clock(), e->dwFirstChance ? "had a fault (it may deal with it itself)" : "CRASHED", e->ExceptionRecord.ExceptionCode, (DWORD)e->ExceptionRecord.ExceptionAddress);
    Put(line);
    memset(&c, 0, sizeof c);
    c.ContextFlags = CONTEXT_FULL;
    if (!thread || !GetThreadContext(thread, &c)) return;
    v[0] = c.Eax; v[1] = c.Ebx; v[2] = c.Ecx; v[3] = c.Edx; v[4] = c.Esi; v[5] = c.Edi;
    for (i = 0; i < 6; i++)
        if (!breaking && IS_MARK(v[i])) {
            mark_seen = 1;
            Format(line, "           it holds our mark %08lx: it has READ %lx\r\n", v[i], words[v[i] - MARK]);
            Put(line);
        }
    Registers(&c);
}

/* ---------------------------------------------------------------- the game under our eyes */
static void AddThread(DWORD id, HANDLE handle)
{
    if (n_threads == MAX_THREADS) { Put("more threads than this program can follow\r\n"); return; }
    threads[n_threads].id = id;
    threads[n_threads].handle = handle;
    n_threads++;
    if (watch[0] || watch[1] || watch[2] || watch[3]) SetThread(handle);
}
static void DropThread(DWORD id)
{
    int i;
    for (i = 0; i < n_threads; i++) if (threads[i].id == id) { threads[i] = threads[--n_threads]; return; }
}
/* 1: the game ran and has ended; 0: it could not be watched */
static int Follow(void)
{
    DEBUG_EVENT e;
    DWORD last_look = GetTickCount(), last_four = last_look, last_word = last_look, answer;
    int begun = 0, faults = 0;
    for (;;) {
        if (WaitForDebugEvent(&e, 100)) {
            answer = DBG_CONTINUE;
            switch (e.dwDebugEventCode) {
            case CREATE_PROCESS_DEBUG_EVENT:
                game = e.u.CreateProcessInfo.hProcess;
                if (e.u.CreateProcessInfo.hFile) CloseHandle(e.u.CreateProcessInfo.hFile);
                if (!RightVersion()) {
                    Put("This is another version of the game. Nothing was tested.\r\n");
                    TerminateProcess(game, 1);
                    ContinueDebugEvent(e.dwProcessId, e.dwThreadId, DBG_CONTINUE);
                    return 0;
                }
                if (!Prepare()) {
                    Put("The game's memory could not be prepared. Nothing was tested.\r\n");
                    TerminateProcess(game, 1);
                    ContinueDebugEvent(e.dwProcessId, e.dwThreadId, DBG_CONTINUE);
                    return 0;
                }
                AddThread(e.dwThreadId, e.u.CreateProcessInfo.hThread);
                if (breaking) { if (held) SetAll(0); else NextFour(0); }
                break;
            case CREATE_THREAD_DEBUG_EVENT:
                AddThread(e.dwThreadId, e.u.CreateThread.hThread);
                break;
            case EXIT_THREAD_DEBUG_EVENT:
                DropThread(e.dwThreadId);
                break;
            case LOAD_DLL_DEBUG_EVENT:
                if (e.u.LoadDll.hFile) CloseHandle(e.u.LoadDll.hFile);
                break;
            case EXIT_PROCESS_DEBUG_EVENT:
                Look();
                Format(line, "%s  the game has ended\r\n", Clock());
                Put(line);
                ContinueDebugEvent(e.dwProcessId, e.dwThreadId, DBG_CONTINUE);
                return 1;
            case EXCEPTION_DEBUG_EVENT:
                answer = (DWORD)DBG_EXCEPTION_NOT_HANDLED;
                switch (e.u.Exception.ExceptionRecord.ExceptionCode) {
                case EXCEPTION_BREAKPOINT:              /* Windows stops once by itself, before the game begins */
                    if (!begun) { begun = 1; answer = DBG_CONTINUE; if (breaking) SetAll(0); }
                    break;
                case EXCEPTION_SINGLE_STEP:
                    if (Touched(e.dwThreadId)) answer = DBG_CONTINUE;
                    break;
                case EXCEPTION_ACCESS_VIOLATION:
                case EXCEPTION_ILLEGAL_INSTRUCTION:
                case EXCEPTION_INT_DIVIDE_BY_ZERO:
                case EXCEPTION_STACK_OVERFLOW:
                    if (!e.u.Exception.dwFirstChance || faults++ < 20) Crash(&e.u.Exception, e.dwThreadId);
                    break;
                }
                break;
            }
            ContinueDebugEvent(e.dwProcessId, e.dwThreadId, answer);
        } else if (GetLastError() != ERROR_SEM_TIMEOUT) {
            Put("The connection to the game was lost.\r\n");
            return 1;
        }
        if (!begun) continue;
        if (GetTickCount() - last_look >= 1000) {
            last_look = GetTickCount();
            Look();
            if (breaking) CheckRegisters();
        }
        if (breaking && !held && GetTickCount() - last_four >= ROUND_MS) { last_four = GetTickCount(); NextFour(1); }
        if (GetTickCount() - last_word >= 300000) { last_word = GetTickCount(); Format(line, "%s  still running\r\n", Clock()); Put(line); }
    }
}

/* ---------------------------------------------------------------- the end */
static void Summary(int ran)
{
    int i, used = 0;
    DWORD s = (GetTickCount() - start_time) / 1000;
    static char text[1024];
    if (!ran) { MessageBoxA(0, "The game could not be tested. The text file rooms_watch-... in this folder says why.", "rooms_watch", MB_OK | MB_ICONWARNING); return; }
    Put("\r\nRESULT\r\n");
    for (i = 0; i < N_ROOMS; i++) {
        if (!changes[i] && !touches[i]) continue;
        used++;
        Format(line, "%lx, %d bytes (%s): changed %d times, touched %d times\r\n", rooms[i].at, rooms[i].bytes, rooms[i].where, changes[i], touches[i]);
        Put(line);
    }
    for (i = 0; i < n_spots; i++) { Format(line, "    the instruction that ends at %lx touched %lx %d times\r\n", spots[i].eip, spots[i].word, spots[i].count); Put(line); }
    Format(line, "%d of %d places were used in %lu minutes and %lu seconds. Only what was played was tested.\r\n", used, (int)N_ROOMS, s / 60, s % 60);
    Put(line);
    if (mark_seen) Put("The game crashed with one of our marks in hand: it reads a place.\r\n");
    Format(text, "%s%d of %d places were used while you played (%lu minutes).\n\nThe newest text file rooms_watch-... in this folder has the details.",
              mark_seen ? "The game crashed with one of our marks in hand: it reads a place.\n" : "", used, (int)N_ROOMS, s / 60);
    MessageBoxA(0, text, "rooms_watch", MB_OK | MB_ICONINFORMATION);
}
static const char *Skip(const char *p)          /* to the next word of the command line */
{
    if (*p == '"') { p++; while (*p && *p != '"') p++; if (*p) p++; }
    else while (*p && *p != ' ') p++;
    while (*p == ' ') p++;
    return p;
}
static int Same(const char *p, const char *word) { while (*word) if (*p++ != *word++) return 0; return *p == 0 || *p == ' '; }
static DWORD Hex(const char *p)
{
    DWORD v = 0;
    if (p[0] == '0' && p[1] == 'x') p += 2;
    for (;; p++) {
        if (*p >= '0' && *p <= '9') v = v * 16 + *p - '0';
        else if (*p >= 'a' && *p <= 'f') v = v * 16 + *p - 'a' + 10;
        else return v;
    }
}

void __cdecl start(void)
{
    const char *p = Skip(GetCommandLineA());
    static STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    SYSTEMTIME t;
    static char folder[MAX_PATH], path[MAX_PATH + 32], command[MAX_PATH + 40];
    int i, ran, bytes = 0;
    ListWords();
    if (Same(p, "/list")) {
        log_file = GetStdHandle(STD_OUTPUT_HANDLE);
        for (i = 0; i < N_ROOMS; i++) { Format(line, "%7lx %5d  %s\n", rooms[i].at, rooms[i].bytes, rooms[i].where); Put(line); bytes += rooms[i].bytes; }
        Format(line, "%d places, %d bytes, %d words; the first round has %d\n", (int)N_ROOMS, bytes, bytes / 4, first_round);
        Put(line);
        ExitProcess(bytes == 4 * ALL_WORDS ? 0 : 1);
    }
    if (Same(p, "/break")) breaking = 1;
    else if (Same(p, "/hold")) {
        breaking = held = 1;
        for (i = 0, p = Skip(p); i < 4 && *p; i++, p = Skip(p)) watch[i] = Hex(p) & ~3;
    } else if (!Same(p, "/marks")) {
        i = MessageBoxA(0, "Yes: look whether anything writes to the 53 places (do this first).\n"
                           "No: let the processor watch them, four at a time, to see also who reads them.\n"
                           "Cancel: do nothing.\n\nThe game starts afterwards. Play as you like and leave it in the normal way.", "rooms_watch: which test?", MB_YESNOCANCEL | MB_ICONQUESTION);
        if (i == IDCANCEL || !i) ExitProcess(0);
        breaking = i == IDNO;
    }
    GetModuleFileNameA(0, folder, MAX_PATH);
    for (i = lstrlenA(folder); i > 0 && folder[i - 1] != '\\'; i--) ;
    folder[i] = 0;
    Format(path, "%s%s", folder, GAME);
    if (GetFileAttributesA(path) == (DWORD)-1) {
        MessageBoxA(0, "\"SILENT HILL 4.exe\" is not here. Copy rooms_watch.exe into the folder of the game and start it there.", "rooms_watch", MB_OK | MB_ICONWARNING);
        ExitProcess(2);
    }
    GetLocalTime(&t);
    Format(command, "%srooms_watch-%04d%02d%02d-%02d%02d%02d.txt", folder, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    log_file = CreateFileA(command, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (log_file == INVALID_HANDLE_VALUE) {
        MessageBoxA(0, "No text file can be written in this folder. Move the game's folder to a place where you may write, or start rooms_watch as administrator.", "rooms_watch", MB_OK | MB_ICONWARNING);
        ExitProcess(2);
    }
    Format(line, "rooms_watch, %04d-%02d-%02d %02d:%02d. %s\r\nTimes are minutes and seconds since the game's start.\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute,
              held ? "Second test, with fixed addresses." : breaking ? "Second test: the processor watches, four words at a time." : "First test: marks in all places.");
    Put(line);
    si.cb = sizeof si;
    Format(command, "\"%s\"", path);
    SetEnvironmentVariableA("_NO_DEBUG_HEAP", "1");       /* or Windows gives a watched program slower memory with other contents than usual */
    start_time = GetTickCount();
    if (!CreateProcessA(path, command, 0, 0, FALSE, DEBUG_ONLY_THIS_PROCESS, 0, folder, &si, &pi)) {
        Format(line, "The game does not start: Windows' error %lu.\r\n", GetLastError());
        Put(line);
        Summary(0);
        ExitProcess(2);
    }
    ran = Follow();
    Summary(ran);
    CloseHandle(log_file);
    ExitProcess(0);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
