# pair.sh <name> <folder A> <folder B> <seconds> <file of buttons> [VAR=value ...]: runs two programs with the same buttons and compares them.
# The folders are in build/play and hold a default.xbe with the disc's files. The seconds are the game's, not the clock's: so both runs cover the same ground.
# EVERY=250 in front: a picture every 250 thousandths of a second (500 without it). HDD_A=<folder> HDD_B=<folder>: the console's hard disk with which each
# run begins; without them it is empty. What a run leaves on it lies in build/play/<name>-<folder>-hdd.
# The breakpoints: 1318d0 Henry's own function, once a frame; 2f180, 49e30, 164fd0 DrawPartNoLight, EilMakeCursedTexture and PackedFileGetInfo, whose
# calls are counted; 55bc0 and 55c30 EnemyBattleReduceHP and EnemyBattleReduceHPOnly, through which
# every loss of an enemy's life goes: the second of the numbers handed in is how much.
# A program made by tools/xbox/link/free.py has all of the game at other addresses. build/play/<folder>.tsv, the list that free.py wrote with it, says where; state.py --points translates the
# breakpoints with it, and state.py translates back what they wrote. start.py --free lays the list there. A folder without such a list has the original's addresses.
# With such a program the console's drive takes no time, in both runs (XERMU_IDE_TIMING=instant): the emulator lets the drive read the program itself too, and one of another length begins some
# thousandths of a second earlier or later, so that all it does comes a picture earlier or later. XERMU_IDE_TIMING=accurate behind the file of buttons brings the drive back.
# Compared: everything the breakpoints wrote (state.py): the game's numbers in every frame in which Henry's function runs, the damage to every enemy, the calls of those
# three functions; the pictures, the sound and the saved games (tools/xbox/play/cmp.py).
# Exit status: 0 the same in all of it. 1 not so, or a run did not start. 2 wrong use.
H="$(cd "$(dirname "$0")" && pwd)"; cd "$H/../../../.." || exit 2
[ $# -ge 5 ] && [ -f "$5" ] || { echo 'use: zsh pair.sh <name> <folder A> <folder B> <seconds> <file of buttons> [VAR=value ...]' >&2; exit 2; }
L=$1; A=$2; B=$3; G=$4; S=$5; shift 5; extra=("$@")
POINTS=1318d0,2f180,49e30,164fd0,55bc0,55c30; MEM=fa0224:4,f9bed0:8,cb4fe8:4,cb5020:c,cb51e4:10,f9c004:4,2a2ef4:4
[ -f "build/play/$A.tsv" ] || [ -f "build/play/$B.tsv" ] && { export XERMU_IDE_TIMING=${XERMU_IDE_TIMING:-instant}; echo "$L: one of the programs stands at other addresses; the drive takes no time in either run unless XERMU_IDE_TIMING says so"; }
one() {  # folder, hard disk
  local P=$POINTS M=$MEM; rm -f "build/play/$L-$1.tsv"
  if [ -f "build/play/$1.tsv" ]; then cp "build/play/$1.tsv" "build/play/$L-$1.tsv"; P=$(python3 -I "$H/state.py" --points "build/play/$1.tsv" $P) && M=$(python3 -I "$H/state.py" --points "build/play/$1.tsv" $M) || return 2; fi
  env EVERY=${EVERY:-500} zsh tools/xbox/play/run.sh "$L-$1" "build/play/$1" 900 XERMU_DEVICE_THREADS=0 XERMU_VK_RENDER_THREAD=0 ${2:+HDD=$2} \
    XERMU_BREAK=$P XERMU_BREAK_LIMIT=1000000 XERMU_BREAK_STACK=4 XERMU_BREAK_MEM=$M "${extra[@]}" \
    -- --steps 100000000 --guest-seconds "$G" --input-script "$S"; }
one "$A" "$HDD_A" & a=$!; one "$B" "$HDD_B" & b=$!
wait $a; ra=$?; wait $b; rb=$?; [ $ra -eq 0 ] && [ $rb -eq 0 ] || exit 1
python3 -I "$H/state.py" "build/play/$L-$A" "build/play/$L-$B"; s=$?
cd build/play && python3 ../../tools/xbox/play/cmp.py "$L-$A" "$L-$B"; c=$?
if [ $s -eq 0 ] && [ $c -eq 0 ]; then echo "$L: THE SAME in numbers, pictures, sound and saved games"; else echo "$L: NOT THE SAME, see above"; exit 1; fi
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
