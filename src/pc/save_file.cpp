/* pc/save_file.cpp (folder, file and all names ours): the file save\sh4.sav. There is no prototype for this file. */
// FLAGS /GX
/* /GX: the game's functions with an MD5 object have the frame that destroys it when an exception comes through. */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <sys/stat.h>
#include "pc_save.h"
#include "pc_md5.h"

// PC 0x00407c10
void SaveFile::getPath(char *path)
{
    char program[MAX_PATH] = "";
    char drive[4] = "";
    char folder[MAX_PATH] = "";

    GetModuleFileNameA(NULL, program, MAX_PATH);
    _splitpath(program, drive, folder, NULL, NULL);
    strcpy(path, drive);
    strcat(path, folder);
    strcat(path, "save\\");
    if (_access(path, 0)) CreateDirectoryA(path, NULL);
    strcat(path, "sh4.sav");
}

// PC 0x00407d60
int SaveFile::open(DWORD access, DWORD how)
{
    char path[MAX_PATH] = "";
    getPath(path);
    handle = CreateFileA(path, access, access == GENERIC_READ ? FILE_SHARE_READ : 0, NULL, how, 0, NULL);
    return handle != INVALID_HANDLE_VALUE;
}

/* If the file is write-protected, the protection is taken away. */
// PC 0x00407df0
int SaveFile::openToWrite()
{
    int opened = open(GENERIC_READ | GENERIC_WRITE, CREATE_ALWAYS);

    if (GetLastError() == ERROR_ACCESS_DENIED) {
        char path[MAX_PATH] = "";
        getPath(path);
        _chmod(path, _S_IWRITE);
        return open(GENERIC_READ | GENERIC_WRITE, CREATE_ALWAYS);
    }
    return opened;
}

// PC 0x00407ea0
int SaveFile::read(SaveFileData *data)
{
    if (!open(GENERIC_READ, OPEN_EXISTING)) return 0;
    DWORD n = 0;
    DWORD size = GetFileSize(handle, &n);
    if (size > sizeof(SaveFileData)) size = sizeof(SaveFileData);
    n = 0;
    if (ReadFile(handle, data, size, &n, NULL)) {
        close();
        if (data->version == SAVE_FILE_VERSION_OLD || data->version == SAVE_FILE_VERSION_OLD2) return 1;
        if (data->version == SAVE_FILE_VERSION) {
            MD5 md5;
            char sum[16] = "";
            md5.init();
            md5.update(data, offsetof(SaveFileData, sum));
            md5.final((u8 *)sum);
            if (memcmp(data->sum, sum, sizeof sum) != 0) {
                memset(data, 0, sizeof(SaveFileData));
                return 0;
            }
            return 1;
        }
        memset(data, 0, sizeof(SaveFileData));
    }
    return 0;
}

// PC 0x00408030
int SaveFile::write(SaveFileData *data)
{
    data->version = SAVE_FILE_VERSION;
    if (!openToWrite()) return 0;
    MD5 md5;
    md5.init();
    md5.update(data, offsetof(SaveFileData, sum));
    md5.final((u8 *)data->sum);
    DWORD n = 0;
    if (!WriteFile(handle, data, sizeof(SaveFileData), &n, NULL)) return 0;
    close();
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
