/*
 * folder_picker.c - Folder-only file picker for ShadowSneS.
 */

#include "folder_picker.h"
#include "library_internal.h"

static void getDirNoExt(const char *path)
{
    int fd = 0;
    int b = 0;

    nfiles = 0;
    if (strcmp(path, "ms0:/") != 0 && strcmp(path, "ef0:/") != 0) {
        strcpy(files[nfiles].d_name, "..");
        files[nfiles].d_stat.st_attr = TYPE_DIR;
        nfiles++;
        b = 1;
    }
    fd = sceIoDopen(path);
    if (fd < 0) return;

    while (nfiles < MAX_ENTRY) {
        if (sceIoDread(fd, &files[nfiles]) <= 0) break;
        if (files[nfiles].d_name[0] == '.') continue;
        if (files[nfiles].d_stat.st_attr == TYPE_DIR ||
            (files[nfiles].d_stat.st_attr & FIO_SO_IFDIR)) {
            size_t len = strlen(files[nfiles].d_name);
            if (len < sizeof(files[nfiles].d_name) - 1) {
                files[nfiles].d_name[len] = '/';
                files[nfiles].d_name[len + 1] = '\0';
            }
            nfiles++;
        }
    }
    sceIoDclose(fd);
    if (b) library_ui_sort(files + 1, 0, nfiles - 2);
    else   library_ui_sort(files, 0, nfiles - 1);
}

int getNoExtFilePath(char *out, int can_exit)
{
    int sel = 0;
    int rows = LIB_ROWS, top = 0, i, up = 0, pad_cnt = 5, pad_cnt_acc = 0;
    int retval = 0;
    char path[MAXPATH], oldDir[MAXPATH], tmp[128], *p;

    filer_bg = (u16 *)malloc(480 * 272 * 2);
    if (!filer_bg) {
        msgBoxLines(s9xTYL_msg[ERR_OUT_OF_MEM], 60);
        return -1;
    }
    library_ui_buildbg(0);
    strcpy(path, LastPath);
    getDirNoExt(path);

    while (get_pad()) pgWaitV();
    old_pad = 0;

    sceKernelLibcGettimeofday(&filer_next, 0);
    filer_next.tv_usec += 33 * 1000;

    for (;;) {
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
            if (nfiles > 0 && sel >= 0 && sel < nfiles) {
                if (files[sel].d_stat.st_attr & FIO_SO_IFDIR) {
                    if (!strcmp(files[sel].d_name, "..") || (strlen(files[sel].d_name) >= 4 && files[sel].d_name[3] == ':')) {
                        up = 1;
                    } else {
                        size_t plen = strlen(path);
                        if (plen < MAXPATH - 1) {
                            snprintf(path + plen, MAXPATH - plen, "%s", files[sel].d_name);
                        }
                        getDirNoExt(path);
                        sel = 0;
                        while (get_pad()) pgWaitV();
                    }
                } else {
                    snprintf(out, MAXPATH, "%s%s", path, files[sel].d_name);
                    retval = 1;
                    break;
                }
            }
        } else if (new_pad & os9x_btn_negative_code) {
            if (can_exit) { retval = 0; break; }
        } else if (new_pad & PSP_CTRL_TRIANGLE) {
            up = 1; os9x_beep1();
        } else if (new_pad & PSP_CTRL_UP) {
            sel--; os9x_beep1();
        } else if (new_pad & PSP_CTRL_DOWN) {
            sel++; os9x_beep1();
        } else if (new_pad & (PSP_CTRL_LEFT | PSP_CTRL_LTRIGGER)) {
            sel -= 10; if (sel < 0) sel = 0; os9x_beep1();
        } else if (new_pad & (PSP_CTRL_RIGHT | PSP_CTRL_RTRIGGER)) {
            sel += 10;
            if (nfiles > 0 && sel >= nfiles) sel = nfiles - 1;
            else if (nfiles <= 0) sel = 0;
            os9x_beep1();
        }

        if (up) {
            if (strlen(path) > 5) {
                p = strrchr(path, '/');
                if (p) {
                    *p = 0;
                    p = strrchr(path, '/');
                    if (p) {
                        p++;
                        snprintf(oldDir, sizeof(oldDir), "%s/", p);
                        *p = 0;
                        getDirNoExt(path);
                        sel = 0;
                        for (i = 0; i < nfiles; i++) {
                            if (!strcmp(oldDir, files[i].d_name)) {
                                sel = i;
                                top = sel - 3;
                                break;
                            }
                        }
                    }
                }
            } else if (nfiles > 0 && files[0].d_name[3] == ':') {
                snprintf(oldDir, sizeof(oldDir), "%s", path);
                snprintf(path, sizeof(path), "%s", files[0].d_name);
                getDirNoExt(path);
                sel = top = 0;
            }
            up = 0;
        }

        library_filter_clamp_selection(&sel, &top, nfiles, rows);

        show_bg(filer_bg);
        mh_print(8, 7, FilerMsg[0] ? FilerMsg : path, COLOR_PIXEL_ACCENT);
        mh_print(472 - (int)strlen("Pasta") * 6, 7, "Pasta", COLOR_PIXEL_INK);

        for (i = 0; i < rows; i++) {
            int ry = 29 + i * 12;
            if (top + i >= nfiles) break;
            if (top + i == sel) {
                pgFillBox(6, ry - 1, 472, ry + 10, COLOR_PIXEL_ACCENT);
                mh_print(12, ry, files[top + i].d_name, COLOR_PIXEL_FOCUS_FG);
            } else {
                mh_print(12, ry, files[top + i].d_name, COLOR_PIXEL_INK);
            }
        }

        {
            int hx = 10;
            library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, library_ui_positive_key_kind(), "Abrir");
            if (can_exit) library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, library_ui_negative_key_kind(), "Voltar");
            library_ui_draw_key_hint(&hx, PIXEL_FOOTER_Y + 5, 'T', "Acima");
            snprintf(tmp, sizeof(tmp), "%d itens", nfiles);
            mh_print(470 - (int)strlen(tmp) * 6, PIXEL_FOOTER_Y + 5, tmp, COLOR_PIXEL_MUTED);
        }

        pgScreenFlipV2();
        if (psp_ExitCheck()) { retval = -1; break; }
    }

    while (get_pad()) pgWaitV();
    free(filer_bg);
    return retval;
}
