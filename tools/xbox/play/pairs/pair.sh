# pair.sh <name> <folder A> <folder B> <seconds> <file of buttons> [VAR=value ...]: runs two programs with the same buttons and compares them.
# The folders are in build/play and hold a default.xbe with the disc's files. The seconds are the game's, not the clock's: so both runs cover the same ground.
# EVERY=250 in front: a picture every 250 thousandths of a second (500 without it). HDD_A=<folder> HDD_B=<folder>: the console's hard disk with which each
# run begins; without them it is empty. What a run leaves on it lies in build/play/<name>-<folder>-hdd.
# The breakpoints: 1318d0 Henry's own function, once a frame; 2f180, 49e30, 164fd0 DrawPartNoLight, EilMakeCursedTexture and PackedFileGetInfo, which
# did not give the original's bytes when the runs of docs/xbox/first-run.md were made (today they do); 55bc0 and 55c30 EnemyBattleReduceHP and EnemyBattleReduceHPOnly, through which
# every loss of an enemy's life goes: the second of the numbers handed in is how much.
# Compared: everything the breakpoints wrote (state.py): the game's numbers in every frame in which Henry's function runs, the damage to every enemy, the calls of those
# three functions; the pictures, the sound and the saved games (tools/xbox/play/cmp.py).
# Exit status: 0 the same in all of it. 1 not so, or a run did not start. 2 wrong use.
H="$(cd "$(dirname "$0")" && pwd)"; cd "$H/../../../.." || exit 2
[ $# -ge 5 ] && [ -f "$5" ] || { echo 'use: zsh pair.sh <name> <folder A> <folder B> <seconds> <file of buttons> [VAR=value ...]' >&2; exit 2; }
L=$1; A=$2; B=$3; G=$4; S=$5; shift 5; extra=("$@")
one() {  # folder, hard disk
  env EVERY=${EVERY:-500} zsh tools/xbox/play/run.sh "$L-$1" "build/play/$1" 900 XERMU_DEVICE_THREADS=0 XERMU_VK_RENDER_THREAD=0 ${2:+HDD=$2} \
    XERMU_BREAK=1318d0,2f180,49e30,164fd0,55bc0,55c30 XERMU_BREAK_LIMIT=1000000 XERMU_BREAK_STACK=4 XERMU_BREAK_MEM=fa0224:4,f9bed0:8,cb4fe8:4,cb5020:c,cb51e4:10,f9c004:4,2a2ef4:4 "${extra[@]}" \
    -- --steps 100000000 --guest-seconds "$G" --input-script "$S"; }
one "$A" "$HDD_A" & a=$!; one "$B" "$HDD_B" & b=$!
wait $a; ra=$?; wait $b; rb=$?; [ $ra -eq 0 ] && [ $rb -eq 0 ] || exit 1
python3 -I "$H/state.py" "build/play/$L-$A" "build/play/$L-$B"; s=$?
cd build/play && python3 ../../tools/xbox/play/cmp.py "$L-$A" "$L-$B"; c=$?
if [ $s -eq 0 ] && [ $c -eq 0 ]; then echo "$L: THE SAME in numbers, pictures, sound and saved games"; else echo "$L: NOT THE SAME, see above"; exit 1; fi
