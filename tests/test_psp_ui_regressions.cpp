#include <cassert>
#include <cstdio>
#include <cstring>
#include <strings.h>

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

enum { FOUND_SRAM = 0 };
static const char *s9xTYL_msg[] = { "found sram" };

struct FakeMemory {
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
#include "psp/psp_state.c"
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

int main() {
    RUN_TEST(test_loadfname_without_extension_does_not_crash);
    RUN_TEST(test_getstate_closes_only_when_open_succeeds);
    std::printf("Total: %d passed, %d failed\n", g_tests_run - g_tests_failed, g_tests_failed);
    return g_tests_failed ? 1 : 0;
}
