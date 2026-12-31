/* pc/resource_cache.cpp: the lists of the Direct3D textures, index buffers and vertex buffers.

   All of them but a film's two pictures (movie.cpp) are made by the three cacheCreate... functions and remembered here together with the PLACE of the
   game's pointer to it. That serves two ends:
   - Direct3D: before the device is reset everything in the default pool must be released (cacheReleaseAll), and at the end everything (cacheEnd).
   - the game's own memory: the pointers to a loaded file's resources stand inside the file's data. When the file reader moves or gives up
     a piece of memory (sf_fileread.c: sfFileMove, sfFileDelete, sfFileFlush, ReallocateCache), the four pcTexture... functions correct the
     remembered places or release the resources whose pointers are gone. They repeat what the file reader does with its own table
     (MoveBucketValue and its neighbors in sf_fileread.c).
   Each kind has two lists: `file...` for resources that belong to loaded files (keep = 0) and `lasting...` for the game's own (keep = 1).

   The lists are std::map, so most of this file's code in the game comes out of the compiler's own headers, not out of the lines below. match.py checks
   only the functions with a `// PC` line; for the others, and for the `// PCT` lines, there is tools/prove_templates.py (docs/evidence.md). */
// FLAGS /GX
#include <map>
#include <d3d8.h>
extern "C" {
#include "pc_d3d.h"
#include "sys_apps.h"
}

/* STAND-IN: these two of Microsoft's functions report a text that is too long or a position past its end. In the game they do nothing, so
   Konami must have defined them empty somewhere. The only texts here are those inside the map's two exceptions. */
void std::_String_base::_Xlen() const {}
void std::_String_base::_Xran() const {}

/* the memory pool a resource lives in: only those in D3DPOOL_DEFAULT are lost when the device is reset */
inline D3DPOOL resourcePool(IDirect3DTexture8 *texture)
{
    D3DSURFACE_DESC desc;
    texture->GetLevelDesc(0, &desc);
    return desc.Pool;
}

inline D3DPOOL resourcePool(IDirect3DIndexBuffer8 *buffer)
{
    D3DINDEXBUFFER_DESC desc;
    buffer->GetDesc(&desc);
    return desc.Pool;
}

inline D3DPOOL resourcePool(IDirect3DVertexBuffer8 *buffer)
{
    D3DVERTEXBUFFER_DESC desc;
    buffer->GetDesc(&desc);
    return desc.Pool;
}

/* One list: for every resource, the place of the game's pointer to it. Where the three kinds give identical code the linker kept one copy;
   the `// PCT` lines name the kinds only where the game has three. */
template <class T>
class ResourceList {
public:
    typedef std::map<T *, T **> Map;
    Map map;                            /* 00 the resource -> where the game's pointer to it stands */
    typename Map::iterator it;          /* 0c every walk through the list uses this one */
                                        /* 0x10 bytes */

    // PCT 0x00417770 ResourceList: all
    // PCT ~ResourceList: IDirect3DTexture8 0x004177b0, IDirect3DIndexBuffer8 0x004177e0, IDirect3DVertexBuffer8 0x00417810

    /* the pair is Map::value_type: clang wants `typename` before that name here, and the compiler of 2002 refuses it */
    void add(T **place) { map.insert(std::pair<T *const, T **>(*place, place)); }

    /* Gives the resource back to Direct3D and forgets it. Returns what Release() returned, or 0 if the list does not have it. */
    int release(T *resource)
    {
        int left = 0;
        it = map.find(resource);
        if (it != map.end()) {
            left = it->first->Release();
            map.erase(it);
        }
        return left;
    }

    /* `size` bytes of memory were copied from `from` to `to`: the pointers in them stand at the new place now */
    // PCT 0x00416370 moved: all
    void moved(void *to, void *from, unsigned int size)
    {
        it = map.begin();
        while (it != map.end()) {
            if ((unsigned int)it->second >= (unsigned int)from && (unsigned int)it->second + 4 <= (unsigned int)from + size)
                it->second = (T **)((unsigned int)it->second - (unsigned int)from + (unsigned int)to);
            it++;
        }
    }

    /* MATCH: `while`, not `for`; `it++`, not `++it` */
    // PCT releaseAll: IDirect3DTexture8 0x00416580, IDirect3DIndexBuffer8 0x004165e0, IDirect3DVertexBuffer8 0x00416640
    void releaseAll()
    {
        it = map.begin();
        while (it != map.end()) {
            it->first->Release();
            it++;
        }
        map.clear();
    }

    /* before the device is reset. After each release the walk starts again at the beginning. */
    // PCT releaseDefaultPool: IDirect3DTexture8 0x00417170, IDirect3DIndexBuffer8 0x004171e0, IDirect3DVertexBuffer8 0x00417250
    void releaseDefaultPool()
    {
        it = map.begin();
        while (it != map.end()) {
            if (resourcePool(it->first) == D3DPOOL_DEFAULT) {
                it->first->Release();
                map.erase(it);
                it = map.begin();
            } else it++;
        }
    }

    /* The memory from `from` to `to` is given up: releases the resources whose pointers stand in it and clears the pointers. Returns how many. */
    // PCT 0x004172c0 deleteRange: all
    int deleteRange(void *from, void *to)
    {
        int n = 0;
        it = map.begin();
        while (it != map.end()) {
            T **place = it->second;
            if ((unsigned int)place >= (unsigned int)from && (unsigned int)place + 4 <= (unsigned int)to) {
                it->first->Release();
                *place = NULL;
                map.erase(it);
                n++;
                it = map.begin();
            } else it++;
        }
        return n;
    }

    /* The memory from from_ to to_ has moved by move_offset: the pointers in it moved along, and resources whose pointers lay where the
       memory went are released. Returns how many were released. The names and the two tests are MoveBucketValue's (sf_fileread.c).

       BUG (original): there the second test is an `else`; here it also sees the pointers that were just moved, with their old end. So when memory
       moves down (move_offset below 0) every resource in it is released as well. That costs only time: the pointers are cleared too, and who
       draws makes the resource again. */
    // PCT 0x00417330 move: all
    int move(void *from_, void *to_, int move_offset)
    {
        int n = 0;
        unsigned int from = (unsigned int)from_;
        unsigned int to = (unsigned int)to_;
        unsigned int dist_start = from + move_offset;
        unsigned int dist_end = dist_start + (to - from);
        unsigned int e_value;
        if (from == to) return 0;
        if (!to) to = 0xf0000000;
        it = map.begin();
        while (it != map.end()) {
            unsigned int value = (unsigned int)it->second;
            e_value = value + 4;
            if (value >= from && e_value <= to) {
                value += move_offset;
                it->second = (T **)value;
            }
            if (value <= dist_end && e_value > dist_start) {
                it->first->Release();
                *it->second = NULL;
                map.erase(it);
                n++;
                it = map.begin();
            } else it++;
        }
        return n;
    }
};

/* ORDER: do not rename or move them. The game makes them in this order when it starts. */
static ResourceList<IDirect3DTexture8> fileTexMap;
static ResourceList<IDirect3DIndexBuffer8> fileIbMap;
static ResourceList<IDirect3DVertexBuffer8> fileVbMap;
static ResourceList<IDirect3DTexture8> lastingTexMap;
static ResourceList<IDirect3DIndexBuffer8> lastingIbMap;
static ResourceList<IDirect3DVertexBuffer8> lastingVbMap;

/* A file was copied to another place in memory. */
// PC 0x00416540
void pcTextureMoved(void *to, void *from, unsigned int size)
{
    fileIbMap.moved(to, from, size);
    fileTexMap.moved(to, from, size);
    fileVbMap.moved(to, from, size);
}

/* The end of the program: releases the game's own resources, gives back all its memory, by which those of the files are released too (sfFileFlush calls
   pcTextureFlush), and ends Direct3D. Also called when Direct3D did not start. */
// PC 0x00416740
void cacheEnd(void)
{
    lastingTexMap.releaseAll();
    lastingIbMap.releaseAll();
    lastingVbMap.releaseAll();
    sfMemoryStackFreeAll();
    d3dEnd();
}

/* These three make a resource and write it to *ib, *tex or *vb. keep: 1 for the game's own, 0 for a loaded file's. They return Direct3D's answer. */
// PC 0x00417410
HRESULT cacheCreateIndexBuffer(IDirect3DDevice8 *dev, UINT size, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DIndexBuffer8 **ib, int keep)
{
    HRESULT hr = dev->CreateIndexBuffer(size, usage, format, pool, ib);

    if (SUCCEEDED(hr)) {
        if (keep) lastingIbMap.add(ib);
        else fileIbMap.add(ib);
    }
    return hr;
}

// PC 0x00417480
HRESULT cacheCreateTexture(IDirect3DDevice8 *dev, UINT w, UINT h, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture8 **tex, int keep)
{
    HRESULT hr = dev->CreateTexture(w, h, levels, usage, format, pool, tex);

    if (SUCCEEDED(hr)) {
        if (keep) lastingTexMap.add(tex);
        else fileTexMap.add(tex);
    }
    return hr;
}

// PC 0x004174f0
HRESULT cacheCreateVertexBuffer(IDirect3DDevice8 *dev, UINT size, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer8 **vb, int keep)
{
    HRESULT hr = dev->CreateVertexBuffer(size, usage, fvf, pool, vb);

    if (SUCCEEDED(hr)) {
        if (keep) lastingVbMap.add(vb);
        else fileVbMap.add(vb);
    }
    return hr;
}

/* Only the game's own resources can be released one by one. */
// PC 0x00417560
int cacheReleaseTexture(IDirect3DTexture8 *tex) { return lastingTexMap.release(tex); }
// PC 0x004175c0
int cacheReleaseIndexBuffer(IDirect3DIndexBuffer8 *ib) { return lastingIbMap.release(ib); }
// PC 0x00417620
int cacheReleaseVertexBuffer(IDirect3DVertexBuffer8 *vb) { return lastingVbMap.release(vb); }

/* Before the device is reset. Not all, in spite of the name: only what Direct3D cannot keep through a reset. */
// PC 0x00417680
void cacheReleaseAll(void)
{
    fileTexMap.releaseDefaultPool();
    fileIbMap.releaseDefaultPool();
    fileVbMap.releaseDefaultPool();
    lastingTexMap.releaseDefaultPool();
    lastingIbMap.releaseDefaultPool();
    lastingVbMap.releaseDefaultPool();
}

/* the memory from `from` to `to` is given up */
// PC 0x004176c0
void pcTextureDelete(void *from, void *to)
{
    fileIbMap.deleteRange(from, to);
    fileTexMap.deleteRange(from, to);
    fileVbMap.deleteRange(from, to);
}

/* everything from `from` to the end of memory */
// PC 0x00417700
void pcTextureFlush(void *from)
{
    fileIbMap.deleteRange(from, (void *)-1);
    fileTexMap.deleteRange(from, (void *)-1);
    fileVbMap.deleteRange(from, (void *)-1);
}

/* the memory from `from` to `to` has moved by move_offset */
// PC 0x00417730
void pcTextureMove(void *from, void *to, int move_offset)
{
    fileIbMap.move(from, to, move_offset);
    fileTexMap.move(from, to, move_offset);
    fileVbMap.move(from, to, move_offset);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
