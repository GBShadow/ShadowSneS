/*
 * input_autofire.c - Pure helpers for SNES autofire pulses and audio volume scaling.
 */
#include "input_autofire.h"

unsigned int input_autofire_mask_from_preset(int preset)
{
    switch (preset) {
        case 1:  return AUTOFIRE_MASK_AB;
        case 2:  return AUTOFIRE_MASK_XY;
        case 3:  return AUTOFIRE_MASK_ABXY;
        case 4:  return AUTOFIRE_MASK_LR;
        case 5:  return AUTOFIRE_MASK_ALL;
        default: return AUTOFIRE_MASK_NONE;
    }
}

unsigned int input_autofire_apply(unsigned int pad,
                                  unsigned int mask,
                                  unsigned int frame_counter,
                                  unsigned int period_frames)
{
    if (mask == 0u || period_frames < 2u) {
        return pad;
    }
    if ((frame_counter % period_frames) >= (period_frames / 2u)) {
        return pad & ~mask;
    }
    return pad;
}

int os9x_audio_volume_scale(int max_volume, int volume_pct)
{
    if (max_volume <= 0) {
        return 0;
    }
    if (volume_pct <= 0) {
        return 0;
    }
    if (volume_pct >= 100) {
        return max_volume;
    }
    return (max_volume * volume_pct) / 100;
}
