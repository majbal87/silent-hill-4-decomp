# The Xbox game in an emulator on a Mac

**It runs, and a program with our versions of three functions did the same as the original wherever the two were compared: pictures, sound, saved games and the game's own numbers.** No file of a console was needed.

The two programs differed only in those three functions, `DrawPartNoLight`, `EilMakeCursedTexture` and `PackedFileGetInfo` (455 bytes), which did not give the original's bytes on the day of the runs (Dec 25, 2026). So these runs tested the three. For all other functions the equal bytes speak ([whole-file.md](whole-file.md)).

**Today there is no such pair any more.** All three give the original's bytes now, and what `own.py` makes of the source as it stands is the original's file, byte for byte. So the runs below cannot be repeated from this source: both programs would be the same file. The way they were made serves for a change of your own ("To do it again").

## What was run
- **The emulator:** Xermu (github.com/PatrickvL/Xermu, GPL 3, commit 869c606), built from its source into `toolchain/emulator/xermu`. It makes the console's kernel itself, so it needs no BIOS and no boot ROM. It is an Intel program and runs under Rosetta 2. On a Mac it needs a small change: a function of its drawing program is called `address`, which Apple's Metal already uses, so nothing could be drawn. `tools/xbox/play/xermu-mac.diff` renames it (the file is a change to Xermu and stands under Xermu's licence). In each run its log has two lines `[mvk-error]`: one drawing program that cannot be made. What it is for is not known; both programs of a pair have the same two lines.
- **Two programs:** the player's own `default.xbe` ("original"), and the same with our three functions in the original's places ("ours"). `tools/xbox/link/own.py` made the second. `link/final.py` cannot: it takes the player's bytes for whatever differs.
- **The same buttons for both,** from a file. With the emulator's two threads off, two runs of one program are the same in every point.

### Ten runs
"Seconds" are the game's. Most begin at another place than a new game does, with weapons in hand: "To do it again" says how.

| Run | What happens | Seconds | Pictures the same | What of the three ran, and how often |
|---|---|---|---|---|
| `walk` | subway: through a door and back, a text, the pause, the map, some steps | 84 | 168 of 168 | `PackedFileGetInfo` 3 |
| `rooms` | subway: into the next scene, where Henry meets Cynthia: a cutscene with voices | 110 | 220 of 220 | `PackedFileGetInfo` 3 |
| `hall` | the same, but he arrives for the first time: the cutscene on the escalator comes in front | 150 | 300 of 300 | `PackedFileGetInfo` 3 |
| `fight` | subway: a dog; Henry has the iron pipe, hits it four times and is bitten, from 60 of his 100 down to 39.8 | 74 | 148 of 148 | `PackedFileGetInfo` 1 |
| `death` | the same with little life: he dies, and the game is over | 90 | 180 of 180 | `PackedFileGetInfo` 3 |
| `eileen` | hospital: Eileen, fully cursed, and two nurses; Henry dies | 84 | 168 of 168 | `EilMakeCursedTexture` 2,348 |
| `sink` | room 302, haunted: he stands at the bleeding sink until it kills him | 74 | 296 of 296 | `DrawPartNoLight` 2,485 |
| `save` | room 302: the game is saved | 76 | 152 of 152 | `DrawPartNoLight` 3,591 |
| `load` | each program loads the other's saved game | 70 | 140 of 140 | `DrawPartNoLight` 5,255 |
| `options` | the title, the options menu and the empty list of saved games | 66 | 132 of 132 | `PackedFileGetInfo` 2 |

- **Sound:** 869 seconds compared, every sample the same.
- **The game's numbers** (place, life, scene, the state of the random numbers), once in every frame in which Henry is there: 7,700 frames, all the same.
- **The damage to enemies** in the three runs with a fight: `fight` 4 times, `death` 2, `eileen` 11, each time the same amount.
- **The saved games** of both programs are the same files, byte for byte: `sh4_save_00.dat`, `sh4_common.dat`, `SaveMeta.xbx`, `saveimage.xbx`.
- **The lines in which `DrawPartNoLight` differed** were one loop for pictures that move on a surface. Only 5 of the disc's 451 models can reach it, all in the haunted flat. So `sink` is the one run of these ten that tested them: 2,183 passes through the loop.
- **The results of `PackedFileGetInfo`** were also read directly at its end, in four minutes of play: the same. Pictures hardly test this function, see below.

### Sixteen runs more, to other places
| Run | What happens | Seconds | Pictures the same | What of the three ran, and how often | Damage to enemies |
|---|---|---|---|---|---|
| `forest` | forest: two dogs, a handgun; one dog dies | 84 | 168 of 168 | `PackedFileGetInfo` 2 | 15 times |
| `water` | water prison: Henry aims and strikes; no enemy comes | 84 | 168 of 168 | `PackedFileGetInfo` 2 | none |
| `building` | building world: a group of Gumheads; Henry dies | 84 | 168 of 168 | `PackedFileGetInfo` 1 | 18 |
| `ghost` | a train of the subway: he strikes at nothing; no ghost came | 84 | 168 of 168 | `PackedFileGetInfo` 1 | none |
| `ghost2` | a platform of the subway: two ghosts | 84 | 168 of 168 | `PackedFileGetInfo` 1 | 7 |
| `boss` | the Wall Men, with the revolver; not won | 84 | 168 of 168 | `PackedFileGetInfo` 1 | 4 |
| `bosswin` | the same with the handgun, whose shots do twenty times the damage in both programs: won | 120 | 240 of 240 | `PackedFileGetInfo` 2 | 5 |
| `last` | last stage: the film before it, Walter; Henry dies; the title, a new game | 110 | 220 of 220 | `DrawPartNoLight` 1,126 | none |
| `ending` | the ending "Mother", begun by the flag for Walter's fall: film, names, results, a saved game | 200 | 400 of 400 | `PackedFileGetInfo` 3 | none |
| `eilforest` | forest: Eileen, half cursed, a burning ghost and a Twin Victim; Henry dies | 74 | 148 of 148 | `EilMakeCursedTexture` 1,977 | 17 |
| `haunt1` | room 302, everything haunted, in the living room | 74 | 148 of 148 | `DrawPartNoLight` 46,205 | none |
| `haunt2` | the same in the bedroom: a cutscene | 74 | 148 of 148 | `DrawPartNoLight` 8,264 | none |
| `bar` | subway: a dog and a healthy Henry, with the bar of his life; the dog leaves him alone | 74 | 148 of 148 | `PackedFileGetInfo` 1 | none |
| `bar2` | `fight` with the bar of his life | 74 | 148 of 148 | `PackedFileGetInfo` 1 | 4 |
| `memos`, `memo2` | the map and the memos, with five memos and with all | 78 each | 156 and 156, all | `PackedFileGetInfo` 2 each | none |

Together 2,920 pictures, 1,445 seconds of sound, 15,848 frames of the game's numbers, and the saved games. Nothing differed.

### Can such a comparison see a mistake?
Six were planted, one at a time:

| Planted in ours | Pictures | Sound | Numbers or files |
|---|---|---|---|
| a wrong drift in the curse's stains (`eileen`) | 30 of 168 differ | the same | the same |
| a wrong number in `DrawPartNoLight`'s loop (`sink`) | 54 of 296 differ | 2,304 samples differ | the same |
| a wrong spread of the damage (`fight`) | **all the same** | 9,009 samples differ | life differs |
| the same for the damage to enemies (`fight`): the pipe takes 12.94 instead of 13.49 from the dog | **all the same** | the same | nothing of Henry's; only the damage to the dog differs |
| a wrong number in the saved game (`save`) | **all the same** | the same | the saved file differs |
| `PackedFileGetInfo` gives a size one byte too small (`fight`) | **all the same** | the same | the same; seen only at the function's end |

So pictures alone miss mistakes. That is why sound, saved games and numbers are compared too. The numbers are Henry's (place, life, scene, the state of the random numbers), and every loss of life of every enemy, with its amount: `pair.sh` stops both programs at the two functions through which it goes. What an enemy does without being hurt shows in the pictures only.

**One thing on the console's disk differs from run to run, for one and the same program too:** four bytes, 4 to 7, in each `Partition*.fatx`, behind the letters `FATX`. They change with the time of the run. They are not the game's data, so `cmp.py` leaves them out.

## A game with a change of your own
**It can be built and run, for some changes.** In one trial Henry was made 20 % faster, and it showed: 13.0 units in a frame before, 15.6 after, with the same buttons. In another the brightness at the start was changed, and that showed too.

What `own.py` can put in is narrow, because every piece of the program stands at a fixed address (`xbox/README.md`, "Can it be changed?"): a function that becomes no longer than its room, with no new number, text, variable or table. It names what it leaves out, and changes nothing else. After a change in a header run it without file names, over the whole tree; with a file name it says that other files read the header too.

## What these runs do not show
- **A real console.** Nobody tried one. The emulator calls itself unfinished; that its pictures and sound are the console's is not known. Two programs were compared in the same emulator.
- **The whole game.** Each run is one to three and a half minutes and begins at a chosen place. Nobody won against Walter, or against the Wall Men at the usual strength; the ending was begun by a flag, and it is one of four. No "Continue" after a death, no second place for saving. The apartments were not entered, nor, on the second visit, the platforms of the subway, the water prison and the building.
- **The bar of Henry's life.** The game draws it only when event flag 1506 is set (`miscGaugeDraw` in `misc_gauge.c`). Of the first ten runs only `sink` and `save` set it. So `fight`, `death` and `eileen` show no bar, and that is no fault of the programs.
- **How it sounds.** The recordings were compared with each other. Nobody listened.

## To do it again
Run everything in the project's folder. You need the set-up of `xbox/README.md` and all the disc's files in `original/xbox-us`, not only `default.xbe`: `cp -Rc work/disc/ original/xbox-us/`.

1. **The emulator** (some minutes):
   ```
   brew install cmake ninja nasm
   git clone https://github.com/PatrickvL/Xermu.git toolchain/emulator/xermu
   cd toolchain/emulator/xermu && git checkout 869c606 && git apply ../../../tools/xbox/play/xermu-mac.diff
   ```
   then the five lines of its `doc/design/building.md`, "macOS", and back to the project's folder.
2. **Your program:** change a function in `xbox/src`, then
   ```
   python3 -I tools/xbox/link/own.py
   ```
   It says what it put in and what it left out, and writes `work/xbox/link/own.xbe`. Without a change it is the original's file, and there is nothing to compare.
3. **The programs with another start:**
   ```
   F=tools/xbox/play/pairs
   python3 -I $F/start.py walk rooms hall fight death eileen sink save
   ```
   For each name it makes two folders, `build/play/original-<name>` and `build/play/ours-<name>`, as copies of the disc's files (on a Mac's disk a copy takes no room). `options` and `load` need the two programs without another start:
   ```
   cp -Rc original/xbox-us/ build/play/original
   cp -Rc original/xbox-us/ build/play/ours && chmod -R u+w build/play/ours && cp work/xbox/link/own.xbe build/play/ours/default.xbe
   ```
4. **The pairs.** Two emulators run at a time; each pair takes one to three minutes.
   ```
   B=$F/buttons
   zsh $F/pair.sh walk    original-walk   ours-walk    84 $B/walk.txt
   zsh $F/pair.sh rooms   original-rooms  ours-rooms  110 $B/rooms.txt
   zsh $F/pair.sh hall    original-hall   ours-hall   150 $B/hall.txt
   zsh $F/pair.sh fight   original-fight  ours-fight   74 $B/fight.txt
   zsh $F/pair.sh death   original-death  ours-death   90 $B/death.txt
   zsh $F/pair.sh eileen  original-eileen ours-eileen  84 $B/eileen.txt
   EVERY=250 zsh $F/pair.sh sink original-sink ours-sink 74 $B/sink.txt
   zsh $F/pair.sh save    original-save   ours-save    76 $B/save.txt
   zsh $F/pair.sh options original        ours         66 $B/options.txt
   P=$PWD/build/play
   HDD_A=$P/save-ours-save-hdd HDD_B=$P/save-original-save-hdd zsh $F/pair.sh load original ours 70 $B/load.txt
   ```
   The sixteen others, the seconds from their table (six to ten minutes for four at a time):
   ```
   python3 -I $F/start.py forest water building ghost ghost2 boss bosswin last ending eilforest haunt1 haunt2 bar bar2 memos memo2
   zsh $F/pair.sh forest original-forest ours-forest 84 $B/forest.txt        # and so on
   ```
   `bosswin` needs stronger shots in both programs, before its pair: in `work/xbox/start-bosswin/src/sh4/game/enemy/en_battle.c` write `damage *= d * 20.0f;` for `damage *= d;`, then
   ```
   for w in original ours; do X=build/play/$w-bosswin/default.xbe
   SH4_XBOX_TREE=work/xbox/start-bosswin python3 -I tools/xbox/link/own.py work/xbox/start-bosswin/src/sh4/game/enemy/en_battle.c -b $X -o build/play/bw.xbe && mv build/play/bw.xbe $X; done
   ```
   Each prints how many frames, pictures, samples and files are the same, what damage was done to enemies, and how often each of the three functions was called. The last line says THE SAME or NOT THE SAME, and the exit status is 0 or 1. A change that is meant to show gives NOT THE SAME, and the lines above say where. The pictures are in `build/play/<run>-<folder>`, the sound beside it as `.wav`.
5. **To look at a run:** in `build/play`, `python3 ../../tools/xbox/play/sheet.py out.png 8 3 walk-ours-walk/guest_*.png` joins its pictures into one.

Steps 3 and 4 were tried once more on Dec 27, 2026, with one run, `walk`, and with an emulator that was built already: THE SAME, as it must be, since `own.xbe` was the original's file.

### The files for it
| In `tools/xbox/play/pairs/` | What it is |
|---|---|
| `starts/<name>.c` | the start of a run, as C: stage and scene, Henry's place, what he carries, which events are over. `start.py` puts it in the place of `GameSpecialModeItemInit` (`game_misc.c`), the last function a new game calls |
| `buttons/<name>.txt` | the buttons, one a line: `43000:a:100` holds A for 100 thousandths of a second from the game's 43rd second on; `ly-:3500` pushes the left stick all the way up or down for that long. The emulator's `src/frontend/input_script.hpp` lists all words |
| `start.py`, `pair.sh`, `state.py` | make the programs; run and compare a pair; compare the game's numbers and the damage to enemies in the emulator's logs |

### To read a value while the game runs
`XERMU_BREAK` stops at an address each time the program comes there, writes a line into the log and goes on. `XERMU_BREAK_MEM` adds bytes of memory. This writes Henry's place, three floats, in every frame of a run of 60 seconds:
```
zsh tools/xbox/play/run.sh try build/play/original-walk 900 XERMU_BREAK=1318d0 XERMU_BREAK_LIMIT=1000000 XERMU_BREAK_MEM=cb5020:c -- --steps 100000000 --guest-seconds 60 --input-script tools/xbox/play/pairs/buttons/walk.txt
grep 'mem 0x00CB5020' build/play/try.log | head
```
