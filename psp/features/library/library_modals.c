/*
 * library_modals.c - Library ASCII search and options modals for ShadowSneS.
 */

#include "library_modals.h"
#include "library_internal.h"

void library_modals_run_ascii_search(char *query, size_t max_len)
{
    const char charset[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
    const int ccount = (int)(sizeof(charset) - 1);
    char buf[LIB_META_QUERY_MAX];
    int len, cur = 0, pad_cnt = 0;
    u32 npad, opad = 0;

    snprintf(buf, sizeof(buf), "%s", query ? query : "");
    len = (int)strlen(buf);
    if (len > (int)max_len - 2) len = (int)max_len - 2;
    cur = len;

    while (get_pad()) pgWaitV();

    for (;;) {
        int bx = 110, by = 92, bw = 260, bh = 88;
        int i;
        char display[LIB_META_QUERY_MAX + 2];

        npad = 0;
        if (!pad_cnt) {
            npad = get_pad();
            if (npad) pad_cnt = (npad == opad) ? 3 : 7;
            opad = npad;
        } else {
            pad_cnt--;
        }

        if (npad & os9x_btn_positive_code) {
            /* Trim trailing spaces */
            while (len > 0 && buf[len - 1] == ' ') buf[--len] = '\0';
            buf[len] = '\0';
            snprintf(query, max_len, "%s", buf);
            os9x_beep2();
            break;
        } else if (npad & os9x_btn_negative_code) {
            os9x_beep1();
            break;
        } else if (npad & PSP_CTRL_TRIANGLE) {
            if (len > 0) {
                buf[--len] = '\0';
                if (cur > len) cur = len;
                os9x_beep1();
            }
        } else if (npad & PSP_CTRL_LEFT) {
            if (cur > 0) { cur--; os9x_beep1(); }
        } else if (npad & PSP_CTRL_RIGHT) {
            if (cur < (int)max_len - 2 && cur <= len) {
                if (cur == len) { buf[len++] = ' '; buf[len] = '\0'; }
                cur++;
                os9x_beep1();
            }
        } else if (npad & (PSP_CTRL_UP | PSP_CTRL_DOWN)) {
            int idx = 0;
            int dir = (npad & PSP_CTRL_UP) ? 1 : -1;
            char ch = (cur < len) ? buf[cur] : ' ';
            for (i = 0; i < ccount; i++) {
                if (charset[i] == ch) { idx = i; break; }
            }
            idx = (idx + dir + ccount) % ccount;
            if (cur == len && len < (int)max_len - 2) {
                buf[len++] = charset[idx];
                buf[len] = '\0';
            } else if (cur < len) {
                buf[cur] = charset[idx];
            }
            os9x_beep1();
        }

        show_bg(filer_bg);
        pgFillBox(bx, by, bx + bw, by + bh, COLOR_PIXEL_GROUND2);
        pgDrawFrame(bx, by, bx + bw, by + bh, COLOR_PIXEL_ACCENT);
        pgDrawFrame(bx - 1, by - 1, bx + bw + 1, by + bh + 1, COLOR_PIXEL_BORDER);

        mh_print(bx + 10, by + 8, "BUSCAR JOGOS (ASCII)", COLOR_PIXEL_ACCENT);
        pgFillBox(bx + 10, by + 28, bx + bw - 10, by + 48, COLOR_PIXEL_GROUND);
        pgDrawFrame(bx + 10, by + 28, bx + bw - 10, by + 48, COLOR_PIXEL_BORDER);

        snprintf(display, sizeof(display), "%s", buf);
        mh_print(bx + 16, by + 33, display, COLOR_PIXEL_INK);
        /* Underline active cursor slot */
        pgFillBox(bx + 16 + cur * 6, by + 44, bx + 21 + cur * 6, by + 45, COLOR_PIXEL_ACCENT);

        mh_print(bx + 10, by + 60, "^v Carac. <> Mover []/Tr Apag.", COLOR_PIXEL_MUTED);
        mh_print(bx + 10, by + 72, "O Aplicar  X Cancelar", COLOR_PIXEL_MUTED);

        pgScreenFlipV2();
        if (psp_ExitCheck()) break;
    }
    while (get_pad()) pgWaitV();
}

int library_modals_open_library_options(const char *current_dir, const SceIoDirent *selected_ent)
{
    int opt_sel = 0;
    const int opt_count = 7;
    int changed = 0;
    int pad_cnt = 0;
    u32 npad, opad = 0;
    int genre_idx = 0, year_idx = 0, i;
    int is_rom = (selected_ent && !(selected_ent->d_stat.st_attr & FIO_SO_IFDIR));

    /* Sync initial genre/year facet indices */
    for (i = 0; i < g_genre_count; i++) {
        if (!strcasecmp(g_genres[i], g_genre_filter)) { genre_idx = i + 1; break; }
    }
    for (i = 0; i < g_year_count; i++) {
        if (!strcmp(g_years[i], g_year_filter)) { year_idx = i + 1; break; }
    }

    while (get_pad()) pgWaitV();

    for (;;) {
        int mx = 96, my = 52, mw = 288, mh = 166;
        char line[64];

        npad = 0;
        if (!pad_cnt) {
            npad = get_pad();
            if (npad) pad_cnt = (npad == opad) ? 3 : 6;
            opad = npad;
        } else {
            pad_cnt--;
        }

        if (npad & PSP_CTRL_UP) {
            opt_sel = (opt_sel + opt_count - 1) % opt_count;
            os9x_beep1();
        } else if (npad & PSP_CTRL_DOWN) {
            opt_sel = (opt_sel + 1) % opt_count;
            os9x_beep1();
        } else if (npad & (os9x_btn_negative_code | PSP_CTRL_SQUARE)) {
            os9x_beep1();
            break;
        } else if (npad & (os9x_btn_positive_code | PSP_CTRL_LEFT | PSP_CTRL_RIGHT)) {
            int dir = (npad & PSP_CTRL_LEFT) ? -1 : 1;
            if (opt_sel == 0) {
                g_view_mode = (g_view_mode + dir + 3) % 3;
                changed = 1;
                os9x_beep2();
            } else if (opt_sel == 1 && (npad & os9x_btn_positive_code)) {
                if (is_rom) {
                    library_meta_toggle_favorite(selected_ent->d_name);
                    changed = 1;
                    os9x_beep2();
                }
            } else if (opt_sel == 2) {
                int total = g_genre_count + 1;
                genre_idx = (genre_idx + dir + total) % total;
                if (genre_idx == 0) g_genre_filter[0] = '\0';
                else snprintf(g_genre_filter, sizeof(g_genre_filter), "%s", g_genres[genre_idx - 1]);
                changed = 1;
                os9x_beep2();
            } else if (opt_sel == 3) {
                int total = g_year_count + 1;
                year_idx = (year_idx + dir + total) % total;
                if (year_idx == 0) g_year_filter[0] = '\0';
                else snprintf(g_year_filter, sizeof(g_year_filter), "%s", g_years[year_idx - 1]);
                changed = 1;
                os9x_beep2();
            } else if (opt_sel == 4 && (npad & os9x_btn_positive_code)) {
                library_modals_run_ascii_search(g_query, sizeof(g_query));
                changed = 1;
            } else if (opt_sel == 5 && (npad & os9x_btn_positive_code)) {
                g_view_mode = LIB_VIEW_ALL;
                g_query[0] = '\0';
                g_genre_filter[0] = '\0';
                g_year_filter[0] = '\0';
                genre_idx = 0;
                year_idx = 0;
                changed = 1;
                os9x_beep2();
            } else if (opt_sel == 6 && (npad & os9x_btn_positive_code)) {
                os9x_beep1();
                break;
            }
        }

        show_bg(filer_bg);
        /* Modal box */
        pgFillBox(mx, my, mx + mw, my + mh, COLOR_PIXEL_GROUND2);
        pgDrawFrame(mx, my, mx + mw, my + mh, COLOR_PIXEL_ACCENT);
        pgDrawFrame(mx - 1, my - 1, mx + mw + 1, my + mh + 1, COLOR_PIXEL_BORDER);

        mh_print(mx + 14, my + 12, "OPCOES DA BIBLIOTECA", COLOR_PIXEL_ACCENT);
        for (i = mx + 14; i <= mx + mw - 14; i++) {
            ((u16 *)pgGetVramAddr(0, 0))[i + (my + 26) * 512] = COLOR_PIXEL_BORDER;
        }

        for (i = 0; i < opt_count; i++) {
            int ry = my + 36 + i * 16;
            unsigned short fg = (i == opt_sel) ? COLOR_PIXEL_FOCUS_FG : COLOR_PIXEL_INK;
            if (i == opt_sel) {
                pgFillBox(mx + 10, ry - 2, mx + mw - 10, ry + 11, COLOR_PIXEL_ACCENT);
            }
            switch (i) {
                case 0:
                    snprintf(line, sizeof(line), "Visao: %s", library_filter_view_mode_label(g_view_mode));
                    break;
                case 1:
                    if (!is_rom) snprintf(line, sizeof(line), "Favorito: (selec. ROM)");
                    else snprintf(line, sizeof(line), "Favorito: %s",
                                  library_meta_is_favorite(selected_ent->d_name) ? "Remover [*]" : "Adicionar [*]");
                    break;
                case 2:
                    snprintf(line, sizeof(line), "Genero: %s", g_genre_filter[0] ? g_genre_filter : "Todos");
                    break;
                case 3:
                    snprintf(line, sizeof(line), "Ano: %s", g_year_filter[0] ? g_year_filter : "Todos");
                    break;
                case 4:
                    snprintf(line, sizeof(line), "Buscar: %s", g_query[0] ? g_query : "(nenhum)");
                    break;
                case 5:
                    snprintf(line, sizeof(line), "Limpar filtros");
                    break;
                default:
                    snprintf(line, sizeof(line), "Fechar");
                    break;
            }
            mh_print(mx + 16, ry, line, fg);
        }

        /* Footer hints */
        {
            int hx = 10;
            library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, library_ui_positive_key_kind(), "Editar");
            library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, library_ui_negative_key_kind(), "Fechar");
            library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, 'D', "Navegar");
        }

        pgScreenFlipV2();
        if (psp_ExitCheck()) break;
    }

    while (get_pad()) pgWaitV();
    (void)current_dir;
    return changed;
}
