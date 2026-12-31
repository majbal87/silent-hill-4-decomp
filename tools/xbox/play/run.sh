# run.sh <name> <folder with default.xbe> <seconds> [VAR=value ...] [-- more options of xermu_capture]
# Runs a program in the emulator and writes into build/play: <name>/ a picture every EVERY milliseconds of the game's time (2000), <name>.wav the sound, <name>-hdd/ the console's disk with the
# saved games (new and empty; HDD=<folder> takes that one instead), <name>.log. What an earlier run of that name left there is deleted first. The name may have letters, digits, _ . and -.
# GUEST=<seconds> stops by the game's own time, so that two runs cover the same ground; <seconds> is then only the longest it may take by the clock. cmp.py compares two runs.
# Exit status: 0 it ran (the last line says how it ended). 1 the emulator did not start or gave no result: the log says why. 2 wrong use, nothing was run or deleted.
cd "$(dirname "$0")/../../.." || exit 2
stop() { echo "$1" >&2; echo 'use: zsh tools/xbox/play/run.sh <name> <folder with default.xbe> <seconds> [VAR=value ...] [-- more options of xermu_capture]' >&2; exit 2; }
[ $# -ge 3 ] || stop 'run.sh: a name, a folder and a number of seconds are needed'
N=$1; G=$2; T=$3; shift 3; X=$PWD/toolchain/emulator/xermu
case "$N" in ''|.|..|-*|*[!A-Za-z0-9_.-]*) stop "run.sh: '$N' is no name for a run: letters, digits, _ . and - only";; esac
case "$T" in ''|*[!0-9]*) stop "run.sh: '$T' is no number of seconds";; esac
[ -f "$G/default.xbe" ] || stop "run.sh: there is no $G/default.xbe"
[ -x "$X/build/xermu_capture" ] || { echo "run.sh: the emulator is not there ($X/build/xermu_capture): docs/xbox/first-run.md, \"To do it again\"" >&2; exit 1; }
export DYLD_LIBRARY_PATH="$X/moltenvk"
while [ $# -gt 0 ] && [ "$1" != "--" ]; do case "$1" in [A-Za-z_]*=*) export "$1";; *) stop "run.sh: '$1' is not VAR=value";; esac; shift; done; [ "$1" = "--" ] && shift
[ -z "$HDD" ] || [ -d "$HDD" ] || stop "run.sh: there is no folder $HDD"
for D in "$G" "$HDD"; do [ -z "$D" ] || case "$(cd "$D" && pwd -P)/" in "$PWD/build/play/$N/"*|"$PWD/build/play/$N-hdd/"*) stop "run.sh: $D belongs to the run $N, and that is deleted first: give this run another name";; esac; done
rm -rf "build/play/${N:?}" "build/play/${N:?}-hdd" "build/play/${N:?}.wav" "build/play/${N:?}.log"; mkdir -p "build/play/$N"
if [ -n "$HDD" ]; then cp -R "$HDD" "build/play/$N-hdd"; else mkdir -p "build/play/$N-hdd"; fi
export XERMU_HDD_DIR="${XERMU_HDD_DIR:-$PWD/build/play/$N-hdd}" XERMU_AUDIO_WAV="${XERMU_AUDIO_WAV:-$PWD/build/play/$N.wav}"
[ -n "$GUEST" ] && set -- --guest-seconds "$GUEST" "$@"
"$X/build/xermu_capture" --out "build/play/$N" --capture-every-ms "${EVERY:-2000}" --time-limit "$T" "$@" "$G/default.xbe" > "build/play/$N.log" 2>&1
E=$(grep RESULT "build/play/$N.log" | cut -c1-230)
case "$E" in ''|*boot-failed*|*vulkan-failed*) echo "$N: IT DID NOT RUN. ${E:-No result}; the end of build/play/$N.log: $(tail -n 2 "build/play/$N.log" | cut -c1-300)" >&2; exit 1;; esac
echo "$N: $E"
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
