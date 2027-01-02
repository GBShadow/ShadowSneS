#ifndef SHADOWSNES_CORE_CRC32_H
#define SHADOWSNES_CORE_CRC32_H

/*
 * crc32.h - Pure CRC32 (IEEE 802.3) implementation for ShadowSneS.
 *
 * PSP/PSPSDK-free. Safe to compile and test on host.
 * Contract: pass crc32 = 0xFFFFFFFFu for a standard buffer CRC.
 * The function finalizes the value (bitwise NOT) before returning.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t caCRC32(const uint8_t *data, uint32_t size, uint32_t crc32);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_CORE_CRC32_H */
