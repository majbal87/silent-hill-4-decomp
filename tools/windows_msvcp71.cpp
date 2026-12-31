/* A stand-in for Microsoft's msvcp71.dll, with only the eleven functions that the C++ compiler 7.1 asks for: its class for texts, as the headers of that compiler
   lay it out in memory (toolchain/msvc7.1/Include/xstring). tools/windows.py builds it with the compiler of 2002; on a Mac wibo has functions of its own for these. */
typedef unsigned int size_t;
extern "C" { void *__cdecl memcpy(void *, const void *, size_t); void *__cdecl memmove(void *, const void *, size_t); void __cdecl abort(void); }
void *__cdecl operator new(size_t); void __cdecl operator delete(void *);
#define DLL __declspec(dllexport)
namespace std {
template<class E> struct char_traits {
    static DLL E *__cdecl copy(E *to, const E *from, size_t n);
    static DLL E *__cdecl move(E *to, const E *from, size_t n);
    static DLL int __cdecl compare(const E *a, const E *b, size_t n);
};
template<> DLL unsigned short *__cdecl char_traits<unsigned short>::copy(unsigned short *to, const unsigned short *from, size_t n) { return (unsigned short *)memcpy(to, from, n * 2); }
template<> DLL unsigned short *__cdecl char_traits<unsigned short>::move(unsigned short *to, const unsigned short *from, size_t n) { return (unsigned short *)memmove(to, from, n * 2); }
template<> DLL int __cdecl char_traits<unsigned short>::compare(const unsigned short *a, const unsigned short *b, size_t n)
{
    for (; n; n--, a++, b++) if (*a != *b) return *a < *b ? -1 : 1;
    return 0;
}
template<class E> class allocator {};
class _String_base {
public:
    DLL void _Xlen() const;     /* the original throws an error; the compiler never gets here with a source that it can read */
    DLL void _Xran() const;
};
void _String_base::_Xlen() const { abort(); }
void _String_base::_Xran() const { abort(); }
template<class E, class T, class A> class basic_string : public _String_base {
    int alval; union { E buf[16 / sizeof(E)]; E *ptr; } bx; size_t mysize, myres;
    enum { SMALL = 16 / sizeof(E) };
    E *at() { return myres >= SMALL ? bx.ptr : bx.buf; }
    static size_t length(const E *p) { size_t n = 0; while (p[n]) n++; return n; }
    void add(const E *p, size_t n)
    {
        size_t all = mysize + n;
        if (all > myres) {
            size_t room = all | (SMALL - 1); E *q;
            if (room < myres + myres / 2) room = myres + myres / 2;
            q = (E *)operator new((room + 1) * sizeof(E)); memcpy(q, at(), mysize * sizeof(E)); memcpy(q + mysize, p, n * sizeof(E));     /* p may lie in the old text */
            if (myres >= SMALL) operator delete(bx.ptr);
            bx.ptr = q; myres = room;
        } else memmove(at() + mysize, p, n * sizeof(E));
        mysize = all; at()[all] = 0;
    }
    void empty() { mysize = 0; myres = SMALL - 1; bx.buf[0] = 0; }
public:
    DLL basic_string(const E *p) { empty(); add(p, length(p)); }
    DLL basic_string(const basic_string &s) { empty(); add(((basic_string &)s).at(), s.mysize); }
    DLL ~basic_string() { if (myres >= SMALL) operator delete(bx.ptr); empty(); }
    DLL basic_string &append(const E *p) { add(p, length(p)); return *this; }
};
template class basic_string<char, char_traits<char>, allocator<char> >;
template class basic_string<unsigned short, char_traits<unsigned short>, allocator<unsigned short> >;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
