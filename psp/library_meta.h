/* ShadowSneS library metadata: favorites, recents, playtime, and filters.
 * Matches ShadowGBA library_meta semantics in portable C.
 */
#ifndef SHADOWSNES_LIBRARY_META_H
#define SHADOWSNES_LIBRARY_META_H

#define LIB_META_MAX_FAVORITES (128)
#define LIB_META_MAX_RECENT    (20)
#define LIB_META_MAX_PLAYTIME  (128)
#define LIB_META_NAME_MAX      (160)
#define LIB_META_QUERY_MAX     (24)
#define LIB_META_FACET_MAX     (32)

#define LIB_VIEW_ALL       (0)
#define LIB_VIEW_FAVORITES (1)
#define LIB_VIEW_RECENT    (2)

void library_meta_init(const char *base_path);
void library_meta_reset_state(void);

int  library_meta_is_favorite(const char *filename);
int  library_meta_toggle_favorite(const char *filename);
int  library_meta_get_favorite_count(void);

int  library_meta_record_recent(const char *filename);
int  library_meta_get_recent_index(const char *filename);
int  library_meta_get_recent_count(void);

int  library_meta_substr_ci(const char *haystack, const char *needle);
int  library_meta_matches_filter(const char *filename,
                                 int view_mode,
                                 const char *query,
                                 const char *genre_filter,
                                 const char *year_filter,
                                 const char *rom_genre,
                                 const char *rom_year);

int  library_meta_save_favorites(void);
int  library_meta_save_recent(void);
int  library_meta_load_favorites(void);
int  library_meta_load_recent(void);

int  library_meta_load_playtime(void);
int  library_meta_save_playtime(void);
int  library_meta_get_playtime_count(void);
unsigned int library_meta_get_playtime(const char *filename);
int  library_meta_add_playtime(const char *filename, unsigned int seconds);
void library_meta_format_playtime(unsigned int seconds, char *out, unsigned int out_size);

void playtime_session_start(const char *rom_name);
void playtime_session_flush(void);

#endif /* SHADOWSNES_LIBRARY_META_H */
