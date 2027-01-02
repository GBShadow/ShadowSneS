/* Host unit tests for pure ShadowSneS core modules (Phase 2A). */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../psp/core/crc32.h"
#include "../psp/core/input_autofire.h"

static void test_crc32_known_vector(void)
{
    /* Standard CRC32 (IEEE 802.3) check value for "123456789". */
    const uint8_t *data = (const uint8_t *)"123456789";
    uint32_t crc = caCRC32(data, 9u, 0xFFFFFFFFu);
    assert(crc == 0xCBF43926u);
    puts("  [OK] crc32 known vector 123456789");
}

static void test_crc32_empty_input(void)
{
    uint32_t crc = caCRC32((const uint8_t *)"", 0u, 0xFFFFFFFFu);
    assert(crc == 0x00000000u);
    puts("  [OK] crc32 empty input");
}

static void test_autofire_presets_and_pulse(void)
{
    unsigned int mask = input_autofire_mask_from_preset(1); /* A / B */
    assert(mask == AUTOFIRE_MASK_AB);
    assert(input_autofire_mask_from_preset(0) == AUTOFIRE_MASK_NONE);
    assert(input_autofire_mask_from_preset(99) == AUTOFIRE_MASK_NONE);

    /* Frames 0..2 keep held buttons on; frames 3..5 clear masked buttons only. */
    assert(input_autofire_apply(0xFFFFu, mask, 0u, 6u) == 0xFFFFu);
    assert(input_autofire_apply(0xFFFFu, mask, 2u, 6u) == 0xFFFFu);
    assert(input_autofire_apply(0xFFFFu, mask, 3u, 6u) == (0xFFFFu & ~mask));
    assert(input_autofire_apply(0xFFFFu, mask, 5u, 6u) == (0xFFFFu & ~mask));
    assert(input_autofire_apply(0x1234u, 0u, 3u, 6u) == 0x1234u);
    puts("  [OK] autofire presets and square-wave pulse");
}

static void test_audio_volume_scale(void)
{
    assert(os9x_audio_volume_scale(32768, 100) == 32768);
    assert(os9x_audio_volume_scale(32768, 150) == 32768);
    assert(os9x_audio_volume_scale(32768, 50) == 16384);
    assert(os9x_audio_volume_scale(32768, 0) == 0);
    assert(os9x_audio_volume_scale(32768, -20) == 0);
    assert(os9x_audio_volume_scale(0, 50) == 0);
    puts("  [OK] audio volume scale clamping");
}

int main(void)
{
    puts("Running ShadowSneS core module tests...");
    test_crc32_known_vector();
    test_crc32_empty_input();
    test_autofire_presets_and_pulse();
    test_audio_volume_scale();
    puts("ALL CORE MODULE TESTS PASSED");
    return 0;
}
