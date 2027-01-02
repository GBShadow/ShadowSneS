/* ShadowSneS automatic cover loader (covers/<rom_basename>.png -> NO_COVER fallback) */
#ifndef SHADOWSNES_COVER_H
#define SHADOWSNES_COVER_H

#define COVER_BOX_W (124)
#define COVER_BOX_H (84)

void cover_init(const char *launch_dir);
void clear_cover_cache(void);
void draw_selected_cover(const char *current_dir, const char *rom_name, int is_dir, int dest_x, int dest_y);

#endif /* SHADOWSNES_COVER_H */
