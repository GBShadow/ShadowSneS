#!/usr/bin/env python3
"""Compile and run host regression test suites using MinGW64/host g++."""
from __future__ import annotations

import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TESTS_DIR = ROOT / "tests"

SUITES = [
    "test_core_regressions.cpp",
    "test_io_audio_regressions.cpp",
    "test_psp_ui_regressions.cpp",
    "test_audit_regressions.cpp",
]

C_SUITES = [
    {
        "name": "test_core_modules.c",
        "sources": [
            ROOT / "psp" / "core" / "crc32.c",
            ROOT / "psp" / "core" / "input_autofire.c",
        ],
    },
    {
        "name": "test_library_modules.c",
        "sources": [
            ROOT / "psp" / "metadata.c",
            ROOT / "psp" / "library_meta.c",
        ],
    },
]


def extract_c_function(source: str, signature_pattern: str) -> str:
    """Extract a function definition from source by brace matching."""
    match = re.search(signature_pattern, source)
    if not match:
        raise ValueError(f"Could not find function matching {signature_pattern!r}")
    start = match.start()
    brace_start = source.index("{", match.end() - 1)
    depth = 0
    for idx in range(brace_start, len(source)):
        ch = source[idx]
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return source[start : idx + 1]
    raise ValueError(f"Unbalanced braces for function matching {signature_pattern!r}")


def generate_extracted_headers(out_dir: Path) -> None:
    """Extract production functions from PSP-coupled .c/.cpp files for real host tests."""
    psp_utils = (ROOT / "psp" / "psp_utils.c").read_text(encoding="utf-8", errors="replace")
    # Keep a stub include for legacy psp_utils_sut namespace if needed.
    (out_dir / "psp_utils_sut.inc").write_text("/* no extracted psp_utils functions */\n", encoding="utf-8")

    apu_src = (ROOT / "apu.cpp").read_text(encoding="utf-8", errors="replace")
    deinit_apu = extract_c_function(apu_src, r"void\s+S9xDeinitAPU\s*\(\s*\)\s*\{")
    reset_apu = extract_c_function(apu_src, r"void\s+S9xResetAPU\s*\(\s*\)\s*\{")
    init_apu = extract_c_function(apu_src, r"bool8\s+S9xInitAPU\s*\(\s*\)\s*\{")
    (out_dir / "apu_sut.inc").write_text(
        "static uint8 KeyOn = 0;\nstatic uint8 KeyOnPrev = 0;\n"
        + deinit_apu
        + "\n\n"
        + reset_apu
        + "\n\n"
        + init_apu
        + "\n",
        encoding="utf-8",
    )

    cpuexec_src = (ROOT / "cpuexec_opti.cpp").read_text(encoding="utf-8", errors="replace")
    mainloop_src = extract_c_function(cpuexec_src, r"void\s+S9xMainLoop\s*\(\s*void\s*\)\s*\{")
    (out_dir / "cpuexec_opti_sut.inc").write_text(mainloop_src + "\n", encoding="utf-8")

    snap_src = (ROOT / "snapshot.cpp").read_text(encoding="utf-8", errors="replace")
    freeze_internal = extract_c_function(snap_src, r"static\s+void\s+Freeze_Internal\s*\(\s*STREAM\s+stream\s*\)\s*\{")
    unfreeze = extract_c_function(snap_src, r"static\s+int\s+Unfreeze\s*\(\s*STREAM\s+stream\s*\)\s*\{")
    freeze_block = extract_c_function(snap_src, r"void\s+FreezeBlock\s*\(\s*STREAM\s+stream\s*,\s*const\s+char\s*\*name\s*,\s*uint8\s*\*block\s*,\s*int\s+size\s*\)\s*\{")
    unfreeze_block = extract_c_function(snap_src, r"int\s+UnfreezeBlock\s*\(\s*STREAM\s+stream\s*,\s*const\s+char\s*\*name\s*,\s*uint8\s*\*block\s*,\s*int\s+size\s*\)\s*\{")
    (out_dir / "snapshot_sut.inc").write_text(
        freeze_block + "\n\n" + unfreeze_block + "\n\n" + freeze_internal + "\n\n" + unfreeze + "\n", encoding="utf-8"
    )

    getset_src = (ROOT / "getset.h").read_text(encoding="utf-8", errors="replace")
    set_pc_base = extract_c_function(getset_src, r"INLINE\s+void\s+S9xSetPCBase\s*\(\s*uint32\s+Address\s*\)\s*\{")
    set_pc_base = set_pc_base.replace("switch ((int) GetAddress)", "switch ((intptr_t) GetAddress)")
    (out_dir / "getset_sut.inc").write_text(set_pc_base + "\n", encoding="utf-8")

    c4_src = (ROOT / "c4.cpp").read_text(encoding="utf-8", errors="replace")
    c4_op0d = extract_c_function(c4_src, r"void\s+C4Op0D\s*\(\s*void\s*\)\s*\{")
    (out_dir / "c4_sut.inc").write_text(c4_op0d + "\n", encoding="utf-8")

    c4emu_src = (ROOT / "c4emu.cpp").read_text(encoding="utf-8", errors="replace")
    c4_wire = extract_c_function(c4emu_src, r"static\s+void\s+C4DrawWireFrame\s*\(\s*void\s*\)\s*\{")
    c4_disint = extract_c_function(c4emu_src, r"static\s+void\s+C4SprDisintegrate\s*\(\s*\)\s*\{")
    c4_set = extract_c_function(c4emu_src, r"void\s+S9xSetC4\s*\([^)]*\)\s*\{")
    (out_dir / "c4emu_sut.inc").write_text(
        c4_wire + "\n\n" + c4_disint + "\n\n" + c4_set + "\n", encoding="utf-8"
    )

    spc7110emu_src = (ROOT / "spc7110emu.cpp").read_text(encoding="utf-8", errors="replace")
    datarom_fn = extract_c_function(
        spc7110emu_src, r"unsigned\s+SPC7110::datarom_addr\s*\([^)]*\)\s*\{"
    )
    (out_dir / "spc7110emu_sut.inc").write_text(datarom_fn + "\n", encoding="utf-8")

    spc7110_src = (ROOT / "spc7110.cpp").read_text(encoding="utf-8", errors="replace")
    postload_fn = extract_c_function(
        spc7110_src, r"void\s+S9xSPC7110PostLoadState\s*\(\s*\)\s*\{"
    )
    (out_dir / "spc7110_sut.inc").write_text(postload_fn + "\n", encoding="utf-8")

    memmap_src = (ROOT / "memmap.cpp").read_text(encoding="latin-1")
    mem_init_fn = extract_c_function(memmap_src, r"bool8\s+CMemory::Init\s*\(\s*\)\s*\{")
    mem_init_fn = mem_init_fn.replace("::SRAM", "SRAM")
    mem_deinit_fn = extract_c_function(memmap_src, r"void\s+CMemory::Deinit\s*\(\s*\)\s*\{")
    (out_dir / "memmap_sut.inc").write_text(
        mem_init_fn + "\n\n" + mem_deinit_fn + "\n", encoding="utf-8"
    )

    dma_src = (ROOT / "dma.cpp").read_text(encoding="utf-8", errors="replace")
    dma_start = dma_src.index("if (Settings.SDD1)")
    dma_end = dma_src.index("#ifdef DEBUGGER", dma_start)
    (out_dir / "dma_guards_sut.inc").write_text(dma_src[dma_start:dma_end] + "\n", encoding="utf-8")

    spc700_src = (ROOT / "spc700.h").read_text(encoding="utf-8", errors="replace")
    me_start = spc700_src.index("#ifdef ME_SOUND")
    me_end = spc700_src.index("#if 0", me_start)
    (out_dir / "spc700_me_sut.inc").write_text(spc700_src[me_start:me_end] + "\n#endif\n", encoding="utf-8")

    soundux_src = (ROOT / "soundux.cpp").read_text(encoding="utf-8", errors="replace")
    s_asl = extract_c_function(soundux_src, r"static\s+inline\s+int32\s+S9xASL\s*\([^)]*\)\s*\{")
    s_dir = extract_c_function(soundux_src, r"static\s+inline\s+uint16\s+S9xReadSampleDirWord\s*\([^)]*\)\s*\{")
    s_echo = extract_c_function(soundux_src, r"void\s+S9xSetEchoDelay\s*\([^)]*\)\s*\{")
    s_decode = extract_c_function(soundux_src, r"void\s+DecodeBlock\s*\([^)]*\)\s*\{")
    s_mixst = extract_c_function(soundux_src, r"void\s+MixStereo\s*\([^)]*\)\s*\{")
    s_mix = extract_c_function(soundux_src, r"void\s+S9xMixSamples\s*\([^)]*\)\s*\{")
    (out_dir / "soundux_sut.inc").write_text(
        "\n\n".join([s_asl, s_dir, s_echo, s_decode, s_mixst, s_mix]) + "\n", encoding="utf-8"
    )

    dsp_src = (ROOT / "psp" / "openspc++" / "dsp.cpp").read_text(encoding="utf-8", errors="replace")
    dsp_r = extract_c_function(dsp_src, r"static\s+inline\s+unsigned\s+short\s+dsp_read_u16_wrap\s*\([^)]*\)\s*\{")
    dsp_w = extract_c_function(dsp_src, r"static\s+inline\s+void\s+dsp_write_u16_wrap\s*\([^)]*\)\s*\{")
    (out_dir / "openspc_dsp_sut.inc").write_text(dsp_r + "\n\n" + dsp_w + "\n", encoding="utf-8")

    spc_src = (ROOT / "psp" / "openspc++" / "spc.cpp").read_text(encoding="utf-8", errors="replace")
    wb_idx = spc_src.index("spc::WriteByte")
    f4_idx = spc_src.index("case 0xF4:", wb_idx)
    fa_idx = spc_src.index("case 0xFA:", f4_idx)
    (out_dir / "openspc_spc_ports_sut.inc").write_text(spc_src[f4_idx:fa_idx] + "\n", encoding="utf-8")

    ospc_src = (ROOT / "psp" / "openspc++" / "os9xZ_openspc.cpp").read_text(encoding="utf-8", errors="replace")
    get_id666_fn = extract_c_function(ospc_src, r"SPC_ID666\s*\*OSPC_GetID666\s*\([^)]*\)\s*\{")
    (out_dir / "openspc_id666_sut.inc").write_text(get_id666_fn + "\n", encoding="utf-8")

    cheats2_src = (ROOT / "cheats2.cpp").read_text(encoding="utf-8", errors="replace")
    c2_add = extract_c_function(cheats2_src, r"int\s+S9xAddCheat\s*\([^)]*\)\s*\{")
    c2_load = extract_c_function(cheats2_src, r"bool8\s+S9xLoadCheatFile\s*\([^)]*\)\s*\{")
    (out_dir / "cheats2_sut.inc").write_text(c2_add + "\n\n" + c2_load + "\n", encoding="utf-8")

    cheats_src = (ROOT / "cheats.cpp").read_text(encoding="utf-8", errors="replace")
    macros_start = cheats_src.index("#define WRAM_BITS")
    macros_end = cheats_src.index("static bool8 S9xAllHex", macros_start)
    ch_start = extract_c_function(cheats_src, r"void\s+S9xStartCheatSearch\s*\([^)]*\)\s*\{")
    ch_change = extract_c_function(cheats_src, r"void\s+S9xSearchForChange\s*\([^)]*\)\s*\{")
    ch_val = extract_c_function(cheats_src, r"void\s+S9xSearchForValue\s*\([^)]*\)\s*\{")
    ch_addr = extract_c_function(cheats_src, r"void\s+S9xSearchForAddress\s*\([^)]*\)\s*\{")
    (out_dir / "cheats_sut.inc").write_text(
        cheats_src[macros_start:macros_end]
        + "\n\n"
        + "\n\n".join([ch_start, ch_change, ch_val, ch_addr])
        + "\n",
        encoding="utf-8",
    )

    bridge_cpp = (ROOT / "psp" / "platform" / "app_s9x_bridge.cpp").read_bytes().decode("latin-1")
    save_fn = extract_c_function(bridge_cpp, r"const\s+char\s*\*S9xGetSaveFilename\s*\([^)]*\)\s*\{")
    osk_src = (ROOT / "psp" / "features" / "viewer" / "app_osk_scroll.cpp").read_bytes().decode("latin-1")
    osk_fn = extract_c_function(osk_src, r"(?:static\s+)?void\s+os9x_osk_decode_to_sjis\s*\([^)]*\)\s*\{")
    (out_dir / "psp_cpp_sut.inc").write_text(save_fn + "\n\n" + osk_fn + "\n", encoding="utf-8")

    menu_state_src = (ROOT / "psp" / "features" / "menu" / "menu_state_browser.c").read_text(encoding="utf-8", errors="replace")
    savestate_fn = extract_c_function(menu_state_src, r"(?:static\s+)?int\s+savestate\s*\(\s*\)\s*\{")
    menu_audio_src = (ROOT / "psp" / "features" / "menu" / "menu_options_audio_misc.c")
    bat_src = menu_audio_src.read_text(encoding="utf-8", errors="replace")
    bat_fn = extract_c_function(bat_src, r"(?:static\s+)?void\s+show_batteryinfo\s*\(\s*\)\s*\{")
    menu_cheats_src = (ROOT / "psp" / "features" / "menu" / "menu_cheats.c").read_text(encoding="utf-8", errors="replace")
    menu_osk_fn = extract_c_function(menu_cheats_src, r"void\s+menu_osk_decode_to_sjis_clamped\s*\([^)]*\)\s*\{")
    in_start = menu_cheats_src.index("void menu_inputName(char *name)")
    in_body_start = menu_cheats_src.index("const unsigned char max_name_len", in_start)
    in_max_end = menu_cheats_src.index(";", in_body_start) + 1
    danzeff_if = extract_c_function(menu_cheats_src[in_start:], r"if\s*\(\s*os9x_osk\s*\)\s*\{")
    danzeff_wrapper = (
        "static void menu_inputName_danzeff(char *name) {\n"
        "    SceCtrlData paddata = {};\n"
        "    int exit_osk;\n"
        "    unsigned char key, name_pos;\n"
        "    "
        + menu_cheats_src[in_body_start:in_max_end]
        + "\n    "
        + danzeff_if
        + "\n}\n"
    )
    (out_dir / "menu_sut.inc").write_text(
        "\n\n".join([savestate_fn, bat_fn, menu_osk_fn, danzeff_wrapper]) + "\n", encoding="utf-8"
    )
    ui_src = (ROOT / "psp" / "psp_ui.c").read_text(encoding="utf-8", errors="replace")
    ui_fmt_fn = extract_c_function(ui_src, r"static\s+void\s+ui_format_code_box\s*\([^)]*\)\s*\{")
    (out_dir / "psp_ui_sut.inc").write_text(ui_fmt_fn + "\n", encoding="utf-8")

    dec_src = (ROOT / "psp" / "decrypt.c").read_text(encoding="utf-8", errors="replace")
    dec_body = dec_src.replace('#include "psp.h"', "")
    (out_dir / "decrypt_sut.inc").write_text(dec_body + "\n", encoding="utf-8")

    img_src = (ROOT / "psp" / "imageio.c").read_text(encoding="utf-8", errors="replace")
    img_hdr = extract_c_function(img_src, r"static\s+int\s+bmp_header_valid\s*\([^)]*\)\s*\{")
    img_clr = extract_c_function(img_src, r"static\s+int\s+bmp_clamp_palette_count\s*\([^)]*\)\s*\{")
    img_alloc = extract_c_function(img_src, r"static\s+IMAGE\*\s+image_alloc\s*\([^)]*\)\s*\{")
    img_free = extract_c_function(img_src, r"void\s+image_free\s*\([^)]*\)\s*\{")
    img_buf = extract_c_function(img_src, r"IMAGE\*\s+load_bmp_buffer\s*\([^)]*\)\s*\{")
    img_buf = img_buf.replace("char *buffer = image->pixels;", "char *buffer = (char*)image->pixels;")
    (out_dir / "imageio_sut.inc").write_text(
        "\n\n".join([img_alloc, img_free, img_hdr, img_clr, img_buf]) + "\n", encoding="utf-8"
    )

    jpeg_src = (ROOT / "psp" / "img_jpeg.c").read_text(encoding="utf-8", errors="replace")
    jpeg_row = extract_c_function(jpeg_src, r"static\s+int\s+jpeg_decode_row_index\s*\([^)]*\)\s*\{")
    jpeg_copy = extract_c_function(jpeg_src, r"static\s+void\s+jpeg_copy_scanline_rgb555\s*\([^)]*\)\s*\{")
    (out_dir / "img_jpeg_sut.inc").write_text(jpeg_row + "\n\n" + jpeg_copy + "\n", encoding="utf-8")

    blit_src = (ROOT / "psp" / "blitter.c").read_text(encoding="utf-8", errors="replace")
    blit_cx = extract_c_function(blit_src, r"static\s+unsigned\s+int\s+blitter_center_offset\s*\([^)]*\)\s*\{")
    (out_dir / "blitter_sut.inc").write_text(blit_cx + "\n", encoding="utf-8")

    gfx_src = (ROOT / "gfx.cpp").read_text(encoding="utf-8", errors="replace")
    gfx_clamp = extract_c_function(gfx_src, r"static\s+inline\s+uint32\s+gfx_clamp_line_index\s*\([^)]*\)\s*\{")
    gfx_copy = extract_c_function(gfx_src, r"static\s+void\s+gfx_copy_scanlines_u32\s*\([^)]*\)\s*\{")
    (out_dir / "gfx_sut.inc").write_text(gfx_clamp + "\n\n" + gfx_copy + "\n", encoding="utf-8")

    gfx_psp_src = (ROOT / "gfx_psp.cpp").read_text(encoding="utf-8", errors="replace")
    psp_vwrap = extract_c_function(gfx_psp_src, r"static\s+inline\s+uint16\s*\*psp_vram_wrap_u16\s*\([^)]*\)\s*\{")
    psp_voff = extract_c_function(gfx_psp_src, r"static\s+inline\s+uint16\s*\*psp_vram_offset_u16\s*\([^)]*\)\s*\{")
    psp_lclamp = extract_c_function(gfx_psp_src, r"static\s+inline\s+uint32\s+psp_clamp_line_index\s*\([^)]*\)\s*\{")
    (out_dir / "gfx_psp_sut.inc").write_text(
        "\n\n".join([psp_vwrap, psp_voff, psp_lclamp]) + "\n", encoding="utf-8"
    )

    gfx_psp_fix_src = (ROOT / "gfx_psp_fix.cpp").read_text(encoding="utf-8", errors="replace")
    fix_vwrap = extract_c_function(gfx_psp_fix_src, r"static\s+inline\s+uint16\s*\*psp_fix_vram_wrap_u16\s*\([^)]*\)\s*\{")
    fix_voff = extract_c_function(gfx_psp_fix_src, r"static\s+inline\s+uint16\s*\*psp_fix_vram_offset_u16\s*\([^)]*\)\s*\{")
    fix_lclamp = extract_c_function(gfx_psp_fix_src, r"static\s+inline\s+uint32\s+psp_fix_clamp_line_index\s*\([^)]*\)\s*\{")
    fix_budget = extract_c_function(gfx_psp_fix_src, r"static\s+inline\s+int\s+psp_obj_vertex_budget\s*\([^)]*\)\s*\{")
    (out_dir / "gfx_psp_fix_sut.inc").write_text(
        "\n\n".join([fix_vwrap, fix_voff, fix_lclamp, fix_budget]) + "\n", encoding="utf-8"
    )

    tile_src = (ROOT / "tile_psp.cpp").read_text(encoding="utf-8", errors="replace")
    tile_store = extract_c_function(tile_src, r"static\s+inline\s+int\s+tile_cache_store_is_blank\s*\([^)]*\)\s*\{")
    (out_dir / "tile_psp_sut.inc").write_text(tile_store + "\n", encoding="utf-8")

    gfx_org_src = (ROOT / "gfx_org.cpp").read_text(encoding="utf-8", errors="replace")
    org_vwrap = extract_c_function(gfx_org_src, r"static\s+inline\s+uint16\s*\*org_vram_wrap_u16\s*\([^)]*\)\s*\{")
    org_voff = extract_c_function(gfx_org_src, r"static\s+inline\s+uint16\s*\*org_vram_offset_u16\s*\([^)]*\)\s*\{")
    org_lclamp = extract_c_function(gfx_org_src, r"static\s+inline\s+uint32\s+org_clamp_line_index\s*\([^)]*\)\s*\{")
    (out_dir / "gfx_org_sut.inc").write_text(
        "\n\n".join([org_vwrap, org_voff, org_lclamp]) + "\n", encoding="utf-8"
    )

    adhoc_src = (ROOT / "psp" / "adhoc" / "pspadhoc.c").read_text(encoding="utf-8", errors="replace")
    adhoc_copy_fn = extract_c_function(
        adhoc_src, r"static\s+void\s+adhoc_copy_match_optdata\s*\([^)]*\)\s*\{"
    )
    (out_dir / "pspadhoc_sut.inc").write_text(adhoc_copy_fn + "\n", encoding="utf-8")

    sel_src = (ROOT / "psp" / "adhoc" / "selectorMenu.cpp").read_text(encoding="utf-8", errors="replace")
    sel_mac_fn = extract_c_function(sel_src, r"static\s+inline\s+int\s+psp_mac_equal\s*\([^)]*\)\s*\{")
    sel_entry_start = sel_src.index("struct PspEntry")
    sel_entry_end = sel_src.index("typedef", sel_entry_start)
    (out_dir / "selector_menu_sut.inc").write_text(
        sel_mac_fn + "\n\n" + sel_src[sel_entry_start:sel_entry_end] + "\n", encoding="utf-8"
    )

    draw_prim_src = (ROOT / "psp" / "ui" / "draw_primitives.c").read_text(encoding="utf-8", errors="replace")
    fill_all_fn = extract_c_function(draw_prim_src, r"void\s+pgFillAllvram\s*\([^)]*\)\s*\{")
    (out_dir / "draw_primitives_sut.inc").write_text(fill_all_fn + "\n", encoding="utf-8")

    font_src = (ROOT / "psp" / "ui" / "font_bitmap.c").read_text(encoding="utf-8", errors="replace")
    trim_fn = extract_c_function(font_src, r"int\s+mh_trimlength\s*\([^)]*\)\s*\{")
    (out_dir / "font_trim_sut.inc").write_text(trim_fn + "\n", encoding="utf-8")

    obc1_src = (ROOT / "obc1.cpp").read_text(encoding="utf-8", errors="replace")
    obc1_body = obc1_src.replace('#include "snes9x.h"', "").replace('#include "memmap.h"', "").replace('#include "obc1.h"', "")
    (out_dir / "obc1_sut.inc").write_text(obc1_body + "\n", encoding="utf-8")

    exhirom_src = (ROOT / "exhirom.cpp").read_text(encoding="utf-8", errors="replace")
    exhirom_fn = extract_c_function(exhirom_src, r"void\s+CMemory::ExtendedHiROMMap\s*\(\s*\)\s*\{")
    (out_dir / "exhirom_sut.inc").write_text(exhirom_fn + "\n", encoding="utf-8")


def build_unzip_objects(out_dir: Path) -> list[str]:
    """Compile real unzip.c and minimal zlib objects for host testing."""
    c_sources = [
        ROOT / "unzip.c",
        ROOT / "zlib" / "adler32.c",
        ROOT / "zlib" / "crc32.c",
        ROOT / "zlib" / "inffast.c",
        ROOT / "zlib" / "inflate.c",
        ROOT / "zlib" / "inftrees.c",
        ROOT / "zlib" / "zutil.c",
    ]
    objs: list[str] = []
    for c_src in c_sources:
        obj = out_dir / (c_src.stem + ".o")
        cmd = [
            "gcc",
            "-std=gnu89",
            "-O2",
            "-w",
            f"-I{ROOT}",
            f"-I{ROOT / 'zlib'}",
            "-c",
            str(c_src),
            "-o",
            str(obj),
        ]
        res = subprocess.run(cmd, cwd=ROOT)
        if res.returncode != 0:
            raise RuntimeError(f"Failed compiling {c_src}")
        objs.append(str(obj))
    return objs


def main() -> int:
    ran = 0
    failed = 0
    with tempfile.TemporaryDirectory(prefix="shadowsnes_tests_") as tmp:
        gen_dir = Path(tmp)
        generate_extracted_headers(gen_dir)
        unzip_objs = build_unzip_objects(gen_dir)

        for name in SUITES:
            src = TESTS_DIR / name
            if not src.exists():
                continue
            exe = gen_dir / (src.stem + (".exe" if os.name == "nt" else ""))
            compile_cmd = [
                "g++",
                "-std=c++17",
                "-O2",
                "-Wall",
                "-Wextra",
                f"-I{ROOT}",
                f"-I{ROOT / 'psp'}",
                f"-I{ROOT / 'zlib'}",
                f"-I{gen_dir}",
                str(src),
            ]
            if name == "test_io_audio_regressions.cpp":
                compile_cmd.extend(unzip_objs)
            if name == "test_psp_ui_regressions.cpp":
                compile_cmd.append(str(ROOT / "psp" / "core" / "hacks_db.c"))
                compile_cmd.append(str(ROOT / "psp" / "core" / "savedata_layout.c"))
                compile_cmd.append(str(ROOT / "psp" / "core" / "library_filter.c"))
                compile_cmd.append(str(TESTS_DIR / "fs_port_fake.cpp"))
                compile_cmd.append(str(ROOT / "psp" / "ui" / "font_bitmap.c"))
                compile_cmd.append(str(ROOT / "psp" / "features" / "menu" / "menu_music.c"))
                compile_cmd.append(str(ROOT / "psp" / "features" / "menu" / "menu_cheats.c"))
                compile_cmd.append("-DHOST_TEST_BUILD")
                compile_cmd.insert(6, f"-I{ROOT / 'psp' / 'ui'}")
                compile_cmd.insert(6, f"-I{ROOT / 'psp' / 'features' / 'menu'}")
            compile_cmd.extend(["-o", str(exe)])
            print(f"[build] {' '.join(compile_cmd)}")
            res = subprocess.run(compile_cmd, cwd=ROOT)
            if res.returncode != 0:
                failed += 1
                continue
            print(f"[run]   {exe}")
            res = subprocess.run([str(exe)], cwd=ROOT)
            ran += 1
            if res.returncode != 0:
                failed += 1

        for suite in C_SUITES:
            name = suite["name"]
            src = TESTS_DIR / name
            if not src.exists():
                continue
            exe = gen_dir / (src.stem + (".exe" if os.name == "nt" else ""))
            compile_cmd = [
                "gcc",
                "-std=c11",
                "-O2",
                "-Wall",
                "-Wextra",
                "-Werror",
                f"-I{ROOT}",
                f"-I{ROOT / 'psp'}",
                f"-I{ROOT / 'psp' / 'core'}",
                f"-I{ROOT / 'psp' / 'platform'}",
                str(src),
            ]
            for extra in suite.get("sources", []):
                compile_cmd.append(str(extra))
            compile_cmd.extend(["-o", str(exe)])
            print(f"[build] {' '.join(compile_cmd)}")
            res = subprocess.run(compile_cmd, cwd=ROOT)
            if res.returncode != 0:
                failed += 1
                continue
            print(f"[run]   {exe}")
            res = subprocess.run([str(exe)], cwd=ROOT)
            ran += 1
            if res.returncode != 0:
                failed += 1

    if ran == 0 and failed == 0:
        print("No host test suites found.", file=sys.stderr)
        return 1

    print(f"Host test suites run: {ran}, failed: {failed}")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
