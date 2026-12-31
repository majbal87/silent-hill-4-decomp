/* sh4/game/gamemain/playing_info.c: how the game is played: levels, settings, results. A remainder: these values are set when the program starts,
   the results are cleared for each new game, and nothing reads any of them. The functions without an address are only found inside PlayingInfoInit. */
#include "gamemain.h"

static PlayingInfo playing_info;

void PlayingInfoSetActionLevel(PlayingInfoActionLevelM level);
void PlayingInfoSetRiddleLevel(PlayingInfoRiddleLevelM level);
void PlayingInfoSetLanguage(PlayingInfoLanguageM language);
void PlayingInfoSetBrightnessLevel(int level);
void PlayingInfoSetScreenPositionX(int x);
void PlayingInfoSetScreenPositionY(int y);
void PlayingInfoSetVibration(PlayingInfoVibrationM vib);
void PlayingInfoSetAutoLoad(PlayingInfoAutoLoadM auto_load);
void PlayingInfoSetSound(PlayingInfoSoundM sound);
void PlayingInfoSetBgmVolume(int volume);
void PlayingInfoSetSeVolume(int volume);
void PlayingInfoSetBloodColor(PlayingInfoBloodColorM color);
void PlayingInfoSetViewControl(PlayingInfoViewControlM control);
void PlayingInfoSetMapZoom(PlayingInfoMapZoomM zoom);
void PlayingInfoSetBulletAdjust(int adjust);
void PlayingInfoSetSubtitles(PlayingInfoSubtitlesM subtitles);
void PlayingInfoSetNoiseEffect(PlayingInfoNoiseEffectM mode);

// XBOX 0x000fe3f0 PC 0x004fbc50
void PlayingInfoInit(void)
{
    sgQzero(&playing_info, sizeof(playing_info));
    GameResultSetDataAddress(&playing_info.result);
    PlayingInfoSetActionLevel(ACTION_LEVEL_NORMAL);
    PlayingInfoSetRiddleLevel(RIDDLE_LEVEL_NORMAL);
    PlayingInfoSetBrightnessLevel(4);
    PlayingInfoSetScreenPositionX(0);
    PlayingInfoSetScreenPositionY(0);
    PlayingInfoSetVibration(VIBRATION_NORMAL);
    PlayingInfoSetAutoLoad(AUTO_LOAD_OFF);
    PlayingInfoSetSound(SOUND_STEREO_SPEAKER);
    PlayingInfoSetBgmVolume(15);
    PlayingInfoSetSeVolume(15);
    PlayingInfoSetBloodColor(BLOOD_COLOR_NORMAL);
    PlayingInfoSetViewControl(VIEW_CONTROL_NORMAL);
    PlayingInfoSetMapZoom(MAP_ZOOM_IN);
    PlayingInfoSetBulletAdjust(1);
    PlayingInfoSetSubtitles(SUBTITLES_ON);
    PlayingInfoSetNoiseEffect(NOISE_EFFECT_ON);
    PlayingInfoSetLanguage(LANGUAGE_JAPANESE);
}

// XBOX 0x000fe3e0 PC 0x004fbc40
void PlayingInfoReset(void) { sgQzero(&playing_info.result, sizeof(playing_info.result)); }

void PlayingInfoSetActionLevel(PlayingInfoActionLevelM level) { playing_info.action_level = level; }
void PlayingInfoSetRiddleLevel(PlayingInfoRiddleLevelM level) { playing_info.riddle_level = level; }
void PlayingInfoSetLanguage(PlayingInfoLanguageM language) { playing_info.language = language; }
void PlayingInfoSetBrightnessLevel(int level) { playing_info.brightness_level = level; }
void PlayingInfoSetScreenPositionX(int x) { playing_info.screen_position_x = x; }
void PlayingInfoSetScreenPositionY(int y) { playing_info.screen_position_y = y; }
void PlayingInfoSetVibration(PlayingInfoVibrationM vib) { playing_info.vibration = vib; }
void PlayingInfoSetAutoLoad(PlayingInfoAutoLoadM auto_load) { playing_info.auto_load = auto_load; }
void PlayingInfoSetSound(PlayingInfoSoundM sound) { playing_info.sound = sound; }
void PlayingInfoSetBgmVolume(int volume) { playing_info.bgm_volume = volume; }
void PlayingInfoSetSeVolume(int volume) { playing_info.se_volume = volume; }
void PlayingInfoSetBloodColor(PlayingInfoBloodColorM color) { playing_info.blood_color = color; }
void PlayingInfoSetViewControl(PlayingInfoViewControlM control) { playing_info.view_control = control; }
void PlayingInfoSetMapZoom(PlayingInfoMapZoomM zoom) { playing_info.map_zoom = zoom; }
void PlayingInfoSetBulletAdjust(int adjust) { playing_info.bullet_adjust = adjust; }
void PlayingInfoSetSubtitles(PlayingInfoSubtitlesM subtitles) { playing_info.subtitles = subtitles; }
void PlayingInfoSetNoiseEffect(PlayingInfoNoiseEffectM mode) { playing_info.noise_effect = mode; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
