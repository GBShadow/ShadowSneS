/*
 * library_ui.c - Library main loop.
 */

#include "library_internal.h"

static void truncate_ascii(const char *src, char *dst, size_t max_chars)
{
    size_t len;
    if (!src || !dst || max_chars == 0) return;
    len = strlen(src);
    if (len <= max_chars) {
        memcpy(dst, src, len + 1);
    } else if (max_chars > 3) {
        memcpy(dst, src, max_chars - 3);
        dst[max_chars - 3] = '.';
        dst[max_chars - 2] = '.';
        dst[max_chars - 1] = '.';
        dst[max_chars] = '\0';
    } else {
        memcpy(dst, src, max_chars);
        dst[max_chars] = '\0';
    }
}

static void strip_ext_copy(const char *src, char *dst, size_t dst_size)
{
    const char *dot;
    size_t len;
    if (!dst || dst_size == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    dot = strrchr(src, '.');
    len = (dot && dot > src) ? (size_t)(dot - src) : strlen(src);
    if (len >= dst_size) len = dst_size - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

int getFilePath(char *out, int can_exit)
{
    static int sel = 0;
    int reload_entries = 0;
    int top = 0, i, up = 0, pad_cnt = 0, nopress = 1, pad_cnt_acc = 0;
    int retval = 0;
    char path[MAXPATH], oldDir[MAXPATH], tmp[128], *p;
    int last_sel_idx = -1;
    const RomMetadata *cur_meta = NULL;

    library_ui_ensure_init();

    filer_bg = (u16 *)malloc(480 * 272 * 2);
    if (!filer_bg) {
        msgBoxLines(s9xTYL_msg[ERR_OUT_OF_MEM], 60);
        return -1;
    }

    library_ui_buildbg(1);
    snprintf(path, sizeof(path), "%s", LastPath);
    {
        size_t plen = strlen(path);
        if (plen > 0 && path[plen - 1] != '/' && plen + 1 < sizeof(path)) {
            path[plen] = '/';
            path[plen + 1] = '\0';
        }
    }
    library_ui_getDir(path);
    library_ui_rebuild_facets(path);
    library_ui_rebuild_filtered_list(path);

    if (out && out[0]) {
        for (i = 0; i < g_filtered_count; i++) {
            if (!strcmp(out, files[g_filtered_idx[i]].d_name)) {
                sel = i;
                break;
            }
        }
    }

    while (get_pad()) pgWaitV();
    old_pad = 0;

    sceKernelLibcGettimeofday(&filer_next, 0);
    filer_next.tv_usec += 33 * 1000;

    for (;;) {
        int cur_file_idx = -1;
        SceIoDirent *cur_ent = NULL;

        if (g_bSleep) {
#ifdef ME_SOUND
            sceGuDisplay(0);
#endif
            while (g_bSleep) pgWaitVn(10);
#ifdef ME_SOUND
            sceGuDisplay(1);
#endif
        }
        if (!g_bLoop) { retval = 0; break; }

        for (;;) {
            sceKernelLibcGettimeofday(&filer_cur, 0);
            if (timercmp(&filer_next, &filer_cur, <)) break;
            {
                long remain = (filer_next.tv_sec - filer_cur.tv_sec) * 1000000L + (filer_next.tv_usec - filer_cur.tv_usec);
                if (remain > 2000) sceKernelDelayThread((SceUInt)(remain - 1500));
            }
        }
        filer_next = filer_cur;
        filer_next.tv_usec += 33 * 1000;
        while (filer_next.tv_usec >= 1000000) {
            filer_next.tv_sec += 1;
            filer_next.tv_usec -= 1000000;
        }

        new_pad = 0;
        if (!pad_cnt) {
            new_pad = get_pad();
            nopress = !new_pad;
            if (!new_pad) pad_cnt_acc = 0;
        } else {
            pad_cnt--;
        }
        if (new_pad) {
            if (old_pad == new_pad) {
                if (pad_cnt_acc < 6) { pad_cnt = 1; pad_cnt_acc++; }
                else pad_cnt = 0;
            } else {
                pad_cnt_acc = 0;
                pad_cnt = 5;
            }
            old_pad = new_pad;
        }

        if (new_pad & os9x_btn_positive_code) {
            if (g_filtered_count > 0 && sel >= 0 && sel < g_filtered_count) {
                cur_ent = &files[g_filtered_idx[sel]];
                if (cur_ent->d_stat.st_attr & FIO_SO_IFDIR) {
                    if (!strcmp(cur_ent->d_name, "..") || (strlen(cur_ent->d_name) >= 4 && cur_ent->d_name[3] == ':')) {
                        up = 1;
                    } else {
                        size_t plen = strlen(path);
                        if (plen < MAXPATH - 1) {
                            snprintf(path + plen, MAXPATH - plen, "%s", cur_ent->d_name);
                        }
                        library_ui_getDir(path);
                        library_ui_rebuild_facets(path);
                        library_ui_rebuild_filtered_list(path);
                        sel = top = 0;
                        last_sel_idx = -1;
                        while (get_pad()) pgWaitV();
                    }
                } else {
                    snprintf(out, MAXPATH, "%s%s", path, cur_ent->d_name);
                    snprintf(LastPath, MAXPATH, "%s", path);
                    library_meta_record_recent(cur_ent->d_name);
                    playtime_session_start(cur_ent->d_name);
                    retval = 1;
                    break;
                }
            }
        } else if (new_pad & PSP_CTRL_SQUARE) {
            cur_ent = (g_filtered_count > 0 && sel >= 0 && sel < g_filtered_count)
                      ? &files[g_filtered_idx[sel]] : NULL;
            if (library_modals_open_library_options(path, cur_ent)) {
                library_ui_rebuild_filtered_list(path);
                sel = top = 0;
                last_sel_idx = -1;
            }
        } else if (new_pad & os9x_btn_negative_code) {
            if (can_exit) { retval = 0; break; }
        } else if (new_pad & PSP_CTRL_TRIANGLE) {
            up = 1;
            os9x_beep1();
        } else if (new_pad & PSP_CTRL_SELECT) {
            g_view_mode = (g_view_mode + 1) % 3;
            library_ui_rebuild_filtered_list(path);
            sel = top = 0;
            last_sel_idx = -1;
            os9x_beep2();
        } else if (new_pad & PSP_CTRL_UP) {
            sel--;
            os9x_beep1();
        } else if (new_pad & PSP_CTRL_DOWN) {
            sel++;
            os9x_beep1();
        } else if (new_pad & (PSP_CTRL_LEFT | PSP_CTRL_LTRIGGER)) {
            sel -= 10;
            if (sel < 0) sel = 0;
            os9x_beep1();
        } else if (new_pad & (PSP_CTRL_RIGHT | PSP_CTRL_RTRIGGER)) {
            sel += 10;
            if (g_filtered_count > 0 && sel >= g_filtered_count) sel = g_filtered_count - 1;
            else if (g_filtered_count <= 0) sel = 0;
            os9x_beep1();
        } else if (new_pad & PSP_CTRL_START) {
            os9x_netplay ^= 1;
            pad_cnt = 10;
        }
#ifdef HOME_HOOK
        if (readHomeButton() > 0) {
            if (inputBox(s9xTYL_msg[ASK_EXIT])) {
                S9xExit();
            }
        }
#endif

        if (up) {
            up = 0;
            if (strlen(path) > 5) {
                p = strrchr(path, '/');
                if (p) {
                    *p = 0;
                    p = strrchr(path, '/');
                    if (p) {
                        p++;
                        snprintf(oldDir, sizeof(oldDir), "%s/", p);
                        *p = 0;
                        reload_entries = 1;
                    }
                }
            } else if (nfiles > 0 && strlen(files[0].d_name) >= 4 && files[0].d_name[3] == ':') {
                snprintf(oldDir, sizeof(oldDir), "%s", path);
                snprintf(path, sizeof(path), "%s", files[0].d_name);
                library_ui_getDir(path);
                library_ui_rebuild_filtered_list(path);
                sel = top = 0;
            }
        }

        if (reload_entries) {
            reload_entries = 0;
            library_ui_getDir(path);
            library_ui_rebuild_facets(path);
            library_ui_rebuild_filtered_list(path);
            sel = 0;
            last_sel_idx = -1;
            for (i = 0; i < g_filtered_count; i++) {
                if (!strcmp(oldDir, files[g_filtered_idx[i]].d_name)) {
                    sel = i;
                    top = sel - 3;
                    break;
                }
            }
        }

        library_ui_clamp_selection(&sel, &top, g_filtered_count, LIB_ROWS);
        if (g_filtered_count > 0 && sel >= 0 && sel < g_filtered_count) {
            cur_file_idx = g_filtered_idx[sel];
            cur_ent = &files[cur_file_idx];
        }

        if (nopress && cur_file_idx != last_sel_idx) {
            last_sel_idx = cur_file_idx;
            if (cur_ent && !(cur_ent->d_stat.st_attr & FIO_SO_IFDIR)) {
                cur_meta = metadata_get_for_rom(path, cur_ent->d_name, 0);
            } else {
                cur_meta = NULL;
            }
        }

        show_bg(filer_bg);

        {
            int y;
            u16 *vram = (u16 *)pgGetVramAddr(0, 0);
            for (y = PIXEL_TOPBAR_H; y < PIXEL_FOOTER_Y; y++) {
                vram[y * 512 + PIXEL_LIST_W] = COLOR_PIXEL_BORDER;
            }
        }

        mh_print(8, 7, "ShadowSneS", COLOR_PIXEL_ACCENT);
        {
            int rx = 472;
            const char *chip = NULL;
            if (g_view_mode == LIB_VIEW_FAVORITES) chip = "FAV";
            else if (g_view_mode == LIB_VIEW_RECENT) chip = "REC";
            else if (g_query[0] || g_genre_filter[0] || g_year_filter[0]) chip = "FLT";

            if (chip) {
                int cw = (int)strlen(chip) * 6 + 6;
                rx -= cw;
                pgFillBox(rx, 6, rx + cw, 17, COLOR_PIXEL_ACCENT);
                mh_print(rx + 3, 7, chip, COLOR_PIXEL_FOCUS_FG);
                rx -= 6;
            }
            mh_print(rx - (int)strlen("Biblioteca") * 6, 7, "Biblioteca", COLOR_PIXEL_INK);
        }

        if (g_filtered_count == 0) {
            mh_print(12, 40, library_ui_has_active_filter() ? "Nenhuma ROM encontrada" : "Pasta vazia", COLOR_PIXEL_MUTED);
            if (library_ui_has_active_filter()) {
                mh_print(12, 56, "Aperte [] Opcoes ou Select", COLOR_PIXEL_ACCENT);
            }
        } else {
            for (i = 0; i < LIB_ROWS; i++) {
                int li = top + i;
                int ry = 30 + i * LIB_ROW_H;
                int is_sel = (li == sel);
                const SceIoDirent *ent;
                const char *badge;
                char name_buf[32];
                int is_dir, is_fav = 0;
                unsigned short row_fg;

                if (li >= g_filtered_count) break;
                ent = &files[g_filtered_idx[li]];
                is_dir = (ent->d_stat.st_attr & FIO_SO_IFDIR) ? 1 : 0;
                badge = library_ui_entry_badge(ent);
                if (!is_dir) is_fav = library_meta_is_favorite(ent->d_name);

                if (is_sel) {
                    pgFillBox(2, ry - 1, PIXEL_LIST_W - 2, ry + 12, COLOR_PIXEL_ACCENT);
                    row_fg = COLOR_PIXEL_FOCUS_FG;
                } else {
                    row_fg = is_dir ? COLOR_PIXEL_ACCENT : COLOR_PIXEL_INK;
                }

                library_ui_draw_entry_badge(5, ry, badge, is_sel);

                truncate_ascii(ent->d_name, name_buf, is_fav ? 25 : 27);
                mh_print(35, ry, name_buf, row_fg);

                if (is_fav) {
                    pgFillBox(PIXEL_LIST_W - 10, ry + 3, PIXEL_LIST_W - 6, ry + 7,
                              is_sel ? COLOR_PIXEL_FOCUS_FG : COLOR_PIXEL_ACCENT);
                }
            }

            if (g_filtered_count > LIB_ROWS) {
                int sb_h = PIXEL_FOOTER_Y - PIXEL_TOPBAR_H - 6;
                int thumb_h = sb_h * LIB_ROWS / g_filtered_count;
                int thumb_y = PIXEL_TOPBAR_H + 3 + (sb_h - thumb_h) * top / (g_filtered_count - LIB_ROWS);
                if (thumb_h < 10) thumb_h = 10;
                pgFillBox(1, PIXEL_TOPBAR_H + 3, 1, PIXEL_FOOTER_Y - 3, COLOR_PIXEL_BORDER);
                pgFillBox(0, thumb_y, 2, thumb_y + thumb_h, COLOR_PIXEL_ACCENT);
            }
        }

        if (cur_ent) {
            int is_dir = (cur_ent->d_stat.st_attr & FIO_SO_IFDIR) ? 1 : 0;
            int detail_x = PIXEL_DETAIL_X + 10;
            int dy = 132;
            char title_buf[44];
            unsigned int pt_sec;

            draw_selected_cover(path, cur_ent->d_name, is_dir, detail_x, 36);

            if (!is_dir) {
                pt_sec = library_meta_get_playtime(cur_ent->d_name);
                if (pt_sec > 0) {
                    char pt_str[24];
                    library_meta_format_playtime(pt_sec, pt_str, sizeof(pt_str));
                    mh_print(detail_x + COVER_BOX_W + 10, 40, "Jogado:", COLOR_PIXEL_MUTED);
                    mh_print(detail_x + COVER_BOX_W + 10, 54, pt_str, COLOR_PIXEL_ACCENT);
                } else {
                    mh_print(detail_x + COVER_BOX_W + 10, 40, "Jogado:", COLOR_PIXEL_MUTED);
                    mh_print(detail_x + COVER_BOX_W + 10, 54, "Nunca", COLOR_PIXEL_MUTED);
                }
                if (library_meta_is_favorite(cur_ent->d_name)) {
                    mh_print(detail_x + COVER_BOX_W + 10, 74, "[FAVORITO]", COLOR_PIXEL_ACCENT);
                }
            }

            if (cur_meta && cur_meta->title[0]) {
                truncate_ascii(cur_meta->title, title_buf, 39);
            } else if (!is_dir) {
                char base[MAXPATH];
                strip_ext_copy(cur_ent->d_name, base, sizeof(base));
                truncate_ascii(base, title_buf, 39);
            } else {
                truncate_ascii(cur_ent->d_name, title_buf, 39);
            }
            mh_print(detail_x, dy, title_buf, COLOR_PIXEL_ACCENT);
            dy += 14;

            mh_print(detail_x, dy, library_ui_entry_type_label(cur_ent), COLOR_PIXEL_INK);
            dy += 13;

            if (!is_dir && cur_meta && cur_meta->loaded) {
                char meta_line[64];
                meta_line[0] = '\0';
                if (cur_meta->year[0]) {
                    snprintf(meta_line, sizeof(meta_line), "%s", cur_meta->year);
                }
                if (cur_meta->genre[0]) {
                    size_t l = strlen(meta_line);
                    snprintf(meta_line + l, sizeof(meta_line) - l, "%s%s", l ? " | " : "", cur_meta->genre);
                }
                if (cur_meta->players[0]) {
                    size_t l = strlen(meta_line);
                    snprintf(meta_line + l, sizeof(meta_line) - l, "%s%sP", l ? " | " : "", cur_meta->players);
                }
                if (meta_line[0]) {
                    truncate_ascii(meta_line, title_buf, 39);
                    mh_print(detail_x, dy, title_buf, COLOR_PIXEL_MUTED);
                    dy += 12;
                }
                if (cur_meta->developer[0]) {
                    snprintf(meta_line, sizeof(meta_line), "Dev: %s", cur_meta->developer);
                    truncate_ascii(meta_line, title_buf, 39);
                    mh_print(detail_x, dy, title_buf, COLOR_PIXEL_MUTED);
                    dy += 12;
                }
                if (cur_meta->description[0]) {
                    char desc_lines[META_WRAP_MAX_LINES][44];
                    int nlines = metadata_wrap_lines(cur_meta->description, 39, 3, desc_lines);
                    int li;
                    for (li = 0; li < nlines && dy < 224; li++) {
                        mh_print(detail_x, dy, desc_lines[li], COLOR_PIXEL_INK);
                        dy += 11;
                    }
                }
            } else if (!is_dir) {
                mh_print(detail_x, dy, "Sem metadados (covers/*.txt)", COLOR_PIXEL_MUTED);
            }
        } else {
            draw_selected_cover(path, "", 1, PIXEL_DETAIL_X + 10, 36);
            mh_print(PIXEL_DETAIL_X + 10, 140, library_ui_has_active_filter() ? "Filtro retornou 0 itens." : "Nenhuma ROM nesta pasta.", COLOR_PIXEL_MUTED);
        }

        library_ui_draw_clock_and_battery(PIXEL_DETAIL_X + 10, 232);

        {
            int hx = 10;
            library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, library_ui_positive_key_kind(), "Abrir");
            if (can_exit) library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, library_ui_negative_key_kind(), "Voltar");
            library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, 'T', "Pasta");
            library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, 'S', "Opcoes");

            if (library_ui_has_active_filter()) {
                snprintf(tmp, sizeof(tmp), "%d/%d", g_filtered_count, nfiles);
            } else {
                snprintf(tmp, sizeof(tmp), "%d itens", g_filtered_count);
            }
            mh_print(470 - (int)strlen(tmp) * 6, PIXEL_FOOTER_Y + 5, tmp, COLOR_PIXEL_MUTED);
        }

        pgScreenFlipV2();
        if (psp_ExitCheck()) { retval = -1; break; }
    }

    while (get_pad()) pgWaitV();
    free(filer_bg);
    filer_bg = NULL;
    return retval;
}
