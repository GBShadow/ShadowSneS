#ifndef SHADOWSNES_CORE_HACKS_DB_H
#define SHADOWSNES_CORE_HACKS_DB_H

/*
 * hacks_db.h - Pure parser for snesadvance.dat ROM hack entries.
 *
 * PSP/PSPSDK-free. Safe to compile and test on host.
 *
 * File format (text): lines like "XXXXXXXX|AAAA=VV,BBBB=WWWW\r\n"
 * where XXXXXXXX is the ROM CRC32 hex, AAAA is a ROM offset hex, and VV/WWWW
 * is the byte/word value to patch.
 *
 * Ownership: caller owns f and rom. This function does not close f.
 * It reads the whole file from the current position/SEEK_SET.
 *
 * Return values:
 *   1  - matching CRC found and patch(es) applied
 *   0  - CRC not found / no patch applied
 *  -1  - read/allocation error (no partial patch is guaranteed beyond
 *         bounds-checked writes already performed)
 */

#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

int hacks_db_apply(FILE *f, unsigned char *rom, uint32_t rom_max_size,
                   uint32_t game_crc32);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_CORE_HACKS_DB_H */
