#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef int32_t int32;
typedef uint8_t bool8;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define ZeroMemory(dst, sz) std::memset((dst), 0, (sz))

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

// --- T9: APU lifecycle (S9xInitAPU, S9xDeinitAPU, S9xResetAPU) ---
namespace apu_sut {
static int g_malloc_calls = 0;
static int g_fail_malloc_on = -1;
static int g_live_allocs = 0;
static int g_free_calls = 0;

static void *tracked_malloc(size_t sz) {
    g_malloc_calls++;
    if (g_malloc_calls == g_fail_malloc_on) return nullptr;
    void *p = std::malloc(sz);
    if (p) g_live_allocs++;
    return p;
}

static void tracked_free(void *p) {
    if (p) {
        g_free_calls++;
        g_live_allocs--;
        std::free(p);
    }
}

#define malloc(sz) tracked_malloc(sz)
#define free(p) tracked_free(p)

enum {
    APU_ENDX = 0x7c,
    APU_KOFF = 0x5c,
    APU_KON = 0x4c,
    APU_FLG = 0x6c,
    APU_MUTE = 0x40,
    APU_ECHO_DISABLED = 0x20
};

struct YAVal { uint16 W; };
struct SAPUReg { YAVal YA; uint8 X, S, P; uint16 PC; };
struct SAPUState {
    uint8 OutPorts[4];
    uint8 ExtraRAM[64];
    int32 Cycles;
    bool8 ShowROM;
    bool8 TimerEnabled[3];
    uint8 TimerValueWritten[3];
    uint16 TimerTarget[3];
    uint16 Timer[3];
    uint8 DSP[0x80];
    uint8 KeyedChannels;
};
struct SIAPUState {
    uint8 *RAM = nullptr;
    uint8 *ShadowRAM = nullptr;
    uint8 *CachedSamples = nullptr;
    uint8 *DirectPage = nullptr;
    uint8 *PC = nullptr;
    uint8 *WaitAddress1 = nullptr;
    uint8 *WaitAddress2 = nullptr;
    uint32 WaitCounter = 0;
    uint32 Address = 0;
    uint32 OneCycle = 1;
    uint32 TwoCycles = 2;
};
struct SAPUPackState {
    SAPUState APU;
};
struct SSettingsState {
    bool8 APUEnabled = TRUE;
    bool8 NextAPUEnabled = TRUE;
};

static SIAPUState IAPU;
static SIAPUState IAPUuncached;
static SAPUState APUuncached;
static SAPUReg APURegistersUncached;
static SAPUPackState APUPack;
static SSettingsState Settings;
static uint8 Uncache_APU_OutPorts[4];
static int32 Uncache_APU_Cycles = 0;
static bool8 IAPU_APUExecuting = FALSE;
static uint8 APUROM[64] = {0};

static int APUI00a, APUI00b, APUI00c;
static int APUI01a, APUI01b, APUI01c;
static int APUI02a, APUI02b, APUI02c;
static int APUI03a, APUI03b, APUI03c;
static int apu_init_after_load = 0;
static int apu_cycles_left = 0;
static int apu_event1_cpt1 = 0, apu_event1_cpt2 = 0;
static int apu_event2_cpt1 = 0, apu_event2_cpt2 = 0;
static int apu_ram_write_cpt1 = 0, apu_ram_write_cpt2 = 0;

static void S9xSuspendSoundProcess() {}
static void S9xResumeSoundProcess() {}
static void S9xAPUUnpackStatusUncached() {}

static void reset_tracker() {
    g_malloc_calls = 0;
    g_fail_malloc_on = -1;
    g_live_allocs = 0;
    g_free_calls = 0;
}

#include "apu_sut.inc"

#undef malloc
#undef free
} // namespace apu_sut

static bool test_apu_init_reset_deinit_lifecycle() {
    using namespace apu_sut;

    // 1. Fail on 2nd malloc -> must return FALSE, free 1st alloc, leave all pointers NULL.
    reset_tracker();
    g_fail_malloc_on = 2;
    if (S9xInitAPU() != FALSE) return false;
    if (g_live_allocs != 0) return false;
    if (IAPU.RAM != nullptr || IAPUuncached.RAM != nullptr ||
        IAPUuncached.ShadowRAM != nullptr || IAPUuncached.CachedSamples != nullptr) {
        return false;
    }

    // 2. Normal init -> reset clears KeyOn/KeyOnPrev -> deinit frees all and NULLs pointers.
    reset_tracker();
    if (S9xInitAPU() != TRUE) return false;
    if (g_live_allocs != 3) return false;
    if (IAPU.RAM == nullptr || IAPUuncached.RAM != IAPU.RAM) return false;

    KeyOn = 0x55;
    KeyOnPrev = 0xAA;
    S9xResetAPU();
    if (KeyOn != 0 || KeyOnPrev != 0) return false;

    S9xDeinitAPU();
    if (g_live_allocs != 0) return false;
    if (IAPU.RAM != nullptr || IAPUuncached.RAM != nullptr ||
        IAPUuncached.ShadowRAM != nullptr || IAPUuncached.CachedSamples != nullptr) {
        return false;
    }

    // Double deinit must be safe no-op.
    S9xDeinitAPU();
    return g_live_allocs == 0;
}

int main() {
    RUN_TEST(test_apu_init_reset_deinit_lifecycle);
    std::printf("Total: %d passed, %d failed\n", g_tests_run - g_tests_failed, g_tests_failed);
    return g_tests_failed ? 1 : 0;
}
