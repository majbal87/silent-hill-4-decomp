/* A part of every program that tools/xbox/link/free.py makes; it is no part of the game.
   C++ files can have global objects that must be made before main begins (the game has two: sound_engine and player). The compiler puts the address of a small function for each into the list
   .CRT$XCU, and the C library calls the functions of such a list at the start. Its own list stands in Microsoft's part of the program, which stays as it is, and has room for the game's two.
   So free.py puts free_start into the first of these two places and nothing into the second; free_start calls the functions of the new program's list, however many there are. */
typedef void(__cdecl *Start)(void);
#pragma data_seg(".CRT$XCA")
static Start first = 0;         /* the linker sorts the parts of the list by their names: A, U, Z */
#pragma data_seg(".CRT$XCZ")
static Start last = 0;
#pragma data_seg()

static void __cdecl start_all(void)
{
    Start *p;

    for (p = &first; p < &last; p++) {
        if (*p) (*p)();
    }
}

/* Before it returns it leaves three numbers on the stack, where the original's start leaves the same. The game takes the seed of its random numbers from there: ColdInit (main.c) reads two
   variables that nothing has set (sceCdReadClock in ps2_sys.c says more). In the original they hold what the last function of the list had there, the address of the end code of `player`
   (0x17f150) and the one that its call returns to (0x17f134). So the original begins with the same random numbers each time. Here these functions stand elsewhere, and the numbers would be
   others after every change of the source. */
__declspec(naked) void __cdecl free_start(void)
{
    __asm {
        call start_all
        push 17f150h
        push 17f134h
        push 17f150h
        add esp, 12
        ret
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
