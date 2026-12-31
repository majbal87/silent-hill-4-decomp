# Who is who: the developers' words for the characters

The code uses the developers' own working names, not the names players know. They are kept as they are, because they are the developers'. This page says who each one is in the game.
Each folder's main file says the same in its first lines, with how that character behaves.

| In the code | In the game | Where |
|---|---|---|
| `player` | Henry Townshend | `src/sh4/game/player/`; his fighting in `player/battle/` |
| `eileen`, `eil_` | Eileen Galvin | `src/sh4/game/eileen/` |
| `killer` | Walter Sullivan, who hunts the player through the second half of the game; `en_killer_last.c` is the last fight, with his real body (`EnemyKillerBody...`) | `src/sh4/game/enemy/killer/` |
| `pickgirl` | the ghost with the long hair, Cynthia Velasquez | `enemy/pickgirl/` |
| `flames` | the burning ghost, Jasper Gein | `enemy/flames/` |
| `fat` | the fat ghost that sings, Andrew DeSalvo | `enemy/fat/` |
| `scratch` | the ghost that jerks like a scratched record, Richard Braintree; and `NURSE`, the hospital's Patients, built from the same code | `enemy/scratch/` |
| `multi` | the ordinary ghosts; the pattern for the other ghosts | `enemy/multi/` |
| `ghost` | what all ghosts share: going into walls, coming after the player from another scene | `enemy/ghost/`, top of `include/en_ghost.h` |
| `twins` | the Twin Victims | `enemy/twins/` |
| `jinmen` ("man face") | the Gumheads | `enemy/jinmen/` |
| `hyena` | the dogs | `enemy/hyena/` |
| `kabe` ("wall") | the Wall Men | `enemy/kabe/` |
| `wheel` | the wheelchairs ("Wheelmen" in the code) | `enemy/wheel/` |
| `buzz` | the Buzzes, winged things that fly at the player's head | `enemy/buzz/` |
| `hil` | the leeches | `enemy/hil/` |
| `mm` | the worm that lies in the way and cannot be killed | `enemy/mm/` |
| `mush` | the mushrooms that burst when touched | `enemy/mush/` |
| `cell` | the cells, small strips that wander about | `enemy/cell/` |
| `3ldk` | room 302, Henry's flat | its events in `src/sh4/game/event/3ldk0/`; Henry in the flat: `src/sh4/game/player/player_3ldk*.c` |
| `phenom` | the hauntings of room 302 (the clock, the dolls, the phone and the others) | `src/sh4/game/room/` |

People who only appear in scenes of the story have no folder: `src/sh4/game/gamemain/demo/` plays their finished animations, and `src/sh4/game/event/<stage>/` begins the scenes.
More on how the pieces hang together: [START-HERE.md](../START-HERE.md#the-characters) and [reading-the-game.md](reading-the-game.md).

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
