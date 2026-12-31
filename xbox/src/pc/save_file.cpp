/* pc/save_file.cpp (folder, file and all names ours): the Xbox's saved game: the class that reads and writes its files, and behind it the functions
   for the game's C code (mc_sys.c, save_main.c, misc_option.c), which on the PS2 talked to the memory cards. Most of those fetch the one XboxSave
   object and make one call of it. xbox_save.h says how the saved game lies on the disk. There is no prototype for this file. The functions stand in
   the Xbox program's order.
   That both parts are one file, compiled with C++ exceptions (/GX) like input.cpp, is our choice between two forms that give the program's
   bytes. Certain: xbSaveWriteImage has XboxSave::close() in place of a call, and the others call XboxSave::get(). In one file that needs /GX
   (without it the compiler puts get() in place too, and 13 functions differ). The other form, tried by a checker on a copy of the tree: two
   files as on the PC (the class here, the C functions in save_data.cpp), close() defined inside the class declaration in xbox_save.h, no
   /GX; all functions matched there too. Nothing seen in the program decides between the two.

   Nothing of the PC's save_file.cpp is in the Xbox program: its SaveFile (getPath 0x407c10, open 0x407d60, openToWrite 0x407df0, read 0x407ea0,
   write 0x408030) keeps one file save\sh4.sav with an MD5 sum. The Xbox program has no MD5 code (pc/md5.cpp) and no text "sh4.sav". */
// FLAGS /GX
#include <stdio.h>
#include <string.h>
#include "xbox_save.h"
#include "xbox_save_image.h"
extern "C" {
#include "gamemain.h"                   /* LANGUAGE_... */
}

static WCHAR save_name[] = L"GAME DATA";        /* the name of the saved game in the Xbox's own menu */
static WCHAR save_pattern[] = L"GAME DATA";     /* what the name of a saved game on the disk is compared with; a ? would stand for any letter */
static XboxSave *instance;
/* the files in the folder of the saved game: a game is game_file_name, its number in two digits, file_name_end */
static const char game_file_name[] = "sh4_save_";
static const char file_name_end[] = ".dat";
static const char system_file_name[] = "sh4_common.dat";
static const char image_file_name[] = "saveimage.xbx";

/* Forgets the name of the saved game and of the file, and closes the file.
   MATCH: memset for the one and a loop for the other; the program has `rep stosd` for the first and eight stores for the second (with
   memset for both 22 functions differ, for the compiler then has reset() inside them).
   BUG (original): the handle is not cleared afterwards, and one of INVALID_HANDLE_VALUE (a file that could not be opened) is closed too.
   Whether the player notices is not known. */
// XBOX 0x00015360
void XboxSave::reset()
{
    int i;

    memset(name, 0, sizeof name);
    for (i = 0; i < SAVE_FILE_NAME_SIZE; i++) file_name[i] = 0;
    if (handle) CloseHandle(handle);
}

/* Leaves the game for the page of the Xbox's own menu where the player can delete things, with the number of blocks the game needs.
   Does not come back if that works. */
// XBOX 0x000153b0
BOOL XboxSave::leaveToFreeBlocks(DWORD blocks)
{
    LaunchData launch;
    BOOL rtv = TRUE;

    launch.page = LAUNCH_FREE_BLOCKS;
    launch.unknown = 0;
    launch.drive = SAVE_DRIVE;
    launch.blocks = blocks;
    if (FAILED(XLaunchNewImageA(NULL, &launch))) rtv = FALSE;
    return rtv;
}

/* The room on a drive, in blocks (clusters), each number rounded up. */
// XBOX 0x00015410
BOOL XboxSave::getBlocks(char drive, DWORD *free_for_game, DWORD *total, DWORD *free)
{
    char root[4] = "X:\\";
    ULARGE_INTEGER bytes_for_game, bytes_total, bytes_free;
    BOOL rtv = FALSE;

    root[0] = drive;
    if (GetDiskFreeSpaceExA(root, &bytes_for_game, &bytes_total, &bytes_free)) {
        DWORD cluster = XGetDiskClusterSizeA(root);

        *free_for_game = (bytes_for_game.QuadPart + (cluster - 1)) / cluster;
        *total = (bytes_total.QuadPart + (cluster - 1)) / cluster;
        *free = (bytes_free.QuadPart + (cluster - 1)) / cluster;
        rtv = TRUE;
    }
    return rtv;
}

// XBOX 0x000154d0
BOOL XboxSave::openToWrite()
{
    char path[MAX_PATH + SAVE_FILE_NAME_SIZE];
    BOOL rtv = TRUE;

    strcpy(path, folder);
    strcat(path, file_name);
    handle = CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

/* Opens the file of the picture for the Xbox's own menu, to write it. */
// XBOX 0x00015570
BOOL XboxSave::openImage()
{
    char path[MAX_PATH + SAVE_FILE_NAME_SIZE];
    BOOL rtv = TRUE;

    strcpy(path, folder);
    strcat(path, image_file_name);
    handle = CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

// XBOX 0x00015610
BOOL XboxSave::write(const void *data, DWORD size)
{
    BOOL rtv = TRUE;
    DWORD n;

    if (!WriteFile(handle, data, size, &n, NULL) || size != n) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

// XBOX 0x00015660
BOOL XboxSave::writeSignature()
{
    BOOL rtv = TRUE;
    DWORD n;

    if (!WriteFile(handle, signature, sizeof signature, &n, NULL) || n != sizeof signature) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

// XBOX 0x000156b0
BOOL XboxSave::close()
{
    if (handle != INVALID_HANDLE_VALUE) {
        CloseHandle(handle);
        return TRUE;
    }
    reset();
    return FALSE;
}

// XBOX 0x000156d0
BOOL XboxSave::openToRead()
{
    char path[MAX_PATH + SAVE_FILE_NAME_SIZE];
    BOOL rtv = TRUE;

    strcpy(path, folder);
    strcat(path, file_name);
    handle = CreateFileA(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

// XBOX 0x00015770
BOOL XboxSave::read(void *data, DWORD size)
{
    BOOL rtv = TRUE;
    DWORD n;

    if (!ReadFile(handle, data, size, &n, NULL) || size != n) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

/* Returns what DeleteFileA says: not 0 if the file is gone.
   MATCH: `rtv = FALSE` changes nothing, for rtv is 0 there. But the program sets the result to 0 again behind the call of reset(), and all sister
   functions have this line. */
// XBOX 0x000157c0
BOOL XboxSave::deleteFile()
{
    char path[MAX_PATH + SAVE_FILE_NAME_SIZE];
    BOOL rtv;

    strcpy(path, folder);
    strcat(path, file_name);
    rtv = DeleteFileA(path);
    if (!rtv) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

// XBOX 0x00015830
BOOL XboxSave::readSignature()
{
    BOOL rtv = TRUE;
    DWORD n;

    if (!ReadFile(handle, file_signature, sizeof file_signature, &n, NULL) || n != sizeof file_signature) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

/* Returns 1 if the signature made from the data is the one read from the file. */
// XBOX 0x00015880
BOOL XboxSave::signatureFits()
{
    BOOL rtv = TRUE;

    if (memcmp(signature, file_signature, sizeof signature) != 0) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

/* Returns 1 if the name of a saved game found on the disk is the game's. */
// XBOX 0x000158b0
BOOL XboxSave::nameFits(const WCHAR *found)
{
    int i = 0;
    int n = wcslen(found);

    if (n != (int)wcslen(save_pattern)) return FALSE;
    for (; i < n; i++) {
        if (found[i] != save_pattern[i] && save_pattern[i] != '?') return FALSE;
    }
    return TRUE;
}

/* Says which file the next open or delete means: the system data, or the saved game `no` (0 to 29). */
// XBOX 0x00015910
BOOL XboxSave::setFileName(int kind, int no)
{
    char number[8];
    char game[SAVE_FILE_NAME_SIZE];

    strcpy(game, game_file_name);
    sprintf(number, "%02d", no);
    strcat(game, number);
    strcat(game, file_name_end);
    if (kind == SAVE_KIND_SYSTEM) strcpy(file_name, system_file_name);
    else strcpy(file_name, game);
    return TRUE;
}

// XBOX 0x00015a00
XboxSave::XboxSave()
{
    int i;

    handle = NULL;
    for (i = 0; i < MAX_PATH; i++) folder[i] = 0;
    reset();
}

// XBOX 0x00015a70
XboxSave *XboxSave::get()
{
    if (!instance) instance = new XboxSave;
    return instance;
}

/* Lists the names of the saved games on a drive that are the game's. max_names is not looked at: every name that fits is written.
   Returns 0 if there is no saved game at all on the drive, or if the search cannot be closed. */
// XBOX 0x00015aa0
BOOL XboxSave::findSavedGames(char drive, WCHAR (*names)[SAVE_NAME_SIZE], int *n_names, int max_names)
{
    char root[4] = "X:\\";
    SavedGameFound found;
    HANDLE search;
    BOOL rtv = FALSE;
    int n;

    *n_names = 0;
    root[0] = drive;
    search = XFindFirstSaveGame(root, &found);
    if (search != INVALID_HANDLE_VALUE) {
        n = 0;
        do {
            if (nameFits(found.name)) {
                wcscpy(names[n], found.name);
                n++;
            }
        } while (XFindNextSaveGame(search, &found));
        *n_names = n;
        if (XFindClose(search)) rtv = TRUE;
    }
    return rtv;
}

/* Makes the saved game "GAME DATA" on the drive, or opens it if it is there. */
// XBOX 0x00015b70
BOOL XboxSave::createSavedGame(char drive)
{
    BOOL rtv = TRUE;
    char root[4] = "X:\\";

    wcscpy(name, save_name);
    root[0] = drive;
    if (XCreateSaveGame(root, name, OPEN_ALWAYS, 1, folder, MAX_PATH) != ERROR_SUCCESS) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

// XBOX 0x00015bd0
BOOL XboxSave::writeImage()
{
    BOOL rtv = TRUE;
    DWORD n;

    if (!WriteFile(handle, save_image, sizeof save_image, &n, NULL) || n != sizeof save_image) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

/* Makes the signature of the data. */
// XBOX 0x00015c20
BOOL XboxSave::sign(const void *data, DWORD size)
{
    BOOL rtv = FALSE;
    HANDLE h = XCalculateSignatureBegin(0);

    if (h != INVALID_HANDLE_VALUE && !FAILED(XCalculateSignatureUpdate(h, (const BYTE *)data, size))
        && !FAILED(XCalculateSignatureEnd(h, signature))) rtv = TRUE;
    else reset();
    return rtv;
}

/* Opens a saved game that is on the drive. */
// XBOX 0x00015c80
BOOL XboxSave::openSavedGame(char drive, const WCHAR *saved_game)
{
    BOOL rtv = TRUE;
    char root[4] = "X:\\";

    if (saved_game) wcscpy(name, saved_game);
    else wcscpy(name, save_name);
    root[0] = drive;
    if (XCreateSaveGame(root, name, OPEN_EXISTING, 0, folder, MAX_PATH) != ERROR_SUCCESS) {
        reset();
        rtv = FALSE;
    }
    return rtv;
}

/* Reads one file of the opened saved game. It must be as long as the data and the signature, and the signature must fit. */
// XBOX 0x00015cf0
BOOL XboxSave::readFile(int kind, int no, void *data, DWORD size)
{
    setFileName(kind, no);
    if (!openToRead()) return FALSE;
    if (GetFileSize(handle, NULL) != size + SIGNATURE_SIZE) {
        reset();
        return FALSE;
    }
    if (!read(data, size)) return FALSE;
    if (!readSignature()) return FALSE;
    if (!sign(data, size)) return FALSE;
    if (!signatureFits()) return FALSE;
    if (!close()) return FALSE;
    return TRUE;
}

/* Writes one file of the opened saved game: the data, then its signature. */
// XBOX 0x00015d90
BOOL XboxSave::writeFile(int kind, int no, void *data, DWORD size)
{
    setFileName(kind, no);
    if (!openToWrite()) return FALSE;
    if (!write(data, size)) return FALSE;
    if (!sign(data, size)) return FALSE;
    if (!writeSignature()) return FALSE;
    if (!close()) return FALSE;
    return TRUE;
}

/* Returns 1 if drive U: has the saved game "GAME DATA".
   The list has room for one name; findSavedGames would write more if more saved games had that name. */
// XBOX 0x00015e00
BOOL XboxSave::savedGameExists()
{
    int n;
    WCHAR names[1][SAVE_NAME_SIZE];
    WCHAR wanted[SAVE_NAME_SIZE];
    int i;

    wcscpy(wanted, save_name);
    if (findSavedGames(SAVE_DRIVE, names, &n, -1)) {
        for (i = 0; i < n; i++) {
            if (wcscmp(names[i], wanted) == 0) return TRUE;
        }
    }
    return FALSE;
}

/* Returns 1 if there is a file for the saved game `no`. */
// XBOX 0x00015e80
BOOL XboxSave::slotExists(int no)
{
    if (!openSavedGame('u', NULL)) return FALSE;
    setFileName(SAVE_KIND_GAME, no);
    if (!openToRead()) return FALSE;
    close();
    return TRUE;
}

// XBOX 0x00015f10
BOOL XboxSave::anySlotExists()
{
    int i;

    if (openSavedGame('u', NULL)) {
        for (i = 0; i < N_SAVE_SLOTS; i++) {
            setFileName(SAVE_KIND_GAME, i);
            if (openToRead()) {
                close();
                return TRUE;
            }
        }
    }
    return FALSE;
}

/* Returns 1 if there is a file with the system data. */
// XBOX 0x00015fb0
BOOL XboxSave::systemDataExists()
{
    if (!openSavedGame('u', NULL)) return FALSE;
    setFileName(SAVE_KIND_SYSTEM, 0);
    if (!openToRead()) return FALSE;
    close();
    return TRUE;
}

/* ---------------------------------------------------------------- for the game's C code
   The names are the PC source's, where the same calls stand in the game's code, but for four that would be wrong here: xbSaveCreate (on the PC
   xbSaveCheckDrive), xbSaveWriteImage (xbSaveVerify), xbSaveExists (xbSaveHasDrive), saveSystemDataExists (saveMakeFile). Each says what it does. */

/* Makes the saved game on the drive, or opens it. */
// XBOX 0x00016040 PC 0x0044bdd0
int xbSaveCreate(int drive)
{
    XboxSave *save = XboxSave::get();

    return save->createSavedGame(drive);
}

/* Opens a saved game that is on the drive. name: the address of its name as a number; the game always gives 0, for "GAME DATA". */
// XBOX 0x00016060 PC 0x004089d0
int xbSaveOpen(int drive, int name)
{
    XboxSave *save = XboxSave::get();

    return save->openSavedGame(drive, (const WCHAR *)name);
}

/* The room on the drive in blocks. */
// XBOX 0x00016080 PC 0x0044bdd0
int xbSaveGetBlocks(int drive, int *a, int *b, unsigned int *free)
{
    XboxSave *save = XboxSave::get();

    return save->getBlocks(drive, (DWORD *)a, (DWORD *)b, (DWORD *)free);
}

/* Leaves the game for the Xbox's own menu, where the player can make room. Only the Xbox has this function: the game calls it through
   xbSaveMakeRoom (mc_sys.c), which is the one the PC source has too. */
// XBOX 0x000160b0
int xbSaveLeaveToFreeBlocks(int blocks)
{
    XboxSave *save = XboxSave::get();

    return save->leaveToFreeBlocks(blocks);
}

// XBOX 0x000160d0 PC 0x00408920
int saveRead(int kind, int no, void *data, int size)
{
    XboxSave *save = XboxSave::get();

    return save->readFile(kind, no, data, size);
}

// XBOX 0x00016100 PC 0x00408960
int saveWrite(int kind, int no, void *data, int size)
{
    XboxSave *save = XboxSave::get();

    return save->writeFile(kind, no, data, size);
}

/* Deletes the file of the system data or of a saved game. */
// XBOX 0x00016130 PC 0x004089a0
int saveDelete(int kind, int no)
{
    XboxSave *save = XboxSave::get();

    save->setFileName(kind, no);
    if (!save->deleteFile()) return 0;
    return 1;
}

/* Writes the picture that the Xbox's own menu shows beside the saved game. */
// XBOX 0x00016160 PC 0x0044bdd0
int xbSaveWriteImage(void)
{
    XboxSave *save = XboxSave::get();

    if (!save->openImage()) return 0;
    if (!save->writeImage()) return 0;
    return save->close();
}

/* Returns 1 if the drive has the game's saved game. */
// XBOX 0x000161b0 PC 0x0044bdd0
int xbSaveExists(void) { return XboxSave::get()->savedGameExists(); }

// XBOX 0x000161c0 PC 0x004089b0
int saveIsUsed(int no)
{
    XboxSave *save = XboxSave::get();

    return save->slotExists(no);
}

// XBOX 0x000161e0 PC 0x004089c0
int saveIsAnyUsed(void) { return XboxSave::get()->anySlotExists(); }

/* Returns 1 if the saved game has a file with the system data, and makes nothing. The PC's saveMakeFile makes an empty save file if there is none. */
// XBOX 0x000161f0 PC 0x004089d0
int saveSystemDataExists(void) { return XboxSave::get()->systemDataExists(); }

/* The language the console is set to, as the game counts languages (LANGUAGE_... in gamemain.h): 0 Japanese, 1 English, 6 Korean; any other setting
   gives English. The Xbox program really fetches the XboxSave object first (0x16200) and does nothing with it. */
// XBOX 0x00016200
int xboxLanguageGet(void)
{
    XboxSave *save = XboxSave::get();

    switch (XGetLanguage()) {
    case CONSOLE_ENGLISH: return LANGUAGE_ENGLISH;
    case CONSOLE_JAPANESE: return LANGUAGE_JAPANESE;
    case CONSOLE_KOREAN: return LANGUAGE_KOREAN;
    }
    return LANGUAGE_ENGLISH;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
