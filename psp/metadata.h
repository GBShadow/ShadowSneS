/* ShadowSneS lightweight ROM metadata loader (covers/<rom_basename>.txt)
 * Matches ShadowGBA key=value format so scraped assets can be reused across emulators.
 */
#ifndef SHADOWSNES_METADATA_H
#define SHADOWSNES_METADATA_H

#include <stddef.h>

#define META_MAX_FILE_BYTES (4096u)
#define META_WRAP_COLS      (38)
#define META_WRAP_MAX_LINES (3)

typedef struct
{
	int  loaded;
	char title[64];
	char year[8];
	char developer[40];
	char publisher[40];
	char genre[32];
	char players[12];
	char rating[8];
	char description[192];
} RomMetadata;

void metadata_init(const char *launch_dir);
int  metadata_parse_buffer(const char *buf, size_t len, RomMetadata *out);
int  metadata_wrap_lines(const char *text, int max_cols, int max_lines, char out_lines[][44]);

void clear_metadata_cache(void);
const RomMetadata *metadata_get_for_rom(const char *current_dir, const char *rom_name, int is_dir);

#endif /* SHADOWSNES_METADATA_H */
