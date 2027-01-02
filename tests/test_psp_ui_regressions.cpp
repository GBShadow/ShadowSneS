#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <strings.h>
#include <vector>

#include "psp/core/hacks_db.h"
#include "psp/core/savedata_layout.h"
#include "psp/core/library_filter.h"

extern "C" {
void fs_port_fake_reset(void);
void fs_port_fake_set_succeed_path(const char *path);
int fs_port_fake_open_count(void);
int fs_port_fake_close_count(void);
const char *fs_port_fake_open_path(int idx);
int fs_port_fake_open_fd(int idx);
int fs_port_fake_close_fd(int idx);
}

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

// Minimal stubs to compile and exercise real psp/psp_state.c logic on the host.
struct ScePspDateTime {
    unsigned short year;
    unsigned short month;
    unsigned short day;
    unsigned short hour;
    unsigned short minute;
    unsigned short second;
    unsigned int microsecond;
};

struct SceIoStat {
    ScePspDateTime sce_st_mtime;
};

typedef void *STREAM;

static int g_open_result = 0;
static int g_close_calls = 0;
static int g_load_sram_calls = 0;
static int g_unfreeze_calls = 0;
static int g_reschedule_calls = 0;
static int os9x_externstate_mode = 0;

enum {
    FOUND_SRAM = 0,
    ASK_SAVEDIR = 1
};
static const char *s9xTYL_msg[] = { "found sram", "ask savedir" };

struct FakeMemory {
    unsigned char *ROM = nullptr;
    unsigned int MAX_ROM_SIZE = 0;
    void LoadSRAM(char *) { g_load_sram_calls++; }
    void SaveSRAM(char *) {}
} Memory;

static const char *S9xGetSaveFilename(const char *) { return "nonexistent_test_file.z00"; }
static int sceIoGetstat(const char *, SceIoStat *st) {
    st->sce_st_mtime = {2027, 1, 2, 3, 4, 5, 0};
    return 0;
}
static int S9xOpenSnapshotFile(const char *, int, STREAM *f) {
    if (g_open_result) {
        *f = reinterpret_cast<STREAM>(0x1234);
        return 1;
    }
    return 0;
}
static void S9xCloseSnapshotFile(STREAM) { g_close_calls++; }
static void S9xFreezeGame(const char *) {}
static void S9xUnfreezeGame(const char *) { g_unfreeze_calls++; }
static void S9xReschedule() { g_reschedule_calls++; }
static void msgBoxLines(const char *, int) {}

namespace psp_state_sut {
#define PSP_STATE_SUT
#include "psp/platform/psp_state.cpp"
#undef PSP_STATE_SUT
}

// Minimal stubs to compile and exercise real checkdirs() & os9x_findhacks() from psp/psp_utils.c.
namespace psp_utils_sut {
static char LaunchDir[256] = {};
static char SaveDir[256] = {};

struct FakeDopenRecord {
    std::string path;
    int fd;
};
static std::vector<FakeDopenRecord> g_dopen_calls;
static std::vector<int> g_dclose_calls;
static std::vector<std::string> g_mkdir_calls;
static int g_dopen_next_fd = 10;
static std::string g_succeed_dopen_path;
static int g_pad_val = 0;

static int sceIoDopen(const char *path) {
    int fd = (path && g_succeed_dopen_path == path) ? g_dopen_next_fd++ : -1;
    g_dopen_calls.push_back({path ? path : "", fd});
    return fd;
}
static int sceIoDclose(int fd) {
    g_dclose_calls.push_back(fd);
    return 0;
}
static int sceIoMkdir(const char *path, int) {
    g_mkdir_calls.push_back(path ? path : "");
    return 0;
}
static int get_pad() { return g_pad_val; }
static void pgWaitV() {}
static void sceKernelDelayThread(int) {}

// Unused utility dialog stubs required to compile checkdirs().
enum {
    PSP_SYSTEMPARAM_LANGUAGE_ENGLISH = 1,
    PSP_UTILITY_ACCEPT_CROSS = 1,
    PSP_UTILITY_SAVEDATA_AUTOSAVE = 1,
    PSP_UTILITY_SAVEDATA_FOCUS_FIRSTEMPTY = 1,
    PSP_UTILITY_DIALOG_VISIBLE = 1,
    PSP_UTILITY_DIALOG_QUIT = 2
};
struct FakeBuf { const void *buf; unsigned int bufSize; unsigned int size; };
struct FakeBase {
    unsigned int size;
    int language, buttonSwap, graphicsThread, accessThread, fontThread, soundThread;
};
struct FakeSfo { char title[128], savedataTitle[128], detail[1024]; int parentalLevel; };
struct SceUtilitySavedataParam {
    FakeBase base;
    int mode, overwrite;
    char gameName[16], saveName[20];
    FakeSfo sfoParam;
    FakeBuf pic1FileData, icon0FileData, icon1FileData, snd0FileData;
    int focus;
};
static unsigned char pic1[1] = {0};
static unsigned int size_pic1 = 1;
static unsigned char icon0[1] = {0};
static unsigned int size_icon0 = 1;
static int sceUtilitySavedataInitStart(SceUtilitySavedataParam *) { return 0; }
static int sceUtilitySavedataGetStatus() { return PSP_UTILITY_DIALOG_QUIT; }
static int sceUtilitySavedataUpdate(int) { return 0; }
static int sceUtilitySavedataShutdownStart() { return 0; }
static constexpr int PSP_CTRL_CIRCLE = 1;
static constexpr int PSP_CTRL_CROSS = 2;

#include "psp_utils_sut.inc"
}

static int g_tests_run = 0;
static int g_tests_failed = 0;

#define RUN_TEST(fn)                                                           \
    do {                                                                       \
        g_tests_run++;                                                         \
        if ((fn)()) {                                                          \
            std::printf("PASS: %s\n", #fn);                                    \
        } else {                                                               \
            std::printf("FAIL: %s\n", #fn);                                    \
            g_tests_failed++;                                                  \
        }                                                                      \
    } while (0)

static bool test_loadfname_without_extension_does_not_crash() {
    g_load_sram_calls = 0;
    g_unfreeze_calls = 0;
    g_reschedule_calls = 0;
    int rc = psp_state_sut::os9x_loadfname("nonexistent_savestate_no_ext");
    return rc == 0 && g_load_sram_calls == 0 && g_unfreeze_calls == 0 &&
           g_reschedule_calls == 0 && os9x_externstate_mode == 1;
}

static bool test_getstate_closes_only_when_open_succeeds() {
    char ext[] = ".z00";
    char buf[64] = {};

    g_open_result = 0;
    g_close_calls = 0;
    int rc_fail = psp_state_sut::os9x_getstate(ext, buf);
    if (rc_fail != 1 || g_close_calls != 0) return false;
    if (std::strcmp(buf, "2027/01/02 03:04:05") != 0) return false;

    g_open_result = 1;
    g_close_calls = 0;
    int rc_ok = psp_state_sut::os9x_getstate(ext, buf);
    return rc_ok == 1 && g_close_calls == 1;
}

static bool test_checkdirs_uses_slash_saves_and_closes_ef0() {
    // 1. Verify LaunchDir + "/SAVES" path join (not "LaunchDirSAVES").
    char save_dir[256] = {0};
    fs_port_fake_reset();
    fs_port_fake_set_succeed_path("ms0:/PSP/GAME/ShadowSneS/SAVES");
    int rc = savedata_layout_resolve_saves(save_dir, sizeof(save_dir),
                                           "ms0:/PSP/GAME/ShadowSneS");
    if (rc != 1) return false;
    if (std::strcmp(save_dir, "ms0:/PSP/GAME/ShadowSneS/SAVES") != 0) return false;
    if (fs_port_fake_open_count() < 1) return false;
    if (std::strcmp(fs_port_fake_open_path(0), "ms0:/PSP/GAME/ShadowSneS/SAVES") != 0) {
        return false;
    }
    if (fs_port_fake_close_count() != 1 ||
        fs_port_fake_close_fd(0) != fs_port_fake_open_fd(0)) {
        return false;
    }

    // 2. Verify ef0: fallback assigns fd and closes it cleanly.
    std::memset(save_dir, 0, sizeof(save_dir));
    fs_port_fake_reset();
    fs_port_fake_set_succeed_path("ef0:/PSP/SAVEDATA/S9XTYLSAVES");
    rc = savedata_layout_resolve_saves(save_dir, sizeof(save_dir),
                                       "ms0:/PSP/GAME/ShadowSneS");
    if (rc != 1) return false;
    if (std::strcmp(save_dir, "ef0:/PSP/SAVEDATA/S9XTYLSAVES") != 0) return false;
    if (fs_port_fake_open_count() != 3) return false;
    if (std::strcmp(fs_port_fake_open_path(0), "ms0:/PSP/GAME/ShadowSneS/SAVES") != 0) {
        return false;
    }
    if (std::strcmp(fs_port_fake_open_path(1), "ms0:/PSP/SAVEDATA/S9XTYLSAVES") != 0) {
        return false;
    }
    if (std::strcmp(fs_port_fake_open_path(2), "ef0:/PSP/SAVEDATA/S9XTYLSAVES") != 0) {
        return false;
    }
    if (fs_port_fake_close_count() != 1 ||
        fs_port_fake_close_fd(0) != fs_port_fake_open_fd(2)) {
        return false;
    }
    return true;
}

static bool test_os9x_findhacks_respects_rom_bounds() {
    char tmp_dir[] = "tests_tmp_hackdir";
    char data_dir[] = "tests_tmp_hackdir/DATA";
#ifdef _WIN32
    _mkdir(tmp_dir);
    _mkdir(data_dir);
#else
    mkdir(tmp_dir, 0777);
    mkdir(data_dir, 0777);
#endif
    std::string dat_path = std::string(data_dir) + "/snesadvance.dat";
    FILE *f = std::fopen(dat_path.c_str(), "wb");
    if (!f) return false;
    // CRC 12345678:
    // - 0x07=42DB (2-byte write at last valid index -> must NOT overflow past byte 7)
    // - 0x08=42   (1-byte write at MAX_ROM_SIZE -> must NOT write)
    // - 0x02=4242 (2-byte write in bounds -> MUST write)
    const char *content = "12345678|07=42DB,08=42,02=4242\r\n";
    std::fwrite(content, 1, std::strlen(content), f);
    std::fclose(f);

    // Allocate 8 ROM bytes + 4 sentinel guard bytes after it.
    unsigned char rom_with_guard[12];
    std::memset(rom_with_guard, 0xAA, sizeof(rom_with_guard));

    FILE *dat = std::fopen(dat_path.c_str(), "rb");
    if (!dat) return false;
    int rc = hacks_db_apply(dat, rom_with_guard, 8u, 0x12345678u);
    std::fclose(dat);

    std::remove(dat_path.c_str());
#ifdef _WIN32
    _rmdir(data_dir);
    _rmdir(tmp_dir);
#else
    std::remove(data_dir);
    std::remove(tmp_dir);
#endif

    if (rc != 1) return false;
    // In-bounds 2-byte write succeeded.
    if (rom_with_guard[2] != 0x42 || rom_with_guard[3] != 0x42) return false;
    // Boundary/OOB writes left byte 7 and sentinel bytes untouched.
    for (int idx = 7; idx < 12; idx++) {
        if (rom_with_guard[idx] != 0xAA) return false;
    }
    return true;
}

// --- T27: psp/psp.cpp S9xGetSaveFilename & os9x_osk_decode_to_sjis ---
namespace psp_cpp_sut {
#ifndef _MAX_PATH
static constexpr int _MAX_PATH = 260;
#endif
static char SaveDir[256] = "ms0:/SAVES";
struct FakeMem { char ROMFilename[256]; };
static FakeMem Memory = {};
static constexpr int TOTAL_TBL = 3;
static const unsigned short map[TOTAL_TBL][2] = {
    { 'A', 0x0041 },
    { 'z', 0x007A },
    { 0x82A0, 0x3042 }, // Shift-JIS hiragana 'a'
};
#include "psp_cpp_sut.inc"
} // namespace psp_cpp_sut

static bool test_psp_osk_decode_bounds_and_sjis() {
    using namespace psp_cpp_sut;
    // >31 chars mixed ASCII + 2-byte Shift-JIS into 32-byte buffer (limit = 31).
    unsigned short in[40];
    for (int i = 0; i < 38; i++) in[i] = 0x3042; // 2 bytes each
    in[38] = 0;
    char out[40];
    std::memset(out, 0xCC, sizeof(out));
    os9x_osk_decode_to_sjis(in, out, 31);
    size_t len = std::strlen(out);
    if (len != 30) return false; // 15 * 2 bytes = 30 <= 30, next 2-byte char would hit 32 >= 31
    if (static_cast<unsigned char>(out[0]) != 0x82 || static_cast<unsigned char>(out[1]) != 0xA0) return false;
    for (int i = 31; i < 40; i++) {
        if (static_cast<unsigned char>(out[i]) != 0xCC) return false;
    }
    return true;
}

static bool test_psp_osk_decode_ascii_single_byte() {
    using namespace psp_cpp_sut;
    unsigned short in[] = { 0x0041, 0x007A, 0x1234, 0 }; // 'A', 'z', unknown -> '?'
    char out[16];
    std::memset(out, 0xCC, sizeof(out));
    os9x_osk_decode_to_sjis(in, out, 16);
    return std::strcmp(out, "Az?") == 0;
}

static bool test_psp_save_filename_without_slash_or_dot() {
    std::strcpy(psp_cpp_sut::SaveDir, "ms0:/SAVES");
    std::strcpy(psp_cpp_sut::Memory.ROMFilename, "bare_rom_name");
    const char *r1 = psp_cpp_sut::S9xGetSaveFilename(".SRM");
    if (std::strcmp(r1, "ms0:/SAVES/bare_rom_name.SRM") != 0) return false;

    std::strcpy(psp_cpp_sut::Memory.ROMFilename, "ms0:/ROMS/game.smc");
    const char *r2 = psp_cpp_sut::S9xGetSaveFilename(".z00");
    return std::strcmp(r2, "ms0:/SAVES/game.z00") == 0;
}

// --- T28: psp/core/library_filter SJISCopy & empty directory selection clamp ---
static bool test_filer_sjis_copy_preserves_trail_bytes() {
    // Lead 0x82 + trail 0x61 ('a' value!) must NOT be uppercased to 0x41.
    // Lead 0xE0 + trail 0x62 ('b' value!) must NOT be uppercased to 0x42.
    // ASCII 'a' -> 'A', 'z' -> 'Z'.
    const unsigned char raw[] = { 0x82, 0x61, 0xE0, 0x62, 'a', 'z', 0x00 };
    char name[256];
    std::memcpy(name, raw, sizeof(raw));
    char out[256];
    std::memset(out, 0xAA, sizeof(out));
    library_filter_sjis_copy(name, out);
    return static_cast<unsigned char>(out[0]) == 0x82 &&
           static_cast<unsigned char>(out[1]) == 0x61 &&
           static_cast<unsigned char>(out[2]) == 0xE0 &&
           static_cast<unsigned char>(out[3]) == 0x62 &&
           out[4] == 'A' && out[5] == 'Z' && out[6] == '\0';
}

static bool test_filer_empty_dir_never_negative_sel() {
    int sel = -1, top = -5;
    library_filter_clamp_selection(&sel, &top, 0, 20);
    if (sel != 0 || top != 0) return false;
    sel = 5; top = 3;
    library_filter_clamp_selection(&sel, &top, 0, 20);
    if (sel != 0 || top != 0) return false;
    // Non-empty wrap still works.
    sel = -1; top = 0;
    library_filter_clamp_selection(&sel, &top, 5, 20);
    return sel == 4 && top == 0;
}

// --- T29: psp/menu.c savestate, show_batteryinfo, menu_inputName, menu_pick_music_index ---
namespace menu_sut {
static int os9x_timezone = 0;
static int os9x_daylsavings = 0;
static int os9x_lowbat = 0;
static int slot_occupied = 0;
static int state_slot = 0;
static int os9x_osk = 1;
static int menu_current_smoothing = 0;
static int g_inputbox_result = 1;
static int g_save_calls = 0;
static std::string g_last_saved_ext;
static int g_bat_temp = 123;
static int g_bat_life = 305;
enum {
    MENU_TITLE_GENERIC_BAT_TIME = 0,
    MENU_TITLE_GENERIC_BAT_TEMP = 1,
    MENU_TITLE_GENERIC_BAT = 2,
    MENU_TITLE_GENERIC_BAT_PLG = 3,
    MENU_TITLE_GENERIC_BAT_CHRG = 4,
    MENU_TITLE_GENERIC_BAT_LOW = 5,
    MENU_STATE_WARNING_LOWBAT = 6,
    MENU_STATE_CONFIRMSAVE = 7,
    MENU_STATE_ISSAVING = 8,
    ERR_INIT_OSK = 9
};
static const char *s9xTYL_msg[10] = {
    " (%dh%02d)",
    " %dC",
    "BAT",
    "[AC]",
    "[C]",
    "[LOW]",
    "lowbat",
    "confirm",
    "saving",
    "err_init_osk"
};
struct SceCtrlData { unsigned int Buttons; };
static constexpr unsigned char DANZEFF_START = 1;
static constexpr unsigned char DANZEFF_SELECT = 2;
static std::vector<unsigned char> g_danzeff_keys;
static size_t g_danzeff_key_idx = 0;
static int danzeff_isinitialized() { return 1; }
static void danzeff_moveTo(int, int) {}
static void menu_basic(int) {}
static void sceCtrlPeekBufferPositive(SceCtrlData *, int) {}
static unsigned char danzeff_readInput(SceCtrlData) {
    if (g_danzeff_key_idx < g_danzeff_keys.size()) {
        return g_danzeff_keys[g_danzeff_key_idx++];
    }
    return DANZEFF_START;
}
static void mh_printSel_light(int, int, const char *, int, int) {}
static void danzeff_render() {}
static void pgScreenFlipV2() {}
static int inputBox(const char *) { return g_inputbox_result; }
static void msgBoxLines(const char *, int) {}
static void os9x_save(const char *ext) {
    g_save_calls++;
    g_last_saved_ext = ext ? ext : "";
}
static char g_last_bat_info[128] = {};
struct SceKernelTimeval { unsigned int tv_sec; unsigned int tv_usec; };
static int sceKernelLibcGettimeofday(SceKernelTimeval *tv, void *) {
    if (tv) { tv->tv_sec = 123456; tv->tv_usec = 0; }
    return 0;
}
static int scePowerIsBatteryExist() { return 1; }
static int scePowerGetBatteryLifeTime() { return g_bat_life; }
static int scePowerGetBatteryTemp() { return g_bat_temp; }
static int scePowerIsPowerOnline() { return 0; }
static int scePowerIsBatteryCharging() { return 0; }
static int scePowerIsLowBattery() { return 0; }
static int scePowerGetBatteryLifePercent() { return 88; }
static void mh_print(int, int, const char *s, int) {
    std::snprintf(g_last_bat_info, sizeof(g_last_bat_info), "%s", s);
}
static constexpr int TOTAL_TBL = 2;
static const unsigned short map[TOTAL_TBL][2] = {
    { 'A', 0x0041 },
    { 0x82A0, 0x3042 },
};
#include "psp/theme.h"
#include "menu_sut.inc"
} // namespace menu_sut

static bool test_menu_savestate_slot_10_uses_zat_and_slots_0_to_9() {
    using namespace menu_sut;
    os9x_lowbat = 0;
    slot_occupied = 0;
    g_inputbox_result = 1;

    // Slot 10 (autosave) must invoke os9x_save(".zat").
    state_slot = 10;
    g_save_calls = 0;
    g_last_saved_ext.clear();
    if (savestate() != 1 || g_save_calls != 1 || g_last_saved_ext != ".zat") return false;

    // Slots 0..9 must invoke os9x_save(".za0"..".za9").
    for (int slot = 0; slot <= 9; slot++) {
        state_slot = slot;
        g_save_calls = 0;
        g_last_saved_ext.clear();
        char expected[5] = { '.', 'z', 'a', static_cast<char>('0' + slot), '\0' };
        if (savestate() != 1 || g_save_calls != 1 || g_last_saved_ext != expected) return false;
    }

    // Declining low-battery prompt aborts without calling os9x_save.
    os9x_lowbat = 1;
    g_inputbox_result = 0;
    state_slot = 10;
    g_save_calls = 0;
    if (savestate() != 0 || g_save_calls != 0) return false;
    os9x_lowbat = 0;
    return true;
}

static bool test_menu_show_batteryinfo_en_ja_ch_no_overflow() {
    using namespace menu_sut;
    const char *temp_fmts[] = {
        " %dC",                    // EN
        " \xE6\xB8\xA9\xE5\xBA\xA6:%d\xE2\x84\x83", // JA UTF-8/multibyte long format
        " \xE6\xB8\xA9\xE5\xBA\xA6:%dC"             // CH
    };
    g_bat_temp = 125; // 3-digit temperature
    for (int i = 0; i < 3; i++) {
        menu_sut::s9xTYL_msg[MENU_TITLE_GENERIC_BAT_TEMP] = temp_fmts[i];
        // show_batteryinfo updates every 16 calls; run 16 calls to force refresh.
        g_last_bat_info[0] = '\0';
        for (int c = 0; c < 16; c++) show_batteryinfo();
        if (std::strlen(g_last_bat_info) == 0 || std::strstr(g_last_bat_info, "125") == nullptr) {
            return false;
        }
    }
    return true;
}

static bool test_menu_inputname_clamps_to_21_and_big_endian_sjis() {
    using namespace menu_sut;
    unsigned short in[30];
    for (int i = 0; i < 25; i++) in[i] = 0x3042; // 2 bytes each
    in[25] = 0;
    char name[26];
    std::memset(name, 0xCC, sizeof(name));
    menu_osk_decode_to_sjis_clamped(in, name, 21);
    if (std::strlen(name) != 20) return false; // 10 * 2 bytes = 20 <= 21
    // Big-endian Shift-JIS: 0x82 then 0xA0.
    if (static_cast<unsigned char>(name[0]) != 0x82 || static_cast<unsigned char>(name[1]) != 0xA0) return false;
    if (name[20] != '\0') return false;
    for (int i = 21; i < 26; i++) {
        if (static_cast<unsigned char>(name[i]) != 0xCC) return false;
    }
    return true;
}

static bool test_menu_inputname_danzeff_clamps_to_21_in_22_byte_buf() {
    using namespace menu_sut;
    char buf[30];
    std::memset(buf, 0xCC, sizeof(buf));
    buf[0] = '\0';

    // Feed 26 printable chars ('A'..'Z') into a 22-byte Cheat.c[i].name buffer.
    g_danzeff_keys.clear();
    g_danzeff_key_idx = 0;
    for (unsigned char c = 'A'; c <= 'Z'; c++) g_danzeff_keys.push_back(c);
    g_danzeff_keys.push_back(DANZEFF_START);
    os9x_osk = 1;
    menu_inputName_danzeff(buf);

    if (std::strlen(buf) != 21 || buf[21] != '\0') return false;
    if (std::memcmp(buf, "ABCDEFGHIJKLMNOPQRSTU", 21) != 0) return false;
    for (int i = 22; i < 30; i++) {
        if (static_cast<unsigned char>(buf[i]) != 0xCC) return false;
    }

    // Backspace from empty buffer and then type 'X' must not underflow.
    buf[0] = '\0';
    g_danzeff_keys = { 8, 8, 'X', DANZEFF_START };
    g_danzeff_key_idx = 0;
    menu_inputName_danzeff(buf);
    return std::strcmp(buf, "X") == 0;
}

extern "C" int menu_pick_music_index(int count, int cur_idx, int random_mode);

static bool test_menu_pick_music_zero_tracks() {
    return menu_pick_music_index(0, 0, 1) == -1 &&
           menu_pick_music_index(0, 0, 0) == -1 &&
           menu_pick_music_index(-3, 0, 1) == -1;
}

static bool test_menu_pick_music_one_track() {
    return menu_pick_music_index(1, 0, 1) == 0 &&
           menu_pick_music_index(1, 0, 0) == 0 &&
           menu_pick_music_index(1, 5, 1) == 0;
}

// --- T30: psp/ui/font_bitmap.c Shift-JIS glyph lookup bounds ---
#include "font_bitmap.h"

static bool test_pg_sjis_lookup_rejects_font404_and_oob() {
    // SJIS 0x81AD -> EUC 0xA2AF (start of font404 hole) -> must return -1.
    if (pg_sjis_to_zenkaku_index(0x81, 0xAD, 8000) != -1) return false;
    // Out-of-range lead/trail bytes that produce negative or >= max_glyphs -> must return -1.
    if (pg_sjis_to_zenkaku_index(0x80, 0x01, 8000) != -1) return false;
    if (pg_sjis_to_zenkaku_index(0xEF, 0xFC, 100) != -1) return false;
    // Valid glyph: SJIS 0x8140 (ideographic space) -> EUC 0xA1A1 -> index 0.
    return pg_sjis_to_zenkaku_index(0x81, 0x40, 8000) == 0;
}

// --- T31: psp/psp_ui.c InputCodeBox formatting without overlapping sprintf ---
namespace psp_ui_sut {
#include "psp_ui_sut.inc"
} // namespace psp_ui_sut

static bool test_psp_ui_format_code_box_mask() {
    using namespace psp_ui_sut;
    char out[256] = {};
    char cursor[64] = {};
    int line = -1;
    ui_format_code_box(out, sizeof(out), cursor, sizeof(cursor),
                       "Enter Code", "PAR: %X%X%X%X-%9%9", "ABCD12", 2, 1, &line);
    if (line != 2) return false;
    return std::strcmp(out, "Enter Code\n\nPAR: ABCD-12\n       ^    \n") == 0;
}

// --- T32: psp/decrypt.c cle[32] copy without 1-byte overflow ---
namespace decrypt_sut {
#include "decrypt_sut.inc"
} // namespace decrypt_sut

static bool test_decrypt_short_key_matches_default_tail() {
    using namespace decrypt_sut;
    char key_short[] = "abc";
    char key_full[] = "abcdefg" "hijklmnopqrstuvwxyz012345";
    char src[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    char out1[8] = {}, out2[8] = {};
    decrypt(src, out1, sizeof(src), key_short);
    decrypt(src, out2, sizeof(src), key_full);
    return std::memcmp(out1, out2, sizeof(src)) == 0;
}

static bool test_decrypt_long_key_truncates_at_32() {
    using namespace decrypt_sut;
    char key_32[] = "01234567890123456789012345678901";
    char key_40[] = "01234567890123456789012345678901EXTRA999";
    char src[8] = { 10, 20, 30, 40, 50, 60, 70, 80 };
    char out1[8] = {}, out2[8] = {};
    decrypt(src, out1, sizeof(src), key_32);
    decrypt(src, out2, sizeof(src), key_40);
    return std::memcmp(out1, out2, sizeof(src)) == 0;
}

// --- T33: psp/imageio.c BMP header validation, biClrUsed clamp and alloc ---
namespace imageio_sut {
#include "psp/imageio.h"
typedef unsigned char BYTE;
typedef unsigned DWORD;
typedef int LONG;
typedef unsigned short WORD;
typedef struct tagRGBQUAD {
    BYTE rgbBlue;
    BYTE rgbGreen;
    BYTE rgbRed;
    BYTE rgbReserved;
} RGBQUAD;
typedef struct tagBITMAPINFOHEADER {
    DWORD biSize;
    LONG  biWidth;
    LONG  biHeight;
    WORD  biPlanes;
    WORD  biBitCount;
    DWORD biCompression;
    DWORD biSizeImage;
    LONG  biXPelsPerMeter;
    LONG  biYPelsPerMeter;
    DWORD biClrUsed;
    DWORD biClrImportant;
} BITMAPINFOHEADER;
#include "imageio_sut.inc"
} // namespace imageio_sut

static bool test_imageio_bmp_clamps_biclrused_1000() {
    using namespace imageio_sut;
    if (bmp_clamp_palette_count(1000, 8, 256) != 256) return false;
    if (bmp_clamp_palette_count(0x80000005U, 8, 256) != 256) return false;
    if (bmp_clamp_palette_count(0, 8, 256) != 256) return false;
    if (bmp_clamp_palette_count(16, 8, 256) != 16) return false;

    // Exercise load_bmp_buffer end-to-end with biClrUsed == 1000.
    std::vector<unsigned char> buf(2 + 12 + sizeof(BITMAPINFOHEADER) + 256 * 4 + 4, 0);
    WORD bfType = 'M' * 256 + 'B';
    struct { DWORD bfSize; WORD bfReserved1; WORD bfReserved2; DWORD bfOffBits; } bf = {};
    bf.bfOffBits = static_cast<DWORD>(2 + 12 + sizeof(BITMAPINFOHEADER) + 256 * 4);
    bf.bfSize = static_cast<DWORD>(buf.size());
    BITMAPINFOHEADER bi = {};
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = 2;
    bi.biHeight = 1;
    bi.biPlanes = 1;
    bi.biBitCount = 8;
    bi.biCompression = 0;
    bi.biClrUsed = 1000;
    std::memcpy(buf.data(), &bfType, 2);
    std::memcpy(buf.data() + 2, &bf, 12);
    std::memcpy(buf.data() + 14, &bi, sizeof(bi));
    buf[14 + sizeof(bi) + 2] = 0x5A; // palette[0].rgbRed
    IMAGE *img = load_bmp_buffer(buf.data());
    if (!img) return false;
    bool ok = (img->n_palette == 256 && img->palette[0].r == 0x5A);
    image_free(img);
    return ok;
}

static bool test_imageio_bmp_rejects_invalid_dimensions_and_bpp() {
    using namespace imageio_sut;
    BITMAPINFOHEADER bi = {};
    bi.biWidth = 0; bi.biHeight = 10; bi.biBitCount = 8;
    if (bmp_header_valid(&bi)) return false;
    bi.biWidth = -5; bi.biHeight = 10; bi.biBitCount = 8;
    if (bmp_header_valid(&bi)) return false;
    bi.biWidth = 10; bi.biHeight = 0; bi.biBitCount = 24;
    if (bmp_header_valid(&bi)) return false;
    bi.biWidth = 10; bi.biHeight = -1; bi.biBitCount = 24;
    if (bmp_header_valid(&bi)) return false;
    bi.biWidth = 10; bi.biHeight = 10; bi.biBitCount = 4;
    if (bmp_header_valid(&bi)) return false;
    bi.biWidth = 10; bi.biHeight = 10; bi.biBitCount = 16;
    if (bmp_header_valid(&bi)) return false;
    bi.biWidth = 10; bi.biHeight = 10; bi.biBitCount = 32;
    if (bmp_header_valid(&bi)) return false;
    if (image_alloc(0, 10, 8) != nullptr) return false;
    if (image_alloc(10, -2, 24) != nullptr) return false;
    bi.biWidth = 3; bi.biHeight = 2; bi.biBitCount = 24;
    return bmp_header_valid(&bi) != 0;
}

// --- T34: psp/img_jpeg.c row indexing and grayscale/RGB scanline copy ---
namespace img_jpeg_sut {
typedef unsigned short u16;
#include "img_jpeg_sut.inc"
} // namespace img_jpeg_sut

static bool test_jpeg_row_index_starts_at_zero_no_shift() {
    using namespace img_jpeg_sut;
    if (jpeg_decode_row_index(0, 10) != 0) return false;
    if (jpeg_decode_row_index(9, 10) != 9) return false;
    if (jpeg_decode_row_index(10, 10) != -1) return false;
    return jpeg_decode_row_index(0, 0) == -1;
}

static bool test_jpeg_copy_scanline_grayscale_no_oob() {
    using namespace img_jpeg_sut;
    // Exactly 3 grayscale samples with no padding past index 2.
    unsigned char gray[3] = { 0x00, 0x80, 0xF8 };
    u16 dst[3] = { 0xFFFF, 0xFFFF, 0xFFFF };
    jpeg_copy_scanline_rgb555(dst, 3, gray, 3, 1);
    u16 mid = static_cast<u16>((16 << 10) | (16 << 5) | 16);
    u16 hi = static_cast<u16>((31 << 10) | (31 << 5) | 31);
    if (dst[0] != 0 || dst[1] != mid || dst[2] != hi) return false;

    // Also verify RGB 3-component packing.
    unsigned char rgb[3] = { 0xF8, 0x40, 0x80 }; // R=31, G=8, B=16
    u16 dst_rgb[1] = { 0 };
    jpeg_copy_scanline_rgb555(dst_rgb, 1, rgb, 1, 3);
    return dst_rgb[0] == static_cast<u16>((16 << 10) | (8 << 5) | 31);
}

// --- T35: psp/blitter.c center offset guard against unsigned underflow ---
namespace blitter_sut {
#include "blitter_sut.inc"
} // namespace blitter_sut

static bool test_blitter_center_offset_no_underflow() {
    using namespace blitter_sut;
    if (blitter_center_offset(480, 500) != 0) return false;
    if (blitter_center_offset(480, 480) != 0) return false;
    if (blitter_center_offset(480, 256) != 112) return false;
    if (blitter_center_offset(272, 300) != 0) return false;
    return blitter_center_offset(272, 224) == 24;
}

// --- T36: gfx.cpp scanline copy loop and LineData clamp ---
namespace gfx_sut {
typedef unsigned char uint8;
typedef unsigned int uint32;
static void __memcpy4a(unsigned long *dst, unsigned long *src, unsigned int words) {
    std::memcpy(dst, src, words * 4);
}
#include "gfx_sut.inc"
} // namespace gfx_sut

static bool test_gfx_clamp_line_index_bounds() {
    using namespace gfx_sut;
    if (gfx_clamp_line_index(-5) != 0) return false;
    if (gfx_clamp_line_index(0) != 0) return false;
    if (gfx_clamp_line_index(239) != 239) return false;
    if (gfx_clamp_line_index(240) != 239) return false;
    return gfx_clamp_line_index(300) == 239;
}

static bool test_gfx_copy_scanlines_advances_src_and_dst() {
    using namespace gfx_sut;
    uint8 src[3 * 16] = {};
    uint8 dst[3 * 8] = {};
    // Distinct 8-byte payload per row with src_pitch=16, dst_pitch=8.
    std::memset(src + 0 * 16, 0x11, 8);
    std::memset(src + 1 * 16, 0x22, 8);
    std::memset(src + 2 * 16, 0x33, 8);
    gfx_copy_scanlines_u32(dst, 8, src, 16, 3, 8);
    return dst[0] == 0x11 && dst[7] == 0x11 &&
           dst[8] == 0x22 && dst[15] == 0x22 &&
           dst[16] == 0x33 && dst[23] == 0x33;
}

// --- T37: gfx_psp.cpp VRAM wraparound within 0x8000 uint16 elements ---
namespace gfx_psp_sut {
typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
#include "gfx_psp_sut.inc"
} // namespace gfx_psp_sut

static bool test_gfx_psp_vram_wrap_stays_in_0x8000_u16() {
    using namespace gfx_psp_sut;
    alignas(16) uint8 vram[0x10000] = {};
    uint16 *base = reinterpret_cast<uint16 *>(vram);
    // SCBase near end of VRAM (0x7C00 u16s = 0xF800 bytes).
    uint16 *sc0 = psp_vram_wrap_u16(vram, 0x7C00);
    uint16 *sc1 = psp_vram_offset_u16(vram, sc0, 1024); // wraps to 0x0000
    uint16 *sc2 = psp_vram_offset_u16(vram, sc1, 1024); // 0x0400
    uint16 *sc3 = psp_vram_offset_u16(vram, sc2, 1024); // 0x0800
    if (sc0 != base + 0x7C00) return false;
    if (sc1 != base + 0x0000) return false;
    if (sc2 != base + 0x0400) return false;
    return sc3 == base + 0x0800;
}

static bool test_gfx_psp_vram_wrap_handles_large_scbase_and_line_clamp() {
    using namespace gfx_psp_sut;
    alignas(16) uint8 vram[0x10000] = {};
    uint16 *base = reinterpret_cast<uint16 *>(vram);
    uint16 *sc0 = psp_vram_wrap_u16(vram, 0x10400); // > 0x8000 u16s
    if (sc0 != base + 0x0400) return false;
    return psp_clamp_line_index(240) == 239 && psp_clamp_line_index(-1) == 0;
}

// --- T38: gfx_psp_fix.cpp VRAM wrap, line clamp and OBJ vertex budget ---
namespace gfx_psp_fix_sut {
typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
#include "gfx_psp_fix_sut.inc"
} // namespace gfx_psp_fix_sut

static bool test_gfx_psp_fix_vram_wrap_and_line_clamp() {
    using namespace gfx_psp_fix_sut;
    alignas(16) uint8 vram[0x10000] = {};
    uint16 *base = reinterpret_cast<uint16 *>(vram);
    uint16 *sc0 = psp_fix_vram_wrap_u16(vram, 0x7C00);
    uint16 *sc1 = psp_fix_vram_offset_u16(vram, sc0, 1024); // wraps to 0x0000
    uint16 *sc2 = psp_fix_vram_offset_u16(vram, sc1, 1024); // 0x0400
    uint16 *sc_big = psp_fix_vram_wrap_u16(vram, 0x10400);  // > 0x8000 u16s -> 0x0400
    if (sc0 != base + 0x7C00 || sc1 != base + 0x0000 || sc2 != base + 0x0400) return false;
    if (sc_big != base + 0x0400) return false;
    return psp_fix_clamp_line_index(-3) == 0 &&
           psp_fix_clamp_line_index(120) == 120 &&
           psp_fix_clamp_line_index(240) == 239;
}

static bool test_gfx_psp_fix_obj_vertex_budget_includes_clipcount() {
    using namespace gfx_psp_fix_sut;
    // 16x16 sprite (2x2 tiles), 0 clip regions -> defaults to 1 clip, (2+1)*2*1 = 6 quads.
    int b0 = psp_obj_vertex_budget(16, 0);
    int b1 = psp_obj_vertex_budget(16, 1);
    int b3 = psp_obj_vertex_budget(16, 3);
    if (b0 != 6 || b1 != 6 || b3 != 18) return false;
    return psp_obj_vertex_budget(0, 4) == 0 && psp_obj_vertex_budget(8, 2) == 4;
}

// --- T39: tile_psp.cpp BLANK_TILE precedence and NULL cache entry guard ---
namespace tile_psp_sut {
typedef unsigned short u16;
static constexpr u16 BLANK_TILE = 2;
struct tile_cache_t { u16 tile_type; };
#include "tile_psp_sut.inc"
} // namespace tile_psp_sut

static bool test_tile_psp_stores_blank_tile_value_2() {
    using namespace tile_psp_sut;
    tile_cache_t entry = { 0 };
    if (!tile_cache_store_is_blank(&entry, BLANK_TILE)) return false;
    if (entry.tile_type != BLANK_TILE) return false;
    // Subsequent cache hit must recognize tile_type == BLANK_TILE (2).
    if (tile_cache_store_is_blank(&entry, 1)) return false;
    return entry.tile_type == 1;
}

static bool test_tile_psp_null_cache_ptr_safe() {
    using namespace tile_psp_sut;
    return tile_cache_store_is_blank(nullptr, 1) != 0;
}

// --- T40: gfx_org.cpp VRAM wraparound and LineData clamp ---
namespace gfx_org_sut {
typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
#include "gfx_org_sut.inc"
} // namespace gfx_org_sut

static bool test_gfx_org_vram_wrap_and_line_clamp() {
    using namespace gfx_org_sut;
    alignas(16) uint8 vram[0x10000] = {};
    uint16 *base = reinterpret_cast<uint16 *>(vram);
    uint16 *sc0 = org_vram_wrap_u16(vram, 0x7E00);
    uint16 *sc1 = org_vram_offset_u16(vram, sc0, 1024);
    uint16 *sc2 = org_vram_offset_u16(vram, sc1, 1024);
    uint16 *sc3 = org_vram_offset_u16(vram, sc2, 1024);
    if (sc1 < base || sc1 >= base + 0x8000) return false;
    if (sc2 < base || sc2 >= base + 0x8000) return false;
    if (sc3 < base || sc3 >= base + 0x8000) return false;
    if (sc1 != base + 0x0200 || sc2 != base + 0x0600 || sc3 != base + 0x0A00) return false;
    return org_clamp_line_index(240) == 239 && org_clamp_line_index(-2) == 0;
}

// --- T41: psp/adhoc/pspadhoc.c optdata bounds and NUL termination ---
namespace pspadhoc_sut {
#include "pspadhoc_sut.inc"
} // namespace pspadhoc_sut

static bool test_adhoc_copy_match_optdata_bounds_and_nul() {
    using namespace pspadhoc_sut;
    char dst[8];
    std::memset(dst, 'X', sizeof(dst));
    const char *long_src = "ABCDEFGHIJKLMN";
    adhoc_copy_match_optdata(dst, sizeof(dst), long_src, 20);
    if (std::strcmp(dst, "ABCDEFG") != 0 || dst[7] != '\0') return false;

    adhoc_copy_match_optdata(dst, sizeof(dst), "HI", 2);
    if (std::strcmp(dst, "HI") != 0) return false;

    adhoc_copy_match_optdata(dst, sizeof(dst), long_src, -3);
    if (dst[0] != '\0') return false;

    adhoc_copy_match_optdata(dst, sizeof(dst), nullptr, 5);
    return dst[0] == '\0';
}

// --- T42: psp/adhoc/selectorMenu.cpp MAC memcmp and m_Name truncation ---
namespace selector_menu_sut {
#include "selector_menu_sut.inc"
} // namespace selector_menu_sut

static bool test_selector_mac_compare_with_embedded_nul() {
    using namespace selector_menu_sut;
    const unsigned char mac_a[6] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55 };
    const unsigned char mac_b[6] = { 0x00, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE };
    PspEntry entry(mac_a, "PSP-A", 5);
    if (!psp_mac_equal(entry.m_Mac, mac_a)) return false;
    return !psp_mac_equal(entry.m_Mac, mac_b);
}

static bool test_selector_entry_name_truncation_and_negative_len() {
    using namespace selector_menu_sut;
    const unsigned char mac[6] = { 0x10, 0x20, 0x30, 0x40, 0x50, 0x60 };
    char long_name[300];
    std::memset(long_name, 'Z', sizeof(long_name));
    PspEntry entry_long(mac, long_name, 300);
    if (std::strlen(entry_long.m_Name) != 255) return false;
    if (entry_long.m_Name[255] != '\0') return false;

    PspEntry entry_neg(mac, long_name, -10);
    return entry_neg.m_Name[0] == '\0';
}

int main() {
    RUN_TEST(test_loadfname_without_extension_does_not_crash);
    RUN_TEST(test_getstate_closes_only_when_open_succeeds);
    RUN_TEST(test_checkdirs_uses_slash_saves_and_closes_ef0);
    RUN_TEST(test_os9x_findhacks_respects_rom_bounds);
    RUN_TEST(test_psp_osk_decode_bounds_and_sjis);
    RUN_TEST(test_psp_osk_decode_ascii_single_byte);
    RUN_TEST(test_psp_save_filename_without_slash_or_dot);
    RUN_TEST(test_filer_sjis_copy_preserves_trail_bytes);
    RUN_TEST(test_filer_empty_dir_never_negative_sel);
    RUN_TEST(test_menu_savestate_slot_10_uses_zat_and_slots_0_to_9);
    RUN_TEST(test_menu_show_batteryinfo_en_ja_ch_no_overflow);
    RUN_TEST(test_menu_inputname_clamps_to_21_and_big_endian_sjis);
    RUN_TEST(test_menu_inputname_danzeff_clamps_to_21_in_22_byte_buf);
    RUN_TEST(test_menu_pick_music_zero_tracks);
    RUN_TEST(test_menu_pick_music_one_track);
    RUN_TEST(test_pg_sjis_lookup_rejects_font404_and_oob);
    RUN_TEST(test_psp_ui_format_code_box_mask);
    RUN_TEST(test_decrypt_short_key_matches_default_tail);
    RUN_TEST(test_decrypt_long_key_truncates_at_32);
    RUN_TEST(test_imageio_bmp_clamps_biclrused_1000);
    RUN_TEST(test_imageio_bmp_rejects_invalid_dimensions_and_bpp);
    RUN_TEST(test_jpeg_row_index_starts_at_zero_no_shift);
    RUN_TEST(test_jpeg_copy_scanline_grayscale_no_oob);
    RUN_TEST(test_blitter_center_offset_no_underflow);
    RUN_TEST(test_gfx_clamp_line_index_bounds);
    RUN_TEST(test_gfx_copy_scanlines_advances_src_and_dst);
    RUN_TEST(test_gfx_psp_vram_wrap_stays_in_0x8000_u16);
    RUN_TEST(test_gfx_psp_vram_wrap_handles_large_scbase_and_line_clamp);
    RUN_TEST(test_gfx_psp_fix_vram_wrap_and_line_clamp);
    RUN_TEST(test_gfx_psp_fix_obj_vertex_budget_includes_clipcount);
    RUN_TEST(test_tile_psp_stores_blank_tile_value_2);
    RUN_TEST(test_tile_psp_null_cache_ptr_safe);
    RUN_TEST(test_gfx_org_vram_wrap_and_line_clamp);
    RUN_TEST(test_adhoc_copy_match_optdata_bounds_and_nul);
    RUN_TEST(test_selector_mac_compare_with_embedded_nul);
    RUN_TEST(test_selector_entry_name_truncation_and_negative_len);
    std::printf("Total: %d passed, %d failed\n", g_tests_run - g_tests_failed, g_tests_failed);
    return g_tests_failed ? 1 : 0;
}
