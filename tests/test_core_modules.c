/* Host unit tests for pure ShadowSneS core modules (Phase 2A). */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../psp/core/crc32.h"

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

int main(void)
{
    puts("Running ShadowSneS core module tests...");
    test_crc32_known_vector();
    test_crc32_empty_input();
    puts("ALL CORE MODULE TESTS PASSED");
    return 0;
}
