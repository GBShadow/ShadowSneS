/* ShadowSneS lightweight ROM metadata loader (covers/<rom_basename>.txt) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef __psp__
#include <pspkernel.h>
#include <pspiofilemgr.h>
#else
#include <dirent.h>
#endif

#include "metadata.h"

#define META_CACHE_SLOTS  (32)
#define META_PATH_MAX     (512)
#define META_INDEX_MAX    (256)
#define META_NAME_MAX     (96)

typedef struct
{
	char key[META_PATH_MAX];
	unsigned int last_used;
	int valid;
	RomMetadata data;
} MetaCacheEntry;

typedef struct
{
	char dir[META_PATH_MAX];
	char names[META_INDEX_MAX][META_NAME_MAX];
	int count;
	int scanned;
	int overflowed;
} MetaDirIndex;

static MetaCacheEntry g_meta_cache[META_CACHE_SLOTS];
static unsigned int g_meta_lru_clock = 0;
static char g_meta_launch_dir[META_PATH_MAX];
static MetaDirIndex g_cur_dir_index;
static MetaDirIndex g_launch_dir_index;

void metadata_init(const char *launch_dir)
{
	if (launch_dir && launch_dir[0]) {
		snprintf(g_meta_launch_dir, sizeof(g_meta_launch_dir), "%s", launch_dir);
	} else {
		g_meta_launch_dir[0] = '\0';
	}
	clear_metadata_cache();
}

void clear_metadata_cache(void)
{
	memset(g_meta_cache, 0, sizeof(g_meta_cache));
	memset(&g_cur_dir_index, 0, sizeof(g_cur_dir_index));
	memset(&g_launch_dir_index, 0, sizeof(g_launch_dir_index));
	g_meta_lru_clock = 0;
}

static void strip_extension(const char *filename, char *out, size_t out_size)
{
	const char *dot = strrchr(filename, '.');
	size_t len = (dot != NULL && dot > filename) ? (size_t)(dot - filename) : strlen(filename);
	if (len >= out_size) len = out_size - 1;
	memcpy(out, filename, len);
	out[len] = '\0';
}

static void join_dir_path(char *out, size_t out_size, const char *dir, const char *sub)
{
	size_t dlen = strlen(dir);
	if (dlen > 0 && (dir[dlen - 1] == '/' || dir[dlen - 1] == '\\')) {
		snprintf(out, out_size, "%s%s", dir, sub);
	} else {
		snprintf(out, out_size, "%s/%s", dir, sub);
	}
}

static void trim_inplace(char *s)
{
	size_t len;
	char *start = s;
	if (!s) return;
	while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') start++;
	if (start != s) memmove(s, start, strlen(start) + 1);
	len = strlen(s);
	while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
		s[--len] = '\0';
	}
}

static void copy_sanitized(char *dst, size_t dst_size, const char *src)
{
	size_t j = 0;
	int prev_space = 1;
	size_t i;

	if (!dst || dst_size == 0) return;
	for (i = 0; src && src[i] != '\0' && j + 1 < dst_size; i++) {
		unsigned char ch = (unsigned char)src[i];
		if (ch == '\r' || ch == '\n' || ch == '\t') ch = ' ';
		if (ch < 0x20 || ch > 0x7E) continue;
		if (ch == ' ') {
			if (prev_space) continue;
			prev_space = 1;
		} else {
			prev_space = 0;
		}
		dst[j++] = (char)ch;
	}
	while (j > 0 && dst[j - 1] == ' ') j--;
	dst[j] = '\0';
}

static int eq_ci(const char *a, const char *b)
{
	while (*a && *b) {
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
		a++;
		b++;
	}
	return (*a == '\0' && *b == '\0');
}

int metadata_parse_buffer(const char *buf, size_t len, RomMetadata *out)
{
	size_t pos = 0;
	int any_field = 0;

	if (!out) return 0;
	memset(out, 0, sizeof(*out));
	if (!buf || len == 0) return 0;
	if (len > META_MAX_FILE_BYTES) len = META_MAX_FILE_BYTES;

	/* Skip optional UTF-8 BOM */
	if (len >= 3 && (unsigned char)buf[0] == 0xEF &&
	    (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF) {
		pos = 3;
	}

	while (pos < len) {
		size_t line_start = pos;
		size_t line_end;
		char line[320];
		size_t line_len;
		char *eq;
		char *key;
		char *val;

		while (pos < len && buf[pos] != '\n' && buf[pos] != '\r') pos++;
		line_end = pos;
		while (pos < len && (buf[pos] == '\n' || buf[pos] == '\r')) pos++;

		line_len = line_end - line_start;
		if (line_len == 0) continue;
		if (line_len >= sizeof(line)) line_len = sizeof(line) - 1;
		memcpy(line, buf + line_start, line_len);
		line[line_len] = '\0';

		trim_inplace(line);
		if (line[0] == '\0' || line[0] == '#') continue;

		eq = strchr(line, '=');
		if (!eq) continue;
		*eq = '\0';
		key = line;
		val = eq + 1;
		trim_inplace(key);
		trim_inplace(val);
		if (key[0] == '\0' || val[0] == '\0') continue;

		if (eq_ci(key, "title")) {
			copy_sanitized(out->title, sizeof(out->title), val);
			any_field |= (out->title[0] != '\0');
		} else if (eq_ci(key, "year")) {
			copy_sanitized(out->year, sizeof(out->year), val);
			any_field |= (out->year[0] != '\0');
		} else if (eq_ci(key, "developer") || eq_ci(key, "dev")) {
			copy_sanitized(out->developer, sizeof(out->developer), val);
			any_field |= (out->developer[0] != '\0');
		} else if (eq_ci(key, "publisher") || eq_ci(key, "pub")) {
			copy_sanitized(out->publisher, sizeof(out->publisher), val);
			any_field |= (out->publisher[0] != '\0');
		} else if (eq_ci(key, "genre")) {
			copy_sanitized(out->genre, sizeof(out->genre), val);
			any_field |= (out->genre[0] != '\0');
		} else if (eq_ci(key, "players")) {
			copy_sanitized(out->players, sizeof(out->players), val);
			any_field |= (out->players[0] != '\0');
		} else if (eq_ci(key, "rating")) {
			copy_sanitized(out->rating, sizeof(out->rating), val);
			any_field |= (out->rating[0] != '\0');
		} else if (eq_ci(key, "description") || eq_ci(key, "desc")) {
			copy_sanitized(out->description, sizeof(out->description), val);
			any_field |= (out->description[0] != '\0');
		}
	}

	out->loaded = any_field ? 1 : 0;
	return out->loaded;
}

int metadata_wrap_lines(const char *text, int max_cols, int max_lines, char out_lines[][44])
{
	int line_idx = 0;
	size_t i = 0;
	size_t len;

	if (!text || !text[0] || !out_lines || max_cols <= 0 || max_lines <= 0) return 0;
	if (max_cols > 43) max_cols = 43;
	len = strlen(text);

	while (i < len && line_idx < max_lines) {
		int col = 0;
		int last_space = -1;
		size_t start;

		while (i < len && text[i] == ' ') i++;
		if (i >= len) break;
		start = i;

		while (i < len && col < max_cols) {
			if (text[i] == ' ') last_space = col;
			out_lines[line_idx][col++] = text[i++];
		}

		if (i < len) {
			if (line_idx == max_lines - 1) {
				if (col >= 3) {
					out_lines[line_idx][col - 3] = '.';
					out_lines[line_idx][col - 2] = '.';
					out_lines[line_idx][col - 1] = '.';
				}
				out_lines[line_idx][col] = '\0';
				line_idx++;
				break;
			}
			if (last_space > 0 && text[i] != ' ') {
				out_lines[line_idx][last_space] = '\0';
				i = start + (size_t)last_space + 1;
			} else {
				out_lines[line_idx][col] = '\0';
			}
		} else {
			out_lines[line_idx][col] = '\0';
		}
		line_idx++;
	}

	return line_idx;
}

static int try_load_meta_file(const char *path, RomMetadata *out)
{
	FILE *fp;
	char buf[META_MAX_FILE_BYTES + 1];
	size_t nread;

	fp = fopen(path, "rb");
	if (!fp) return 0;
	nread = fread(buf, 1, META_MAX_FILE_BYTES, fp);
	fclose(fp);
	if (nread == 0) return 0;
	buf[nread] = '\0';
	return metadata_parse_buffer(buf, nread, out);
}

static void meta_index_add(MetaDirIndex *idx, const char *name)
{
	size_t len;
	if (!name || !name[0]) return;
	len = strlen(name);
	if (len <= 4 || strcasecmp(name + len - 4, ".txt") != 0) return;
	if (idx->count >= META_INDEX_MAX || len >= META_NAME_MAX) {
		idx->overflowed = 1;
		return;
	}
	memcpy(idx->names[idx->count], name, len + 1);
	idx->count++;
}

static void meta_index_ensure(MetaDirIndex *idx, const char *covers_dir)
{
	if (!covers_dir || !covers_dir[0]) return;
	if (idx->scanned && strcmp(idx->dir, covers_dir) == 0) return;
	memset(idx, 0, sizeof(*idx));
	snprintf(idx->dir, sizeof(idx->dir), "%s", covers_dir);
	idx->scanned = 1;
#ifdef __psp__
	{
		SceUID fd = sceIoDopen(covers_dir);
		if (fd >= 0) {
			SceIoDirent ent;
			memset(&ent, 0, sizeof(ent));
			while (sceIoDread(fd, &ent) > 0) {
				meta_index_add(idx, ent.d_name);
				memset(&ent, 0, sizeof(ent));
			}
			sceIoDclose(fd);
		}
	}
#else
	{
		DIR *d = opendir(covers_dir);
		if (d) {
			struct dirent *ent;
			while ((ent = readdir(d)) != NULL) {
				meta_index_add(idx, ent->d_name);
			}
			closedir(d);
		}
	}
#endif
}

static int meta_index_contains(const MetaDirIndex *idx, const char *txt_name)
{
	int i;
	if (idx->overflowed) return 1;
	for (i = 0; i < idx->count; i++) {
		if (strcasecmp(idx->names[i], txt_name) == 0) return 1;
	}
	return 0;
}

const RomMetadata *metadata_get_for_rom(const char *current_dir, const char *rom_name, int is_dir)
{
	char key[META_PATH_MAX];
	char base[META_PATH_MAX];
	char covers_dir[META_PATH_MAX];
	char txt_name[META_PATH_MAX];
	char candidate[META_PATH_MAX];
	int i, slot = 0;

	if (is_dir || !rom_name || !rom_name[0]) return NULL;

	join_dir_path(key, sizeof(key), current_dir ? current_dir : "", rom_name);

	for (i = 0; i < META_CACHE_SLOTS; i++) {
		if (g_meta_cache[i].valid && strcmp(g_meta_cache[i].key, key) == 0) {
			g_meta_cache[i].last_used = ++g_meta_lru_clock;
			return g_meta_cache[i].data.loaded ? &g_meta_cache[i].data : NULL;
		}
	}

	for (i = 0; i < META_CACHE_SLOTS; i++) {
		if (!g_meta_cache[i].valid) {
			slot = i;
			break;
		}
		if (g_meta_cache[i].last_used < g_meta_cache[slot].last_used) {
			slot = i;
		}
	}

	memset(&g_meta_cache[slot], 0, sizeof(g_meta_cache[slot]));
	snprintf(g_meta_cache[slot].key, sizeof(g_meta_cache[slot].key), "%s", key);
	g_meta_cache[slot].valid = 1;
	g_meta_cache[slot].last_used = ++g_meta_lru_clock;

	strip_extension(rom_name, base, sizeof(base));
	snprintf(txt_name, sizeof(txt_name), "%.500s.txt", base);

	if (current_dir && current_dir[0]) {
		join_dir_path(covers_dir, sizeof(covers_dir), current_dir, "covers");
		meta_index_ensure(&g_cur_dir_index, covers_dir);
		if (meta_index_contains(&g_cur_dir_index, txt_name)) {
			join_dir_path(candidate, sizeof(candidate), covers_dir, txt_name);
			if (try_load_meta_file(candidate, &g_meta_cache[slot].data)) {
				return &g_meta_cache[slot].data;
			}
		}
	}

	if (g_meta_launch_dir[0]) {
		join_dir_path(covers_dir, sizeof(covers_dir), g_meta_launch_dir, "covers");
		meta_index_ensure(&g_launch_dir_index, covers_dir);
		if (meta_index_contains(&g_launch_dir_index, txt_name)) {
			join_dir_path(candidate, sizeof(candidate), covers_dir, txt_name);
			if (try_load_meta_file(candidate, &g_meta_cache[slot].data)) {
				return &g_meta_cache[slot].data;
			}
		}
	}

	return NULL;
}
