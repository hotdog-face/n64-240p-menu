/**
 * @file sound.c
 * @brief Sound component implementation
 * @ingroup ui_components
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <libdragon.h>
#include "mp3_player.h"
#include "sound.h"
#include "utils/fs.h"

#define SOUNDS_SD_DIRECTORY "menu/n64ever/audio"

#define DEFAULT_FREQUENCY   (44100)
#define NUM_BUFFERS         (4)
#define NUM_CHANNELS        (16)

static wav64_t sfx_cursor, sfx_error, sfx_enter, sfx_exit, sfx_setting;
static wav64_t sfx_grid_move, sfx_grid_enter, sfx_grid_back, sfx_launch;

static bool sound_initialized = false;
static bool sfx_enabled       = false;
static bool sfx_grid_loaded   = false;
static bool grid_sfx_active   = false;

/**
 * @brief Reconfigure the sound system with the specified frequency.
 * 
 * @param frequency The audio frequency.
 */
static void sound_reconfigure (int frequency) {
    if ((frequency > 0) && (audio_get_frequency() != frequency)) {
        
        sound_deinit();

        audio_init(frequency, NUM_BUFFERS);
        mixer_init(NUM_CHANNELS);

        // Attempt to initialize wav64 compression level 1
        wav64_init_compression(1);

        // Initialize MP3 player mixer
        mp3player_mixer_init();
        sound_initialized = true;

        if (sfx_enabled) {
            sound_init_sfx();
        }
    }
}

/**
 * @brief Initialize the default sound system.
 */
void sound_init_default (void) {
    sound_reconfigure(DEFAULT_FREQUENCY);
}

/**
 * @brief Initialize the sound system for MP3 playback.
 */
void sound_init_mp3_playback (void) {
    sound_reconfigure(mp3player_get_samplerate());
}

/**
 * @brief Initialize the sound effects.
 */
void sound_init_sfx (void) {
    // Ensure SFX channel can play standard 44.1 kHz effects even if the
    // global mixer/sample rate was reconfigured to a lower value for MP3.
    mixer_ch_set_limits(SOUND_SFX_CHANNEL, 16, DEFAULT_FREQUENCY, 0);
    mixer_ch_set_vol(SOUND_SFX_CHANNEL, 0.5f, 0.5f);
    wav64_open(&sfx_cursor,  "rom:/cursorsound.wav64");
    wav64_open(&sfx_exit,    "rom:/back.wav64");
    wav64_open(&sfx_setting, "rom:/settings.wav64");
    wav64_open(&sfx_enter,   "rom:/enter.wav64");
    wav64_open(&sfx_error,   "rom:/error.wav64");
    sfx_enabled = true;
}

/**
 * @brief Load grid SFX from ROM; if the user placed files at sd:/menu/sounds/ those override.
 */
void sound_init_grid_sfx(const char *storage_prefix) {
    wav64_open(&sfx_grid_move,  "rom:/grid_move.wav64");
    wav64_open(&sfx_grid_enter, "rom:/grid_enter.wav64");
    wav64_open(&sfx_grid_back,  "rom:/grid_back.wav64");
    wav64_open(&sfx_launch,     "rom:/launch.wav64");

    /* SD overrides: if user placed their own files, prefer those */
    char p[128];
    snprintf(p, sizeof(p), "%s/" SOUNDS_SD_DIRECTORY "/grid_move.wav64",  storage_prefix);
    if (file_exists(p)) { wav64_close(&sfx_grid_move);  wav64_open(&sfx_grid_move,  p); }
    snprintf(p, sizeof(p), "%s/" SOUNDS_SD_DIRECTORY "/grid_enter.wav64", storage_prefix);
    if (file_exists(p)) { wav64_close(&sfx_grid_enter); wav64_open(&sfx_grid_enter, p); }
    snprintf(p, sizeof(p), "%s/" SOUNDS_SD_DIRECTORY "/grid_back.wav64",  storage_prefix);
    if (file_exists(p)) { wav64_close(&sfx_grid_back);  wav64_open(&sfx_grid_back,  p); }
    snprintf(p, sizeof(p), "%s/" SOUNDS_SD_DIRECTORY "/launch.wav64",     storage_prefix);
    if (file_exists(p)) { wav64_close(&sfx_launch);     wav64_open(&sfx_launch,     p); }

    sfx_grid_loaded = true;
}

void sound_set_grid_sfx_enabled(bool enabled) {
    grid_sfx_active = enabled;
}

static void sound_deinit_grid_sfx(void) {
    if (sfx_grid_loaded) {
        wav64_close(&sfx_grid_move);
        wav64_close(&sfx_grid_enter);
        wav64_close(&sfx_grid_back);
        wav64_close(&sfx_launch);
        sfx_grid_loaded = false;
    }
}

/**
 * @brief Enable or disable sound effects.
 *
 * @param state True to enable, false to disable.
 */
void sound_use_sfx(bool state) {
    sfx_enabled = state;
}

/**
 * @brief Play a sound effect.
 * 
 * @param sfx The sound effect to play.
 */
/* ---- Theme sounds: every home-screen theme has its own move / choose / back / change (rom:/t<theme><m|o|b|s>.wav64,
   made by tools/make_sfx.py). While a set is on it replaces the general ones. ---- */
static wav64_t tset[5]; static int tset_id = -1;
void sound_theme_set (int theme) {
    if (!sound_initialized || theme == tset_id) return;
    if (tset_id >= 0) { mixer_ch_stop(SOUND_SFX_CHANNEL); for (int k = 0; k < 5; k++) wav64_close(&tset[k]); }
    tset_id = -1;
    if (theme < 0) return;
    char p[24]; snprintf(p, sizeof p, "rom:/t%ds.wav64", theme);
    if (!file_exists(p)) return;
    for (int k = 0; k < 4; k++) { snprintf(p, sizeof p, "rom:/t%d%c.wav64", theme, "mobs"[k]); wav64_open(&tset[k], p); }
    wav64_open(&tset[4], "rom:/la.wav64");
    mixer_ch_set_limits(SOUND_SFX_CHANNEL, 16, DEFAULT_FREQUENCY, 0);
    mixer_ch_set_vol(SOUND_SFX_CHANNEL, 0.5f, 0.5f);
    tset_id = theme;
}
void sound_play_effect(sound_effect_t sfx) {
    if (tset_id >= 0 && sfx != SFX_ERROR) {
        static const int8_t map[] = { [SFX_CURSOR] = 0, [SFX_ENTER] = 1, [SFX_EXIT] = 2, [SFX_SETTING] = 3, [SFX_GRID_MOVE] = 0, [SFX_GRID_ENTER] = 1, [SFX_GRID_BACK] = 2, [SFX_LAUNCH] = 4 };
        if ((unsigned)sfx < sizeof map) wav64_play(&tset[map[sfx]], SOUND_SFX_CHANNEL);
        return;
    }
    if(sfx_enabled) {
        switch (sfx) {
            case SFX_CURSOR:
                wav64_play(&sfx_cursor, SOUND_SFX_CHANNEL);
                break;
            case SFX_EXIT:
                wav64_play(&sfx_exit, SOUND_SFX_CHANNEL);
                break;
            case SFX_SETTING:
                wav64_play(&sfx_setting, SOUND_SFX_CHANNEL);
                break;
            case SFX_ENTER:
                wav64_play(&sfx_enter, SOUND_SFX_CHANNEL);
                break;
            case SFX_ERROR:
                wav64_play(&sfx_error, SOUND_SFX_CHANNEL);
                break;
            case SFX_GRID_MOVE:
                if (sfx_grid_loaded && grid_sfx_active) wav64_play(&sfx_grid_move, SOUND_SFX_CHANNEL);
                break;
            case SFX_GRID_ENTER:
                if (sfx_grid_loaded && grid_sfx_active) wav64_play(&sfx_grid_enter, SOUND_SFX_CHANNEL);
                break;
            case SFX_GRID_BACK:
                if (sfx_grid_loaded && grid_sfx_active) wav64_play(&sfx_grid_back, SOUND_SFX_CHANNEL);
                break;
            case SFX_LAUNCH:
                if (sfx_grid_loaded) wav64_play(&sfx_launch, SOUND_SFX_CHANNEL);
                break;
            default:
                break;
        } 
    }
}

/* ---- Menu music: one looping wav64 streamed from the SD card (menu/music/<name>.wav64).
   Channel 4 (SFX 0, MP3 player 2-3). Fades in; stops before a game or the MP3 player runs. ---- */
#define SOUND_MUSIC_CHANNEL 4
static wav64_t music_wav;
static bool    music_open = false;
static char    music_name[16] = "";
static float   music_vol = 0.0f, music_target = 0.0f;

void sound_music_play (const char *storage_prefix, const char *name) {
    if (!sound_initialized || !name) return;
    if (music_open && strcmp(music_name, name) == 0) { music_target = 0.34f; return; }
    static char missing[16] = "";                 /* don't hit the SD card every frame for a file that isn't there */
    if (strcmp(missing, name) == 0) return;
    sound_music_stop();
    char p[160];
    snprintf(p, sizeof(p), "%s/menu/music/%s.wav64", storage_prefix, name);
    if (!file_exists(p)) { debugf("[MUSIC] missing %s\n", p); snprintf(missing, sizeof missing, "%s", name); return; }
    debugf("[MUSIC] play %s\n", p);
    wav64_open(&music_wav, p);
#ifndef EMU_OLD_AUDIO
    /* The decoder works in blocks of 32 samples that must start on an 8-byte address. A track of any other length
       leaves everything after its first loop out of line, so drop the odd samples at the end (under 1 ms). */
    music_wav.wave.len &= ~31;
#endif
    wav64_set_loop(&music_wav, true);
    mixer_ch_set_limits(SOUND_MUSIC_CHANNEL, 16, 48000, 0);
    music_vol = 0.0f; music_target = 0.34f;
    mixer_ch_set_vol(SOUND_MUSIC_CHANNEL, 0.0f, 0.0f);
    wav64_play(&music_wav, SOUND_MUSIC_CHANNEL);
    snprintf(music_name, sizeof music_name, "%s", name);
    music_open = true;
}

#ifdef EMU_LOOP_TEST
/* Emulator only: mixes a track through its loop as fast as it can and compares the second round with the first. */
void sound_loop_test (const char *storage_prefix) {
    static const char *const T[] = { "shop", "atomic", "night" };
    static int16_t out[1764 * 2] __attribute__((aligned(16))); static int8_t *first; if (!first) first = malloc(1600000);
    for (int k = 0; k < 3; k++) {
        sound_music_play(storage_prefix, T[k]); if (!music_open) { debugf("[LOOP] no %s\n", T[k]); continue; }
        mixer_ch_set_vol(SOUND_MUSIC_CHANNEL, 1, 1); mixer_ch_set_freq(SOUND_MUSIC_CHANNEL, audio_get_frequency());
        int len = music_wav.wave.len, bad[3] = { 0 }, worst = 0; long n = 0, end = len + 400000L;
        while (n < end) {
            mixer_poll(out, 1764); rspq_highpri_sync(); int16_t *o = UncachedAddr(out);
            for (int i = 0; i < 1764; i++, n++) { int v = o[2 * i] >> 8; if (n < len) { if (n < 1600000) first[n] = v; } else if (n - len > 2000 && n - len < 390000) { int e = v - first[n - len]; if (e < 0) e = -e; if (e > worst) worst = e; bad[0] += e > 3; bad[1] += e > 10; bad[2] += e > 30; } }
        }
        debugf("[LOOP] %s len %d (mod 32 = %d): samples off by >3: %d, >10: %d, >30: %d, worst %d of 128\n", T[k], len, len & 31, bad[0], bad[1], bad[2], worst);
        sound_music_stop();
    }
}
#endif

void sound_music_stop (void) {
    if (!music_open) return;
    mixer_ch_stop(SOUND_MUSIC_CHANNEL);
    wav64_close(&music_wav);
    music_open = false; music_name[0] = 0; music_vol = 0.0f;
}

/* duck under the screensaver / a menu, or fade back up */
void sound_music_level (float level) { if (music_open) music_target = 0.34f * level; }

static void sound_music_tick (void) {
    if (!music_open) return;
    if (music_vol != music_target) {
        float d = music_target - music_vol;
        music_vol += (d > 0.012f) ? 0.012f : (d < -0.012f) ? -0.012f : d;
        mixer_ch_set_vol(SOUND_MUSIC_CHANNEL, music_vol, music_vol);
    }
}

/**
 * @brief Deinitialize the sound system.
 */
void sound_deinit (void) {
    if (sound_initialized) {
        sound_music_stop();
        sound_theme_set(-1);
        sound_deinit_grid_sfx();
        if (sfx_enabled) {
            wav64_close(&sfx_cursor);
            wav64_close(&sfx_exit);
            wav64_close(&sfx_setting);
            wav64_close(&sfx_enter);
            wav64_close(&sfx_error);
        }
        mixer_close();
        audio_close();
        sound_initialized = false;
    }
}

/* Keep the music going during a long read from the card. There is only about 0.16 s of sound in reserve, and a
   full-screen picture takes 0.6 to 1 s to read. Safe to call often; the music's own reads don't come back in here. */
void sound_feed (void) {
    static bool busy = false;
    if (!sound_initialized || busy) return;
    busy = true;
#ifdef EMU_SLOW_SD
    static uint32_t gaps = 0; if (music_open && !(*(volatile uint32_t *)0xA450000C & (1u << 30))) debugf("[AUDIO] ran dry, %lu so far, at %lu ms\n", (unsigned long)++gaps, (unsigned long)get_ticks_ms());
#endif
    mixer_try_play();
    busy = false;
}

/**
 * @brief Poll the sound system to process audio playback.
 */
void sound_poll (void) {
    if (sound_initialized) {
        
        sound_music_tick();
        // Check whether one audio buffer is ready, otherwise wait for next
        // frame to perform mixing.
        sound_feed();
    }
}
