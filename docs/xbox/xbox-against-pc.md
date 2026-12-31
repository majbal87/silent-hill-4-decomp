# Silent Hill 4: the Xbox version against the PC version

Read from the two decompilations and from the files of one copy of each version.

**Nothing here was seen on a screen or heard.** The page says what the two programs do. How that looks and sounds is worked out from it, and has to be seen before anything is built on it.

- **Xbox** = the American disc (program built June 29, 2004). **PC** = the version that GOG sells; where it differs from the PC game of 2004, that is said.
- **What the code shows** stands in the tables. **What is better** is an opinion and stands in a part of its own.
- For one version with the best of both, go to the last part: "For a version with the best of both".

## The answer, in half a page

**The game itself is the same.** Enemies' health and strength, weapons, items, rooms, songs, voices and the English story are the same. An attack works the same: it comes when the button is let go, because holding it charges the blow. What differs is around the game: how it is drawn, how it sounds, how the controls feel, and how it saves.

**What a player meets all the time:**
1. **The buttons.** On the Xbox a button acts when it is pressed. On the PC a button of the pad or keyboard mostly acts when it is let go: examine, open, cancel, pause, map, choices in menus.
2. **The shape of the picture.** Both show the same from side to side. From top to bottom the Xbox shows 8 % more, so people and things come out 7 to 8 % lower for their width.
3. **Darkness.** The Xbox starts with settings that darken the picture to three quarters of itself at the most, and take a little more away. How much it is on a real screen was not measured. The PC starts with a picture that is left alone, or nearly.
4. **Sharpness.** The Xbox picture is always 640 x 480 and softened on purpose. The PC goes up to 3840 x 2160.
5. **Shadows.** On the Xbox they are there without an option, lighter, and laid three times for a soft edge. In GOG's game they are off at first; switched on, they are darker and, on a large picture, should be harder.
6. **Walking.** On the Xbox it counts how far you push the stick. The PC knows only "not pushed" and "fully pushed".

**What only one of them has:**
- **Only the Xbox shows a mist over the whole screen** in the forest and the building world of the second half, on the water prison's tower and in the last fight. The PC has the code, but a fault makes it invisible. How the mist looks, nobody has seen.
- **The PC's chance is faulty.** Some things that are chosen by lot never come. GOG repaired it for the hauntings only.
- **The Xbox has six speakers and an echo.** GOG's game has no echo, but for one slip.
- **The Xbox keeps each saved game in its own file.** On the PC one damaged byte loses all 30 games.
- **The PC has a pause menu, free choice of keys, mouse and keyboard, five Western languages and wide screen.**
- **Two enemy rules are broken on the Xbox:** mushrooms hardly ever grow from bodies, and an enemy past the left or upper edge of the picture counts as in the picture.

**By the code the Xbox's start settings darken the picture.** Brightness 6 and contrast 7 take that away in the last drawing step. How dark it looks on a screen was not measured.

**Can one game have both?** Mostly yes. The PC still has the code for most of what the Xbox shows. The last part of the page lists it piece by piece.

## How to read the tables

| Word | Meaning |
|---|---|
| **code** | both sources say it, and the Xbox function gives the disc's program byte for byte. It says what the program does, not how it looks |
| **files** | measured in the two sets of files ([data-files.md](data-files.md)) |
| **likely** | the code says it, but the result hangs on something outside the program |
| **not confirmed** | true in the code, but whether a player meets it is not known |

- The last column says where: a file, then the function. Xbox files are under `xbox/src`, the PC's under `src`, with the same names unless both are given.
- Percentages are worked out from the numbers in the code, not measured on a screen.
- All 7,853 of the Xbox's functions match today.

## Controls

| Thing | Xbox | PC | In play | How sure | Where |
|---|---|---|---|---|---|
| **When a button acts:** examine, pick up, open; cancel; step back; pause; map; choices in menus and questions | when it is pressed | when it is let go. The mouse acts when pressed | The PC answers a moment later, by as long as you hold the button | code | `pc/input.cpp`: Xbox `Pad::read`, PC `Input::update` (`trigger`) |
| Attack and shot | when the button is let go | the same | Holding it charges a strong blow | code | `player_another_ui.c` `PlayerUISet` |
| Using an item; moving through a menu | when pressed | the same | | code | `player_another_ui.c` `PlayerUIItemORShoot`; `sf_pad2.c` `sfPadRead` |
| **Stick** | how far you push it counts, in any direction. Outside the flat Henry walks at 40 % of his speed or more | 0 or full, eight directions | Slow walking is possible on the Xbox only | code | `pc/input.cpp`; `sf_pad2.c` `PadAnalogGet` |
| On a diagonal | the same speed as straight on | 8 % too fast, and 4 degrees off | A PC fault | code | `sf_pad2.c` `PadAnalogGet` |
| **Rumble** | two motors, each with strength and length | on or off, one strength for both | | code | `pc/input.cpp`; `sf_pad2.c` `sfPadActuatorRun` |
| Rumble when you look through a hole, open the box or save | is stopped | is not stopped | | code | `ev_3ldk0_peepdoor.c`, `ev_3ldk0_peeproom.c`, `ev_3ldk_save.c`, `ev_cmn_itembox.c` |
| Choosing buttons | three ready layouts | every key, mouse and keyboard | | code | `misc_keyconf.c` |
| Running | shares the button for cancel | a key of its own on the keyboard. On a gamepad, as GOG ships it, the same button as cancel until you change it | | code; `input.ini` | `player_another_ui.c` |
| While the view turns to a thing in room 302 | you can still turn and step sideways | both are blocked | The PC can get stuck here, see "Faults" | code | `game_pad.c`, `player_another_ui.c`, `game_camera_3ldk.c` |
| Four gamepads | all count as one | one | | code | `sf_pad2.c` |
| Gamepad pulled out | the game stops and asks for it | nothing. The box is in the program and never comes | | code | `wait_screen.c` |
| START and BACK held for two seconds | back to the title | not there | | code | `pc/main.c` `MainLoop` |

## Picture

| Thing | Xbox | PC | In play | How sure | Where |
|---|---|---|---|---|---|
| **Shape of the 3D picture** | from side to side as on the PC, 8 % more from top to bottom | less from top to bottom | On the Xbox things are 7 to 8 % lower for their width. On a screen of exactly 4 to 3 neither is quite right: worked out, things are 11 % too flat on the Xbox and 4 % on the PC | code | `raster.c` `sfSysEnvPixelAspect`; `sf_camera.c` `sfCameraInit`; PC also `sg_screen.c` |
| Wide screen | none | GOG's: the same from top to bottom, a third more from side to side | | code | PC `sf_camera.c`, `sg_screen.c` |
| **Size** | always 640 x 480 | up to 3840 x 2160 | | code | `d3d_device.c` `d3dStart`; PC `main.c` |
| TV filters | softening on, flicker filter 5 | none | Softer on the Xbox, and no menu changes it | code | `d3d_device.c` `d3dStart` |
| **Brightness and contrast at the start** | step 5 and 5: the picture darkened to x 0.75 at the most, then 8 of 255 taken away | step 4 and 5: brightness leaves it alone; for the contrast see the next row | On the Xbox a middle grey of 128 becomes about 88 at the darkest, a dark 40 about 22. The multiplying goes by a strength stored with each point of the picture (its alpha); these figures hold where that is full, and where it is less the picture darkens less. It was not measured | code for the numbers | `misc_option.c` `def_option`; `misc_opt_screen.c`; `raster.c` `DrawToDisp` |
| Contrast above the neutral step | step 7 is neutral; step 8 gives x 1.13 | step 4 is neutral; the code asks for x 1.13 at step 5 and more above. **Likely it does nothing:** by Direct3D's rule, numbers for this kind of pixel shader end at 1 | Not tried. GOG's own `d3d8.dll` may do otherwise. `docs/faults.md` takes it to be visible | Xbox code; PC likely | `raster.c` `DrawToDisp` |
| **Mist over the whole screen** | drawn | the fault: strength always 0 | See below. Not seen by anybody | code | `game_tex_fog.c` `TexFog_Draw`; `gs_state.c` `gsSetAlpha` |
| **Shadows: when** | without an option. None in scene 31 of the water prison and in cutscenes 19, 47 and 67 | an option, off when GOG's game is first started. Switched off, 24 scenes of the water prison, 2 of the hospital and 1 of the flat still have them | | code | `sf_chara.c` `sfCharacterShadowDraw`; `sf_shadow.c` `ShadowDraw`; `sg_svrender_vd_vu1.c` |
| Shadows: how dark | flat 24 %, forest and building 26 %, water prison 33 %, hospital 23 %, tunnel 20 % | 35, 42, 53, 37 and about 32 % | In these worlds the PC's are 1.5 to 1.6 times as dark | code | `sf_shadow.c` `ShadowDraw` |
| Shadows: how soft | three copies, 2.5 pixels apart, on a picture 640 wide | two copies, 2 pixels apart, on any width | On a large PC picture 2 pixels are nearly nothing, so the edge should be hard | code; the look is reasoned | the same |
| Shadows: how far they can reach | 10 m along the light, for every kind of light (a light can set another length) | twice that for a light with a direction | The same wherever floor or wall is that near. Farther away only the PC's gets there | code | `sg_svrender_vd_vu1.c` `SendMeshVU1` |
| Far walls | one size of each picture | up to 6 smaller copies, taken for what is far away | Without them far walls usually shimmer when the view moves. Not seen | code and files | PC `sg_emrender_vu1.c` `UpdateGSEnv`; `data-files.md` |
| Pictures of walls and figures | 2,885 pictures, 256 colours, no loss | 96 % compressed with loss, same size | Fine noise in the PC's. Henry's are exact on both. Exceptions: four event pictures of room 302 are 2.1 to 2.5 times brighter on the PC, and three small ones differ | files | `data-files.md` |
| Grain over the picture | up to 14 % in the worlds; flat 8 %, later 16 % | 9 %; 6 %, later 13 % | Stronger on the Xbox. Both can switch it off | code | `sf_filter_noise.c` `sfFilterNoiseSet`; `game_filter_noise.c` |
| White flicker: pain, death, the tunnel, some cutscenes | twice as strong: at death up to 19 % | up to 9 % | | code | `sf_filter.c` `sfFilterFlash` |
| Light on figures | about 7 % brighter; things lying about that you can take, up to twice as bright | plain | Before the darkening. Items should stand out more | code | `model3_vu1.c` `DrawPartLit`, `DrawPartPhong`, `DrawPartBlinn`; `game_obj.c` `GameObjRender` |
| Light in rooms | same light data, same 121 light programs | the same | The rooms are not lit brighter to make up for the darkening | code, files | `sg_emrender_vu1.c`; `vs_room.h` |
| Fog in the forest | reaches the ground and trees half again as far away | nearer | You see farther on the Xbox. Figures keep the nearer fog | code | `sg_emrender_vu1.c` `UpdateVUEnv` |
| Worm's creeping skin | 512 x 512 | 256 x 256 | Finer on the Xbox | code | `en_tex_earthworm.c` |
| Curse on Henry: red edge | full strength | two thirds | | code | `player_battle_curse.c` `PlayerCurseSet2DEffect` |
| Curse on Henry: red over all | half the PC's | twice the Xbox's | | code | `sf_filter.c` `sfFilterFadeRed` |
| Eileen's curse stains | spots creep, and there is a third kind | spots stand still | | code | `eil_sub.c` `EilMakeCursedTexture` |
| Sword that pins a ghost | its glow swells and fades with the pulse | the added glow does not follow it | | code | `player_sword.c` `PlayerSwordObjRender` |
| Muzzle flash of the revolver | in the right place | can stand beside the muzzle | | code | `player_weapon.c` `PlayerWeaponAttackGun` |
| Sparks | fade evenly; left out when partly off the picture | brighter, and flicker from a number too large | | code | `line_spark.c` `Make_LineSpark_Packet` |
| After-images of Walter in the last fight | drawn once | drawn twice | More solid on the PC than meant | code | `game_obj.c`; `en_effect_afterimage.c` |
| Slime trail of the leech, when it disappears | half as strong | full | | code | `en_effect.c` `eedbpww_make_packet_rev` |
| Black bars in cutscenes | cover 32 % of the height | 27 % | The strip between them is lower, but shows the same part of the scene, because the Xbox picture is taller | code | `game_gui.c` `GameGuiInitBelt` |
| Picture after a cutscene | comes back in 2.1 seconds | 1.1 seconds | Going dark takes 1.1 on both | code | `ev_cmn_demo.c` `DemoAutoFade` |
| Menu pictures | not smoothed when enlarged | smoothed | Edges may look rougher on the Xbox | code | `sf_2d.c` `sf2dBaseInit` |
| Text shadow, green text | closer shadow, stronger green | wider, paler | | code | `sf_message.c` |

**The mist, in more words.** It is one colour mixed over the finished scene, without a picture in it. Its strength wanders between 15 % and all of a value that each place has.

| Where | Colour | The most it covers |
|---|---|---|
| Forest, second half, most scenes | dark grey | 12 to 41 % |
| Forest, first half, scene 13 only, once Henry has the rusty bloody key | dark grey | 8 % |
| Building world, second half, scenes 1 to 5 and 18 | dark grey | 35 % |
| Water prison's tower, first half | **white** | 21 % |
| Water prison's tower, second half | light grey-blue | 33 and 37 % |
| Last fight | dark brown-grey | 27 % in the cutscene, 12 % in the fight, then gone |

- On the PC the smaller drifting fog pictures are still there. Only the layer over the whole screen is missing.
- The PC's broken mist stands in `docs/faults.md` too.

**Films are not darkened.** They are shown without the last drawing step, on both.

**Four picture filters** (contrast, drawn look, grey, sepia) work in the Xbox's code and do nothing on the PC. It makes no difference: nothing in either game ever asks for them.

## Sound

The Xbox asks the console's sound setting once, at the start: mono, stereo or surround (`sound_engine.cpp` `openDevice`, `start`). The PC has an option; it starts with "Dolby", which is Windows' 3D sound.

| Thing | Xbox | PC | In play | How sure | Where |
|---|---|---|---|---|---|
| Songs, voices, cutscene sound | the same bytes | the same | 696 pieces, 279 minutes | files | `data-files.md` |
| **Songs and voices with six speakers** | songs also a fifth behind you; voices full in the centre and very faint behind | front only | | code | `sound_stream.cpp` `spreadOf`, `applyVolume` |
| Level music with six speakers | front full, centre a tenth, rear a fifth | front | | code | `sound_pack.cpp` `setVolume` |
| Sounds with a place | front, rear, centre, bass and echo. With the console set to mono: no place, no echo | "Dolby": Windows' 3D sound. Else left and right | | code | `sound_pack.cpp` `start3D`; `pc_sound.h` `is3D` |
| Sounds without a place, six speakers | in the middle: centre speaker only; never behind you | left and right | | code | `sound_pack.cpp` `setVolume` |
| **Echo** | on, for sounds with a place. Songs, voices and level music have none. Three settings, by world | none in GOG's game, because the check of the computer was cut out. One slip: looped sounds get it after the option is changed from "Dolby" to another | | code | `sound_engine.cpp` `setReverbStage`; `sound_pack.cpp`; PC `main.c` (`checkSpec`) |
| Level music's quality | 11,025 Hz, compressed 4 to 1 | 11,025 Hz, not compressed | The PC's copy is the cleaner one | files | `data-files.md` |
| Openings of 9 music loops and 17 effects | played once, then the loop | missing: the PC's files hold only the loop | | code and files | `sound_pack.cpp` `startSeq`, `start` |
| Steps, shots and hits in quick succession | overlap | the one before is faded out | | code | PC only: `SoundEngine::stopSame` |
| Several waterfalls at once | all are heard | with "Dolby" all; with mono or stereo only the loudest | | code | PC only: `SoundEngine::onlyLoudest` |
| The cassette in room 302 | leaves the radio's noise alone | sets it to 0 when the cassette starts; whatever plays the noise sets it again in the next frame | Whether you hear a difference is not known | not confirmed | `sound_engine.cpp` `startTrack` |
| Memo and map sounds while a menu turns the sound down | quieter | keep their volume | | code | `sound_engine.cpp` |
| Films | six speakers with surround; sound not compressed | two channels, compressed | | code, files | `movie_graph.cpp` `XmvPlayer::start` |
| Changing the sound setting in the pause | not possible | possible; it can crash the game or start the music over | The crash is a known PC fault | code | PC only: `SoundEngine::setOutput` |

## Menus and options

| Thing | Xbox | PC | How sure | Where |
|---|---|---|---|---|
| **Pause** | "PAUSE" and one button, to the options. No way from there to the map or the scrapbook; out of the game only by holding START and BACK | a menu: continue, options, map, scrapbook, quit | code | `game_pause.c` `GamePauseMain` |
| Options only the PC has | | resolution, gamma, sound output, shadows, free keys | code | `misc_option.c` |
| Turning or sidestepping in room 302, up and down reversed | on the buttons' screen | in the options | code | `misc_keyconf.c` |
| Language | Japanese, English, Korean. The console decides at the start, the options can change it | English, French, German, Italian, Spanish | code | `misc_option.c` `change_language` |
| Help lines with the buttons' pictures | in the item box, map and scrapbook | gone, but for the word for zoom on the map. The item box's still stands in the source, and nothing calls it | code | `misc_itembox.c` `HandlingInfoDisp`, `misc_map.c`, `misc_memo.c` |
| Map button inside the map | switches to the scrapbook | closes the map | code | `misc_map.c` `miscMapHandle` |
| Yes and no in a question | also react to a held direction | one press, one step | code | `message_handle.c` |
| Warning screen and scrapbook pages | a little margin above and below | fill the screen | code | `misc_logo.c`, `misc_memo.c` |
| Subtitles in cutscenes | 16 lines higher; two lines near the end come 2 to 4 seconds earlier | lower | code | `message_handle.c`, `misc_movie_message.c` |
| Loading picture | begins after 1 second; six pictures | after a third of a second; four of the six | code | `loading.c` `NowLoadingMain` |
| English texts | American spelling | British spelling; the same words but for about 20 small edits | files | `message_*_e.bin`, `message_*_b.bin` |

**The texts, checked letter by letter.** All English story texts of both versions were decoded.
- **The Xbox does not show more text than the PC** (for example in the newspaper in the building world, the red diary, the dolls' parts). The words are on both. The PC keeps in one text with pages what the Xbox keeps in several.
- One line is only on the PC: "The dryer sprayed blood all over the place...". One Xbox line has a word missing: "Get me the out of here..." (PC: "the hell out").

## Saving and loading

| Thing | Xbox | PC | How sure | Where |
|---|---|---|---|---|
| **Files** | one file for each of the 30 games, each with its own check | one file for everything with one check. One damaged byte loses all games, options and endings | code | `save_file.cpp`; PC `SaveFile::read` |
| A damaged game | listed as "Damaged game data." | none can be shown at all | code | `save_main.c` `McLoadMain` |
| Options | read while Konami's logo stands; kept only when you save a game | kept when you say yes | code | `save_main.c` `McCheckAtBoot`; PC `misc_option.c` `opt_Confirm` |
| Not enough room | leads you to the console's own menu | not asked | code | `save_main.c` `McCheckStart` |
| After loading | fades out first | starts at once | code | `save_main.c` `McLoadMain` |
| Yes and no bar in the save screen | a pulsing blue | invisible, a PC fault | code | `save_main.c` `McDrawYN` |

- Both delete a saved game from the save screen (BACK on the Xbox). Under each message the Xbox adds "Please don't turn off your Xbox console."
- How long loading takes was not measured on either side.

## Hauntings and chance

**The PC's random number** repeats the same 15 bits twice. So when the game picks "one of six", two of the six never come. The Xbox has a sound one (`sg_math_custom.c` `sgMathRandI`; PC `include/sg_math.h`).

| What it touches | Xbox | PC of 2004 | GOG today | Where |
|---|---|---|---|---|
| Hauntings: the superintendent, the dolls, the shoes, the sink | come | never | repaired | `phenom_control.c` `PhenomUpdate` |
| Two of six radio programmes in room 302 | as often as the others | rare | **still rare** | `ev_3ldk0_radio.c` |
| One of three texts at the writings in the forest | comes | never | **still never** | `ev_forest0_text.c` |
| Two of six loading pictures (both of men) | come | never | **still never** | `loading.c` |

- `docs/faults.md` counts at least 42 lines of the PC source with this fault.
- Many small things on the Xbox (grain, flicker, particles, the street outside, the hyena's tongue, some sounds, the shake of menu items) ask the C library's plain `rand()` instead: 41 lines of code in 23 files. That one does not have the PC's fault.
- Neither version starts its random numbers from a clock. On the PC the order is the same after every start; whether it is on the Xbox is not known.
- Eileen through the hole: two chances differ a little (shaving 15 against 20 %, eating 5 against 0 %), in one table that is hardly ever used (`ev_3ldk0_peep.c`).

## Enemies and Eileen

All 1,978 functions of the enemies match the Xbox program. Health, strength and weapon tables are the same. These differ in play:

| Thing | Xbox | PC | How sure | Where |
|---|---|---|---|---|
| Mushrooms growing from dead bodies | hardly ever: the test reads the wrong place | grow, one for every 50 minutes | code | `en_manage.c` `EnemyManageSceneSet` |
| Is an enemy in the picture? | one wholly past the left or upper edge still counts as in it. So Walter can shoot from there, and the twins can notice Henry | all four edges count | code | `en_packet.c` `check_clip`; used in `en_killer.c`, `en_twins.c` and others |
| Wheelchairs in scene 31 of the hospital | kept on the floor, as everywhere | not in that scene; why is not known | code | `en_wheel.c` `EnemyWheelHandle` |

**Eileen** behaves the same: same steps, damage, curse and voice lines. Only her stains look different (see "Picture").

## Faults

**On the PC, not on the Xbox:**
- the missing mist; the random number; the revolver's flash; the sparks' flicker; the after-images drawn twice;
- too fast on diagonals; the crash when the sound setting is changed; one save file for all; the invisible yes and no bar;
- the wrong shadow colour in most rooms of the last world;
- in room 302 Henry can get stuck looking at a thing: he can neither walk nor look round until an event begins or the game is paused.

**On the Xbox, not on the PC:**
- the mushrooms; the enemy past the edge of the picture;
- on the title START alone does not skip the black beginning (`misc_title.c` `TitleDrawMain`).

**On both.** The Xbox does not cure these; each was looked up in both sources:
- the U.F.O. ending cannot be reached;
- a silver bullet hurts Walter less than an ordinary one; hit, Walter runs away;
- on hard, wheelchairs heal at once; destroyed ones roll again;
- finishing blows do not count as kills;
- shots pass through moving things;
- a second knocking is missing;
- the blood vessels on the worm's skin cannot be seen;
- a lamp's glow shines through walls;
- Eileen's gun has no shadow, and its flash stands a little to the lower right;
- one of the three figures in the falling cages of the spiral never comes;
- every film can be skipped;
- two slips in the mist that a player will hardly notice: its first strength in the forest is not set, and with a wind along one direction it swells and fades the wrong way round. On the PC they do not show, because the mist does not.

One PC weakness is gone in GOG's version: in 2004 most cutscenes outside the flat ran at 15 pictures a second. The Xbox never leaves pictures out, and GOG's no longer does.

## What is better: an opinion, not a finding

The tables above say what is so. This part is a judgement, and the two were not seen or heard side by side.

- **Worth taking from the Xbox:** buttons that act at once; the stick and the two motors; chance that works; shadows without an option; the mist, because it was plainly meant to be there; a file for each game; six speakers and the echo; pictures without loss; the small effects that are only broken on the PC (red edge, sword glow, stains, revolver's flash, sparks, after-images).
- **Worth keeping from the PC:** the sharp picture and wide screen; its shape, which is nearer to the true one; a picture that is not darkened; smaller copies of the pictures for far walls; the pause menu; free keys, mouse and keyboard; the languages; the two enemy rules that work.
- **Taste, not better or worse:** how strong shadows, grain, white flicker and text shadows are; how far one sees in the forest; how long the picture takes to come back; whether quick shots overlap; how high the subtitles stand.
- **Not to judge before it is seen or heard:** the mist, the echo, the uncompressed pictures in play.

## What is still not known, and what would settle it

| Question | What would settle it |
|---|---|
| How dark the Xbox picture really is. The first step of the darkening depends on a hidden value stored with each point of the picture, which was not measured | The same still scene captured from an Xbox at brightness 5, contrast 5 and at 6, 7 |
| How the mist looks | The forest in the second half, on the Xbox and on a PC build with the repair, side by side |
| Whether the PC's contrast steps 5 to 8 do anything | The same scene in GOG's game at step 4 and step 8 |
| Whether the better pictures can be seen in play, and why four of room 302 are brighter on the PC | The same wall in both, enlarged; the four, side by side |
| Whether far walls shimmer on the Xbox | A long corridor, walking |
| What the softening filter costs | The same still picture with it on and off, on a modified console |
| How echo and surround sound | An Xbox with surround switched on, and a receiver |
| Face lines, the slowdown near Jasper, loading times | A capture of a real console |
| Whether the Xbox sends 480p | The program sets one display switch whose meaning was not followed. A look at the television's display would tell |
| Which films look better | Each pair of films, side by side. Only their data were compared |

**Differences in the code whose effect in play is not known:**
- *Order of drawing:* see-through parts of figures are drawn after the shadows; ghost stains first in the forest; flames; the refrigerator; objects in general; falling water.
- *Things that fade or are see-through:* figures that fade; boards with thin edges; a fill before the lamps' glow.
- *Events:* Henry is stopped when a valve turns; the exit in the last world is another kind of event; one file more is loaded in the flat.
- *Others:* how near the sofa's haunting is drawn; an odd order of two film pictures.

## Questions and answers

| Question | Answer | How sure |
|---|---|---|
| 1. Why is it darker? | The start values and the last drawing step. See "Picture" | code; how dark on a screen: not known |
| 2. Are the textures visibly better? | They are the originals; the PC's are a lossy copy of the same size. Whether you see it in play: not known | files |
| 3. What rate has the level music? | 11,025 Hz on both. The Xbox's is not better, it is even compressed | files |
| 4. How are shadows softened? | The shadow picture is laid over the screen three times, shifted by 2.5 pixels. The small fourth picture (320 x 240) has nothing to do with it: the edge and sharpness filters use it | code |
| 5. Does the echo change from room to room? | No. It changes by world: one for the flat and the past flat, one for the forest, one for everything else | code |
| 6. What reaches the rear speakers? | Sounds with a place in the world, the level music, the songs, the films and, very faintly, the voices. Sounds without a place do not | code |
| 7. Is the random number sound everywhere? | Yes. The game's own is the PS2 trial's good generator; small things ask the C library's `rand()`, which does not have the PC's fault | code |
| 8. Is the grain at half strength, as on the PC by a slip? | No. The Xbox does not have that slip. Its grain is half again as strong as the PC's in the worlds, a quarter stronger in the flat | code |
| 9. Same songs, voices and data? | Songs and voices: the same bytes. Rooms, animation, lights: the same bytes. Pictures, texts, font and the packing of figures differ | files |
| 10. Stick, rumble, glow, languages? | Stick and rumble are real. A lamp's glow shines through things, as on the PC. Languages: Japanese, English, Korean | code |
| 11. How dark is it really? | Open. Needs both consoles and a capture | |
| 12. Do the softening filters cost clarity? | Open. The program switches them on and gives no way to switch them off | code for the switch |
| 13. Face lines, Jasper's slowdown? | Open. The code does not show either | |

## Easily taken for a difference

| It looks as if | What is true |
|---|---|
| The Xbox's shadow code does not ask which cutscene runs | It does: cutscenes 2, 9 and 50 have strengths of their own, and 19, 47 and 67 have no shadows |
| Heights of floors lose their fraction | All are whole numbers, so nothing is lost |
| The sepia filter comes out blue | True, but nothing asks for it |
| No sound fades faster than the others | The radio's noise ends at once, and two sounds fade slower |
| Films fade in and out over 36 pictures on the Xbox | The PC does the same |
| START held on the second gamepad shows all places in the save list | It cannot: the function that reads the pads answers 0 for every number but the first (`sfPadGet`) |

## What was compared, and what was not checked

- **Compared:** the two source trees, by script. The functions with another number or another call were gone through, and all tables with values. Every row above was looked up in both sources.
- About a hundred differences that a player cannot notice are not listed.
- **Not checked:** nothing was played, heard or seen. The comparisons of pictures, sounds and texts are those of [data-files.md](data-files.md). How GOG's `d3d8.dll` behaves is not known.

## For a version with the best of both

**Which source to start from.** Both can be built with any change in them: the PC's with `tools/link/own.py` (`docs/changing-the-game.md`), the Xbox's with `tools/xbox/link/free.py` (`xbox/README.md`, "Can it be changed?"). The tables were written when only the PC's could, so they take the PC source as the start. If it begins from the Xbox source, the second table is the work.

- **How hard** is an estimate from reading both sources. Nothing here has been tried. *Easy:* some lines in the files named. *Medium:* a new piece in one or two files. *Hard:* much new code.
- File names are the PC's, under `src`, unless "Xbox" stands before them.
- Faults that both versions have are not here. `docs/faults.md` has them.

### From the Xbox

| What | Files to change, and where the Xbox has it | How hard | Try in play first |
|---|---|---|---|
| **Buttons act when pressed** | `pc/input.cpp`, `Input::update`: how `trigger` and `sub_trigger` are worked out. Xbox `pc/input.cpp` `Pad::read` | easy | Open and close every menu with one press. A press that closes a text must not also pick something up. The attack must stay as it is |
| **Stick: how far it is pushed** | `pc/input.cpp` (`padAxis`, `updateStick` make 0 or full of it); `sf_pad2.c` `PadAnalogGet`. Xbox the same files | medium | Slow walking, turning in room 302, the camera, a stick that is worn. The keyboard must still work |
| **Two motors with strength** | `pc/input.cpp` `updateRumble`; `sf_pad2.c` `sfPadActuatorRun`, which drops the strength. Xbox the same files | medium | Whether today's gamepads answer the PC's old way (DirectInput) at all |
| **Room 302: free while the view turns** | `player_3ldk.c` (`pcPlayer3ldkFocusStart` and its kind); the four stick functions in `game_pad.c`; `player_another_ui.c` `PlayerAnotherGetUI`; `game_camera_3ldk.c` | easy | Look at every thing in the flat while walking on. It should also end the fault in which Henry gets stuck |
| **Chance that works** | `include/sg_math.h` (`mt_rand`, `sgMathRandI`). Xbox `sg_math_custom.c` | easy | How often each haunting comes: GOG's own repair in `phenom_control.c` must not count twice. A clock for the start would be new: neither version has one |
| **Shadows** | `misc_option.c` (on at the start); `sf_shadow.c`: strengths, a third copy, the shift grown with the picture's width, the missing `break` for the last world | easy | On a large picture: is the edge soft? Are the strengths right without the Xbox's darkening? |
| **Mist** | `game_tex_fog.c` `TexFog_Draw`: hand the strength over as the colour's alpha, the argument that is 0 today. And `TexFog_InitParticle`, which writes the two start values into the wrong structure | easy | The tower in the first half, where it is white; the forest in the second half; the last fight. Whether it stays can only be decided then |
| **A file for each saved game** | `pc/save_file.cpp`, `pc/save_data.cpp`. Xbox `pc/save_file.cpp` (`XboxSave`) | medium | Old saves must still load. End the program while it writes |
| **Echo** | `pc/sound/sound_engine.cpp`, `pc/sound/sound_pack.cpp`: both ask for `cpu_class` above 1, which stays 0 (`pc/main.c` `checkSpec`). Ask for something else there; the shadows' start value hangs on `cpu_class` too. Xbox `reverb_by_stage`, `setReverbStage` | easy to switch on, medium to make it like the Xbox's | How it sounds, and whether Windows still brings that effect |
| **Pictures without loss** | the files, with a converter; the PC already takes plain 32-bit pictures (`pc/preload.c`). Smaller copies must be made for far walls | medium | The same wall in both, enlarged. Four to eight times the memory for each picture. The brighter four of room 302: which are right? The files are Konami's |
| **Openings of 9 music loops and 17 effects** | the sound files alone. The program already plays an opening if the file has one (`pc/sound/sound_pack.cpp` `start`, `startSeq`) | medium (a converter) | Whether you hear it |
| **Six speakers** | `pc/sound/sound_pack.cpp`, `pc/sound/sound_stream.cpp`. Xbox `applyVolume`, `spreadOf`, `setVolume` | hard: a new way to send sound out | With a receiver, against the Xbox |
| **Small effects** | red edge: `player_battle_curse.c`. Revolver's flash: `player_weapon.c`. Sparks: `line_spark.c`. After-images: `en_effect_afterimage.c`. Yes and no bar: `save_main.c` `McDrawYN` | easy, a few lines each | Each once |
| Glow of the sword that pins a ghost | `player_sword.c` `PlayerSwordObjRender`. The PC's Direct3D 8 has no fixed strength for a whole figure, so it needs another way (`pcSetFadeColor` may serve) | medium | A pinned ghost |
| Eileen's creeping stains; the worm's finer skin; brighter items | `eil_sub.c`; `en_tex_earthworm.c`; `model3_vu1.c` with `game_obj.c` | easy to medium | Items twice as bright were made for a darkened picture and may be too bright |
| Help lines with the buttons' pictures | `misc_itembox.c` (`HandlingInfoDisp` is still there), `misc_map.c`, `misc_memo.c` | medium | They must show the keys the player has chosen |
| The game stops when the gamepad is pulled out | `pc/wait_screen.c` (`waitScreenNeeded` always says no), `pc/input.cpp` | medium | Whoever plays with the keyboard must not be stopped |
| Contrast above the middle | `raster.c` `DrawToDisp`, with a newer drawing program | medium | First whether steps 5 to 8 really do nothing in GOG's game |

### From the PC

With the PC source as the start these are there already, and must not get lost.

| What | Files that hold it | How hard to bring to the Xbox source | Try in play first |
|---|---|---|---|
| **Sharp picture and wide screen** | `pc/d3d_device.c`, `pc/main.c`, `sf_camera.c`, `sg_screen.c`, `raster.c`, and every place that draws in fixed 640 x 480 | hard | Menus, filters and shadows at each size |
| **Shape of the picture, with its black bars** | `raster.c` `sfSysEnvPixelAspect`; `game_gui.c` `GameGuiInitBelt`. The two go together: the Xbox's thicker bars on the PC's picture would cut the scene | easy | Cutscenes |
| **A picture that is not darkened** | `misc_option.c` `def_option`, `misc_opt_screen.c` | easy | With the Xbox's lights |
| **No softening** | `pc/d3d_device.c` `d3dStart`: the Xbox has two lines more | easy | On a television it may flicker |
| **Smaller copies for far walls** | `sg_emrender_vu1.c` `UpdateGSEnv`, and the files | medium | A long corridor |
| **The two enemy rules** | `en_manage.c` `EnemyManageSceneSet`; `en_packet.c` `check_clip` | easy | Come back to dead bodies after a while; Walter just outside the picture |
| **Pause menu with a way out** | `game_pause.c`, `misc_map_memo.c` | medium | The pause in a cutscene, at a hole in the wall, while a text stands |
| **Free keys, mouse, keyboard, a key for running** | `pc/input.cpp`, `misc_keyconf.c`, `game_pad.c`, and the menus that ask for the mouse | hard | Every menu with the mouse alone and with the keyboard alone |
| **Options kept at once** | `misc_option.c` `opt_Confirm` | medium | Change one, leave the game without saving, start again |
| **Five Western languages** | `misc_option.c`, the text files | medium. The Xbox disc has French, German, Italian and Spanish texts, but its menu does not offer them | Every menu in each language: do the words fit? |
| Level music without compression | the sound files | medium | Whether you hear it |
| Smooth menu pictures | `sf_2d.c` `sf2dBaseInit` | easy | Every menu: are the edges better? |

**Do not take from the Xbox:** its brightness and contrast values, the softening filter, the thicker black bars alone, the two broken enemy rules, the title's START.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
