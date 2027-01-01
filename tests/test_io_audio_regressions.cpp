#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
#include "unzip.h"
}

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

// --- T19: spc700.h APU_EXECUTE2 volatile & bounded spin-wait ---
namespace spc700_me_sut {
static int32 Uncache_APU_Cycles = 0;
static int apu_glob_cycles = 100;
static int apu_glob_cycles_Main = 100;
static int cpu_glob_cycles = 50;
static int apu_event1_cpt1 = 0;
static int apu_event1_cpt2 = 2;
static int apu_event1[16] = {1, 2, 3, 4};
static constexpr int APU_EVENT_MASK = 15;
static inline void FLUSH_APU() {}

#define ME_SOUND
#define APU_EXECUTE2_MAX_SPIN 128
// Pull only the ME_SOUND APU_EXECUTE2 macro definition directly from spc700.h
#include "spc700_me_sut.inc"
#undef ME_SOUND

static void run_apu_execute2() {
    APU_EXECUTE2();
}
} // namespace spc700_me_sut

static bool test_apu_execute2_terminates_when_cycles_stalled() {
    using namespace spc700_me_sut;
    Uncache_APU_Cycles = 0;
    apu_glob_cycles = 100;
    apu_glob_cycles_Main = 100;
    cpu_glob_cycles = 50;
    apu_event1_cpt1 = 0;
    apu_event1_cpt2 = 2;
    apu_event1[0] = 77;
    apu_event1[1] = 88;
    // Previously spun forever when Uncache_APU_Cycles stayed <= apu_glob_cycles.
    run_apu_execute2();
    return cpu_glob_cycles == 0 && apu_glob_cycles == 50 &&
           Uncache_APU_Cycles == -50 && apu_event1[0] == 0 && apu_event1[1] == 0;
}

// --- T20: soundux.cpp bounds, BRR wrap, negative echo_ptr, sample_count clamp ---
namespace soundux_sut {
typedef int16_t int16;
typedef int32_t int32;

static constexpr int SOUND_DECODE_LENGTH = 16;
static constexpr int SOUND_BUFFER_SIZE = 64;
static constexpr int NUM_CHANNELS = 8;
static constexpr int FIXED_POINT_SHIFT = 16;
static constexpr int FIXED_POINT = 1 << FIXED_POINT_SHIFT;
static constexpr int FIXED_POINT_REMAINDER = FIXED_POINT - 1;
static constexpr int LAST_SAMPLE = 0xffffff;
static constexpr int SOUND_SILENT = 0, SOUND_ATTACK = 1, SOUND_DECAY = 2, SOUND_SUSTAIN = 3, SOUND_RELEASE = 4, SOUND_GAIN = 5, SOUND_INCREASE_LINEAR = 6, SOUND_INCREASE_BENT_LINE = 7, SOUND_DECREASE_LINEAR = 8, SOUND_DECREASE_EXPONENTIAL = 9;
static constexpr int SOUND_SAMPLE = 0, SOUND_NOISE = 1;
static constexpr int MODE_NONE = 0, MODE_RELEASE = 1, MODE_GAIN = 2;
static constexpr int MAX_ENVELOPE_HEIGHT = 127;
static constexpr int ENVX_SHIFT = 24;
static constexpr int VOL16_SHIFT = 15;
static constexpr int APU_DIR = 0x5d, APU_NON = 0x3d, APU_EON = 0x4d;

#define CLIP16(v) do { if ((v) < -32768) (v) = -32768; else if ((v) > 32767) (v) = 32767; } while (0)
#define JUST_PLAYED_LAST_SAMPLE(c) ((c)->sample_pointer >= LAST_SAMPLE)
#define PITCH_MOD(F, M) ((F) * ((((unsigned long)(M)) + 0x800000) >> 16) >> 7)

struct Channel {
    int state = SOUND_SILENT, mode = MODE_NONE, type = SOUND_SAMPLE;
    int left_vol_level = 127, right_vol_level = 127;
    int volume_left = 127, volume_right = 127;
    unsigned long frequency = FIXED_POINT * 32;
    uint32 count = 0, env_error = 0, erate = 0;
    int32 envx = 0, envxx = 0, envx_target = 0;
    int32 sustain_level = 0, sustain_rate = 0, decay_rate = 0;
    int16 decoded[SOUND_DECODE_LENGTH] = {};
    int16 *block = decoded;
    int16 sample = 0, next_sample = 0, interpolate = 0;
    int32 previous[2] = {0, 0};
    uint32 block_pointer = 0;
    uint32 sample_pointer = 0;
    int sample_number = 0;
    bool8 last_block = FALSE, loop = FALSE, needs_decode = FALSE;
    int *echo_buf_ptr = nullptr;
};
struct SSoundData {
    int echo_buffer_size = 0;
    int echo_ptr = 0;
    int echo_feedback = 0;
    int echo_enable = 0;
    int no_filter = 1;
    int pitch_mod = 0;
    int master_volume[2] = {127, 127};
    int echo_volume[2] = {64, 64};
    Channel channels[NUM_CHANNELS];
};
struct SStSoundStatus {
    int playback_rate = 32000;
    int mute_sound = 0;
    uint32 sound_switch = 0xff;
    int32 noise_gen = 1;
};
struct SAPU { uint8 DSP[0x80] = {}; };
struct SAPUPack { SAPU APU; };
struct SIAPU { uint8 RAM[0x10000] = {}; };
struct SSettings { int AltSampleDecode = 0; int InterpolatedSound = 0; };

static SSoundData SoundData;
static SStSoundStatus stSoundStatus;
static SAPUPack APUPack;
static SIAPU IAPU;
static SSettings Settings;
static int MixBuffer[SOUND_BUFFER_SIZE];
static int EchoBuffer[SOUND_BUFFER_SIZE];
static int wave[SOUND_BUFFER_SIZE];
static int Echo[24000];
static int FilterTaps[8] = {};
static int Loop[16] = {};
static int Z = 0;

static void S9xSetEchoEnable(uint8) {}
static void S9xMessage(int, int, const char *) {}
static void S9xAPUSetEndOfSample(int, Channel *ch) { ch->state = SOUND_SILENT; }
static void S9xAPUSetEndX(int) {}
static void S9xSetEnvRate(Channel *, unsigned long, int, int) {}
static void AltDecodeBlock(Channel *) {}
static void AltDecodeBlock2(Channel *) {}

#include "soundux_sut.inc"

#undef CLIP16
#undef JUST_PLAYED_LAST_SAMPLE
#undef PITCH_MOD
} // namespace soundux_sut

static bool test_soundux_sample_pointer_clamped_at_decode_length() {
    using namespace soundux_sut;
    SoundData = SSoundData{};
    stSoundStatus = SStSoundStatus{};
    Settings = SSettings{};
    Channel *ch = &SoundData.channels[0];
    ch->state = SOUND_SUSTAIN;
    ch->needs_decode = TRUE;
    ch->block_pointer = 0x1000;
    ch->echo_buf_ptr = EchoBuffer;
    // freq0 = 16 << 16 gives freq0 * 2017 >> 11 ~= 15.75; use 17 << 16 so sample_pointer >= 16.
    ch->frequency = static_cast<unsigned long>(17u << FIXED_POINT_SHIFT);
    std::memset(IAPU.RAM + 0x1000, 0, 9);
    // Sentinel right after decoded[16] would be read if sample_pointer == 16 was allowed.
    ch->decoded[15] = 1234;
    MixStereo(0);
    // After fix, sample_pointer is clamped to SOUND_DECODE_LENGTH - 1 (15).
    return ch->sample_pointer == static_cast<uint32>(SOUND_DECODE_LENGTH - 1);
}

static bool test_soundux_brr_dir_wraps_within_ram() {
    using namespace soundux_sut;
    std::memset(IAPU.RAM, 0, sizeof(IAPU.RAM));
    APUPack.APU.DSP[APU_DIR] = 0xFF;
    // sample_number = 63 => (0xFF00 + 252) = 0xFFFC; sample_number = 63 + offset 3 => 0xFFFF!
    IAPU.RAM[0xFFFF] = 0x34;
    IAPU.RAM[0x0000] = 0x12;
    uint16 wrapped = S9xReadSampleDirWord(63, 3);
    // Also check DecodeBlock zeroes ch->decoded on OOB block_pointer.
    Channel ch;
    std::memset(ch.decoded, 0x55, sizeof(ch.decoded));
    ch.block_pointer = 0xFFF8;
    DecodeBlock(&ch);
    bool zeroed = true;
    for (int i = 0; i < 16; i++) if (ch.decoded[i] != 0) zeroed = false;
    return wrapped == 0x1234 && zeroed && ch.last_block == TRUE && ch.loop == FALSE;
}

static bool test_soundux_echo_ptr_negative_normalized() {
    using namespace soundux_sut;
    SoundData = SSoundData{};
    stSoundStatus = SStSoundStatus{};
    SoundData.echo_ptr = -5;
    S9xSetEchoDelay(1); // echo_buffer_size = 1024
    if (SoundData.echo_ptr < 0 || SoundData.echo_ptr >= SoundData.echo_buffer_size) return false;
    int expected = (-5 % 1024) + 1024;
    if (SoundData.echo_ptr != expected) return false;

    // Also test S9xMixSamples directly with negative echo_ptr (e.g. corrupt snapshot).
    SoundData.echo_enable = 1;
    SoundData.echo_ptr = -3;
    uint8 out[SOUND_BUFFER_SIZE * 2] = {};
    S9xMixSamples(out, 4);
    return SoundData.echo_ptr >= 0 && SoundData.echo_ptr < SoundData.echo_buffer_size;
}

static bool test_soundux_mixsamples_clamps_and_evens_count() {
    using namespace soundux_sut;
    SoundData = SSoundData{};
    stSoundStatus = SStSoundStatus{};
    stSoundStatus.mute_sound = 1;
    uint8 out[(SOUND_BUFFER_SIZE + 16) * 2];
    std::memset(out, 0xAA, sizeof(out));
    // Request more than SOUND_BUFFER_SIZE and odd count.
    S9xMixSamples(out, SOUND_BUFFER_SIZE + 15);
    // Only the first SOUND_BUFFER_SIZE samples (SOUND_BUFFER_SIZE * 2 bytes) may be written.
    for (int i = 0; i < SOUND_BUFFER_SIZE * 2; i++) {
        if (out[i] != 0) return false;
    }
    for (int i = SOUND_BUFFER_SIZE * 2; i < static_cast<int>(sizeof(out)); i++) {
        if (out[i] != 0xAA) return false;
    }
    // Odd small count (e.g., 5 -> clamped down to 4 samples = 8 bytes).
    std::memset(out, 0xBB, sizeof(out));
    S9xMixSamples(out, 5);
    return out[7] == 0 && out[8] == 0xBB;
}

// --- T21: psp/openspc++/dsp.cpp SPC_RAM wraparound ---
namespace openspc_dsp_sut {
#include "openspc_dsp_sut.inc"
} // namespace openspc_dsp_sut

static bool test_openspc_dsp_echo_wraps_at_fffe() {
    using namespace openspc_dsp_sut;
    unsigned char ram[65536 + 16];
    std::memset(ram, 0xAA, sizeof(ram));
    // Write left/right echo pair at echo_base = 0xFFFE: +0,+1 in [0xFFFE..0xFFFF], +2,+3 wrap to [0x0000..0x0001].
    dsp_write_u16_wrap(ram, 0xFFFE, 0x1234);
    dsp_write_u16_wrap(ram, 0xFFFE + 2, 0x5678);
    if (dsp_read_u16_wrap(ram, 0xFFFE) != 0x1234) return false;
    if (dsp_read_u16_wrap(ram, 0xFFFE + 2) != 0x5678) return false;
    if (ram[0] != 0x78 || ram[1] != 0x56) return false;
    for (int i = 65536; i < 65536 + 16; i++) {
        if (ram[i] != 0xAA) return false;
    }
    return true;
}

static bool test_openspc_dsp_mem_ptr_wraps_at_ffff() {
    using namespace openspc_dsp_sut;
    unsigned char ram[65536 + 16];
    std::memset(ram, 0xAA, sizeof(ram));
    ram[0xFFFF] = 0xEF;
    ram[0x0000] = 0xBE;
    // src_dir entry or unaligned echo read starting at 0xFFFF must wrap to 0x0000, never reading ram[65536].
    unsigned short val = dsp_read_u16_wrap(ram, 0xFFFF);
    return val == 0xBEEF;
}

// --- T22: psp/openspc++/spc.cpp missing break on case 0xF6 ---
namespace openspc_spc_sut {
static uint8 PORTW[4] = {0, 0, 0, 0};
static void write_port(uint16 address, uint8 data) {
    switch (address) {
#include "openspc_spc_ports_sut.inc"
    default:
        break;
    }
}
} // namespace openspc_spc_sut

static bool test_openspc_spc_f6_does_not_fall_through_to_f7() {
    using namespace openspc_spc_sut;
    PORTW[0] = PORTW[1] = PORTW[2] = PORTW[3] = 0xAA;
    write_port(0xF6, 0x55);
    if (PORTW[2] != 0x55 || PORTW[3] != 0xAA) return false;
    write_port(0xF7, 0x77);
    return PORTW[2] == 0x55 && PORTW[3] == 0x77;
}

// --- T23: psp/openspc++/os9xZ_openspc.cpp binary ID666 & fadetime parsing ---
namespace openspc_id666_sut {
enum { SPC_EMULATOR_UNKNOWN = 0, SPC_EMULATOR_ZSNES = 1, SPC_EMULATOR_SNES9X = 2 };
struct SPC_ID666 {
    char songname[33];
    char gametitle[33];
    char dumper[17];
    char comments[33];
    int emulator;
    char author[33];
    int playtime;
    int fadetime;
};
#include "openspc_id666_sut.inc"
} // namespace openspc_id666_sut

static bool test_openspc_binary_id666_returns_null() {
    using namespace openspc_id666_sut;
    char buf[0x100] = {};
    buf[0x23] = 27; // binary ID666 marker (no text ID666 tag)
    if (OSPC_GetID666(buf) != nullptr) return false;
    return OSPC_GetID666(nullptr) == nullptr;
}

static bool test_openspc_id666_parses_playtime_and_fadetime() {
    using namespace openspc_id666_sut;
    char buf[0x100] = {};
    buf[0x23] = 26; // text ID666 tag
    buf[0xA9] = '1'; buf[0xAA] = '2'; buf[0xAB] = '3';
    buf[0xAC] = '4'; buf[0xAD] = '5'; buf[0xAE] = '6'; buf[0xAF] = '7';
    SPC_ID666 *id = OSPC_GetID666(buf);
    if (!id) return false;
    bool ok = (id->playtime == 123 && id->fadetime == 4567);
    std::free(id);
    return ok;
}

// --- T24: unzip.c real archive regression tests ---
namespace unzip_sut {
static void push_u16(std::vector<uint8> &out, uint16 v) {
    out.push_back(static_cast<uint8>(v & 0xff));
    out.push_back(static_cast<uint8>((v >> 8) & 0xff));
}
static void push_u32(std::vector<uint8> &out, uint32 v) {
    out.push_back(static_cast<uint8>(v & 0xff));
    out.push_back(static_cast<uint8>((v >> 8) & 0xff));
    out.push_back(static_cast<uint8>((v >> 16) & 0xff));
    out.push_back(static_cast<uint8>((v >> 24) & 0xff));
}
static std::string write_temp_zip(const char *tag, uint16 method,
                                  const std::string &filename,
                                  const std::vector<uint8> &extra,
                                  const std::vector<uint8> &data,
                                  uint32 uncompressed_size,
                                  const std::string &comment) {
    std::vector<uint8> z;
    // Local file header (30 bytes + filename + extra + data)
    push_u32(z, 0x04034b50);
    push_u16(z, 20);
    push_u16(z, 0);
    push_u16(z, method);
    push_u16(z, 0); push_u16(z, 0);
    push_u32(z, 0);
    push_u32(z, static_cast<uint32>(data.size()));
    push_u32(z, uncompressed_size);
    push_u16(z, static_cast<uint16>(filename.size()));
    push_u16(z, static_cast<uint16>(extra.size()));
    z.insert(z.end(), filename.begin(), filename.end());
    z.insert(z.end(), extra.begin(), extra.end());
    z.insert(z.end(), data.begin(), data.end());

    uint32 cd_offset = static_cast<uint32>(z.size());
    // Central directory header (46 bytes + filename)
    push_u32(z, 0x02014b50);
    push_u16(z, 20); push_u16(z, 20);
    push_u16(z, 0);
    push_u16(z, method);
    push_u16(z, 0); push_u16(z, 0);
    push_u32(z, 0);
    push_u32(z, static_cast<uint32>(data.size()));
    push_u32(z, uncompressed_size);
    push_u16(z, static_cast<uint16>(filename.size()));
    push_u16(z, 0);
    push_u16(z, 0);
    push_u16(z, 0);
    push_u16(z, 0);
    push_u32(z, 0);
    push_u32(z, 0);
    z.insert(z.end(), filename.begin(), filename.end());

    uint32 cd_size = static_cast<uint32>(z.size()) - cd_offset;
    // End of central directory record (22 bytes + comment)
    push_u32(z, 0x06054b50);
    push_u16(z, 0); push_u16(z, 0);
    push_u16(z, 1); push_u16(z, 1);
    push_u32(z, cd_size);
    push_u32(z, cd_offset);
    push_u16(z, static_cast<uint16>(comment.size()));
    z.insert(z.end(), comment.begin(), comment.end());

    const char *tmp = std::getenv("TEMP");
    std::string path = std::string(tmp ? tmp : ".") + "/shadowsnes_" + tag + ".zip";
    FILE *f = std::fopen(path.c_str(), "wb");
    if (!f) return "";
    std::fwrite(z.data(), 1, z.size(), f);
    std::fclose(f);
    return path;
}
} // namespace unzip_sut

static bool test_unzip_local_extrafield_clamps_to_len() {
    std::vector<uint8> extra(40, 0x33);
    std::string path = unzip_sut::write_temp_zip("extra", 0, "a.bin", extra, {'x'}, 1, "");
    if (path.empty()) return false;
    unzFile uf = unzOpen(path.c_str());
    bool ok = false;
    if (uf && unzOpenCurrentFile(uf) == UNZ_OK) {
        uint8 buf[64];
        std::memset(buf, 0xAA, sizeof(buf));
        int got = unzGetLocalExtrafield(uf, buf, 8);
        ok = (got == 8 && buf[0] == 0x33 && buf[7] == 0x33);
        for (int i = 8; i < 64; i++) {
            if (buf[i] != 0xAA) ok = false;
        }
        unzCloseCurrentFile(uf);
    }
    if (uf) unzClose(uf);
    std::remove(path.c_str());
    return ok;
}

static bool test_unzip_truncated_entry_returns_error() {
    // 1. Stored entry with 0 compressed bytes but claims 100 uncompressed bytes.
    std::string p1 = unzip_sut::write_temp_zip("trunc_store", 0, "s.bin", {}, {}, 100, "");
    // 2. Deflated entry with truncated stream.
    std::string p2 = unzip_sut::write_temp_zip("trunc_deflate", Z_DEFLATED, "d.bin", {}, {0x00}, 100, "");
    if (p1.empty() || p2.empty()) return false;

    uint8 out[128] = {};
    int r1 = 0, r2 = 0;
    if (unzFile uf = unzOpen(p1.c_str())) {
        if (unzOpenCurrentFile(uf) == UNZ_OK) {
            r1 = unzReadCurrentFile(uf, out, sizeof(out), nullptr);
            unzCloseCurrentFile(uf);
        }
        unzClose(uf);
    }
    if (unzFile uf = unzOpen(p2.c_str())) {
        if (unzOpenCurrentFile(uf) == UNZ_OK) {
            r2 = unzReadCurrentFile(uf, out, sizeof(out), nullptr);
            unzCloseCurrentFile(uf);
        }
        unzClose(uf);
    }
    std::remove(p1.c_str());
    std::remove(p2.c_str());
    return r1 < 0 && r2 < 0;
}

static bool test_unzip_long_filename_nul_terminated() {
    std::string long_name(40, 'Z');
    std::string path = unzip_sut::write_temp_zip("longname", 0, long_name, {}, {'x'}, 1, "");
    if (path.empty()) return false;
    unzFile uf = unzOpen(path.c_str());
    bool ok = false;
    if (uf) {
        char buf[32];
        std::memset(buf, 0xAA, sizeof(buf));
        unz_file_info info;
        if (unzGetCurrentFileInfo(uf, &info, buf, 12, nullptr, 0, nullptr, 0) == UNZ_OK) {
            ok = (buf[10] == 'Z' && buf[11] == '\0');
            for (int i = 12; i < 32; i++) {
                if (static_cast<uint8>(buf[i]) != 0xAA) ok = false;
            }
        }
        unzClose(uf);
    }
    std::remove(path.c_str());
    return ok;
}

static bool test_unzip_global_comment_null_and_terminated() {
    std::string path = unzip_sut::write_temp_zip("comment", 0, "c.bin", {}, {'x'}, 1, "HELLO");
    if (path.empty()) return false;
    unzFile uf = unzOpen(path.c_str());
    bool ok = false;
    if (uf) {
        int r_null = unzGetGlobalComment(uf, nullptr, 16);
        char buf[16];
        std::memset(buf, 0xAA, sizeof(buf));
        int r_exact = unzGetGlobalComment(uf, buf, 5); // exact length => 4 chars + NUL
        ok = (r_null == UNZ_PARAMERROR && r_exact == 4 &&
              std::strcmp(buf, "HELL") == 0 && static_cast<uint8>(buf[5]) == 0xAA);
        unzClose(uf);
    }
    std::remove(path.c_str());
    return ok;
}

// --- T25: cheats2.cpp MAX_CHEATS bound & S9xAddCheat saved flag reset ---
namespace cheats2_sut {
static constexpr uint32 MAX_CHEATS = 150;
struct SCheat {
    uint32 address;
    uint8 byte;
    uint8 saved_byte;
    bool8 enabled;
    bool8 saved;
    char name[22];
};
struct SCheatData {
    SCheat c[MAX_CHEATS];
    uint32 num_cheats;
};
static SCheatData Cheat;
static uint8 S9xGetByteFree(uint32) { return 0x42; }
#include "cheats2_sut.inc"
} // namespace cheats2_sut

static bool test_cheats2_load_caps_at_max_cheats() {
    using namespace cheats2_sut;
    const char *tmp = std::getenv("TEMP");
    std::string path = std::string(tmp ? tmp : ".") + "/shadowsnes_200cheats.cht";
    FILE *f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    uint8 entry[28] = {};
    for (int i = 0; i < 200; i++) {
        entry[0] = 0;
        entry[1] = static_cast<uint8>(i & 0xff);
        entry[2] = static_cast<uint8>(i & 0xff);
        entry[3] = static_cast<uint8>((i >> 8) & 0xff);
        entry[4] = 0x7e;
        std::memset(entry + 8, 'A', 20);
        std::fwrite(entry, 1, 28, f);
    }
    std::fclose(f);

    std::memset(&Cheat, 0xCC, sizeof(Cheat));
    uint32 sentinel = Cheat.num_cheats;
    (void)sentinel;
    bool8 ok = S9xLoadCheatFile(path.c_str());
    std::remove(path.c_str());
    if (!ok || Cheat.num_cheats != MAX_CHEATS) return false;
    return Cheat.c[0].address == 0x7e0000 &&
           Cheat.c[MAX_CHEATS - 1].address == 0x7e0000 + (MAX_CHEATS - 1) &&
           Cheat.c[MAX_CHEATS - 1].name[20] == '\0';
}

static bool test_cheats2_addcheat_resets_saved_flag() {
    using namespace cheats2_sut;
    std::memset(&Cheat, 0, sizeof(Cheat));
    // Simulate a slot left over from a deleted cheat with saved == TRUE.
    Cheat.c[0].saved = TRUE;
    Cheat.c[0].saved_byte = 0x99;
    if (S9xAddCheat(TRUE, FALSE, 0x7e0100, 0x55) != 0) return false;
    if (Cheat.c[0].saved != FALSE) return false;
    // Now verify save_current_value == TRUE sets saved and captures byte.
    if (S9xAddCheat(TRUE, TRUE, 0x7e0101, 0x66) != 0) return false;
    return Cheat.c[1].saved == TRUE && Cheat.c[1].saved_byte == 0x42;
}

// --- T26: cheats.cpp trailing IRAM_BITS cleared & unsigned shifts ---
namespace cheats_sut {
typedef int8_t int8;
typedef int16_t int16;
enum S9xCheatComparisonType {
    S9X_LESS_THAN,
    S9X_GREATER_THAN,
    S9X_LESS_THAN_OR_EQUAL,
    S9X_GREATER_THAN_OR_EQUAL,
    S9X_EQUAL,
    S9X_NOT_EQUAL
};
enum S9xCheatDataSize {
    S9X_8_BITS,
    S9X_16_BITS,
    S9X_24_BITS,
    S9X_32_BITS
};
struct SCheatData {
    uint8 CWRAM[0x20000];
    uint8 CSRAM[0x10000];
    uint8 CIRAM[0x2000];
    uint8 *RAM;
    uint8 *ROM_GLOBAL;
    uint8 *SRAM;
    uint32 ALL_BITS[0x32000 >> 5];
};
#include "cheats_sut.inc"
} // namespace cheats_sut

static bool test_cheats_iram_trailing_bits_cleared() {
    using namespace cheats_sut;
    static uint8 ram[0x20000] = {};
    static uint8 sram[0x10000] = {};
    static uint8 rom_global[0x8000] = {};
    static SCheatData d = {};
    d.RAM = ram;
    d.SRAM = sram;
    d.ROM_GLOBAL = rom_global;

    // Put high-bit bytes at 0x3000+0x1FFC..0x1FFF to also exercise 32-bit unsigned shift.
    rom_global[0x4FFC] = 0x01;
    rom_global[0x4FFD] = 0x02;
    rom_global[0x4FFE] = 0x03;
    rom_global[0x4FFF] = 0x80;

    S9xStartCheatSearch(&d);
    S9xSearchForValue(&d, S9X_EQUAL, S9X_32_BITS, 0x80030201u, FALSE, FALSE);
    if (!TEST_BIT(d.IRAM_BITS, 0x1FFC)) return false;
    if (TEST_BIT(d.IRAM_BITS, 0x1FFD) || TEST_BIT(d.IRAM_BITS, 0x1FFE) || TEST_BIT(d.IRAM_BITS, 0x1FFF)) {
        return false;
    }

    S9xStartCheatSearch(&d);
    S9xSearchForChange(&d, S9X_EQUAL, S9X_32_BITS, TRUE, FALSE);
    if (TEST_BIT(d.IRAM_BITS, 0x1FFD) || TEST_BIT(d.IRAM_BITS, 0x1FFE) || TEST_BIT(d.IRAM_BITS, 0x1FFF)) {
        return false;
    }

    S9xStartCheatSearch(&d);
    S9xSearchForAddress(&d, S9X_GREATER_THAN_OR_EQUAL, S9X_32_BITS, 0, FALSE);
    if (TEST_BIT(d.IRAM_BITS, 0x1FFD) || TEST_BIT(d.IRAM_BITS, 0x1FFE) || TEST_BIT(d.IRAM_BITS, 0x1FFF)) {
        return false;
    }
    return true;
}

int main() {
    RUN_TEST(test_apu_init_reset_deinit_lifecycle);
    RUN_TEST(test_apu_execute2_terminates_when_cycles_stalled);
    RUN_TEST(test_soundux_sample_pointer_clamped_at_decode_length);
    RUN_TEST(test_soundux_brr_dir_wraps_within_ram);
    RUN_TEST(test_soundux_echo_ptr_negative_normalized);
    RUN_TEST(test_soundux_mixsamples_clamps_and_evens_count);
    RUN_TEST(test_openspc_dsp_echo_wraps_at_fffe);
    RUN_TEST(test_openspc_dsp_mem_ptr_wraps_at_ffff);
    RUN_TEST(test_openspc_spc_f6_does_not_fall_through_to_f7);
    RUN_TEST(test_openspc_binary_id666_returns_null);
    RUN_TEST(test_openspc_id666_parses_playtime_and_fadetime);
    RUN_TEST(test_unzip_local_extrafield_clamps_to_len);
    RUN_TEST(test_unzip_truncated_entry_returns_error);
    RUN_TEST(test_unzip_long_filename_nul_terminated);
    RUN_TEST(test_unzip_global_comment_null_and_terminated);
    RUN_TEST(test_cheats2_load_caps_at_max_cheats);
    RUN_TEST(test_cheats2_addcheat_resets_saved_flag);
    RUN_TEST(test_cheats_iram_trailing_bits_cleared);
    std::printf("Total: %d passed, %d failed\n", g_tests_run - g_tests_failed, g_tests_failed);
    return g_tests_failed ? 1 : 0;
}
