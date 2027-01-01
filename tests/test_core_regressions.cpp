#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef int32_t int32;
typedef int64_t int64;
typedef uint8_t bool8;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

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

// --- T10: S9xMainLoop PCw sync (cpuexec_opti.cpp) ---
namespace cpuexec_sut {
enum { SCAN_KEYS_FLAG = 1 };
struct SSettings { bool8 APUEnabled = FALSE; bool8 SA1 = FALSE; bool8 SuperFX = FALSE; };
struct SCPUState { uint8 *PC = nullptr; uint8 *PCBase = nullptr; uint32 Flags = 0; bool8 BRKTriggered = FALSE; bool8 TriedInterleavedMode2 = FALSE; };
struct SRegisters { uint16 PCw = 0; };

static SSettings Settings;
static SCPUState CPU;
static SRegisters Registers;
static int32 cpu_glob_cycles = -1;

#define START_PROFILE_FUNC(x) ((void)0)
#define FINISH_PROFILE_FUNC(x) ((void)0)
static void S9xMainLoop_SA1_APU() {}
static void S9xMainLoop_NoSA1_APU() {}
static void S9xMainLoop_SA1_NoAPU() {}
static void S9xMainLoop_NoSA1_NoAPU() {}
static void APU_EXECUTE2() {}
static void S9xPackStatus() {}
static void S9xSyncSpeed() {}
static void S9xDeinterleaveMode2() {}

#include "cpuexec_opti_sut.inc"
} // namespace cpuexec_sut

static bool test_mainloop_syncs_pcw_when_pcbase_valid() {
    using namespace cpuexec_sut;
    uint8 fake_bank[0x10000] = {};
    CPU.PCBase = fake_bank;
    CPU.PC = fake_bank + 0x8123;
    CPU.Flags = 0;
    Registers.PCw = 0x1111;
    S9xMainLoop();
    return Registers.PCw == 0x8123;
}

static bool test_mainloop_guards_null_pcbase() {
    using namespace cpuexec_sut;
    CPU.PCBase = nullptr;
    CPU.PC = nullptr;
    CPU.Flags = 0;
    Registers.PCw = 0xBEEF;
    S9xMainLoop();
    return Registers.PCw == 0xBEEF;
}

int main() {
    RUN_TEST(test_mainloop_syncs_pcw_when_pcbase_valid);
    RUN_TEST(test_mainloop_guards_null_pcbase);
    std::printf("Total: %d passed, %d failed\n", g_tests_run - g_tests_failed, g_tests_failed);
    return g_tests_failed ? 1 : 0;
}
