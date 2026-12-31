/* pc/md5.cpp: the MD5 sum that guards the PC's save file. Nothing of it is in the Xbox program, so this file has no function here.

   Taken out (the PC source has them, src/pc/md5.cpp): MD5::MD5 (PC 0x4152f0), MD5::~MD5, MD5::init (0x415300), MD5::transform (0x415340),
   MD5::byteOrder (0x415bb0), MD5::update (0x415bf0), MD5::final (0x415d30).
   How it is known: the whole Xbox program file was searched for the numbers every MD5 carries. Its four starting values (0x67452301 first) and
   its table of 64 constants (0xd76aa478, 0xe8c7b756 first) do not occur once, as instruction operands or as data. The saved files are guarded by
   the Xbox's own signature instead (XCalculateSignature..., pc/save_file.cpp). */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
