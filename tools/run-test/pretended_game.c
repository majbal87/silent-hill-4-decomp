/* A pretended game, to test rooms_watch.c without Windows: `python3 -I tools/run-test/build.py --test` links this in place of the functions of
   Windows that watch another program, and runs the result under wibo. The game's memory is an array here, and what happens to it is a list of
   events by number: a place is written, a thread touches what is watched, the processor's registers are forgotten, the game crashes with a mark
   in hand, it ends. It says so when rooms_watch does something it must not: a wrong answer to an event, or a thread left standing.
   This tests rooms_watch's own steps, not that Windows behaves as pretended here. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define FROM 0x400000
#define SIZE 0x1000000
#define MEMORY(at) ((DWORD *)(memory + (at) - FROM))
#define THREAD_1 ((HANDLE)101)
#define THREAD_2 ((HANDLE)102)
#define CONTEXT_OF(thread) threads[(int)(thread) - 101]
#define ROOM_LARGE (0x13d29f8 + 0x100)
#define ROOM_SMALL 0x6e8dec

static char *memory;
static CONTEXT threads[2];
static DWORD ticks = 1000;                      /* the clock */
static int event_no, standing, open_event;
static DWORD right_answer;

static void Say(const char *text)
{
    DWORD n;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, lstrlenA(text), &n, 0);
}
static void Code(DWORD at, BYTE a, BYTE b, BYTE c, BYTE d, BYTE e)
{
    BYTE *p = (BYTE *)MEMORY(at);
    p[0] = a; p[1] = b; p[2] = c; p[3] = d; p[4] = e;
}

DWORD WINAPI GetTickCount(void) { return ticks; }
DWORD WINAPI GetFileAttributesA(LPCSTR path) { return FILE_ATTRIBUTE_ARCHIVE; }
BOOL WINAPI CreateProcessA(LPCSTR path, LPSTR command, LPSECURITY_ATTRIBUTES a, LPSECURITY_ATTRIBUTES b, BOOL inherit, DWORD flags, LPVOID env, LPCSTR folder,
    LPSTARTUPINFOA start, LPPROCESS_INFORMATION info)
{
    memory = VirtualAlloc(0, SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    Code(0x555bf8, 0xbf, 0x48, 0x6d, 0x23, 0x01);
    Code(0x4fb4ce, 0xbb, 0x18, 0xc1, 0x07, 0x01);
    Code(0x40345f, 0xbe, 0xc4, 0x8d, 0x6e, 0x00);
    *MEMORY(0x1092250) = 7;                     /* a room that is not empty before the start */
    return flags == DEBUG_ONLY_THIS_PROCESS;
}
static BOOL Copy(char *to, const char *from, DWORD at, DWORD n, DWORD *done)
{
    if (at < FROM || at + n > FROM + SIZE) return FALSE;
    for (*done = n; n; n--) *to++ = *from++;
    return TRUE;
}
BOOL WINAPI ReadProcessMemory(HANDLE process, LPCVOID at, LPVOID to, DWORD n, LPDWORD done) { return Copy(to, (char *)MEMORY((DWORD)at), (DWORD)at, n, done); }
BOOL WINAPI WriteProcessMemory(HANDLE process, LPVOID at, LPVOID from, DWORD n, LPDWORD done) { return Copy((char *)MEMORY((DWORD)at), from, (DWORD)at, n, done); }
BOOL WINAPI TerminateProcess(HANDLE process, UINT code) { Say("FAULT: the game was stopped\n"); return TRUE; }
DWORD WINAPI SuspendThread(HANDLE thread) { standing++; return 0; }
DWORD WINAPI ResumeThread(HANDLE thread) { standing--; return 1; }
BOOL WINAPI GetThreadContext(HANDLE thread, LPCONTEXT c)
{
    DWORD flags = c->ContextFlags;
    *c = CONTEXT_OF(thread);
    c->ContextFlags = flags;
    return TRUE;
}
BOOL WINAPI SetThreadContext(HANDLE thread, const CONTEXT *c)
{
    CONTEXT *t = &CONTEXT_OF(thread);
    if (c->ContextFlags != CONTEXT_DEBUG_REGISTERS) Say("FAULT: more than the registers for watching was set\n");
    t->Dr0 = c->Dr0; t->Dr1 = c->Dr1; t->Dr2 = c->Dr2; t->Dr3 = c->Dr3; t->Dr6 = c->Dr6; t->Dr7 = c->Dr7;
    return TRUE;
}
BOOL WINAPI ContinueDebugEvent(DWORD process, DWORD thread, DWORD answer)
{
    open_event = 0;
    if (answer != right_answer) Say("FAULT: a wrong answer to an event\n");
    if (standing) Say("FAULT: a thread was left standing\n");
    return TRUE;
}
static void Fault(DEBUG_EVENT *e, DWORD code, DWORD at)
{
    e->dwDebugEventCode = EXCEPTION_DEBUG_EVENT;
    e->u.Exception.ExceptionRecord.ExceptionCode = code;
    e->u.Exception.ExceptionRecord.ExceptionAddress = (PVOID)at;
}
BOOL WINAPI WaitForDebugEvent(LPDEBUG_EVENT e, DWORD ms)
{
    static DWORD often;                         /* what the first thread touches again and again */
    CONTEXT *one = &threads[0], *two = &threads[1];
    char *p = (char *)e;
    int i;
    for (i = 0; i < sizeof(*e); i++) p[i] = 0;
    if (open_event) Say("FAULT: an event was not answered\n");
    if (standing) Say("FAULT: a thread was left standing\n");
    e->dwProcessId = 1;
    e->dwThreadId = 11;
    right_answer = DBG_CONTINUE;
    open_event = 1;
    ticks += 20;
    event_no++;
    if (event_no == 1) {
        e->dwDebugEventCode = CREATE_PROCESS_DEBUG_EVENT;
        e->u.CreateProcessInfo.hProcess = (HANDLE)5;
        e->u.CreateProcessInfo.hThread = THREAD_1;
    } else if (event_no == 2) {
        e->dwDebugEventCode = LOAD_DLL_DEBUG_EVENT;
        one->Dr0 = 0;                           /* as some systems do while a program begins */
    } else if (event_no == 3) {
        Fault(e, EXCEPTION_BREAKPOINT, 0x77000000);
    } else if (event_no == 4) {
        e->dwDebugEventCode = CREATE_THREAD_DEBUG_EVENT;
        e->dwThreadId = 12;
        e->u.CreateThread.hThread = THREAD_2;
    } else if (event_no >= 90 && event_no < 94) {               /* the second thread writes to the first watched place */
        if (!two->Dr0) Say("FAULT: nothing is watched\n");
        else *MEMORY(two->Dr0) = 0x77;
        two->Dr6 = 1;
        two->Eip = 0x4fb4d3;
        two->Esp = 0x700000;
        *MEMORY(0x700008) = 0x4fbb99;           /* a return address on its stack */
        e->dwThreadId = 12;
        Fault(e, EXCEPTION_SINGLE_STEP, 0x4fb4d3);
    } else if (event_no == 95) {                                /* a stop that is not ours */
        one->Dr6 = 0;
        Fault(e, EXCEPTION_SINGLE_STEP, 0x500000);
        right_answer = (DWORD)DBG_EXCEPTION_NOT_HANDLED;
    } else if (event_no == 100) {                               /* a crash with the mark of 6e8dc0 in eax */
        one->Eax = 0xc5000003;
        one->Eip = 0x500000;
        Fault(e, EXCEPTION_ACCESS_VIOLATION, 0x500000);
        right_answer = (DWORD)DBG_EXCEPTION_NOT_HANDLED;
    } else if (event_no == 101) {
        e->dwDebugEventCode = EXIT_THREAD_DEBUG_EVENT;
        e->dwThreadId = 12;
    } else if (event_no == 3000) {
        e->dwDebugEventCode = EXIT_PROCESS_DEBUG_EVENT;
    } else if (event_no > 200 && event_no < 700 && event_no % 2 && one->Dr1 && (!often || often == one->Dr1)) {       /* more than 200 times the same */
        often = one->Dr1;
        one->Dr6 = 2;
        one->Eip = 0x4fb4f0;
        ticks -= 20;
        Fault(e, EXCEPTION_SINGLE_STEP, 0x4fb4f0);
    } else {                                                    /* nothing for a while; the game goes on */
        if (event_no == 30) *MEMORY(ROOM_LARGE) = 0x12345678;
        if (event_no == 60) { *MEMORY(ROOM_LARGE) = 0x11; *MEMORY(ROOM_SMALL) = 1; }
        if (event_no > 200 && event_no < 700) ticks -= 19;      /* so that the 200 touches fall into five seconds */
        else ticks += 100;
        open_event = 0;
        SetLastError(ERROR_SEM_TIMEOUT);
        return FALSE;
    }
    return TRUE;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
