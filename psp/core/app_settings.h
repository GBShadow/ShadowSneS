/*
 * app_settings.h - Pure configuration-contract types for ShadowSneS.
 *
 * This header is PSP/PSPSDK-free so it can be compiled and tested on host.
 * It groups runtime configuration fields currently stored as os9x_* globals
 * in psp/psp.cpp. The struct is a forward-looking contract for later phases;
 * existing globals remain the runtime source of truth until migration tasks
 * wire this type in.
 *
 * Ownership: caller owns the struct storage. No pointers inside require
 * dynamic allocation.
 */
#ifndef SHADOWSNES_CORE_APP_SETTINGS_H
#define SHADOWSNES_CORE_APP_SETTINGS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Screen/rendering settings (maps to os9x_screen*, os9x_render*, os9x_vsync). */
typedef struct AppVideoSettings {
    int screen_left;
    int screen_top;
    int screen_width;
    int screen_height;
    int vsync;
    int render_mode;      /* 0=hardware/PSP accel path, 1=software */
    int soft_rendering;
    int smoothing;
    int frameskip_value;
    int fps_limit;
    int show_fps;
    int show_pass;
    int gamma_correction;
} AppVideoSettings;

/* Audio settings (maps to os9x_apu*, os9x_sndfreq, os9x_apu_ratio). */
typedef struct AppAudioSettings {
    int apu_enabled;
    int sound_freq;
    int apu_ratio;
    int cycles_percentage;
    int speed_limit;
} AppAudioSettings;

/* Input settings (maps to os9x_inputs*, os9x_inputs_analog, turbo). */
typedef struct AppInputSettings {
    int inputs[32];       /* button mapping slots, matches PSP_BUTTONS_TOTAL usage */
    int analog_enabled;
    int turbo_mode;
} AppInputSettings;

/* Emulation behavior flags (maps to os9x_hack, os9x_BG*, autosave, etc.). */
typedef struct AppEmuSettings {
    int hacks_enabled;
    int hack_flags;       /* bitmask: PPU_IGNORE_* / HIRES_FIX / etc. */
    int bg0;
    int bg1;
    int bg2;
    int bg3;
    int obj;
    int easy_mode;
    int sa1_exec;
    int force_pal_ntsc;
    int auto_save_sram;
    int auto_save_timer;
} AppEmuSettings;

/* Menu/system settings (maps to os9x_language, os9x_menufx, clock/power). */
typedef struct AppSystemSettings {
    int language;
    int menu_music;
    int menu_fx;
    int menu_pad_beep;
    int osk_enabled;
    int cpu_clock_mhz;
    int timezone;
    int day_savings;
} AppSystemSettings;

/* Top-level configuration contract. */
typedef struct AppSettings {
    AppVideoSettings video;
    AppAudioSettings audio;
    AppInputSettings input;
    AppEmuSettings emu;
    AppSystemSettings system;
} AppSettings;

/* Initialize settings with zeroed/default-safe values. */
static inline void app_settings_init(AppSettings *settings) {
    static const AppSettings zero_settings = {0};
    if (settings == NULL) {
        return;
    }
    *settings = zero_settings;
}

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_CORE_APP_SETTINGS_H */
