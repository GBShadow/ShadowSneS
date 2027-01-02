/* ShadowSneS automatic cover loader (covers/<rom_basename>.png -> embedded NO_COVER).
 * Uses libpng (already linked via -lpng -lz). Does NOT mix SaveDir JPEG snapshots.
 */
#include "psp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <png.h>

#include "theme.h"
#include "cover.h"
#include "no_cover_art.h"

#define COVER_MAX_FILE_BYTES (2u * 1024u * 1024u)
#define COVER_MAX_DIM        (2048u)
#define COVER_CACHE_SLOTS    (8)
#define COVER_PATH_MAX       (512)

typedef struct
{
	char key[COVER_PATH_MAX];
	unsigned int last_used;
	int valid;
	int has_cover;
	unsigned short pixels[COVER_BOX_W * COVER_BOX_H];
} CoverCacheEntry;

static CoverCacheEntry g_cover_cache[COVER_CACHE_SLOTS];
static unsigned int g_cover_lru_clock = 0;
static char g_cover_launch_dir[COVER_PATH_MAX];

void cover_init(const char *launch_dir)
{
	if (launch_dir && launch_dir[0]) {
		snprintf(g_cover_launch_dir, sizeof(g_cover_launch_dir), "%s", launch_dir);
	} else {
		g_cover_launch_dir[0] = '\0';
	}
	clear_cover_cache();
}

void clear_cover_cache(void)
{
	int i;
	for (i = 0; i < COVER_CACHE_SLOTS; i++) {
		g_cover_cache[i].valid = 0;
		g_cover_cache[i].has_cover = 0;
		g_cover_cache[i].last_used = 0;
		g_cover_cache[i].key[0] = '\0';
	}
	g_cover_lru_clock = 0;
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

static int try_decode_cover_png(const char *path, unsigned short *dst_pixels)
{
	FILE *fp;
	long fsize;
	png_byte header[8];
	png_structp png_ptr = NULL;
	png_infop info_ptr = NULL;
	png_uint_32 src_w = 0, src_h = 0;
	int bit_depth = 0, color_type = 0;
	png_bytep *row_ptrs = NULL;
	unsigned char *rgba = NULL;
	png_uint_32 row_bytes;
	int x, y;
	int draw_w, draw_h, off_x, off_y;
	float scale_x, scale_y, scale;

	fp = fopen(path, "rb");
	if (!fp) return 0;

	if (fseek(fp, 0, SEEK_END) != 0) {
		fclose(fp);
		return 0;
	}
	fsize = ftell(fp);
	if (fsize <= 8 || (unsigned long)fsize > COVER_MAX_FILE_BYTES) {
		fclose(fp);
		return 0;
	}
	if (fseek(fp, 0, SEEK_SET) != 0) {
		fclose(fp);
		return 0;
	}

	if (fread(header, 1, 8, fp) != 8 || png_sig_cmp(header, 0, 8) != 0) {
		fclose(fp);
		return 0;
	}

	png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if (!png_ptr) {
		fclose(fp);
		return 0;
	}
	info_ptr = png_create_info_struct(png_ptr);
	if (!info_ptr) {
		png_destroy_read_struct(&png_ptr, NULL, NULL);
		fclose(fp);
		return 0;
	}

	if (setjmp(png_jmpbuf(png_ptr))) {
		if (row_ptrs) free(row_ptrs);
		if (rgba) free(rgba);
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		fclose(fp);
		return 0;
	}

	png_init_io(png_ptr, fp);
	png_set_sig_bytes(png_ptr, 8);
	png_read_info(png_ptr, info_ptr);

	src_w = png_get_image_width(png_ptr, info_ptr);
	src_h = png_get_image_height(png_ptr, info_ptr);
	bit_depth = png_get_bit_depth(png_ptr, info_ptr);
	color_type = png_get_color_type(png_ptr, info_ptr);

	if (src_w == 0 || src_h == 0 || src_w > COVER_MAX_DIM || src_h > COVER_MAX_DIM) {
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		fclose(fp);
		return 0;
	}

	if (bit_depth == 16) png_set_strip_16(png_ptr);
	if (color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png_ptr);
	if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png_ptr);
	if (png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png_ptr);
	if (color_type == PNG_COLOR_TYPE_RGB || color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_PALETTE) {
		png_set_filler(png_ptr, 0xFF, PNG_FILLER_AFTER);
	}
	if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
		png_set_gray_to_rgb(png_ptr);
	}

	png_read_update_info(png_ptr, info_ptr);
	row_bytes = png_get_rowbytes(png_ptr, info_ptr);
	rgba = (unsigned char *)malloc((size_t)row_bytes * src_h);
	row_ptrs = (png_bytep *)malloc(sizeof(png_bytep) * src_h);
	if (!rgba || !row_ptrs) {
		if (row_ptrs) free(row_ptrs);
		if (rgba) free(rgba);
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		fclose(fp);
		return 0;
	}

	for (y = 0; y < (int)src_h; y++) {
		row_ptrs[y] = rgba + (size_t)y * row_bytes;
	}
	png_read_image(png_ptr, row_ptrs);
	free(row_ptrs);
	row_ptrs = NULL;
	png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
	fclose(fp);

	/* Fill background before aspect-fit blit */
	for (y = 0; y < COVER_BOX_H * COVER_BOX_W; y++) {
		dst_pixels[y] = COLOR_PIXEL_GROUND2;
	}

	scale_x = (float)COVER_BOX_W / (float)src_w;
	scale_y = (float)COVER_BOX_H / (float)src_h;
	scale = (scale_x < scale_y) ? scale_x : scale_y;
	draw_w = (int)((float)src_w * scale + 0.5f);
	draw_h = (int)((float)src_h * scale + 0.5f);
	if (draw_w < 1) draw_w = 1;
	if (draw_h < 1) draw_h = 1;
	if (draw_w > COVER_BOX_W) draw_w = COVER_BOX_W;
	if (draw_h > COVER_BOX_H) draw_h = COVER_BOX_H;
	off_x = (COVER_BOX_W - draw_w) / 2;
	off_y = (COVER_BOX_H - draw_h) / 2;

	for (y = 0; y < draw_h; y++) {
		int sy = (int)((long long)y * src_h / draw_h);
		const unsigned char *srow = rgba + (size_t)sy * row_bytes;
		unsigned short *drow = dst_pixels + (off_y + y) * COVER_BOX_W + off_x;
		for (x = 0; x < draw_w; x++) {
			int sx = (int)((long long)x * src_w / draw_w);
			const unsigned char *px = srow + sx * 4;
			unsigned int a = px[3];
			if (a < 16) {
				drow[x] = COLOR_PIXEL_GROUND2;
			} else {
				/* Alpha-composite over COLOR_PIXEL_GROUND2 (#151326 -> r=21,g=19,b=38) */
				unsigned int r = (px[0] * a + 21u * (255u - a)) / 255u;
				unsigned int g = (px[1] * a + 19u * (255u - a)) / 255u;
				unsigned int b = (px[2] * a + 38u * (255u - a)) / 255u;
				drow[x] = THEME_RGB555(r >> 3, g >> 3, b >> 3);
			}
		}
	}

	free(rgba);
	return 1;
}

static void build_rom_cache_key(const char *current_dir, const char *rom_name, char *out, size_t out_size)
{
	join_dir_path(out, out_size, current_dir ? current_dir : "", rom_name ? rom_name : "");
}

static int find_cache_slot(const char *key)
{
	int i;
	for (i = 0; i < COVER_CACHE_SLOTS; i++) {
		if (g_cover_cache[i].valid && strcmp(g_cover_cache[i].key, key) == 0) {
			return i;
		}
	}
	return -1;
}

static int pick_lru_slot(void)
{
	int i;
	int best = 0;
	for (i = 0; i < COVER_CACHE_SLOTS; i++) {
		if (!g_cover_cache[i].valid) return i;
		if (g_cover_cache[i].last_used < g_cover_cache[best].last_used) best = i;
	}
	return best;
}

static const unsigned short *lookup_or_load_cover(const char *current_dir, const char *rom_name, int *out_has_cover)
{
	char key[COVER_PATH_MAX];
	char base[COVER_PATH_MAX];
	char covers_dir[COVER_PATH_MAX];
	char png_name[COVER_PATH_MAX];
	char candidate[COVER_PATH_MAX];
	int slot;
	int loaded = 0;

	if (out_has_cover) *out_has_cover = 0;
	if (!rom_name || !rom_name[0]) return NULL;

	build_rom_cache_key(current_dir, rom_name, key, sizeof(key));
	slot = find_cache_slot(key);
	if (slot >= 0) {
		g_cover_cache[slot].last_used = ++g_cover_lru_clock;
		if (out_has_cover) *out_has_cover = g_cover_cache[slot].has_cover;
		return g_cover_cache[slot].has_cover ? g_cover_cache[slot].pixels : NULL;
	}

	slot = pick_lru_slot();
	snprintf(g_cover_cache[slot].key, sizeof(g_cover_cache[slot].key), "%s", key);
	g_cover_cache[slot].valid = 1;
	g_cover_cache[slot].last_used = ++g_cover_lru_clock;

	strip_extension(rom_name, base, sizeof(base));
	snprintf(png_name, sizeof(png_name), "%.500s.png", base);

	/* 1) <current_dir>/covers/<rom_basename>.png */
	if (current_dir && current_dir[0]) {
		join_dir_path(covers_dir, sizeof(covers_dir), current_dir, "covers");
		join_dir_path(candidate, sizeof(candidate), covers_dir, png_name);
		loaded = try_decode_cover_png(candidate, g_cover_cache[slot].pixels);
	}

	/* 2) <LaunchDir>/covers/<rom_basename>.png */
	if (!loaded && g_cover_launch_dir[0]) {
		join_dir_path(covers_dir, sizeof(covers_dir), g_cover_launch_dir, "covers");
		join_dir_path(candidate, sizeof(candidate), covers_dir, png_name);
		loaded = try_decode_cover_png(candidate, g_cover_cache[slot].pixels);
	}

	g_cover_cache[slot].has_cover = loaded;
	if (out_has_cover) *out_has_cover = loaded;
	return loaded ? g_cover_cache[slot].pixels : NULL;
}

void draw_selected_cover(const char *current_dir, const char *rom_name, int is_dir, int dest_x, int dest_y)
{
	int x, y;
	int has_cover = 0;
	const unsigned short *src = NULL;
	unsigned short *vram = (unsigned short *)pgGetVramAddr(0, 0);

	if (!is_dir && rom_name && rom_name[0]) {
		src = lookup_or_load_cover(current_dir, rom_name, &has_cover);
	}

	if (!has_cover || !src) {
		src = no_cover_art_pixels;
	}

	/* Crisp 1px Indigo Pixel frame around cover box */
	pgDrawFrame(dest_x - 1, dest_y - 1, dest_x + COVER_BOX_W, dest_y + COVER_BOX_H, COLOR_PIXEL_BORDER);
	pgDrawFrame(dest_x - 2, dest_y - 2, dest_x + COVER_BOX_W + 1, dest_y + COVER_BOX_H + 1, COLOR_PIXEL_GROUND);

	for (y = 0; y < COVER_BOX_H; y++) {
		unsigned short *dst_row = vram + (dest_y + y) * 512 + dest_x;
		const unsigned short *src_row = src + y * COVER_BOX_W;
		for (x = 0; x < COVER_BOX_W; x++) {
			dst_row[x] = src_row[x];
		}
	}
}
