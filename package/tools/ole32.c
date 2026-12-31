/* A stand-in for the part of Windows' ole32.dll that Microsoft's C++ compiler asks for when it reads __declspec(uuid(...)) of an interface
   (ATL's atlsimpstr.h has some), and that wibo does not have: an identifier written as text, {xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx}, and
   read from such a text.
   check.py builds it with the project's own compiler, in the folder where a program is compiled. */
typedef unsigned short wchar;
typedef struct { unsigned long a; unsigned short b, c; unsigned char d[8]; } Guid;

static wchar *put(wchar *to, unsigned long value, int digits)
{
    while (digits--) *to++ = (wchar)"0123456789ABCDEF"[value >> 4 * digits & 15];
    return to;
}

int __stdcall StringFromGUID2(const Guid *guid, wchar *text, int room)
{
    int i;
    if (room < 39) return 0;
    *text++ = '{';
    text = put(text, guid->a, 8); *text++ = '-';
    text = put(text, guid->b, 4); *text++ = '-';
    text = put(text, guid->c, 4); *text++ = '-';
    for (i = 0; i < 8; i++) {
        text = put(text, guid->d[i], 2);
        if (i == 1) *text++ = '-';
    }
    *text++ = '}';
    *text = 0;
    return 39;
}

int __stdcall CLSIDFromString(const wchar *text, Guid *guid)
{
    unsigned char *to = (unsigned char *)guid;
    static const char place[16] = { 3, 2, 1, 0, 5, 4, 7, 6, 8, 9, 10, 11, 12, 13, 14, 15 };      /* the first three numbers have their low byte first */
    int digits = 0, value = 0;
    for (; *text; text++) {
        int c = *text, d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else continue;
        if (digits == 32) break;
        value = value << 4 | d;
        if (digits++ & 1) { to[place[digits / 2 - 1]] = (unsigned char)value; value = 0; }
    }
    return digits == 32 ? 0 : 0x800401F3;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
