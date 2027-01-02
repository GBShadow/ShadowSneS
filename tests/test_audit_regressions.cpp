/* Host regression tests verifying production fixes from the 2027-01-02 audit. */
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using uint8 = uint8_t;
using uint16 = uint16_t;
using uint32 = uint32_t;
using bool8 = uint8_t;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

namespace draw_sut {
static constexpr unsigned long FRAMESIZE = 0x44000;
static std::vector<u8> g_vram(4 * FRAMESIZE, 0xAA);
static uintptr_t pg_vramtop = reinterpret_cast<uintptr_t>(g_vram.data()) - 0x40000000ULL;
#include "draw_primitives_sut.inc"
}

namespace font_sut {
#include "font_trim_sut.inc"
}

namespace obc1_sut {
#include "obc1_sut.inc"
}

namespace exhirom_sut {
static constexpr int MEMMAP_NUM_BLOCKS = 0x1000;
static uint8 *Map[MEMMAP_NUM_BLOCKS];
struct CMemory {
    enum { MAP_PPU = 1, MAP_CPU, MAP_HIROM_SRAM, MAP_NONE };
    uint8 *ROM;
    uint8 *RAM;
    uint32 CalculatedSize;
    uint8 BlockIsRAM[MEMMAP_NUM_BLOCKS];
    uint8 BlockIsROM[MEMMAP_NUM_BLOCKS];
    void MapRAM() {}
    void WriteProtectROM() {}
    void ExtendedHiROMMap();
};
#include "exhirom_sut.inc"
}

static void test_pgFillAllvram_bounds_and_color_packing() {
    std::fill(draw_sut::g_vram.begin(), draw_sut::g_vram.end(), 0xAA);
    const u16 color = 0x1234;
    draw_sut::pgFillAllvram(color);

    const u16 *px = reinterpret_cast<const u16 *>(draw_sut::g_vram.data());
    const size_t total_px = (2 * draw_sut::FRAMESIZE) / sizeof(u16);
    for (size_t i = 0; i < total_px; i++) {
        assert(px[i] == color);
    }
    /* Guard region past both framebuffers (previously overwritten by 557 KB OOB). */
    for (size_t i = 2 * draw_sut::FRAMESIZE; i < draw_sut::g_vram.size(); i++) {
        assert(draw_sut::g_vram[i] == 0xAA);
    }
    std::puts("  [OK] pgFillAllvram bounds and 16-bit color replication");
}

static void test_mh_trimlength_utf8_latin1() {
    /* 81 * 2-byte UTF-8 'é' (0xC3 0xA9): 81 chars * 6 px = 486 px > 480 px.
       With signed char bug, each byte counted as 6 px and returned 80 bytes (split mid-char).
       With unsigned char fix, it returns 160 bytes (80 complete 2-byte UTF-8 chars). */
    char buf[200];
    int idx = 0;
    for (int i = 0; i < 81; i++) {
        buf[idx++] = static_cast<char>(0xC3);
        buf[idx++] = static_cast<char>(0xA9);
    }
    buf[idx] = '\0';
    int cut = font_sut::mh_trimlength(buf);
    assert(cut == 160);
    std::puts("  [OK] mh_trimlength handles UTF-8 0xC2/0xC3 without splitting");
}

static void test_obc1_offset_and_postload() {
    obc1_sut::S9xResetOBC1();
    obc1_sut::S9xSetOBC1(0x00, 0x7ff5); /* base = 0x1c00 */
    assert(obc1_sut::S9xGetOBC1(0x7ff5) == 0x00);
    obc1_sut::S9xSetOBC1(0x00, 0x7ff6); /* sprite index 0 */
    obc1_sut::S9xSetOBC1(0xAB, 0x7ff0); /* low OAM byte 0 */
    obc1_sut::S9xSetOBC1(0x03, 0x7ff4); /* high OAM bits (+0x200 offset!) */
    /* $7FF4 must NOT corrupt $7FF0! */
    assert(obc1_sut::S9xGetOBC1(0x7ff0) == 0xAB);
    assert((obc1_sut::S9xGetOBC1(0x7ff4) & 0x03) == 0x03);
    assert(obc1_sut::OBC1RAM[0x1c00] == 0xAB);
    assert((obc1_sut::OBC1RAM[0x1c00 + 0x200] & 0x03) == 0x03);

    /* Switch base to 0x1800 and verify PostLoadState restores it. */
    obc1_sut::S9xSetOBC1(0x01, 0x7ff5);
    assert(obc1_sut::S9xGetOBC1(0x7ff5) == 0x01);
    obc1_sut::S9xSetOBC1(0xCD, 0x7ff0);
    assert(obc1_sut::OBC1RAM[0x1800] == 0xCD);
    obc1_sut::S9xOBC1PostLoadState();
    assert(obc1_sut::S9xGetOBC1(0x7ff0) == 0xCD);
    std::puts("  [OK] obc1 $7ff4 +0x200 offset, $7ff5 readback and post-load");
}

static void test_exhirom_8mb_and_zero_guard() {
    exhirom_sut::CMemory mem{};
    std::vector<uint8> rom(0x800000, 0);
    std::vector<uint8> ram(0x20000, 0);
    mem.ROM = rom.data();
    mem.RAM = ram.data();

    /* Zero size must return cleanly without dividing by zero. */
    mem.CalculatedSize = 0;
    mem.ExtendedHiROMMap();

    /* 8 MB ExHiROM: C0-FF -> lower 4MB, 40-7D -> upper 4MB, 00-3F -> upper mirror, 80-BF -> lower mirror. */
    mem.CalculatedSize = 0x800000;
    std::memset(exhirom_sut::Map, 0, sizeof(exhirom_sut::Map));
    mem.ExtendedHiROMMap();
    assert(exhirom_sut::Map[0xc00] == rom.data() + 0x000000);
    assert(exhirom_sut::Map[0x400] == rom.data() + 0x400000);
    assert(exhirom_sut::Map[0x008] == rom.data() + 0x400000);
    assert(exhirom_sut::Map[0x808] == rom.data() + 0x000000);
    assert(exhirom_sut::Map[0x208] == rom.data() + 0x600000);
    assert(exhirom_sut::Map[0xa08] == rom.data() + 0x200000);
    assert(exhirom_sut::Map[0x7e0] == ram.data());
    assert(exhirom_sut::Map[0x7f0] == ram.data() + 0x10000);
    std::puts("  [OK] exhirom 8MB bank mapping and zero-size guard");
}

static void test_help_data_no_double_escaped_hex() {
    FILE *f = std::fopen("psp/help_data.c", "rb");
    assert(f != nullptr);
    std::vector<char> data(65536);
    size_t n = std::fread(data.data(), 1, data.size(), f);
    std::fclose(f);
    for (size_t i = 0; i + 2 < n; i++) {
        assert(!(data[i] == '\\' && data[i + 1] == '\\' && data[i + 2] == 'x'));
    }
    std::puts("  [OK] help_data.c has no double-escaped \\\\x sequences");
}

int main() {
    std::puts("Running ShadowSneS audit regression tests...");
    test_pgFillAllvram_bounds_and_color_packing();
    test_mh_trimlength_utf8_latin1();
    test_obc1_offset_and_postload();
    test_exhirom_8mb_and_zero_guard();
    test_help_data_no_double_escaped_hex();
    std::puts("ALL AUDIT REGRESSION TESTS PASSED");
    return 0;
}
