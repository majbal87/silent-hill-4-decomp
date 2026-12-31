/* A stand-in for Windows' RPCRT4.dll, built by whole.py for links with /DEBUG. The linker's PDB writer wants one function of it: a new
   identifier for the debug data. wibo has none; this one hands out the identifier of the game's own debug record (GAME_ID is put in by
   whole.py from the game's bytes at 0x5d2a90), so those 16 bytes are taken from the original, not made. */
long __stdcall UuidCreate(unsigned char *g) {
    static const unsigned char id[16] = {GAME_ID};
    int i; for (i = 0; i < 16; i++) g[i] = id[i];
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
