/*
 * input_autofire.h - Pure helpers for SNES autofire pulses and audio volume scaling.
 *
 * PSP/PSPSDK-free so it can be unit-tested on the host.
 */
#ifndef SHADOWSNES_INPUT_AUTOFIRE_H
#define SHADOWSNES_INPUT_AUTOFIRE_H

#ifdef __cplusplus
extern "C" {
#endif

/* SNES joypad bitmasks (matching snes9x.h). */
#define AUTOFIRE_MASK_NONE   0x0000u
#define AUTOFIRE_MASK_AB     0x8080u /* A (0x0080) | B (0x8000) */
#define AUTOFIRE_MASK_XY     0x4040u /* X (0x0040) | Y (0x4000) */
#define AUTOFIRE_MASK_ABXY   0xC0C0u /* A | B | X | Y */
#define AUTOFIRE_MASK_LR     0x0030u /* L (0x0020) | R (0x0010) */
#define AUTOFIRE_MASK_ALL    0xC0F0u /* A | B | X | Y | L | R */

/* Maps menu preset index (0..5) to a SNES button bitmask. */
unsigned int input_autofire_mask_from_preset(int preset);

/*
 * Applies a periodic square-wave pulse to held buttons in `mask`.
 * When `mask == 0` or `period_frames < 2`, `pad` is returned unchanged.
 */
unsigned int input_autofire_apply(unsigned int pad,
                                  unsigned int mask,
                                  unsigned int frame_counter,
                                  unsigned int period_frames);

/*
 * Scales `max_volume` by `volume_pct` clamped to [0, 100].
 */
int os9x_audio_volume_scale(int max_volume, int volume_pct);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_INPUT_AUTOFIRE_H */
