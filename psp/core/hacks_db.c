/*
 * hacks_db.c - Pure parser for snesadvance.dat ROM hack entries.
 *
 * PSP/PSPSDK-free. Extracted from os9x_findhacks() in psp/psp_utils.c.
 */

#include "hacks_db.h"

#include <stdlib.h>
#include <string.h>

int hacks_db_apply(FILE *f, unsigned char *rom, uint32_t rom_max_size,
                   uint32_t game_crc32) {
    unsigned int i = 0;
    unsigned int j;
    unsigned int size_snesadvance;
    unsigned char *snesadvance;
    long fsize;
    char str[256];

    if (f == NULL || rom == NULL) {
        return -1;
    }

    if (fseek(f, 0, SEEK_END) != 0) {
        return -1;
    }
    fsize = ftell(f);
    if (fsize <= 0) {
        return 0;
    }
    size_snesadvance = (unsigned int)fsize;
    if (fseek(f, 0, SEEK_SET) != 0) {
        return -1;
    }

    snesadvance = (unsigned char *)malloc(size_snesadvance);
    if (snesadvance == NULL) {
        return -1;
    }
    if (fread(snesadvance, 1, size_snesadvance, f) != size_snesadvance) {
        free(snesadvance);
        return -1;
    }

    for (;;) {
        uint32_t crc32_value = 0;
        char c;

        /* Read CRC32 field up to '|'. */
        j = i;
        while ((i < size_snesadvance) && (snesadvance[i] != '|')) {
            i++;
        }
        if (i == size_snesadvance) {
            free(snesadvance);
            return 0;
        }

        while (j < i) {
            c = (char)snesadvance[j];
            if ((c >= '0') && (c <= '9')) {
                crc32_value = (crc32_value << 4) | (uint32_t)(c - '0');
            } else if ((c >= 'A') && (c <= 'F')) {
                crc32_value = (crc32_value << 4) | (uint32_t)(c - 'A' + 10);
            } else if ((c >= 'a') && (c <= 'f')) {
                crc32_value = (crc32_value << 4) | (uint32_t)(c - 'a' + 10);
            }
            j++;
        }

        if (game_crc32 == crc32_value) {
            for (;;) {
                unsigned int adr = 0;
                unsigned int val = 0;
                unsigned int token_len;

                i++;
                j = i;
                while ((i < size_snesadvance) && (snesadvance[i] != 0x0D) &&
                       (snesadvance[i] != ',')) {
                    if (snesadvance[i] == '|') {
                        j = i + 1;
                    }
                    i++;
                }
                if (i == size_snesadvance) {
                    free(snesadvance);
                    return 0;
                }
                token_len = i - j;
                if (token_len >= sizeof(str)) {
                    free(snesadvance);
                    return -1;
                }
                memcpy(str, &snesadvance[j], token_len);
                str[token_len] = '\0';
                if (sscanf(str, "%X=%X", &adr, &val) == 2) {
                    if ((val == 0x42u) || ((val & 0xFF00u) == 0x4200u)) {
                        if (val & 0xFF00u) {
                            if ((uint32_t)adr + 1u < rom_max_size) {
                                rom[adr] = (unsigned char)((val >> 8) & 0xFFu);
                                rom[adr + 1u] = (unsigned char)(val & 0xFFu);
                            }
                        } else if ((uint32_t)adr < rom_max_size) {
                            rom[adr] = (unsigned char)val;
                        }
                    }
                }

                if (snesadvance[i] == 0x0D) {
                    free(snesadvance);
                    return 1;
                }
            }
        }

        while ((i < size_snesadvance) && (snesadvance[i] != 0x0A)) {
            i++;
        }
        if (i == size_snesadvance) {
            free(snesadvance);
            return 0;
        }
        i++; /* next line */
    }
}
