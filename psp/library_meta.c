/* ShadowSneS library metadata: favorites, recents, playtime, and filters. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#include "library_meta.h"

#define LIB_META_PATH_MAX (512)

typedef struct
{
	char name[LIB_META_NAME_MAX];
	unsigned int seconds;
} PlaytimeEntry;

static char g_base_path[LIB_META_PATH_MAX];
static char g_favorites[LIB_META_MAX_FAVORITES][LIB_META_NAME_MAX];
static int  g_favorite_count = 0;

static char g_recent[LIB_META_MAX_RECENT][LIB_META_NAME_MAX];
static int  g_recent_count = 0;

static PlaytimeEntry g_playtime[LIB_META_MAX_PLAYTIME];
static int g_playtime_count = 0;

static char g_session_rom[LIB_META_NAME_MAX];
static time_t g_session_start = 0;

static void trim_line(char *s)
{
	size_t len;
	if (!s) return;
	len = strlen(s);
	while (len > 0 && (s[len - 1] == '\r' || s[len - 1] == '\n' || s[len - 1] == ' ' || s[len - 1] == '\t')) {
		s[--len] = '\0';
	}
}

static void build_file_path(char *out, size_t out_size, const char *filename)
{
	size_t blen = strlen(g_base_path);
	size_t flen = strlen(filename);
	size_t need_slash = (blen > 0 && g_base_path[blen - 1] != '/' && g_base_path[blen - 1] != '\\') ? 1u : 0u;
	if (out_size == 0) return;
	if (blen + need_slash + flen >= out_size) {
		if (blen >= out_size) blen = out_size - 1;
		memcpy(out, g_base_path, blen);
		out[blen] = '\0';
		return;
	}
	memcpy(out, g_base_path, blen);
	if (need_slash) out[blen++] = '/';
	memcpy(out + blen, filename, flen + 1);
}

void library_meta_reset_state(void)
{
	g_favorite_count = 0;
	g_recent_count = 0;
	g_playtime_count = 0;
	g_session_rom[0] = '\0';
	g_session_start = 0;
	memset(g_favorites, 0, sizeof(g_favorites));
	memset(g_recent, 0, sizeof(g_recent));
	memset(g_playtime, 0, sizeof(g_playtime));
}

void library_meta_init(const char *base_path)
{
	library_meta_reset_state();
	if (base_path && base_path[0]) {
		snprintf(g_base_path, sizeof(g_base_path), "%s", base_path);
	} else {
		g_base_path[0] = '\0';
	}
	library_meta_load_favorites();
	library_meta_load_recent();
	library_meta_load_playtime();
}

static int find_favorite(const char *filename)
{
	int i;
	if (!filename || !filename[0]) return -1;
	for (i = 0; i < g_favorite_count; i++) {
		if (strcmp(g_favorites[i], filename) == 0) return i;
	}
	return -1;
}

int library_meta_is_favorite(const char *filename)
{
	return find_favorite(filename) >= 0 ? 1 : 0;
}

int library_meta_toggle_favorite(const char *filename)
{
	int idx;
	if (!filename || !filename[0]) return 0;
	idx = find_favorite(filename);
	if (idx >= 0) {
		int i;
		for (i = idx; i < g_favorite_count - 1; i++) {
			memcpy(g_favorites[i], g_favorites[i + 1], LIB_META_NAME_MAX);
		}
		g_favorite_count--;
		library_meta_save_favorites();
		return 0;
	}
	if (g_favorite_count < LIB_META_MAX_FAVORITES) {
		snprintf(g_favorites[g_favorite_count], LIB_META_NAME_MAX, "%s", filename);
		g_favorite_count++;
		library_meta_save_favorites();
		return 1;
	}
	return 0;
}

int library_meta_get_favorite_count(void)
{
	return g_favorite_count;
}

int library_meta_get_recent_index(const char *filename)
{
	int i;
	if (!filename || !filename[0]) return -1;
	for (i = 0; i < g_recent_count; i++) {
		if (strcmp(g_recent[i], filename) == 0) return i;
	}
	return -1;
}

int library_meta_record_recent(const char *filename)
{
	int idx, i;
	if (!filename || !filename[0]) return 0;
	idx = library_meta_get_recent_index(filename);
	if (idx == 0) return 1;
	if (idx > 0) {
		for (i = idx; i > 0; i--) {
			memcpy(g_recent[i], g_recent[i - 1], LIB_META_NAME_MAX);
		}
	} else {
		int max_shift = (g_recent_count < LIB_META_MAX_RECENT) ? g_recent_count : (LIB_META_MAX_RECENT - 1);
		for (i = max_shift; i > 0; i--) {
			memcpy(g_recent[i], g_recent[i - 1], LIB_META_NAME_MAX);
		}
		if (g_recent_count < LIB_META_MAX_RECENT) g_recent_count++;
	}
	snprintf(g_recent[0], LIB_META_NAME_MAX, "%s", filename);
	library_meta_save_recent();
	return 1;
}

int library_meta_get_recent_count(void)
{
	return g_recent_count;
}

int library_meta_substr_ci(const char *haystack, const char *needle)
{
	size_t nlen, i, j;
	if (!needle || !needle[0]) return 1;
	if (!haystack || !haystack[0]) return 0;
	nlen = strlen(needle);
	for (i = 0; haystack[i] != '\0'; i++) {
		for (j = 0; j < nlen; j++) {
			if (haystack[i + j] == '\0') return 0;
			if (tolower((unsigned char)haystack[i + j]) != tolower((unsigned char)needle[j])) break;
		}
		if (j == nlen) return 1;
	}
	return 0;
}

static int eq_ci(const char *a, const char *b)
{
	if (!a || !b) return 0;
	while (*a && *b) {
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
		a++;
		b++;
	}
	return (*a == '\0' && *b == '\0');
}

int library_meta_matches_filter(const char *filename,
                                int view_mode,
                                const char *query,
                                const char *genre_filter,
                                const char *year_filter,
                                const char *rom_genre,
                                const char *rom_year)
{
	if (!filename || !filename[0]) return 0;
	if (view_mode == LIB_VIEW_FAVORITES && !library_meta_is_favorite(filename)) return 0;
	if (view_mode == LIB_VIEW_RECENT && library_meta_get_recent_index(filename) < 0) return 0;
	if (query && query[0] && !library_meta_substr_ci(filename, query)) return 0;
	if (genre_filter && genre_filter[0]) {
		if (!rom_genre || !rom_genre[0] || !eq_ci(rom_genre, genre_filter)) return 0;
	}
	if (year_filter && year_filter[0]) {
		if (!rom_year || !rom_year[0] || !eq_ci(rom_year, year_filter)) return 0;
	}
	return 1;
}

static int save_list_file(const char *name, char list[][LIB_META_NAME_MAX], int count)
{
	char path[LIB_META_PATH_MAX];
	FILE *fp;
	int i;
	if (!g_base_path[0]) return 0;
	build_file_path(path, sizeof(path), name);
	fp = fopen(path, "wb");
	if (!fp) return 0;
	for (i = 0; i < count; i++) {
		fprintf(fp, "%s\n", list[i]);
	}
	fclose(fp);
	return 1;
}

static int load_list_file(const char *name, char list[][LIB_META_NAME_MAX], int max_count)
{
	char path[LIB_META_PATH_MAX];
	FILE *fp;
	char line[LIB_META_NAME_MAX + 8];
	int count = 0;
	if (!g_base_path[0]) return 0;
	build_file_path(path, sizeof(path), name);
	fp = fopen(path, "rb");
	if (!fp) return 0;
	while (count < max_count && fgets(line, (int)sizeof(line), fp)) {
		trim_line(line);
		if (line[0] == '\0') continue;
		size_t nlen = strlen(line);
		if (nlen >= LIB_META_NAME_MAX) nlen = LIB_META_NAME_MAX - 1;
		memcpy(list[count], line, nlen);
		list[count][nlen] = '\0';
		count++;
	}
	fclose(fp);
	return count;
}

int library_meta_save_favorites(void)
{
	return save_list_file("favorites.txt", g_favorites, g_favorite_count);
}

int library_meta_save_recent(void)
{
	return save_list_file("recent.txt", g_recent, g_recent_count);
}

int library_meta_load_favorites(void)
{
	g_favorite_count = load_list_file("favorites.txt", g_favorites, LIB_META_MAX_FAVORITES);
	return g_favorite_count;
}

int library_meta_load_recent(void)
{
	g_recent_count = load_list_file("recent.txt", g_recent, LIB_META_MAX_RECENT);
	return g_recent_count;
}

static int find_playtime(const char *filename)
{
	int i;
	if (!filename || !filename[0]) return -1;
	for (i = 0; i < g_playtime_count; i++) {
		if (strcmp(g_playtime[i].name, filename) == 0) return i;
	}
	return -1;
}

int library_meta_load_playtime(void)
{
	char path[LIB_META_PATH_MAX];
	FILE *fp;
	char line[LIB_META_NAME_MAX + 32];
	g_playtime_count = 0;
	if (!g_base_path[0]) return 0;
	build_file_path(path, sizeof(path), "playtime.txt");
	fp = fopen(path, "rb");
	if (!fp) return 0;
	while (g_playtime_count < LIB_META_MAX_PLAYTIME && fgets(line, (int)sizeof(line), fp)) {
		char *tab;
		trim_line(line);
		tab = strrchr(line, '\t');
		if (!tab) continue;
		*tab = '\0';
		if (line[0] == '\0') continue;
		size_t nlen = strlen(line);
		if (nlen >= LIB_META_NAME_MAX) nlen = LIB_META_NAME_MAX - 1;
		memcpy(g_playtime[g_playtime_count].name, line, nlen);
		g_playtime[g_playtime_count].name[nlen] = '\0';
		g_playtime[g_playtime_count].seconds = (unsigned int)strtoul(tab + 1, NULL, 10);
		g_playtime_count++;
	}
	fclose(fp);
	return g_playtime_count;
}

int library_meta_save_playtime(void)
{
	char path[LIB_META_PATH_MAX];
	FILE *fp;
	int i;
	if (!g_base_path[0]) return 0;
	build_file_path(path, sizeof(path), "playtime.txt");
	fp = fopen(path, "wb");
	if (!fp) return 0;
	for (i = 0; i < g_playtime_count; i++) {
		fprintf(fp, "%s\t%u\n", g_playtime[i].name, g_playtime[i].seconds);
	}
	fclose(fp);
	return 1;
}

int library_meta_get_playtime_count(void)
{
	return g_playtime_count;
}

unsigned int library_meta_get_playtime(const char *filename)
{
	int idx = find_playtime(filename);
	return idx >= 0 ? g_playtime[idx].seconds : 0u;
}

int library_meta_add_playtime(const char *filename, unsigned int seconds)
{
	int idx;
	if (!filename || !filename[0] || seconds == 0) return 0;
	idx = find_playtime(filename);
	if (idx >= 0) {
		g_playtime[idx].seconds += seconds;
		return 1;
	}
	if (g_playtime_count < LIB_META_MAX_PLAYTIME) {
		snprintf(g_playtime[g_playtime_count].name, LIB_META_NAME_MAX, "%s", filename);
		g_playtime[g_playtime_count].seconds = seconds;
		g_playtime_count++;
		return 1;
	}
	return 0;
}

void library_meta_format_playtime(unsigned int seconds, char *out, unsigned int out_size)
{
	unsigned int hours, mins;
	if (!out || out_size == 0) return;
	if (seconds < 60u) {
		snprintf(out, out_size, "%us", seconds);
		return;
	}
	hours = seconds / 3600u;
	mins = (seconds % 3600u) / 60u;
	if (hours > 0) {
		snprintf(out, out_size, "%uh %02um", hours, mins);
	} else {
		snprintf(out, out_size, "%um", mins);
	}
}

void playtime_session_start(const char *rom_name)
{
	playtime_session_flush();
	if (!rom_name || !rom_name[0]) return;
	snprintf(g_session_rom, sizeof(g_session_rom), "%s", rom_name);
	g_session_start = time(NULL);
}

void playtime_session_flush(void)
{
	time_t now;
	long elapsed;
	if (!g_session_rom[0] || g_session_start == 0) return;
	now = time(NULL);
	elapsed = (long)(now - g_session_start);
	if (elapsed > 0 && elapsed < 86400L * 7L) {
		library_meta_add_playtime(g_session_rom, (unsigned int)elapsed);
		library_meta_save_playtime();
	}
	g_session_rom[0] = '\0';
	g_session_start = 0;
}
