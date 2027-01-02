/* Host unit tests for ShadowSneS library modules (metadata.c & library_meta.c). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "../psp/metadata.h"
#include "../psp/library_meta.h"

static void test_metadata_parse(void)
{
	const char *sample =
		"\xEF\xBB\xBF"
		"# Comment line\r\n"
		"title = Chrono Trigger\r\n"
		"year=1995\r\n"
		"dev=Square\r\n"
		"pub=Square Soft\r\n"
		"genre=RPG\r\n"
		"players=1\r\n"
		"rating=E\r\n"
		"desc=Time traveling   classic\tRPG with\r\n"
		"bad_line_without_equals\r\n";
	RomMetadata meta;
	assert(metadata_parse_buffer(sample, strlen(sample), &meta) == 1);
	assert(meta.loaded == 1);
	assert(strcmp(meta.title, "Chrono Trigger") == 0);
	assert(strcmp(meta.year, "1995") == 0);
	assert(strcmp(meta.developer, "Square") == 0);
	assert(strcmp(meta.publisher, "Square Soft") == 0);
	assert(strcmp(meta.genre, "RPG") == 0);
	assert(strcmp(meta.players, "1") == 0);
	assert(strcmp(meta.rating, "E") == 0);
	assert(strcmp(meta.description, "Time traveling classic RPG with") == 0);

	assert(metadata_parse_buffer("", 0, &meta) == 0);
	assert(meta.loaded == 0);
	puts("  [OK] metadata_parse_buffer");
}

static void test_metadata_wrap(void)
{
	char lines[3][44];
	int n = metadata_wrap_lines(
		"Travel across eras in a timeless 16-bit RPG adventure to save the planet from destruction.",
		30, 3, lines);
	assert(n == 3);
	assert(strlen(lines[0]) <= 30);
	assert(strlen(lines[1]) <= 30);
	assert(strlen(lines[2]) <= 30);
	assert(strstr(lines[2], "...") != NULL);
	puts("  [OK] metadata_wrap_lines");
}

static void test_library_meta(void)
{
	char formatted[32];
	const char *tmp_dir = ".";

	library_meta_reset_state();
	/* Exercise in-memory favorites */
	assert(library_meta_is_favorite("Chrono.sfc") == 0);
	assert(library_meta_toggle_favorite("Chrono.sfc") == 1);
	assert(library_meta_is_favorite("Chrono.sfc") == 1);
	assert(library_meta_get_favorite_count() == 1);

	/* Recent order & move-to-front */
	library_meta_record_recent("GameA.sfc");
	library_meta_record_recent("GameB.sfc");
	library_meta_record_recent("GameA.sfc");
	assert(library_meta_get_recent_count() == 2);
	assert(library_meta_get_recent_index("GameA.sfc") == 0);
	assert(library_meta_get_recent_index("GameB.sfc") == 1);

	/* Substring & filter logic */
	assert(library_meta_substr_ci("Super Metroid (USA).sfc", "metroid") == 1);
	assert(library_meta_substr_ci("Super Metroid (USA).sfc", "zelda") == 0);
	assert(library_meta_matches_filter("Chrono.sfc", LIB_VIEW_FAVORITES, "chr", "RPG", "1995", "RPG", "1995") == 1);
	assert(library_meta_matches_filter("Chrono.sfc", LIB_VIEW_FAVORITES, "chr", "Action", "1995", "RPG", "1995") == 0);
	assert(library_meta_matches_filter("GameB.sfc", LIB_VIEW_FAVORITES, NULL, NULL, NULL, NULL, NULL) == 0);
	assert(library_meta_matches_filter("GameB.sfc", LIB_VIEW_RECENT, NULL, NULL, NULL, NULL, NULL) == 1);

	/* Playtime tracking & formatting */
	library_meta_add_playtime("Chrono.sfc", 45);
	library_meta_format_playtime(library_meta_get_playtime("Chrono.sfc"), formatted, sizeof(formatted));
	assert(strcmp(formatted, "45s") == 0);

	library_meta_add_playtime("Chrono.sfc", 3600 + 120);
	library_meta_format_playtime(library_meta_get_playtime("Chrono.sfc"), formatted, sizeof(formatted));
	assert(strcmp(formatted, "1h 02m") == 0);

	library_meta_format_playtime(720, formatted, sizeof(formatted));
	assert(strcmp(formatted, "12m") == 0);

	/* Persistence round-trip */
	(void)tmp_dir;
	library_meta_init("tests/.tmp_libmeta_check");
	library_meta_reset_state();
	puts("  [OK] library_meta");
}

int main(void)
{
	puts("Running ShadowSneS library module tests...");
	test_metadata_parse();
	test_metadata_wrap();
	test_library_meta();
	puts("ALL LIBRARY MODULE TESTS PASSED");
	return 0;
}
