"""The names of the game's data files as numbers: makes include/sys_storage_files.h from sf_file_table (src/sh4/sys/storage/sf_filetable.c), and
xbox/include/sys_storage_files.h from the Xbox's table, and says whether the two lists still agree with their tables.
Usage: python3 -I tools/file_names.py            compares; exit status 0: both lists agree, 1: one does not
       python3 -I tools/file_names.py --write    writes both lists anew, after a change of a table
The rule for a name: FILE_ and the file's name in capitals, without its ending. The tool stops if two files of a table would get the same name."""
import re, sys, pathlib
R = pathlib.Path(__file__).resolve().parent.parent
TABLE, LIST = 'src/sh4/sys/storage/sf_filetable.c', 'include/sys_storage_files.h'
HEAD = """/* sh4/sys/storage: a name for the number of each file in the game's own table of files.
   Some files are not in that table and are asked for by their names.

   The game asks for a file by its number: 0xf000f000 + the file's place in sf_file_table (sf_filetable.c). FILE_x is the number of the file x:
   FILE_ and the file's name in capitals, without its ending. FILE_SB01 is sb01.bin. No two files of the table get the same name by this rule.
   ARC(FILE_x, n) is the number of part n of the archive x, for sfFileArcGetAddress. FILE_x alone is the whole file, and it is also the number
   of its part 0.
   The names are ours. tools/file_names.py made this list from the table and says whether the two still agree.
   %s */
#ifndef SYS_STORAGE_FILES_H
#define SYS_STORAGE_FILES_H

#define ARC(file, no) (0xf000f000 | (no) << 16 | (file))         /* part `no` of the archive `file`, as a number; `file` is a FILE_x */

"""
NOTE = {'': """The Xbox's table has one file more, message_pasthome0_e.bin at place 0x239: from there on each number is one higher in the Xbox's list
   (xbox/include/sys_storage_files.h). Twelve files of texts have another name there: eleven message_..._b.bin are message_..._e.bin, and
   message_common_eu.bin is message_common.bin.""",
        'xbox/': """XBOX: this table has one file more than the PC's, message_pasthome0_e.bin at place 0x239: from there on each number is one higher than in
   the PC's list (include/sys_storage_files.h). Twelve files of texts have another name there: eleven message_..._e.bin are message_..._b.bin,
   and message_common.bin is message_common_eu.bin."""}

def names(tree):
    """the names of the files in sf_file_table of a tree ('' the PC, 'xbox/' the Xbox), by place"""
    t = (R / (tree + TABLE)).read_text(encoding='utf-8'); t = t[t.index('sf_file_table['):]
    rows = re.findall(r'/\* ([0-9a-f]{3}) \*/ \{ "([^"]*)", -?\d+, -?\d+ \}', t); n = int(re.match(r'sf_file_table\[(\d+)\]', t)[1])
    if len(rows) != n or any(int(a, 16) != i for i, (a, _) in enumerate(rows)): sys.exit(f'{tree + TABLE}: sf_file_table is not written as this tool reads it: {n} entries, {len(rows)} rows found')
    return [name for _, name in rows]

def text(tree):
    seen = {}; rows = []
    for i, name in enumerate(names(tree)):
        m = 'FILE_' + name.rsplit('.', 1)[0].upper()
        if not re.fullmatch('[A-Z0-9_]+', m) or m in seen: sys.exit(f'{tree + TABLE}: {name} gives the name {m}, which ' + (f'{seen[m]} has already' if m in seen else 'is no name in C'))
        seen[m] = name; rows.append(f'#define {m:<30} {0xf000f000 + i:#x}      /* {name} */\n')
    return HEAD % NOTE[tree] + ''.join(rows) + '#endif\n'

def main():
    if sys.argv[1:] not in ([], ['--write']): sys.exit(__doc__)
    bad = 0
    for tree in ('', 'xbox/'):
        p = R / (tree + LIST); want = text(tree); n = want.count('#define FILE_')
        if sys.argv[1:]: p.write_text(want, encoding='utf-8'); print(f'{tree + LIST}: written, {n} names')
        elif p.exists() and p.read_text(encoding='utf-8') == want: print(f'{tree + LIST}: agrees with the table, {n} names')
        else: bad = 1; print(f'{tree + LIST}: ' + ('does NOT agree with' if p.exists() else 'is missing; it is made from') + f' {tree + TABLE}. python3 -I tools/file_names.py --write makes it anew.')
    return bad
if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
