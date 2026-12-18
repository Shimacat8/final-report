#include "audio.h"

#include "raylib.h"

#include <stddef.h>

static bool audio_ready;
static bool muted;
static float coin_cooldown;

static Sound s_jump;
static Sound s_coin;
static Sound s_purchase;
static Sound s_denied;
static Sound s_unlock;
static Sound s_item;
static Sound s_shield;
static Sound s_wall_break;
static Sound s_skill;
static Sound s_knock;
static Sound s_shatter;
static Sound s_milestone;
static Sound s_death;
static Music music;
static bool music_loaded;
static bool music_playing;

#define SOUND_PATH(name) "assets/sounds/" name

static Sound load_sound(const char *path)
{
    Sound sound = {0};
    if (audio_ready) sound = LoadSound(path);
    return sound;
}

void audio_init(void)
{
    muted = false;
    coin_cooldown = 0.0f;
    audio_ready = false;
    music_loaded = false;
    music_playing = false;

    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    audio_ready = true;

    s_jump        = load_sound(SOUND_PATH("jump.wav"));
    s_coin        = load_sound(SOUND_PATH("coin.wav"));
    s_purchase    = load_sound(SOUND_PATH("purchase.wav"));
    s_denied      = load_sound(SOUND_PATH("denied.wav"));
    s_unlock      = load_sound(SOUND_PATH("unlock.wav"));
    s_item        = load_sound(SOUND_PATH("item.wav"));
    s_shield      = load_sound(SOUND_PATH("shield.wav"));
    s_wall_break  = load_sound(SOUND_PATH("wall_break.wav"));
    s_skill       = load_sound(SOUND_PATH("skill.wav"));
    s_knock       = load_sound(SOUND_PATH("knock.wav"));
    s_shatter     = load_sound(SOUND_PATH("shatter.wav"));
    s_milestone   = load_sound(SOUND_PATH("milestone.wav"));
    s_death       = load_sound(SOUND_PATH("death.wav"));

    music = LoadMusicStream(SOUND_PATH("music.ogg"));
    music_loaded = IsMusicValid(music);
    if (music_loaded) {
        music.looping = true;
        SetMusicVolume(music, 0.45f);
    }
}

void audio_update(unsigned events, GamePhase phase)
{
    if (!audio_ready) return;

    if (coin_cooldown > 0.0f) coin_cooldown -= TICK;

    if (events & EVENT_JUMP) PlaySound(s_jump);
    if ((events & EVENT_COIN) && coin_cooldown <= 0.0f) {
        PlaySound(s_coin);
        coin_cooldown = 0.055f;
    }
    if (events & EVENT_PURCHASE) PlaySound(s_purchase);
    if (events & EVENT_DENIED) PlaySound(s_denied);
    if (events & EVENT_UNLOCK) PlaySound(s_unlock);
    if (events & EVENT_ITEM) PlaySound(s_item);
    if (events & EVENT_SHIELD) PlaySound(s_shield);
    if (events & EVENT_WALL_BREAK) PlaySound(s_wall_break);
    if (events & EVENT_SKILL) PlaySound(s_skill);
    if (events & EVENT_KNOCK) PlaySound(s_knock);
    if (events & EVENT_SHATTER) PlaySound(s_shatter);
    if (events & EVENT_MILESTONE) PlaySound(s_milestone);
    if (events & EVENT_DEATH) {
        PlaySound(s_death);
        if (music_playing) {
            StopMusicStream(music);
            music_playing = false;
        }
    }

    if (phase == PHASE_PLAYING) {
        if (music_loaded) {
            UpdateMusicStream(music);
            if (!music_playing) {
                PlayMusicStream(music);
                music_playing = true;
            } else {
                ResumeMusicStream(music);
            }
        }
    } else if (music_playing) {
        PauseMusicStream(music);
    }
}

void audio_toggle_mute(void)
{
    if (!audio_ready) return;
    muted = !muted;
    SetMasterVolume(muted ? 0.0f : 1.0f);
}

void audio_shutdown(void)
{
    if (!audio_ready) return;

    if (music_playing) StopMusicStream(music);
    if (music_loaded) UnloadMusicStream(music);

    UnloadSound(s_jump);
    UnloadSound(s_coin);
    UnloadSound(s_purchase);
    UnloadSound(s_denied);
    UnloadSound(s_unlock);
    UnloadSound(s_item);
    UnloadSound(s_shield);
    UnloadSound(s_wall_break);
    UnloadSound(s_skill);
    UnloadSound(s_knock);
    UnloadSound(s_shatter);
    UnloadSound(s_milestone);
    UnloadSound(s_death);

    CloseAudioDevice();
    audio_ready = false;
}
