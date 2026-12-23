/* sh4/sys/storage/sf_fileread.c: loading files by number, and remembering which file is where in memory (a hash table of 128 places).

   Files are loaded onto the memory stack (sf_memorystack.c), which says here what becomes of its memory: used again (sfFileDelete), given back
   (sfFileFlush) or moved (sfFileMove). When the stage or the scene changes, files can be moved to the end of the memory instead of being given up. If
   one of them is to be loaded again, it is copied back and not read from the disc. Until then it counts as not there.
   The pcTexture... functions do the same for the textures and buffers that were made from a file (pc/resource_cache.cpp). */
#include "sys_storage.h"
#include "sys_apps.h"
#include "sys_sound.h"
#include "pc_d3d.h"
#include "sys_storage_mc.h"
#include <stdio.h>
#include <string.h>

#define HASH_NUM 128
#define HASH_EMPTY 0            /* a search stops here */
#define HASH_DELETED 1          /* was used: a search goes on */
#define FILE_ID 0xf000f000      /* bits that every file's number has */
#define FILE_ID_OWN_TBL 0x8000000               /* the file is in file_tbl. No number has this bit */
#define ARCHIVE_ID(id) ((id) & 0xf800ffff)      /* the number of the archive itself, see sfFileArcGetAddress */
#define SECTOR_ALIGN(size) (((size) + 2047) / 2048 * 2048)

typedef struct {                /* 0x14 bytes */
    unsigned int key;           /* 00 the file's number, HASH_EMPTY or HASH_DELETED */
    void *addr;                 /* 04 */
    unsigned int size;          /* 08 */
    int moved;                  /* 0c 1: it lies at the end of the memory, and must be copied back before it can be used */
    int used;                   /* 10 set when it is asked for; nothing reads it */
} FileBucket;

static FileBucket hash_table[HASH_NUM];
static int file_tbl_num;
static sfFileTbl file_tbl[64];                  /* a second table of files, never filled */
static char fileload_root_path[256];

static void HashBucketClear(FileBucket *bucket)
{
    bucket->key = HASH_EMPTY;
    bucket->addr = 0;
    bucket->size = 0;
    bucket->moved = 0;
    bucket->used = 0;
}

static void HashBucketDelete(FileBucket *bucket)
{
    bucket->key = HASH_DELETED;
    bucket->addr = 0;
    bucket->size = 0;
    bucket->moved = 0;
    bucket->used = 0;
}

static void InitHash(void)
{
    int i;
    for (i = 0; i < HASH_NUM; i++) HashBucketClear(&hash_table[i]);
}

static int GetHashValue(unsigned int key) { return key % HASH_NUM; }

/* If the table is full, the file is not remembered. */
// PC 0x00572d50
static void InsertBucket(unsigned int key, void *addr, int size)
{
    int index = GetHashValue(key);
    int i;
    FileBucket *bucket;

    for (i = 0; i < HASH_NUM; i++) {
        bucket = &hash_table[index];
        if (bucket->key == HASH_EMPTY || bucket->key == HASH_DELETED) {
            bucket->key = key;
            bucket->addr = addr;
            bucket->size = size;
            break;
        }
        index++;
        if (index >= HASH_NUM) index = 0;
    }
}

/* Returns the file's place in the table, or 0. The file may have been moved. */
// PC 0x00572db0
static FileBucket *GetBucket(int key)
{
    int index = GetHashValue(key);
    int i;
    FileBucket *bucket;

    for (i = 0; i < HASH_NUM; i++) {
        bucket = &hash_table[index];
        if (bucket->key == HASH_EMPTY) break;
        if (bucket->key == key) {
            bucket->used = 1;
            return bucket;
        }
        index++;
        if (index >= HASH_NUM) index = 0;
    }
    return 0;
}

// PC 0x00572e00
void *GetBucketValue(int key)
{
    FileBucket *bucket = GetBucket(key);

    if (bucket && !bucket->moved) {
        bucket->used = 1;
        return bucket->addr;
    }
    return 0;
}

// PC 0x00572e30
static int DeleteBucket(int key)
{
    FileBucket *bucket = GetBucket(key);
    if (!bucket) return 0;
    HashBucketDelete(bucket);
    return 1;
}

/* Forgets the files that reach beyond from_.
   BUG (original): their places become HASH_EMPTY, not HASH_DELETED. Another file that had to take a place behind one of them, because that one was in
   its way, is not found any more, though it is still in memory. It is not known whether that happens in the game. */
// PC 0x00572e60
static void ClearBucketFromValue(void *from_)
{
    int i;
    unsigned int from = (unsigned int)from_;

    for (i = 0; i < HASH_NUM; i++) {
        FileBucket *bucket = &hash_table[i];
        if ((unsigned int)bucket->addr + bucket->size > from) HashBucketClear(bucket);
    }
}

/* forgets the files that touch from_ to to_ (to_ 0: to the end) */
// PC 0x00572f60
static void DeleteBucketFromValue(void *from_, void *to_)
{
    int i;
    unsigned int from = (unsigned int)from_;
    unsigned int to = (unsigned int)to_;
    unsigned int e_value;

    if (from_ == to_) return;
    if (!to_) to = 0xf0000000;
    for (i = 0; i < HASH_NUM; i++) {
        FileBucket *bucket = &hash_table[i];
        e_value = (unsigned int)bucket->addr + bucket->size;
        if ((unsigned int)bucket->addr <= to && e_value > from) HashBucketDelete(bucket);
    }
}

/* the files between from_ and to_ have moved by move_offset; those that lay where they went are forgotten */
// PC 0x005730b0
static void MoveBucketValue(void *from_, void *to_, int move_offset)
{
    int i;
    unsigned int from = (unsigned int)from_;
    unsigned int to = (unsigned int)to_;
    unsigned int dist_start = from + move_offset;
    unsigned int dist_end = dist_start + (to - from);
    unsigned int e_value;

    if (from == to) return;
    if (!to) to = 0xf0000000;
    for (i = 0; i < HASH_NUM; i++) {
        FileBucket *bucket = &hash_table[i];
        e_value = (unsigned int)bucket->addr + bucket->size;
        if ((unsigned int)bucket->addr >= from && e_value <= to) {
            bucket->addr = (char *)bucket->addr + move_offset;
            bucket->moved = 1;
            bucket->used = 0;
        } else if ((unsigned int)bucket->addr <= dist_end && e_value > dist_start) {
            HashBucketDelete(bucket);
        }
    }
}

// PC 0x00573320
void sfFileInit(void)
{
    InitHash();
    file_tbl_num = 0;
    fileload_root_path[0] = 0;
}

// PC 0x00573350
void sfFileLoadSetPath(char *path) { strcpy(fileload_root_path, path); }
static char *sfFileLoadPath(void) { return fileload_root_path; }

/* Mode 0 waits until all files have been read, mode 1 only asks. Returns 1 when they have. */
// PC 0x00573370
int sfFileWait(int mode) { return adxFileReadWaitAll(mode); }

/* Brings a file that was moved back to the start of the free memory. Returns 0 if the free part before it is too small, else 1, also if it was not
   moved.
   BUG (original): if the new place ends exactly where the file begins, making room (sfFileDelete, called by sfMemoryStackAlloc) forgets the file before
   it is copied. Nothing is copied then, the file is not found any more, and still 1 is returned. It is not known whether that happens in the game. */
// PC 0x00573380
static int ReallocateCache(FileBucket *bucket)
{
    void *addr;

    if (bucket->moved) {
        addr = sfMemoryStackAlloc(0);
        addr = (char *)addr + bucket->size;
        if (addr > bucket->addr) return 0;
        addr = sfMemoryStackAlloc(bucket->size);
        memcpy(addr, bucket->addr, bucket->size);
        pcTextureMoved(addr, bucket->addr, bucket->size);
        bucket->addr = addr;
        bucket->moved = 0;
        bucket->used = 0;
    }
    return 1;
}

/* The same, with the same mistake, but to a place the caller gives. Unlike there, the lists of textures and buffers are not told (pcTextureMoved). */
// PC 0x005737b0
static int ReallocateCacheAddr(FileBucket *bucket, void *to_addr)
{
    if (!bucket->moved) return 1;
    if ((unsigned int)to_addr + bucket->size > (unsigned int)bucket->addr) return 0;
    sfFileDelete(to_addr, (char *)to_addr + bucket->size);
    memcpy(to_addr, bucket->addr, bucket->size);
    bucket->addr = to_addr;
    bucket->moved = 0;
    bucket->used = 0;
    return 1;
}

/* If Eileen wears her other dress, returns the number of the file with that model instead. Only the loading does this: whoever then asks for the
   address has to give the number of the other file. */
// PC 0x005733f0
static int EilIDChange(int id)
{
    if (!McGetEileenDress()) return id;
    if (id == 0xf000f253) id = 0xf000f254;              /* eihk.bin, eohk.bin */
    else if (id == 0xf000f250) id = 0xf000f251;         /* eisk.bin, eosk.bin */
    else if (id == 0xf000f259) id = 0xf000f25a;         /* eis_zk.bin, eos_zk.bin */
    else if (id == 0xf000f058) id = 0xf000f059;         /* eil.bin, eol.bin */
    return id;
}

/* the same for Cynthia */
static int CynIDChange(int id)
{
    if (!McGetCynthiaDress()) return id;
    if (id == 0xf000f24e) id = 0xf000f24f;              /* cynhk.bin, cybhk.bin */
    else if (id == 0xf000f25c) id = 0xf000f25d;         /* cynh_zk.bin, cybh_zk.bin */
    else if (id == 0xf000f05f) id = 0xf000f061;         /* cynl.bin, cybl.bin */
    return id;
}

/* never returns 0 */
// PC 0x00573440
sfFileTbl *sfFileGetTblDataFromID(int id)
{
    int sid = id & 0xfff;
    return (id & FILE_ID_OWN_TBL) ? &file_tbl[sid] : &sf_file_table[sid];
}

/* Loads a file onto the memory stack, unless it is still there. Returns 0 if it is there or will be read (sfFileWait tells when), 1 if this is not a
   file's number or too many files are waiting to be read, 2 if there is no memory. A file that is missing on the disc is not noticed here. */
// PC 0x00573470
int sfFileLoad(int id)
{
    char tmpname[512];
    void *addr;
    int size;
    sfFileTbl *tbl;
    FileBucket *bucket;
    int start = 0;

    if ((id & FILE_ID) != FILE_ID) {
        printf("Error: Can't Load File (ID:%x)\n", id);
        return 1;
    }
    id = EilIDChange(id);
    id = CynIDChange(id);
    tbl = sfFileGetTblDataFromID(id);
    if (!tbl) {
        printf("Error: Can't Load File (ID:%x)\n", id);
        return 1;
    }
    bucket = GetBucket(id);
    if (bucket && ReallocateCache(bucket)) return 0;

    size = SECTOR_ALIGN(tbl->size);
    addr = sfMemoryStackAlloc(size);
    if (!addr) return 2;
    strcpy(tmpname, sfFileLoadPath());
    strcat(tmpname, tbl->name);
    {
        int merge_index = tbl->merge_index;

        InsertBucket(id, addr, size);
        /* the last three are for a file that is read in pieces, and not used here */
        if (!adxFileRead(merge_index, tmpname, addr, tbl->size, 0, 0, &start, (u32 *)&start, &start)) {
            DeleteBucket(id);
            return 1;
        }
    }
    return 0;
}

/* The same, to a place the caller gives. But a file that is in memory already and was not moved stays where it is: then nothing comes to addr. */
// PC 0x00573810
int sfFileLoadToAddr(int id, void *addr)
{
    char tmpname[512];
    int size;
    sfFileTbl *tbl;
    FileBucket *bucket;
    int start = 0;

    if ((id & FILE_ID) != FILE_ID) {
        printf("Error: Can't Load File (ID:%x)\n", id);
        return 1;
    }
    id = EilIDChange(id);
    id = CynIDChange(id);
    tbl = sfFileGetTblDataFromID(id);
    if (!tbl) {
        printf("Error: Can't Load File (ID:%x)\n", id);
        return 1;
    }
    bucket = GetBucket(id);
    if (bucket && ReallocateCacheAddr(bucket, addr)) return 0;

    size = SECTOR_ALIGN(tbl->size);
    sfFileDelete(addr, (char *)addr + size);
    strcpy(tmpname, sfFileLoadPath());
    strcat(tmpname, tbl->name);
    {
        int merge_index = tbl->merge_index;

        InsertBucket(id, addr, size);
        /* the last three are for a file that is read in pieces, and not used here */
        if (!adxFileRead(merge_index, tmpname, addr, tbl->size, 0, 0, &start, (u32 *)&start, &start)) {
            DeleteBucket(id);
            return 1;
        }
    }
    return 0;
}

/* the memory from `from` to `to` is given up */
// PC 0x00573660
void sfFileDelete(void *from, void *to)
{
    DeleteBucketFromValue(from, to);
    pcTextureDelete(from, to);
}

// PC 0x00573680
void sfFileFlush(void *from)
{
    ClearBucketFromValue(from);
    pcTextureFlush(from);
}

// PC 0x005736a0
void sfFileMove(void *from, void *to, int move_offset)
{
    MoveBucketValue(from, to, move_offset);
    pcTextureMove(from, to, move_offset);
}

/* nothing to do on the PC */
int sfFileFree(int id) { return id; }

/* Returns the address of a file inside an archive, or 0 if the archive is not in memory. The number holds two: bits 0 to 15 and 27 to 31 are the
   number of the archive itself, bits 16 to 26 the place inside it. An archive begins with the number of its files, then come their offsets. */
// PC 0x005736d0
void *sfFileArcGetAddress(int id)
{
    void *addr;
    int id_arc;
    int id_file;

    if ((id & FILE_ID) == FILE_ID) {
        id_arc = ARCHIVE_ID(id);
        id_file = id >> 16 & 0x7ff;
        addr = GetBucketValue(id_arc);
        if (addr) return (char *)addr + ((int *)addr)[id_file + 1];
    }
    return 0;
}

/* Starts to load the archive if it is not in memory. Returns 1 then, and the caller has to wait for it. */
// PC 0x00573730
int sfFileArcCheck(int id)
{
    int fid = ARCHIVE_ID(id);
    void *addr = GetBucketValue(fid);

    if (!addr) {
        sfFileLoad(fid);
        return 1;
    }
    return 0;
}

/* Reads a file by its name, to a place the caller gives. It is not remembered here. */
// PC 0x00573770
int sfDebugRead(char *name, void *addr, unsigned int size)
{
    int start = 0;
    return adxFileRead(-1, name, addr, size, 0, 0, &start, (u32 *)&start, &start);
}

/* STAND-IN: 8,476 bytes that nothing uses. What they were, and whether they are this file's, is not known (docs/final-link.md). */
static char unused_13d29f8[8476] = { 0 };
