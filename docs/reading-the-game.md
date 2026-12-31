# Reading the game's source

For somebody who has never seen this project and wants to find a thing in it, understand it, or change it. What the project is and how it is set up:
[README.md](../README.md). File names below are inside `src/sh4/` unless they begin with `src/pc`, `src/sglib` or `include`.

## Three questions first

**Must the program still give the same bytes?** Only if you want to stay with the proven version. Then run both checks after every change: `python3 -I tools/match.py`
(one file: `python3 -I tools/match.py src/.../file.c`) and `python3 -I tools/link/final.py`. If you want to change what the game does, the bytes will differ, and that is
right: `match.py` then names the functions and tables that are no longer Konami's. A function on that list that you did not touch is worth a look.

**How is it built?** With the original compiler and linker, which [README.md](../README.md#build-it), "Build it", tells you how to get. `match.py` and `final.py` prove the sources and put the
game's bytes back wherever something differs. **A program with your change in it is made by `python3 -I tools/link/own.py`:** [docs/changing-the-game.md](changing-the-game.md) tells how, and what can
break. It needs the original libraries.

**How do I test one scene?** The program runs: tried on a Mac in CrossOver. The first two of these work now, the third is untried:
- `python3 -I tools/tests/run.py` runs small programs that call single functions of the source and check what they give. A new one is a file in `tools/tests/`; the first
  lines of `run.py` say how.
- `game/objs/scene_obj_data_<stage>.c` lists everything that stands in a scene, so you can read what a scene does without running it.
- Untried: start the game in the scene you want. A new game begins where `GameInit` (`game/gamemain/game_init.c`) says, `GameSetNextStage(GAME_STAGE_3LDK, 2)`.
  Put another stage and scene there and build with `own.py`. No event of the story is done then; for the second half of the game, `EVENT_LATTER_HALF` must be set too.

## From the start of the program to one room

1. **Start.** `WinMain` (`src/pc/main.c`) sets everything up and then runs the loop: 30 times a second it reads the pads, calls `MainStep`, lets the sound work and shows the picture.
2. **Step.** `MainStep` (`common/step.c`) runs one of the program's steps: logo, film, title, loading, options, game. In the game that is `StepGame`, and it calls `GameMain`.
3. **A frame of the game.** `GameMain` (`game/gamemain/game.c`) runs `GamePlay`, and that runs a list of functions, one after the other: `game_play_flow` when the player plays,
   `game_demo_flow` in a scene of the story, `game_pause_flow` in the pause. **These lists are the best table of contents of the game.**
   Two things are not in them: the menus of the pause (`GamePauseMain`, called just before), and what lies over the picture, such as filters, gauge and texts (`GameExecPostdrawOt`, called by `WinMain`).
4. **Stage.** A stage is a world: the flat, the subway, the forest... (`GAME_STAGE`, `include/gamemain.h`). `GameStageMain` (`game/gamemain/game_stage.c`) loads its files and then hands over
   to `Game3ldkMain` (`game_3ldk.c`: the flat and the tunnels) or `GameAnotherWorldMain` (`game_anotherworld.c`: all others).
5. **Scene.** A scene is one room or place of a stage; it is what lies between two doors. In both of these files a table of functions takes the scene from loading its files (`GameFileLoadScene`,
   `game_fileread.c`) through `GameCommonSceneSet` and, every frame, `GameCommonSceneMain` (`game_common.c`) to its end, when a door sets `gamew.next_scene`.
6. **Objects.** Whatever acts in a scene is an object (`sfObj`, `include/sys_apps.h`): the player, an enemy, an event, the camera. It has a function that runs in every frame, and one each to make,
   draw and remove it. `GameObjSetScene` (`game/objs/game_objset.c`) makes them from the scene's list in `scene_obj_data_<stage>.c`; `include/scene_obj_data.h` explains the words of the lists.
7. **Events.** Texts, items, doors and scenes of the story are events. The head of `include/game_event.h` tells how one runs. Each stage has its own in `game/event/<stage>0/`; its line in
   the scene's list is `EVENT(name)`: search for that name.

**To understand one room:** find it in `scene_obj_data_<stage>.c` (`SCENE(7)`; the first scene of a list stands in the line that begins the list; for the flat, subway, forest, water prison
and building the second half of the game has a list of its own, `..._l_start`), then look up each name in its lines. The short names are `rl` the flat, `sb` subway, `fr` forest, `mz` water prison, `bd` building, `ie` apartment house, `hs` hospital,
`cm` apartment house of long ago, `st` spiral, `ls` last stage, `gt` tunnels. So `bd18` is scene 18 of the building. Only the flat counts from 0: `rl01`
is its scene 2, the bedroom.

## Where is ...?

| Subject | Files | Open first |
|---|---|---|
| the hauntings in the flat | `game/room/phenom_*.c`; the table is `phenom_data.c` | `PhenomControlSet` in `phenom_control.c`; it waits for the flag `EVENT_FLAT_HAUNTED` |
| Henry | `game/player/`; what the player presses: `player_another_ui.c`, `player_3ldk_ui.c` | `PlayerAnotherWorldNormalObj` in `player_normal.c`, in the flat `Player3ldkNormalObj` in `player_3ldk.c` |
| a fight | `game/player/battle/` for Henry; `game/gamemain/battle/` what an attack is; `game/enemy/en_battle.c` what it does to an enemy | `PlayerBattleMain` in `player_battle.c` |
| Henry's health and what takes it | `life` (100 is full), `life_max` and `def` in `_PLAYER_WORK` (`include/player.h`). `game/player/player.c` takes health and gives it back: `PlayerDamage`, `PlayerRecover` and the two for the ampoule and the first-aid kit. An enemy's hit arrives in `game/player/battle/player_battle_hit.c` (`battle_hit`), which asks the attack how much it hurts (`BattleHitGetDamage`). What hurts him only because he is near it, a ghost or a haunted place in the flat: `player_battle_curse.c` beside it. An enemy's health: the rows "a fight" and "an enemy" | `PlayerDamage` in `player.c` |
| Eileen | `game/eileen/` | `Eileen` in `eileen.c` |
| an enemy | `game/enemy/<kind>/`; what all share is in `game/enemy/en_*.c`; how much health each has, by difficulty: `game/enemy/enemy_parameter.c` (its head says which of its other numbers are used) | the head of `include/enemy.h`, then `en_twins.c` as an example |
| who stands where, items, texts | `game/objs/scene_obj_data_*.c`, `game/event/` | the scene's lines in the list |
| what has happened already | `include/event_flag.h`; which event sets which flag: `game/event/flags/event_flag_table_<stage>.c`. That an item was taken is noted three times: its event's flag, `game_get_item.c`, `game_item.c` | `include/event_flag.h` |
| the endings | `game/event/event_epi.c` chooses one when Walter dies (`EnemyKillerDead` in `game/enemy/killer/en_killer_last.c`): by whether Eileen died in the last fight (`EileenEventEndingType` in `game/eileen/eileen_event.c`) and whether enough hauntings were driven out of the flat (`PhenomGetCurseForEnding` in `game/room/phenom_control.c`). `game/event/last0/ev_last0_demo.c` plays its film, `game/misc/misc_result.c` is the page after it | `EventEpilogueSet` in `event_epi.c` |
| saving and loading | `game/gamemain/save_data.c` what is saved; `sys/storage/save_main.c` the screens; `src/pc/save_file.cpp` the file | `MakeSaveData` in `save_data.c` |
| music and sounds | `sys/sound/`; music that belongs to places: `sd_track.c`; the PC's own part: `src/pc/sound/` | `sfSdCallEx` (music, voices) and `sfSeCallEx` (sounds) in `sf_sound.c`; quieter in menus: `sfSdPause` in `sound.c` |
| menus | `game/misc/misc_*.c`: items, chest, map, memos, options, title; the pause: `game/gamemain/game_pause.c` | the file with the menu's name |
| the options | `game/misc/misc_option.c`; everybody reads them through `miscOptionGetPtr`. Look here first: the switch you want may exist | `miscOptionMain` in `misc_option.c` |
| items and what they do | `game/gamemain/game_item.c`, `game_get_item.c` | the head of each |
| texts on the screen | `game/message/`; which text is meant: `msg_*.c` beside the events | `MessageCtrlDtMain` in `message_ctrl_dt.c` |
| the camera | `game/gamemain/camera/` | `CameraMain` in `game_camera.c` |
| drawing | things: `game/objs/game_obj.c`; rooms and figures: `src/sglib/renderer/`; flat pictures: `sys/raster/sf_2d.c`; Direct3D: `src/pc/gs_state.c`, `src/pc/d3d_*.c`. That is not a closed layer: 21 files outside `src/pc` call Direct3D 8 themselves (`python3 -I tools/porting_places.py d3d -v` lists the places; a search for `IDirect3D`, `SET_RS`, `SET_TSS` also finds about ten that only hold a texture), most of all `sys/geometry/sf_shadow.c`, `sys/env/raster.c`, `sys/raster/sf_2d.c` and `src/sglib/renderer/`; the shaders are byte code in `src/pc/shaders/` | `GameObjRender` in `game_obj.c`, `pcPrimDraw` in `sf_2d.c` |
| how a texture gets to the screen | On the PC a picture lies in the data files as Direct3D wants it (`pcFileTexture` in `include/pc_preload.h`), and once more for each of its color tables. `sys/storage/sf_fileread.c` loads the file. `src/pc/preload.c` makes the Direct3D textures as soon as a stage's or a scene's files are read; for the others `pcFileTextureGet` in `src/sglib/texture/EHtexture/sg_texarc.c` does it at the first use, and `src/pc/resource_cache.cpp` keeps the list of them. Whoever draws asks `sg_texarc.c` for the texture and sets it: flat pictures in `sys/raster/sf_2d.c`, rooms in `src/sglib/renderer/EMrender/sg_emrender_texture.c`, figures in `src/sglib/renderer/TErender/model3_texture.c` (set by `SetPartTexture` in `model3_vu1.c`). On the Xbox nothing is made: the file holds the texture's head itself (`xbFileTexture` in `xbox/src/sglib/texture/EHtexture/sg_texarc.c`) | `preloadTextures` in `preload.c`, then `pcTexSet` and `pcTexSetClut` in `sg_texarc.c` |
| film grain, haze, blur | `game/effect/filter/`, `sys/raster/sf_filter*.c` | `GameFilterNoiseDraw` in `game_filter_noise.c` |
| doors and where they lead | `game/gamemain/game_scenelink.c`, `game/gamemain/access_data/` | `GameSceneLinkMoveExecute` in `game_scenelink.c` |
| the data files | what is in them: [file-formats.md](file-formats.md). `sys/storage/sf_filetable.c` (the files by number, but not all: films, sound and some texts are missing), `include/sys_storage_files.h` (a name, `FILE_x`, for each file's number), `sf_fileread.c`; which files a scene loads: `game/gamemain/scene_file/scene_file_<short name>.c`, second half `..._l.c`. **What you put into a scene needs its files there** | the head of `include/sys_storage.h`, then `sfFileLoad` in `sf_fileread.c` |
| keyboard, mouse, pad | `src/pc/input.cpp`, `sys/apps/sf_pad2.c`, `game/gamemain/game_pad.c` | `sfPadRead` in `sf_pad2.c` |

Everything else: every file, also every header in `include/`, begins with a sentence that says what it is for.

## What to know before reading

- One unit of length is 5 mm: 200 is a meter (`METER(1.5f)`). **y points down**, so a smaller y is higher. Angles are radians (`RAD(30)`). A frame is a thirtieth of a second.
- "3LDK" is room 302, Henry's flat. "Another world" is every stage but the flat and the tunnels. "Latter half" is the second half of the game.
- `gamew` is the state of the game (`include/gamemain.h`), `playerw[0]` is Henry, `playerw[1]` Eileen (`include/player.h`).
- Most names are the developers' own, spelling mistakes included; those of ours are listed in [docs/our-names.tsv](our-names.tsv), except parameters and other local variables. All comments are ours and can be wrong; the code is proven.
- `// PC 0x...` is a function's place in the program. `MATCH:` and `ORDER:` mark a form that only the exact bytes need: if you do not need those, you may write it better.
  `STAND-IN:` right bytes, but not known what the developers wrote. `BUG (original):` a mistake of Konami's that is in the shipped game; all of them: [docs/faults.md](faults.md).
- Functions named `sce...` were Sony's on the PS2. Those that calculate are in `src/pc/libvu0.c`; the others do nothing on the PC (`src/pc/ps2_sys.c`).

## Before you change something

Search for the name in `src` **and** `include`: who else reads the value, who else calls the function? Three things to expect:
- **An enemy or an event is described in several places**: its own file, the scene's list, `event_flag.h`, what `en_manage.c` remembers when the player leaves, and the saved game.
- **One number is often used for two things**, and the enemies' tables have five rows for the difficulty, of which only 1, 2 and 3 (easy, normal, hard) are used.
- **What looks like a mistake may be one.** Look into [docs/faults.md](faults.md) before you "repair" it, or wonder why it does not work.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
