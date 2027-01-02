#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <strings.h>
#include <vector>

typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef int16_t int16;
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
static bool8 finishedFrame = FALSE;

#define START_PROFILE_FUNC(x) ((void)0)
#define FINISH_PROFILE_FUNC(x) ((void)0)
static void S9xMainLoop_SA1_APU() { finishedFrame = TRUE; }
static void S9xMainLoop_NoSA1_APU() { finishedFrame = TRUE; }
static void S9xMainLoop_SA1_NoAPU() { finishedFrame = TRUE; }
static void S9xMainLoop_NoSA1_NoAPU() { finishedFrame = TRUE; }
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

// --- T11: snapshot.cpp SA-1 PCw sync, C4R block, UnfreezeBlock len <= 0 ---
namespace snapshot_sut {
struct MemStream {
    std::vector<uint8> data;
    size_t pos = 0;
};
typedef MemStream *STREAM;

static constexpr int SUCCESS = 1;
static constexpr int WRONG_FORMAT = -1;
static constexpr int WRONG_VERSION = -2;
#ifndef _MAX_PATH
static constexpr int _MAX_PATH = 260;
#endif
static constexpr const char *SNAPSHOT_MAGIC = "#!s9xsnp";
static constexpr int SNAPSHOT_VERSION = 1;
static constexpr uint32 DEBUG_MODE_FLAG = 1;
static constexpr uint32 TRACE_FLAG = 2;
static constexpr uint32 SINGLE_STEP_FLAG = 4;
static constexpr uint32 FRAME_ADVANCE_FLAG = 8;
#define COUNT(a) (int)(sizeof(a) / sizeof((a)[0]))

static int WRITE_STREAM(const void *buf, int len, STREAM s) {
    if (len <= 0) return 0;
    const uint8 *p = static_cast<const uint8 *>(buf);
    s->data.insert(s->data.end(), p, p + len);
    return len;
}
static int g_read_stream_calls = 0;
static int g_last_read_len = 0;
static int READ_STREAM(void *buf, int len, STREAM s) {
    g_read_stream_calls++;
    g_last_read_len = len;
    if (len <= 0 || s->pos >= s->data.size()) return 0;
    size_t avail = s->data.size() - s->pos;
    size_t to_read = static_cast<size_t>(len) < avail ? static_cast<size_t>(len) : avail;
    std::memcpy(buf, s->data.data() + s->pos, to_read);
    s->pos += to_read;
    return static_cast<int>(to_read);
}

struct SChannel { int32 previous[2]; int16 previous16[2]; };
struct SSoundData { SChannel channels[8]; };
struct SSettings { bool8 APUEnabled = FALSE; bool8 SA1 = FALSE; bool8 SPC7110 = FALSE; bool8 SRTC = FALSE; bool8 SPC7110RTC = FALSE; bool8 C4 = FALSE; bool8 SDD1 = FALSE; bool8 OBC1 = FALSE; };
struct SCPUState { uint32 Flags = 0; bool8 InDMA = FALSE; };
struct SRegisters { uint8 PB = 0; uint8 DB = 0; uint16 PCw = 0; };
struct SICPU { uint32 ShiftedPB = 0; uint32 ShiftedDB = 0; };
struct SIPPU { bool8 ColorsChanged = FALSE; bool8 OBJChanged = FALSE; bool8 RenderThisFrame = FALSE; };
struct SSA1State { uint8 *PC = nullptr; uint8 *PCBase = nullptr; uint32 Flags = 0; };
struct SSA1Reg { uint16 PCw = 0; };
struct SMemory {
    uint8 *C4RAM = nullptr;
    void FixROMSpeed() {}
};
struct SRTCData { uint8 reg[20] = {}; };
struct SPPUPack { int PPU = 0; };
struct SAPUPack { int APU = 0; };
struct SIAPUunc { uint8 *RAM = nullptr; };

static SSoundData SoundData = {};
static SSettings Settings;
static SCPUState CPU;
static SRegisters Registers;
static SICPU ICPU;
static SIPPU IPPU;
static SSA1State SA1;
static SSA1Reg SA1Registers;
static SMemory Memory;
static SRTCData RTCData;
static SPPUPack PPUPack;
static SAPUPack APUPack;
static SIAPUunc IAPUuncached;
static int APUuncached = 0;
static bool8 IAPU_APUExecuting = FALSE;
static int apu_init_after_load = 0;
static int DMA[1] = {}, SnapCPU[1], SnapRegisters[1], SnapPPU[1], SnapDMA[1];
static int SnapAPU[1], SnapAPURegisters[1], SnapSoundData[1], APURegistersUncached = 0;
static int SnapSA1[1], SnapSA1Registers[1], s7snap = 0, SnapSPC7110Snap[1], srtcsnap = 0, SnapSRTCSnap[1];
static uint8 VRAM[0x10000], RAM[0x20000], SRAM[0x20000], ROM_GLOBAL[0x8000];
static const char *ROMFilename = "test.smc";

static uint8 *OBC1RAM = nullptr;
static void S9xFlushDeferredPPUWrites() {}
static void S9xOBC1PostLoadState() {}
static void S9xSetSoundMute(bool8) {}
static void S9xSA1PackStatus() {}
static void S9xSPC7110PreSaveState() {}
static void S9xSRTCPreSaveState() {}
static void S9xSPC7110PostLoadState() {}
static void S9xSRTCPostLoadState() {}
static void S9xSDD1PostLoadState() {}
static void S9xReset() {}
static void S9xFixColourBrightness() {}
static void S9xFixSA1AfterSnapshotLoad() {}
static void S9xSetPCBase(uint32) {}
static void S9xUnpackStatus() {}
static void S9xFixCycles() {}
static void S9xReschedule() {}
static const char *S9xBasename(const char *p) { return p; }
static std::vector<std::string> g_frozen_names;
static void FreezeStruct(STREAM, const char *name, void *, int *, int) {
    g_frozen_names.push_back(name);
}
static int UnfreezeStruct(STREAM, const char *name, void *, int *, int) {
    if (std::strcmp(name, "APU") == 0) return WRONG_FORMAT;
    return SUCCESS;
}

#include "snapshot_sut.inc"
} // namespace snapshot_sut

static bool test_snapshot_sa1_pcw_synced_before_freeze() {
    using namespace snapshot_sut;
    uint8 sa1_bank[0x10000] = {};
    SA1.PCBase = sa1_bank;
    SA1.PC = sa1_bank + 0x4567;
    SA1Registers.PCw = 0x0000;
    Settings.SA1 = TRUE;
    Settings.C4 = FALSE;
    Memory.C4RAM = nullptr;
    g_frozen_names.clear();
    MemStream s;
    Freeze_Internal(&s);
    if (SA1Registers.PCw != 0x4567) return false;
    // Also check NULL PCBase does not overwrite PCw.
    SA1.PCBase = nullptr;
    SA1.PC = nullptr;
    SA1Registers.PCw = 0xCAFE;
    Freeze_Internal(&s);
    return SA1Registers.PCw == 0xCAFE;
}

static bool test_snapshot_c4r_roundtrip_and_legacy_compat() {
    using namespace snapshot_sut;
    auto stream_contains = [](const MemStream &st, const char *needle) {
        size_t nlen = std::strlen(needle);
        if (st.data.size() < nlen) return false;
        for (size_t i = 0; i + nlen <= st.data.size(); i++) {
            if (std::memcmp(st.data.data() + i, needle, nlen) == 0) return true;
        }
        return false;
    };

    uint8 c4_orig[0x2000];
    for (int i = 0; i < 0x2000; i++) c4_orig[i] = static_cast<uint8>((i * 37 + 13) & 0xff);
    Settings = SSettings{};
    Settings.C4 = TRUE;
    Memory.C4RAM = c4_orig;

    // 1. Freeze_Internal must serialize C4R block when Settings.C4 && Memory.C4RAM.
    MemStream s;
    Freeze_Internal(&s);
    if (!stream_contains(s, "C4R:008192:")) return false;

    // 2. Unfreeze must restore the full 0x2000 C4RAM contents.
    uint8 c4_restored[0x2000] = {};
    Memory.C4RAM = c4_restored;
    s.pos = 0;
    if (Unfreeze(&s) != SUCCESS) return false;
    if (std::memcmp(c4_orig, c4_restored, 0x2000) != 0) return false;

    // 3. When Settings.C4 is FALSE, Freeze_Internal must NOT emit C4R.
    Settings.C4 = FALSE;
    MemStream s_legacy;
    Freeze_Internal(&s_legacy);
    if (stream_contains(s_legacy, "C4R:")) return false;

    // 4. Legacy snapshot without C4R block: Unfreeze succeeds and preserves existing buffer.
    Settings.C4 = TRUE;
    uint8 c4_legacy[0x2000];
    std::memset(c4_legacy, 0x5A, sizeof(c4_legacy));
    Memory.C4RAM = c4_legacy;
    s_legacy.pos = 0;
    if (Unfreeze(&s_legacy) != SUCCESS) return false;
    return c4_legacy[0] == 0x5A && c4_legacy[0x1fff] == 0x5A;
}

static bool test_unfreezeblock_rejects_non_positive_len() {
    using namespace snapshot_sut;
    uint8 out[64] = {};
    const char *bad_zero = "BLK:000000:";
    const char *bad_neg = "BLK:-00010:";

    MemStream s1;
    s1.data.assign(bad_zero, bad_zero + 11);
    g_read_stream_calls = 0;
    if (UnfreezeBlock(&s1, "BLK", out, sizeof(out)) != WRONG_FORMAT) return false;
    if (g_read_stream_calls != 1) return false; // only header read

    MemStream s2;
    s2.data.assign(bad_neg, bad_neg + 11);
    g_read_stream_calls = 0;
    if (UnfreezeBlock(&s2, "BLK", out, sizeof(out)) != WRONG_FORMAT) return false;
    return g_read_stream_calls == 1; // rejected before payload READ_STREAM/malloc
}

// --- T12: getset.h S9xSetPCBase for MAP_SPC7110_ROM and MAP_C4 ---
namespace getset_sut {
#define INLINE inline
static constexpr int MEMMAP_SHIFT = 12;
static constexpr int MEMMAP_MASK = 0xfff;
struct CMemory {
    enum {
        MAP_PPU = 0, MAP_CPU, MAP_DSP, MAP_SA1RAM, MAP_LOROM_SRAM,
        MAP_BWRAM, MAP_HIROM_SRAM, MAP_RONLY_SRAM, MAP_SPC7110_ROM, MAP_C4, MAP_OBC1, MAP_DEBUG,
        MAP_NONE, MAP_LAST
    };
    uint32 SRAMMask = 0xffff;
};
struct SCPUState { uint8 *PC = nullptr; uint8 *PCBase = nullptr; };

static CMemory Memory;
static SCPUState CPU;
static uint8 *Map[0x1000] = {};
static uint8 ROM_GLOBAL[0x10000] = {};
static uint8 SRAM[0x10000] = {};
static uint8 BWRAM[0x10000] = {};
static uint8 g_spc_rom_bank[0x10000] = {};
static uint8 *g_c4_base_override = nullptr;

static uint8 *S9xGetBasePointerSPC7110(uint32) { return g_spc_rom_bank; }
static uint8 *S9xGetBasePointerC4(uint16) { return g_c4_base_override; }

#include "getset_sut.inc"
} // namespace getset_sut

static bool test_setpcbase_spc7110_updates_pc() {
    using namespace getset_sut;
    uint32 addr = 0xd01234;
    Map[(addr >> MEMMAP_SHIFT) & MEMMAP_MASK] = reinterpret_cast<uint8 *>(CMemory::MAP_SPC7110_ROM);
    CPU.PCBase = nullptr;
    CPU.PC = nullptr;
    S9xSetPCBase(addr);
    return CPU.PCBase == g_spc_rom_bank && CPU.PC == g_spc_rom_bank + 0x1234;
}

static bool test_setpcbase_c4_guards_null_base() {
    using namespace getset_sut;
    uint8 safe_prev[0x10] = {};
    uint32 addr = 0x007f40;
    Map[(addr >> MEMMAP_SHIFT) & MEMMAP_MASK] = reinterpret_cast<uint8 *>(CMemory::MAP_C4);

    // When C4 returns NULL, CPU.PC must NOT be set to NULL + 0x7f40 (zero page).
    g_c4_base_override = nullptr;
    CPU.PCBase = safe_prev;
    CPU.PC = safe_prev + 4;
    S9xSetPCBase(addr);
    if (CPU.PCBase != nullptr) return false;
    if (CPU.PC != safe_prev + 4) return false;

    // When C4 returns valid base, CPU.PCBase and CPU.PC both update.
    uint8 fake_c4[0x10000] = {};
    g_c4_base_override = fake_c4;
    S9xSetPCBase(addr);
    return CPU.PCBase == fake_c4 && CPU.PC == fake_c4 + 0x7f40;
}

// --- T13: c4.cpp C4Op0D division-by-zero guard ---
namespace c4_sut {
static int16 C41FXVal = 0;
static int16 C41FYVal = 0;
static int16 C41FDistVal = 0;
static double tanval = 0.0;
#include "c4_sut.inc"
} // namespace c4_sut

static bool test_c4op0d_handles_zero_vector() {
    using namespace c4_sut;
    C41FXVal = 0;
    C41FYVal = 0;
    C41FDistVal = 100;
    C4Op0D();
    if (C41FXVal != 0 || C41FYVal != 0 || tanval != 0.0) return false;
    // Non-zero vector continues to scale properly.
    C41FXVal = 30;
    C41FYVal = 40;
    C41FDistVal = 50;
    C4Op0D();
    return C41FXVal == 29 && C41FYVal == 39;
}

// --- T14: c4emu.cpp wireframe infinite loop, C4RAM bounds, NULL checks ---
namespace c4emu_sut {
static inline uint16 READ_WORD(const uint8 *p) { return static_cast<uint16>(p[0] | (p[1] << 8)); }
static inline uint32 READ_3WORD(const uint8 *p) { return static_cast<uint32>(p[0] | (p[1] << 8) | (p[2] << 16)); }
static inline void WRITE_WORD(uint8 *p, uint16 v) { p[0] = v & 0xff; p[1] = (v >> 8) & 0xff; }
static inline void WRITE_3WORD(uint8 *p, uint32 v) { p[0] = v & 0xff; p[1] = (v >> 8) & 0xff; p[2] = (v >> 16) & 0xff; }
#define SAR(b, n) ((b) >> (n))
struct SMemory { uint8 *C4RAM = nullptr; };
static SMemory Memory;
static uint8 *g_mem_ptr = nullptr;
static int g_draw_line_calls = 0;
static uint8 *S9xGetMemPointer(uint32) { return g_mem_ptr; }
static void C4DrawLine(int32, int32, int16, int32, int32, int16, uint8) { g_draw_line_calls++; }
static void S9xC4ProcessSprites() {}
static void C4TransfWireFrame2() {}
static void C4Op1F() {}
static void C4Op0D() {}
static int16 C4CosTable[512] = {}, C4SinTable[512] = {};
static uint8 C4TestPattern[0x100] = {};
static int16 C41FXVal = 0, C41FYVal = 0, C41FDistVal = 0, C41FDist = 0, C41FAngleRes = 0;
static int16 C4WFXVal = 0, C4WFYVal = 0, C4WFZVal = 0, C4WFX2Val = 0, C4WFY2Val = 0, C4WFDist = 0, C4WFScale = 0;
#include "c4emu_sut.inc"
} // namespace c4emu_sut

static bool test_c4_wireframe_terminates_on_all_ff() {
    using namespace c4emu_sut;
    uint8 c4_ram[0x2000] = {};
    Memory.C4RAM = c4_ram;
    c4_ram[0x0295] = 3; // 3 lines
    // All FF line records -> previously spun backward forever!
    uint8 lines[15];
    std::memset(lines, 0xff, sizeof(lines));
    g_mem_ptr = lines;
    g_draw_line_calls = 0;
    C4DrawWireFrame();
    if (g_draw_line_calls != 0) return false;
    // Also NULL pointer from S9xGetMemPointer must return safely.
    g_mem_ptr = nullptr;
    C4DrawWireFrame();
    return g_draw_line_calls == 0;
}

static bool test_s9xsetc4_clamps_c4ram_and_guards_null() {
    using namespace c4emu_sut;
    std::vector<uint8> c4_buf(0x2000 + 512, 0xAA);
    Memory.C4RAM = c4_buf.data();

    // Request copy starting at 0x1ff0 with length 0x0100 -> must clamp to 0x10 bytes.
    WRITE_WORD(c4_buf.data() + 0x1f45, 0x6000 + 0x1ff0);
    WRITE_WORD(c4_buf.data() + 0x1f43, 0x0100);
    uint8 src[0x100];
    std::memset(src, 0x55, sizeof(src));
    g_mem_ptr = src;
    S9xSetC4(0, 0x7f47);
    if (c4_buf[0x1ff0] != 0x55 || c4_buf[0x1fff] != 0x55) return false;
    for (size_t i = 0x2000; i < c4_buf.size(); i++) {
        if (c4_buf[i] != 0xAA) return false;
    }

    // NULL src pointer must not crash or overwrite.
    g_mem_ptr = nullptr;
    c4_buf[0x1ff0] = 0x77;
    S9xSetC4(0, 0x7f47);
    return c4_buf[0x1ff0] == 0x77;
}

static bool test_c4_disintegrate_clamps_c4ram() {
    using namespace c4emu_sut;
    uint8 c4_buf[0x2000 + 64];
    std::memset(c4_buf, 0xAA, sizeof(c4_buf));
    Memory.C4RAM = c4_buf;
    c4_buf[0x1f89] = 250; // width
    c4_buf[0x1f8c] = 250; // height (250*250/2 = 31250 > 0x2000)
    WRITE_WORD(c4_buf + 0x1f80, 125);
    WRITE_WORD(c4_buf + 0x1f83, 125);
    WRITE_WORD(c4_buf + 0x1f86, 0x0100);
    WRITE_WORD(c4_buf + 0x1f8f, 0x0100);
    C4SprDisintegrate();
    for (int i = 0x2000; i < 0x2000 + 64; i++) {
        if (c4_buf[i] != 0xAA) return false;
    }
    return true;
}

// --- T15: spc7110emu.cpp datarom_addr underflow / infinite loop ---
namespace spc7110emu_sut {
static long long g_rom_size = 0;
static long long memory_cartrom_size() { return g_rom_size; }
struct SPC7110 {
    unsigned programmrom_size = 0x100000;
    unsigned datarom_addr(long long addr);
};
#include "spc7110emu_sut.inc"
} // namespace spc7110emu_sut

static bool test_spc7110_datarom_zero_or_small_size() {
    using namespace spc7110emu_sut;
    SPC7110 chip;
    g_rom_size = 0;
    if (chip.datarom_addr(0x1234) != 0) return false;
    g_rom_size = 0x100000;
    return chip.datarom_addr(0x1234) == 0;
}

static bool test_spc7110_datarom_negative_size() {
    using namespace spc7110emu_sut;
    SPC7110 chip;
    g_rom_size = -1024;
    return chip.datarom_addr(0x10) == 0;
}

static bool test_spc7110_datarom_negative_and_huge_adjust() {
    using namespace spc7110emu_sut;
    SPC7110 chip;
    g_rom_size = 0x500000; // data area size = 0x400000
    if (chip.datarom_addr(-1) != 0x100000 + 0x3fffff) return false;
    if (chip.datarom_addr(-0x400001LL) != 0x100000 + 0x3fffff) return false;
    if (chip.datarom_addr(0x100000005LL) != 0x100000 + 5) return false;
    return chip.datarom_addr(0) == 0x100000;
}

// --- T16: spc7110.cpp S9xSPC7110PostLoadState NULL check & ring-buffer masking ---
namespace spc7110_sut {
static constexpr int SPC7110_DECOMP_BUFFER_SIZE = 64;
struct ContextState { uint8 index = 0; uint8 invert = 0; };
struct DecompState {
    unsigned decomp_mode = 0, decomp_offset = 0;
    static constexpr unsigned decomp_buffer_size = SPC7110_DECOMP_BUFFER_SIZE;
    uint8 *decomp_buffer = nullptr;
    unsigned decomp_buffer_rdoffset = 0, decomp_buffer_wroffset = 0, decomp_buffer_length = 0;
    ContextState context[32];
};
struct SPC7110 {
    enum RTC_State { RTCS_Inactive = 0 };
    enum RTC_Mode { RTCM_Linear = 0 };
    uint8 r4801=0,r4802=0,r4803=0,r4804=0,r4805=0,r4806=0,r4807=0,r4808=0,r4809=0,r480a=0,r480b=0,r480c=0;
    uint8 r4811=0,r4812=0,r4813=0,r4814=0,r4815=0,r4816=0,r4817=0,r4818=0,r481x=0;
    bool r4814_latch=false,r4815_latch=false;
    uint8 r4820=0,r4821=0,r4822=0,r4823=0,r4824=0,r4825=0,r4826=0,r4827=0,r4828=0,r4829=0,r482a=0,r482b=0,r482c=0,r482d=0,r482e=0,r482f=0;
    uint8 r4830=0,r4831=0,r4832=0,r4833=0,r4834=0;
    unsigned dx_offset=0,ex_offset=0,fx_offset=0;
    uint8 r4840=0,r4841=0,r4842=0;
    RTC_State rtc_state=RTCS_Inactive;
    RTC_Mode rtc_mode=RTCM_Linear;
    unsigned rtc_index=0;
    DecompState decomp;
    void update_time(int) {}
};
struct SnapState {
    uint8 r4801=0,r4802=0,r4803=0,r4804=0,r4805=0,r4806=0,r4807=0,r4808=0,r4809=0,r480a=0,r480b=0,r480c=0;
    uint8 r4811=0,r4812=0,r4813=0,r4814=0,r4815=0,r4816=0,r4817=0,r4818=0,r481x=0;
    bool8 r4814_latch=FALSE,r4815_latch=FALSE;
    uint8 r4820=0,r4821=0,r4822=0,r4823=0,r4824=0,r4825=0,r4826=0,r4827=0,r4828=0,r4829=0,r482a=0,r482b=0,r482c=0,r482d=0,r482e=0,r482f=0;
    uint8 r4830=0,r4831=0,r4832=0,r4833=0,r4834=0;
    uint32 dx_offset=0,ex_offset=0,fx_offset=0;
    uint8 r4840=0,r4841=0,r4842=0;
    int32 rtc_state=0,rtc_mode=0;
    uint32 rtc_index=0,decomp_mode=0,decomp_offset=0;
    uint8 decomp_buffer[SPC7110_DECOMP_BUFFER_SIZE] = {};
    uint32 decomp_buffer_rdoffset=0,decomp_buffer_wroffset=0,decomp_buffer_length=0;
    ContextState context[32];
};
static SPC7110 s7emu;
static SnapState s7snap;
static void SetSPC7110SRAMMap(uint8) {}
#include "spc7110_sut.inc"
} // namespace spc7110_sut

static bool test_spc7110_postload_masks_offsets_and_guards_null() {
    using namespace spc7110_sut;
    // 1. NULL decomp_buffer must not crash, and out-of-range offsets must be masked to [0, 63].
    s7emu.decomp.decomp_buffer = nullptr;
    s7snap.decomp_buffer_rdoffset = 0x12345; // & 63 == 5
    s7snap.decomp_buffer_wroffset = 0xfffff; // & 63 == 63
    s7snap.decomp_buffer_length = 9999;      // clamped to 64
    S9xSPC7110PostLoadState();
    if (s7emu.decomp.decomp_buffer_rdoffset != (0x12345u & 63u)) return false;
    if (s7emu.decomp.decomp_buffer_wroffset != 63u) return false;
    if (s7emu.decomp.decomp_buffer_length != 64u) return false;

    // 2. Non-NULL decomp_buffer copies all 64 bytes accurately.
    uint8 buf[SPC7110_DECOMP_BUFFER_SIZE] = {};
    for (int i = 0; i < SPC7110_DECOMP_BUFFER_SIZE; i++) s7snap.decomp_buffer[i] = static_cast<uint8>(i + 10);
    s7emu.decomp.decomp_buffer = buf;
    S9xSPC7110PostLoadState();
    return buf[0] == 10 && buf[63] == 73;
}

// --- T17: memmap.cpp CMemory::Init NULL checks & TileCached zero-init size ---
namespace memmap_sut {
typedef uint16 u16;
typedef uint8 u8;
#define ZeroMemory(dst, sz) std::memset((dst), 0, (sz))
static constexpr int TILE_2BIT = 0, TILE_4BIT = 1, TILE_8BIT = 2;
static constexpr size_t MAX_2BIT_TILES = 16, MAX_4BIT_TILES = 16, MAX_8BIT_TILES = 16;

static int g_malloc_calls = 0;
static int g_fail_on = -1;
static int g_live_allocs = 0;

static void *tracked_malloc(size_t sz) {
    g_malloc_calls++;
    if (g_malloc_calls == g_fail_on) return nullptr;
    void *p = std::malloc(sz);
    if (p) {
        std::memset(p, 0xAA, sz);
        g_live_allocs++;
    }
    return p;
}
static void tracked_free(void *p) {
    if (p) {
        g_live_allocs--;
        std::free(p);
    }
}
#define malloc(sz) tracked_malloc(sz)
#define free(p) tracked_free(p)

struct SIPPU {
    uint8 *TileCache[3] = {nullptr, nullptr, nullptr};
    uint8 *TileCache8[3] = {nullptr, nullptr, nullptr};
    uint8 *TileCached[3] = {nullptr, nullptr, nullptr};
};
struct SSuperFX {
    uint8 *pvRegisters = nullptr;
    int nRamBanks = 0;
    uint8 *pvRam = nullptr;
    int nRomBanks = 0;
    uint8 *pvRom = nullptr;
};
static SIPPU IPPU;
static SSuperFX SuperFX;
static uint8 SRAM[0x100] = {};
static u16 *clut256 = nullptr;
static u8 *tile_texture[3] = {nullptr, nullptr, nullptr};
static void S9xMessage(int, int, const char *) {}
static void tile_askforreset(int) {}

struct CMemory {
    uint32 MAX_ROM_SIZE = 0;
    uint8 *ROM_GLOBAL = nullptr;
    uint8 *ROM = nullptr;
    uint8 *C4RAM = nullptr;
    uint8 *sdd1_buffer = nullptr;
    uint8 *SDD1Data = nullptr;
    uint8 *SDD1Index = nullptr;
    void FreeSDD1Data() {
        if (SDD1Index) { tracked_free(SDD1Index); SDD1Index = nullptr; }
        if (SDD1Data) { tracked_free(SDD1Data); SDD1Data = nullptr; }
    }
    bool8 Init();
    void Deinit();
};

#include "memmap_sut.inc"

#undef malloc
#undef free
#undef ZeroMemory
} // namespace memmap_sut

static bool test_memmap_init_null_checks_and_tilecached_zero() {
    using namespace memmap_sut;
    CMemory mem;

    // 1. Fail ROM_GLOBAL malloc (#3: C4RAM=1, sdd1_buffer=2, ROM_GLOBAL=3) -> no crash, clean free.
    g_malloc_calls = 0; g_live_allocs = 0; g_fail_on = 3;
    if (mem.Init() != FALSE || g_live_allocs != 0 || mem.ROM != nullptr) return false;

    // 2. Fail TileCache8[TILE_4BIT] (#8) -> caught by check (not duplicate TileCached check).
    g_malloc_calls = 0; g_live_allocs = 0; g_fail_on = 8;
    if (mem.Init() != FALSE || g_live_allocs != 0) return false;

    // 3. Fail TileCached[TILE_2BIT] (#10) -> TileCached[4BIT/8BIT] stay NULL, returns FALSE.
    g_malloc_calls = 0; g_live_allocs = 0; g_fail_on = 10;
    if (mem.Init() != FALSE || g_live_allocs != 0) return false;
    if (IPPU.TileCached[TILE_4BIT] != nullptr || IPPU.TileCached[TILE_8BIT] != nullptr) return false;

    // 4. Success -> entire TileCached (MAX_*_TILES * 2) is zeroed, not just half.
    g_malloc_calls = 0; g_live_allocs = 0; g_fail_on = -1;
    if (mem.Init() != TRUE) return false;
    size_t total = (MAX_2BIT_TILES + MAX_4BIT_TILES + MAX_8BIT_TILES) * 2;
    for (size_t i = 0; i < total; i++) {
        if (IPPU.TileCached[TILE_2BIT][i] != 0) {
            mem.Deinit();
            return false;
        }
    }
    mem.Deinit();
    return g_live_allocs == 0;
}

// --- T18: dma.cpp S-DD1 ABank < 0xc0, SPC7110 malloc NULL, SA-1 GetBasePointer NULL ---
namespace dma_sut {
struct SDMA {
    uint8 ABank = 0;
    uint16 AAddress = 0;
    uint8 BAddress = 0;
    uint16 TransferBytes = 0;
    bool8 AAddressFixed = FALSE;
    bool8 AAddressDecrement = FALSE;
    bool8 TransferDirection = FALSE;
};
struct SSettings { bool8 SDD1 = FALSE; bool8 SDD1Pack = FALSE; bool8 SPC7110 = FALSE; };
struct SMemory {
    uint8 *SDD1Index = nullptr;
    uint32 SDD1Entries = 0;
    uint8 *SDD1Data = nullptr;
    uint8 SDD1LoggedData[64] = {};
    uint32 SDD1LoggedDataCount = 0;
    uint8 ROM[0x20000] = {};
    uint32 MAX_ROM_SIZE = 0x20000;
};
struct SDecomp { uint8 read() { return 0x42; } };
struct SS7Emu { SDecomp decomp; uint8 r4809 = 0x10; uint8 r480a = 0; };
struct SSA1 { bool8 in_char_dma = FALSE; };

static constexpr uint32 MEMMAP_MAX_SDD1_LOGGED_ENTRIES = 8;
static SSettings Settings;
static SMemory Memory;
static SS7Emu s7emu;
static SSA1 SA1;
static uint8 ROM_GLOBAL[0x5000] = {};
static uint8 *g_base_ptr = nullptr;
static bool g_malloc_should_fail = false;

static uint8 *GetBasePointer(uint32) { return g_base_ptr; }
static int S9xCompareSDD1IndexEntries(const void *, const void *) { return 0; }
static void *dma_malloc(size_t sz) { return g_malloc_should_fail ? nullptr : std::malloc(sz); }
#define malloc(sz) dma_malloc(sz)

static void run_dma_prefix(SDMA *d, int count, uint8 *&spc7110_dma, uint8 *&in_sdd1_dma, bool8 &in_sa1_dma, int &inc) {
    (void)in_sdd1_dma;
    (void)inc;
#include "dma_guards_sut.inc"
}

#undef malloc
} // namespace dma_sut

static bool test_dma_sdd1_guards_low_abank() {
    using namespace dma_sut;
    Settings = SSettings{};
    Settings.SDD1 = TRUE;
    Memory = SMemory{};
    ROM_GLOBAL[0x4801] = 1;
    // Sentinel bytes just below 0x4804 would have been read if ABank < 0xc0 was unguarded.
    ROM_GLOBAL[0x4800] = 0xFF;
    ROM_GLOBAL[0x4802] = 0xFF;
    ROM_GLOBAL[0x4803] = 0xFF;

    SDMA d;
    d.AAddressFixed = TRUE;
    d.ABank = 0x10; // < 0xc0
    d.AAddress = 0x1234;
    d.TransferBytes = 16;

    uint8 *spc7110_dma = nullptr;
    uint8 *in_sdd1_dma = nullptr;
    bool8 in_sa1_dma = FALSE;
    int inc = 0;
    run_dma_prefix(&d, 16, spc7110_dma, in_sdd1_dma, in_sa1_dma, inc);
    // Must not log bogus entry using negative bank index, and must clear 0x4801.
    return Memory.SDD1LoggedDataCount == 0 && ROM_GLOBAL[0x4801] == 0;
}

static bool test_dma_guards_null_malloc_and_null_base() {
    using namespace dma_sut;
    Settings = SSettings{};
    Settings.SPC7110 = TRUE;
    s7emu.r4809 = 0x10;
    s7emu.r480a = 0x00;
    g_malloc_should_fail = true;

    SDMA d;
    d.ABank = 0x50;
    d.AAddress = 0x4800;
    uint8 *spc7110_dma = nullptr;
    uint8 *in_sdd1_dma = nullptr;
    bool8 in_sa1_dma = FALSE;
    int inc = 0;
    run_dma_prefix(&d, 8, spc7110_dma, in_sdd1_dma, in_sa1_dma, inc);
    if (spc7110_dma != nullptr || s7emu.r4809 != 0x10 || d.AAddress != 0x4800) return false;

    // Now test SA-1 char-conv DMA when GetBasePointer returns NULL.
    Settings.SPC7110 = FALSE;
    SA1.in_char_dma = TRUE;
    ROM_GLOBAL[0x2231] = 0;
    d.BAddress = 0x18;
    d.ABank = 0x40;
    d.AAddress = 0x0000;
    g_base_ptr = nullptr;
    in_sa1_dma = FALSE;
    run_dma_prefix(&d, 8, spc7110_dma, in_sdd1_dma, in_sa1_dma, inc);
    return in_sa1_dma == FALSE;
}

int main() {
    RUN_TEST(test_mainloop_syncs_pcw_when_pcbase_valid);
    RUN_TEST(test_mainloop_guards_null_pcbase);
    RUN_TEST(test_snapshot_sa1_pcw_synced_before_freeze);
    RUN_TEST(test_snapshot_c4r_roundtrip_and_legacy_compat);
    RUN_TEST(test_unfreezeblock_rejects_non_positive_len);
    RUN_TEST(test_setpcbase_spc7110_updates_pc);
    RUN_TEST(test_setpcbase_c4_guards_null_base);
    RUN_TEST(test_c4op0d_handles_zero_vector);
    RUN_TEST(test_c4_wireframe_terminates_on_all_ff);
    RUN_TEST(test_s9xsetc4_clamps_c4ram_and_guards_null);
    RUN_TEST(test_c4_disintegrate_clamps_c4ram);
    RUN_TEST(test_spc7110_datarom_zero_or_small_size);
    RUN_TEST(test_spc7110_datarom_negative_size);
    RUN_TEST(test_spc7110_datarom_negative_and_huge_adjust);
    RUN_TEST(test_spc7110_postload_masks_offsets_and_guards_null);
    RUN_TEST(test_memmap_init_null_checks_and_tilecached_zero);
    RUN_TEST(test_dma_sdd1_guards_low_abank);
    RUN_TEST(test_dma_guards_null_malloc_and_null_base);
    std::printf("Total: %d passed, %d failed\n", g_tests_run - g_tests_failed, g_tests_failed);
    return g_tests_failed ? 1 : 0;
}
