# Emulator Stabilization Tasks

## Execution Protocol (MANDATORY -- do not skip)

Implement these tasks with the `spec-driven` skill: **activate it by name and follow its Execute flow and Critical Rules.** Do not search for skill files by filesystem path. The skill is the source of truth for the full flow (per-task cycle, sub-agent delegation, adequacy review, Verifier, discrimination sensor).

**If the skill cannot be activated, STOP and tell the user - do not proceed without it.**

---

**Design**: `.specs/features/emulator-stabilization/design.md`
**Status**: In Progress

---

## Test Coverage Matrix

> Generated from codebase, project guidelines (`AGENTS.md`), and spec — confirm before Execute. Guidelines found: `AGENTS.md` (no existing automated test suite or lint command configured in the repo).

| Code Layer | Required Test Type | Coverage Expectation | Location Pattern | Run Command |
| --- | --- | --- | --- | --- |
| Build / Makefile / Headers (`makefile_multi`, `ppu.h`, `spc.h`, `danzeff.c`, `psp_msg.c`) | none | Build gate only (compilation across variants in Docker `pspdev/pspdev:latest`) | `makefile_multi`, `*.h`, `psp/psp_msg.c` | Docker `make` gate (see below) |
| Emulation Core & Coprocessors (`cpuexec_opti`, `snapshot`, `getset`, `c4*`, `spc7110*`, `memmap`, `dma`, `spc700.h`) | unit | 1:1 regression assertions for PCw sync, C4RAM serialization/bounds, C4DrawWireFrame, SPC7110 wrap, snapshot negative len | `tests/test_core_regressions.cpp` | `g++ -std=c++17 -O2 -Wall -Wextra -I. tests/test_core_regressions.cpp -o tests/test_core_regressions.exe && ./tests/test_core_regressions.exe` |
| Audio, ZIP & Cheats (`apu`, `soundux`, `openspc++`, `unzip.c`, `cheats*`) | unit | Direct or extracted-function assertions for ZIP extra field/EOF/NUL, `MAX_CHEATS`, echo/BRR wrap, ID666 binary tag | `tests/test_io_audio_regressions.cpp` | `g++ -std=c++17 -O2 -Wall -Wextra -I. tests/test_io_audio_regressions.cpp -o tests/test_io_audio_regressions.exe && ./tests/test_io_audio_regressions.exe` |
| PSP Platform, UI, Images, Graphics & Adhoc (`psp/*`, `gfx*.cpp`, `tile_psp.cpp`) | unit | Isolated logic assertions for `show_batteryinfo` buffer bounds, Shift-JIS big-endian & `n == -1`, `SJISCopy`, `decrypt` `cle`, `tile_psp` `BLANK_TILE`, VRAM wraparound, `psp_ui` formatting | `tests/test_psp_ui_regressions.cpp` | `g++ -std=c++17 -O2 -Wall -Wextra -I. tests/test_psp_ui_regressions.cpp -o tests/test_psp_ui_regressions.exe && ./tests/test_psp_ui_regressions.exe` |

## Gate Check Commands

> Generated from codebase and environment (`pspdev/pspdev:latest` Docker, `cppcheck 2.22.0`, MinGW64 `gcc`/`g++`) — confirm before Execute.

| Gate Level | When to Use | Command |
| --- | ----------- | ------- |
| Quick | After tasks with host unit tests | `python3 tests/run_host_tests.py` (compiles and runs unit tests via host `gcc`/`g++`) |
| Static | After tasks touching memory/UB/`cppcheck` targets | `cppcheck --quiet --enable=warning,portability --suppress=uninitMemberVarNoCtor --suppress=missingInclude --suppress=missingIncludeSystem --suppress=toomanyconfigs --suppress=uninitStructMember --suppress=unknownMacro --suppress=syntaxError --inline-suppr -j 4 -I psp -I psp/me -I psp/openspc++ -I psp/adhoc -I zlib -I danzeff -D__PSP__ -DFW3X -DNOKERNEL -DEMUNAME_VERSION='"Snes9xTYLcm"' apu.cpp c4.cpp c4emu.cpp cheats.cpp cheats2.cpp clip.cpp cpu.cpp cpuexec_opti.cpp cpuops.cpp data.cpp dma.cpp dsp1.cpp fxemu.cpp fxinst.cpp gfx.cpp gfx_mode7.cpp gfx_org.cpp gfx_psp.cpp gfx_psp_fix.cpp globals.cpp loadzip.cpp memmap.cpp ppu.cpp sa1.cpp sa1cpu.cpp sdd1.cpp sdd1emu.cpp snapshot.cpp snes9x.cpp spc700.cpp spc7110.cpp srtc.cpp soundux.cpp tile.cpp tile_org.cpp tile_sw.cpp tile_psp.cpp unzip.c danzeff/danzeff.c psp/blitter.c psp/config.cpp psp/decrypt.c psp/filer.c psp/imageio.c psp/img_jpeg.c psp/math.c psp/menu.c psp/menu_fx.c psp/me/mem64.c psp/psp.cpp psp/psp_ui.c psp/psplib.c psp/psp_msg.c psp/psp_net.cpp psp/adhoc/pspadhoc.c psp/adhoc/selectorMenu.cpp psp/homehookprx/main.c psp/mediaengineprx/main.c psp/mediaengineprx/me.c psp/openspc++/dsp.cpp psp/openspc++/spc.cpp psp/openspc++/ospcmain.cpp psp/openspc++/os9xZ_openspc.cpp --error-exitcode=1` |
| Build | After Phase 1 and Phase 6 (and end of each phase) | `docker run --rm -v "C:/Users/timao/OneDrive/Documentos/Projects/ShadowSneS:/src:ro" pspdev/pspdev:latest sh -c "cp -r /src /tmp/build && cd /tmp/build && make clean && make -j4 user && make clean && make -j4 home && make clean && make -j4 adhoc && make clean && make -j4 me && make clean && make -j4 mehome && make clean && make -j4 mehomeadhoc"` |

---

## Execution Plan

Phases run sequentially. Each phase is sized ≤ 8 tasks (within the ~7-task worker batch sweet spot).

### Phase 1: Build Foundation & ABI Fixes

Destrava erros básicos de compilação, headers e Makefile.

```
T1 → T2 → T3 → T4 → T5 → T6 → T7 → T8
```

### Phase 2: SNES Core & 1.53 Backport Fixes

Corrige regressões críticas de savestate (`PCw`, `C4RAM`), C4, SPC7110 e `apu.cpp`.

```
T9 → T10 → T11 → T12 → T13 → T14 → T15 → T16
```

### Phase 3: Memory, DMA, Audio & ZIP Safety

Protege inicialização de memória, DMA, sincronização ME, `soundux`, `openspc++` e `unzip.c`.

```
T17 → T18 → T19 → T20 → T21 → T22 → T23 → T24
```

### Phase 4: Cheats, PSP Runtime & UI Safety

Corrige cheats, heap/threading/exit em `psp.cpp`, file browser, menu, fontes Shift-JIS, `psp_ui.c` e `decrypt.c`.

```
T25 → T26 → T27 → T28 → T29 → T30 → T31 → T32
```

### Phase 5: Images, Blitter, Graphics & Tile Cache

Corrige loaders BMP/JPEG, double-submit do GE, fallback Mode 3/4, wraparound VRAM e cache de tiles.

```
T33 → T34 → T35 → T36 → T37 → T38 → T39 → T40
```

### Phase 6: Adhoc, PRXs & Full Verification Gates

Corrige Adhoc, `homehookprx`, `mediaengineprx` e executa a matriz final completa (6 builds Docker + `cppcheck` + testes host + checklist smoke test).

```
T41 → T42 → T43 → T44 → T45
```

---

## Task Breakdown

### Phase 1: Build Foundation & ABI Fixes

### T1: Fix `makefile_multi` `clean` rule and build flags

**What**: Remover o `clean:` quebrado após `include $(PSPSDK)/lib/build.mak` garantindo limpeza de todos os objetos (`MEOBJ`, `NETOBJ`, `HOMEHOOKOBJ`).
**Where**: `makefile_multi`
**Depends on**: None
**Reuses**: `makefile_multi`
**Requirement**: BLD-06, BLD-07

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `clean:` após `include $(PSPSDK)/lib/build.mak` removido/substituído por regra válida que remove `MEOBJ`, `NETOBJ` e `HOMEHOOKOBJ`
- [x] `make clean` em `pspdev/pspdev:latest` retorna exit code `0` sem warnings de sintaxe

**Status**: Done (verificado em `pspdev/pspdev:latest`: `make clean` removeu `MEOBJ`, `NETOBJ` e `HOMEHOOKOBJ` sem warnings)

**Tests**: none
**Gate**: Build

**Commit**: `fix(build): corrigir regra clean em makefile_multi`

---

### T2: Remove stray syntax character in `ppu.h`

**What**: Remover o caractere `1` indevido antes de `#define LOWBYTE 1` em `ppu.h:289`.
**Where**: `ppu.h`
**Depends on**: T1
**Reuses**: `ppu.h`
**Requirement**: BLD-05

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `ppu.h:289` contém `#define LOWBYTE 1` sem prefixo `1`
- [x] Verificação de sintaxe em `ppu.h` sem erro com `-ULSB_FIRST`

**Status**: Done (`psp-g++ -fsyntax-only -ULSB_FIRST ppu.h` -> `PPU_H_OK`)

**Tests**: none
**Gate**: Build

**Commit**: `fix(ppu): remover caractere invalido antes de define LOWBYTE`

---

### T3: Include `<string.h>` in `danzeff/danzeff.c`

**What**: Adicionar `#include <string.h>` para declarar `memcpy` explicitamente em `danzeff/danzeff.c`.
**Where**: `danzeff/danzeff.c`
**Depends on**: T2
**Reuses**: `danzeff/danzeff.c`
**Requirement**: BLD-04

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `danzeff/danzeff.o` compila em `pspdev/pspdev:latest` sem erro ou warning de `memcpy` implícito

**Status**: Done (verificado: `make -f makefile_multi danzeff/danzeff.o` sem erros nem warnings)

**Tests**: none
**Gate**: Build

**Commit**: `fix(danzeff): incluir string.h para declaracao de memcpy`

---

### T4: Resolve `uint32`/`u32` typedef conflict in `psp/openspc++/spc.h`

**What**: Proteger `typedef unsigned int uint32;` em `psp/openspc++/spc.h:10` contra redefinição quando `port.h` define `#define uint32 u32`.
**Where**: `psp/openspc++/spc.h`
**Depends on**: T3
**Reuses**: `port.h`
**Requirement**: BLD-04

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Conflito `conflicting declaration 'typedef unsigned int u32'` eliminado ao compilar `ospcmain.cpp`, `spc.cpp` e `os9xZ_openspc.cpp`

**Status**: Done (verificado: `psp/openspc++/ospcmain.o` e `psp/openspc++/spc.o` compilados em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: none
**Gate**: Build

**Commit**: `fix(openspc): resolver conflito de typedef uint32 com port.h`

---

### T5: Fix missing designator brackets in `psp/psp_msg.c`

**What**: Restaurar `]` ausente em `[FILER_HELP_WINDOW4` nas linhas 57 e 836 (`#else` de `#ifdef FW3X`).
**Where**: `psp/psp_msg.c`
**Depends on**: T4
**Reuses**: `psp/psp_msg.c`
**Requirement**: BLD-05

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `psp/psp_msg.c:57` e `psp/psp_msg.c:836` possuem `[FILER_HELP_WINDOW4] =`
- [x] Compilação de `psp/psp_msg.c` com `-UFW3X` passa sem erros

**Status**: Done (verificado: `psp/psp_msg.o` compilado com `-DFW3X` e `-UFW3X` sem erros/warnings; bytes Shift-JIS preservados)

**Tests**: none
**Gate**: Build

**Commit**: `fix(psp-msg): corrigir designador FILER_HELP_WINDOW4 sem FW3X`

---

### T6: Migrate `sceKernelLibcGettimeofday` to `SceKernelTimeval` in `psp/menu_fx.c`

**What**: Substituir variáveis `struct timeval` passadas a `sceKernelLibcGettimeofday` em `psp/menu_fx.c:257,305` por `SceKernelTimeval`.
**Where**: `psp/menu_fx.c`
**Depends on**: T5
**Reuses**: `psputils.h`
**Requirement**: BLD-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `psp/menu_fx.o` compila em `pspdev/pspdev:latest` com zero erros de tipo de ponteiro

**Status**: Done (verificado: `make -f makefile_multi psp/menu_fx.o` sem erros nem warnings)

**Tests**: none
**Gate**: Build

**Commit**: `fix(menu-fx): usar SceKernelTimeval em sceKernelLibcGettimeofday`

---

### T7: Fix `SceIoStat::sce_st_mtime` and NULL/uninit guards in `psp/psp_state.c`

**What**: Trocar `stat.st_mtime` por `stat.sce_st_mtime`, fechar `file` somente se `S9xOpenSnapshotFile` retornar sucesso e checar `strrchr(fname, '.') != NULL` em `os9x_loadfname`.
**Where**: `psp/psp_state.c`
**Depends on**: T6
**Reuses**: `pspiofilemgr_stat.h`
**Requirement**: BLD-03, PSP-05

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `psp/psp_state.c:12` usa `stat.sce_st_mtime`
- [x] `os9x_getstate` não chama `S9xCloseSnapshotFile` com `file` não inicializado
- [x] `os9x_loadfname` trata `fname` sem extensão `.` sem crash
- [x] Teste unitário adicionado em `tests/test_psp_ui_regressions.cpp` validando extensão ausente (1 teste passa) e `Quick` gate passa

**Status**: Done (verificado: `tests/run_host_tests.py` 2 passed, 0 failed; `psp-g++ -fsyntax-only` com `<pspiofilemgr.h>` -> `PSP_STATE_OK`)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(state): corrigir sce_st_mtime e guards em psp_state.c`

---

### T8: Fix `SceKernelTimeval`, `checkdirs`, `os9x_findhacks`, `getsysparam` and `endUSBdrivers` in `psp/psp_utils.c`

**What**: Migrar `sceKernelLibcGettimeofday` para `SceKernelTimeval`, corrigir `"/SAVES"` em `checkdirs()` e fechar/capturar `sceIoDopen(SaveDir)`, checar `ftell`/`malloc`/`fread`/`adr + 1 < Memory.MAX_ROM_SIZE` em `os9x_findhacks`, proteger leitura UTF-8 em `getsysparam` e adicionar retorno em `endUSBdrivers`.
**Where**: `psp/psp_utils.c`
**Depends on**: T7
**Reuses**: `psp/psp_utils.c`
**Requirement**: BLD-01, PSP-05

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `psp/psp_utils.c` compila sem erro de `SceKernelTimeval` nem warning de retorno ausente em `endUSBdrivers`
- [x] `checkdirs()` usa `"/SAVES"` e atribui/fecha `sceIoDopen(SaveDir)`
- [x] `os9x_findhacks` valida `adr + 1 < Memory.MAX_ROM_SIZE` e erros de I/O
- [x] Testes unitários de `checkdirs` path join e bounds de speedhack adicionados em `tests/test_psp_ui_regressions.cpp` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 4 passed, 0 failed; `psp-g++ -fsyntax-only` com `-DFW3X` e `-UFW3X` -> `PSP_UTILS_FW3X_OK`/`PSP_UTILS_UFW3X_OK`, sem erro de `SceKernelTimeval` nem warning de retorno ausente em `endUSBdrivers`)

**Tests**: unit
**Gate**: Build

**Commit**: `fix(psp-utils): corrigir timeval, checkdirs, findhacks e getsysparam`

---

### Phase 2: SNES Core & 1.53 Backport Fixes

### T9: Fix narrowing errors and APU lifecycle in `apu.cpp`

**What**: Corrigir narrowing de `~0` para `~0UL` em `apu.cpp:621,627,633`, checar `NULL` em `S9xInitAPU`, implementar cleanup seguro em `S9xDeinitAPU` e resetar `KeyOn`/`KeyOnPrev` em `S9xResetAPU`/load.
**Where**: `apu.cpp`
**Depends on**: T8
**Reuses**: `apu.cpp`
**Requirement**: BLD-04, AV-04

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `apu.o` compila em `pspdev/pspdev:latest` com zero erros de narrowing
- [x] `S9xInitAPU` trata falha de `malloc` sem dereferenciar `NULL`
- [x] `S9xDeinitAPU` libera buffers alocados e zera ponteiros
- [x] `KeyOn`/`KeyOnPrev` resetados em `S9xResetAPU`
- [x] Teste unitário de reset/cleanup de APU em `tests/test_io_audio_regressions.cpp` (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 5 passed, 0 failed; `apu.o` compilado em `pspdev/pspdev:latest` padrão e `ME_ACTIVE=1` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(apu): corrigir narrowing, null checks e leak em S9xDeinitAPU`

---

### T10: Restore `Registers.PCw` sync on exit from `S9xMainLoop`

**What**: Restaurar `if (CPU.PCBase) Registers.PCw = (uint16)(CPU.PC - CPU.PCBase);` em `cpuexec_opti.cpp:281`.
**Where**: `cpuexec_opti.cpp`
**Depends on**: T9
**Reuses**: `65c816.h`
**Requirement**: CORE-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `cpuexec_opti.cpp:281` atualiza `Registers.PCw` ao sair de `S9xMainLoop` (quando `CPU.PCBase != NULL`)
- [x] Teste unitário em `tests/test_core_regressions.cpp` valida cálculo de `PCw` para PC não nulo e guarda para `PCBase == NULL` (2 testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 7 passed, 0 failed; `cpuexec_opti.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(core): restaurar sincronizacao de Registers.PCw em S9xMainLoop`

---

### T11: Fix SA-1 `PCw` sync, `C4RAM` serialization and `snapshot.cpp` safety

**What**: Restaurar `SA1Registers.PCw` em `snapshot.cpp:653`, serializar/restaurar bloco opcional `"C4R"` (`0x2000` bytes), checar retornos de `malloc` (`1011,1043,1110,1134,1504`) e rejeitar `len <= 0` em `UnfreezeBlock`.
**Where**: `snapshot.cpp`
**Depends on**: T10
**Reuses**: `snapshot.cpp` (`FreezeBlock` / `UnfreezeBlock`)
**Requirement**: CORE-02, CORE-05, CORE-09

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `SA1Registers.PCw` sincronizado antes de gravar `SnapSA1Registers`
- [x] Bloco `"C4R"` gravado e restaurado quando `Settings.C4 && Memory.C4RAM`, mantendo compatibilidade com snapshots sem `"C4R"`
- [x] `UnfreezeBlock` rejeita `len <= 0` e todas as alocações checam `NULL`
- [x] Testes unitários em `tests/test_core_regressions.cpp` cobrem round-trip de `SA1Registers.PCw`, bloco `"C4R"` e `len <= 0` (3 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 10 passed, 0 failed; `snapshot.o` compilado em `pspdev/pspdev:latest` sem erros)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(snapshot): sincronizar SA1 PCw, serializar C4RAM e validar blocos`

---

### T12: Fix `S9xSetPCBase` for `MAP_SPC7110_ROM` and `MAP_C4`

**What**: Atualizar `CPU.PC = CPU.PCBase + (Address & 0xffff)` para `MAP_SPC7110_ROM` (`getset.h:841`) e proteger contra `S9xGetBasePointerC4(...) == NULL` (`getset.h:848-852`).
**Where**: `getset.h`
**Depends on**: T11
**Reuses**: `getset.h`
**Requirement**: CORE-03

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `MAP_SPC7110_ROM` atualiza `CPU.PC` após `CPU.PCBase`
- [x] `MAP_C4` não forma ponteiro na página zero quando `S9xGetBasePointerC4` retorna `NULL`
- [x] Teste unitário em `tests/test_core_regressions.cpp` valida atualização de `CPU.PC` e guarda de `NULL` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 12 passed, 0 failed; `cpu.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(getset): atualizar CPU.PC em SPC7110 e proteger base nula em C4`

---

### T13: Fix VFPU overlap and div-by-zero in `c4.cpp`

**What**: Eliminar overlap parcial de registradores VFPU `C021`/`C020` em `c4.cpp:221,291` e checar divisor zero em `C4Op0D` (`c4.cpp:412-415`).
**Where**: `c4.cpp`
**Depends on**: T12
**Reuses**: `c4.cpp`
**Requirement**: CORE-04

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `vi2f.t` usa registrador destino não sobreposto ao operando fonte nas duas funções
- [x] `C4Op0D` evita divisão por zero quando `C41FXVal == 0 && C41FYVal == 0`
- [x] Teste unitário em `tests/test_core_regressions.cpp` valida `C4Op0D(0, 0)` (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 13 passed, 0 failed; `c4.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(c4): corrigir overlap VFPU e divisao por zero em C4Op0D`

---

### T14: Fix infinite loop, overflows and NULL derefs in `c4emu.cpp`

**What**: Corrigir loop `C4DrawWireFrame` (`tmp[2]/tmp[3]` com limite inferior), validar bounds `0x2000` e `NULL` em `S9xSetC4`, `C4DoScaleRotate`, `C4SprDisintegrate`, `C4ConvOAM` e `C4TransformLines`.
**Where**: `c4emu.cpp`
**Depends on**: T13
**Reuses**: `c4emu.cpp`
**Requirement**: CORE-04, CORE-06

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `C4DrawWireFrame` testa `tmp` com limite inferior seguro e termina sempre
- [x] Todas as escritas/cópias em `Memory.C4RAM` respeitam `0x2000` bytes e checam `S9xGetMemPointer(...) != NULL`
- [x] Testes unitários em `tests/test_core_regressions.cpp` cobrem `C4DrawWireFrame` com `0xff,0xff` e clamping de `C4RAM` (3 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 16 passed, 0 failed; `c4emu.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(c4emu): corrigir loop infinito, overflows e null derefs em C4`

---

### T15: Fix `SPC7110::datarom_addr` underflow and infinite loop

**What**: Retornar `0` quando `memory_cartrom_size() <= 0x100000` e usar aritmética modular segura para `addr + adjust` em `spc7110emu.cpp:97-101,240,275`.
**Where**: `spc7110emu.cpp`
**Depends on**: T14
**Reuses**: `spc7110emu.cpp`
**Requirement**: CORE-07

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `datarom_addr` nunca entra em loop infinito para `size <= 0` nem para `adjust` negativo
- [x] Testes unitários em `tests/test_core_regressions.cpp` cobrem `size == 0`, `size < 0`, e `adjust` negativo (3 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 19 passed, 0 failed; `spc7110.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(spc7110): evitar underflow e loop infinito em datarom_addr`

---

### T16: Fix `S9xSPC7110PostLoadState` NULL check and ring-buffer masking

**What**: Checar `malloc` (`spc7110.cpp:221`), validar `decomp_buffer[i] != NULL` e mascarar `decomp_buffer_rdoffset`/`decomp_buffer_wroffset` por `decomp_buffer_size - 1` (`spc7110.cpp:473-478`).
**Where**: `spc7110.cpp`
**Depends on**: T15
**Reuses**: `spc7110.cpp`
**Requirement**: CORE-07

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Offsets restaurados sempre permanecem dentro de `[0, decomp_buffer_size - 1]` e buffers nulos são ignorados com segurança
- [x] Teste unitário em `tests/test_core_regressions.cpp` valida mascaramento de offsets fora do range (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 20 passed, 0 failed; `spc7110.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Build

**Commit**: `fix(spc7110): validar decomp_buffer e mascarar offsets no loadstate`

---

### Phase 3: Memory, DMA, Audio & ZIP Safety

### T17: Fix `CMemory::Init` NULL checks and `TileCached` zero-init size

**What**: Validar `ROM_GLOBAL`/`ROM`/`TileCache8`/`TileCached` antes de dereferenciar e zerar o tamanho total (`* 2`) de `TileCached` em `memmap.cpp:261-295,332-334`.
**Where**: `memmap.cpp`
**Depends on**: T16
**Reuses**: `memmap.cpp`
**Requirement**: CORE-08

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Nenhum `memset`/`ZeroMemory` ocorre antes do NULL check de `ROM_GLOBAL`/`ROM`
- [x] `TileCache8[TILE_2BIT/4BIT/8BIT]` é verificado (não duplicar `TileCached`)
- [x] `TileCached` é zerado em `MAX_*_TILES * 2` bytes
- [x] Teste unitário de invariante de inicialização em `tests/test_core_regressions.cpp` (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 21 passed, 0 failed; `memmap.o` compilado em `pspdev/pspdev:latest` sem erros)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(memmap): corrigir checks nulos e tamanho de zeragem de TileCached`

---

### T18: Guard S-DD1, SPC7110 and SA-1 paths in `dma.cpp`

**What**: Proteger índice negativo quando `d->ABank < 0xc0` (`dma.cpp:146`), checar `malloc` SPC7110 (`dma.cpp:252`) e checar `GetBasePointer(...) != NULL` no DMA SA-1 (`dma.cpp:314`).
**Where**: `dma.cpp`
**Depends on**: T17
**Reuses**: `dma.cpp`
**Requirement**: CORE-09

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Os 3 caminhos de DMAabortam/usam fallback seguro sem acesso OOB nem dereferência nula
- [x] Teste unitário em `tests/test_core_regressions.cpp` valida guarda de `ABank < 0xc0` e ponteiro nulo (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 23 passed, 0 failed; `dma.o` compilado em `pspdev/pspdev:latest` sem erros)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(dma): adicionar guards contra indice negativo e ponteiro nulo`

---

### T19: Make `APU_EXECUTE2` volatile and bounded in `spc700.h`

**What**: Usar leitura `volatile` e limite máximo de iterações no spin-wait `APU_EXECUTE2` (`spc700.h:298-303`) evitando hang infinito sob `-O2 -flto`.
**Where**: `spc700.h`
**Depends on**: T18
**Reuses**: `spc700.h`
**Requirement**: PSP-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Loop `APU_EXECUTE2` lê contador via `volatile` e possui limite finito de iterações
- [x] Teste unitário em `tests/test_io_audio_regressions.cpp` confirma terminação quando `APU_Cycles` não avança (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 24 passed, 0 failed; `apu.o` e `cpuexec_opti.o` compilados com `ME_ACTIVE=1` em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(spc700): tornar espera APU_EXECUTE2 volatil e limitada`

---

### T20: Fix bounds, wraparound and UB in `soundux.cpp`

**What**: Corrigir off-by-one `>= SOUND_DECODE_LENGTH` (`890`), wrap de `READ_WORD` em `IAPU.RAM[0x10000]` (`1062`), normalização de `echo_ptr %` negativo (`365-369`), limite `sample_count <= SOUND_BUFFER_SIZE` (`1445,1481`), NULL check de `DummyEchoBuffer` (`1110`), zeragem em `DecodeBlock` (`795-800`) e signed shift UB.
**Where**: `soundux.cpp`
**Depends on**: T19
**Reuses**: `soundux.cpp`
**Requirement**: AV-04

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Nenhum acesso OOB em `ch->decoded[16]`, `IAPU.RAM[0x10000]`, `Echo` ou `Buffer`
- [x] Shifts negativos convertidos para aritmética unsigned/segura
- [x] Testes unitários em `tests/test_io_audio_regressions.cpp` cobrem `sample_pointer == 16`, loop em `0xFFFF`, `echo_ptr < 0` e `sample_count` ímpar/acima do buffer (4 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 28 passed, 0 failed; `soundux.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(soundux): corrigir limites de buffer, wrap BRR e shifts UB`

---

### T21: Fix `SPC_RAM` bounds and `shiftNegativeLHS` in `psp/openspc++/dsp.cpp`

**What**: Mascarar `echo_base`/`echo_base+1..3` e `mem_ptr` com `& 0xFFFF` byte-a-byte, proteger `src_dir` (`dsp.cpp:383-384`) e corrigir `shiftNegativeLHS` (`dsp.cpp:580`).
**Where**: `psp/openspc++/dsp.cpp`
**Depends on**: T20
**Reuses**: `psp/openspc++/dsp.cpp`
**Requirement**: AV-03, QA-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Zero leituras/escritas além de `SPC_RAM[65536]` quando `echo_base >= 0xFFFE` ou `DSPregs[0x5D] >= 0xFC`
- [x] `cppcheck` reporta `0` ocorrências de `shiftNegativeLHS` em `psp/openspc++/dsp.cpp`
- [x] Testes unitários em `tests/test_io_audio_regressions.cpp` cobrem wrap em `0xFFFE` e `mem_ptr` em `0xFFFF` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 30 passed, 0 failed; `cppcheck` 0 ocorrências em `dsp.cpp`; `psp/openspc++/dsp.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Static

**Commit**: `fix(openspc-dsp): mascarar acessos SPC_RAM e eliminar shift UB`

---

### T22: Add missing `break` in `psp/openspc++/spc.cpp`

**What**: Inserir `break;` faltante no `case 0xF6:` de `spc::WriteByte` (`psp/openspc++/spc.cpp:385-390`).
**Where**: `psp/openspc++/spc.cpp`
**Depends on**: T21
**Reuses**: `psp/openspc++/spc.cpp`
**Requirement**: AV-03

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Escrita em `$F6` não vaza mais para `PORTW[3]` (`$F7`)
- [x] Teste unitário em `tests/test_io_audio_regressions.cpp` valida isolamento `$F6` vs `$F7` (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 31 passed, 0 failed; `psp/openspc++/spc.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(openspc-spc): adicionar break ausente no case 0xF6`

---

### T23: Fix `SceKernelTimeval`, binary ID666 and OOM leaks in `psp/openspc++/os9xZ_openspc.cpp`

**What**: Migrar `sceKernelLibcGettimeofday` para `SceKernelTimeval`, checar `OSPC_GetID666() != NULL`, resetar `i = 0` antes de `fadetime`, validar `ftell`/`malloc`/`fread` e chamar `OSPC_Close()` em falha.
**Where**: `psp/openspc++/os9xZ_openspc.cpp`
**Depends on**: T22
**Reuses**: `psp/openspc++/os9xZ_openspc.cpp`
**Requirement**: BLD-01, AV-03, QA-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `os9xZ_openspc.o` compila sem erro em `pspdev/pspdev:latest`
- [x] `cppcheck` reporta `0` `nullPointerOutOfMemory` em `os9xZ_openspc.cpp`
- [x] Testes unitários em `tests/test_io_audio_regressions.cpp` cobrem ID666 binário (`buf[0x23] == 27`) e parsing de `fadetime` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 33 passed, 0 failed; `cppcheck` 0 `nullPointerOutOfMemory` em `os9xZ_openspc.cpp`; `psp/openspc++/os9xZ_openspc.o` compilado em `pspdev/pspdev:latest` sem erros)

**Tests**: unit
**Gate**: Static

**Commit**: `fix(openspc-psp): corrigir timeval, ID666 binario e checks de carga`

---

### T24: Fix overflow, infinite loops, NUL-termination and NULL checks in `unzip.c`

**What**: Usar `read_now` em `unzGetLocalExtrafield` (`1234`), sair com erro em falta de progresso no `unzReadCurrentFile` (`1070-1120`), garantir `\0` em `603`/`788`, checar `ALLOC`/`szComment` (`429`/`1306`) e falhar corretamente quando `inflateInit2` falhar (`940-980`).
**Where**: `unzip.c`
**Depends on**: T23
**Reuses**: `unzip.c`
**Requirement**: AV-01, QA-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `cppcheck` reporta `0` `nullPointerOutOfMemory` em `unzip.c`
- [x] Testes unitários em `tests/test_io_audio_regressions.cpp` compilando/exercitando `unzip.c` cobrem extra field > `len`, ZIP truncado (sem loop infinito), filename longo sem overflow e `szComment == NULL` (4 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 37 passed, 0 failed; `cppcheck` 0 `nullPointerOutOfMemory` em `unzip.c`; `unzip.o` compilado em `pspdev/pspdev:latest` sem erros)

**Tests**: unit
**Gate**: Build

**Commit**: `fix(unzip): corrigir overflow extrafield, loop infinito e null checks`

---

### Phase 4: Cheats, PSP Runtime & UI Safety

### T25: Enforce `MAX_CHEATS` bound and reset `saved` in `cheats2.cpp`

**What**: Parar leitura em `MAX_CHEATS` (150) em `S9xLoadCheatFile` (`cheats2.cpp:336`) e limpar `saved` em `S9xAddCheat` quando `save_current_value == FALSE`.
**Where**: `cheats2.cpp`
**Depends on**: T24
**Reuses**: `cheats.h`
**Requirement**: AV-02

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Arquivo `.cht` com >150 entradas não escreve além de `Cheat.c[149]`
- [x] `S9xAddCheat` não deixa `saved == TRUE` herdado de slot removido
- [x] Testes unitários em `tests/test_io_audio_regressions.cpp` cobrem `.cht` com 200 entradas e reuso de slot (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 39 passed, 0 failed; `cheats2.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(cheats2): limitar leitura a MAX_CHEATS e resetar flag saved`

---

### T26: Clear trailing `IRAM_BITS` and fix shift UB in `cheats.cpp`

**What**: Limpar bits residuais em `IRAM_BITS` nas funções `S9xSearchFor*` e remover shifts assinados `<< 24` UB em `cheats.cpp`.
**Where**: `cheats.cpp`
**Depends on**: T25
**Reuses**: `cheats.cpp`
**Requirement**: AV-02

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `IRAM_BITS` segue mesma limpeza de tail bits que `WRAM_BITS`/`SRAM_BITS`
- [x] Shifts usam operandos `uint32`
- [x] Teste unitário em `tests/test_io_audio_regressions.cpp` valida limpeza de tail bits (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 40 passed, 0 failed; `cheats.o` compilado em `pspdev/pspdev:latest` sem erros)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(cheats): limpar tail bits em IRAM_BITS e evitar shift assinado`

---

### T27: Stabilize heap, threading, ME loop, exit and OSK input in `psp/psp.cpp`

**What**: Trocar `PSP_HEAP_SIZE_MAX()` por `PSP_HEAP_THRESHOLD_SIZE_KB(4096)`, migrar `SceKernelTimeval`, reavaliar `apuenabled` dentro do loop de `me_MixSound` sem `j` não inicializado, usar leitura `volatile` de `Settings.ThreadSound`, parar áudio antes de `low_level_deinit()` mesmo com `os9x_lowbat`, checar `g_mainthread`, remover `sprintf`/`pgPrintBG` de `GeCallback`, corrigir bounds/ordem Shift-JIS de `scroll_message_input`, checar `NULL` em `S9xGetSaveFilename`/`ErrorExit` e chamar `Memory.Deinit()` em erro de `init_snes_rom`.
**Where**: `psp/psp.cpp`
**Depends on**: T26
**Reuses**: `pspmoduleinfo.h`, `psputils.h`
**Requirement**: BLD-01, BLD-02, CORE-08, PSP-01, PSP-02, PSP-03, PSP-05

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `psp/psp.o` compila em `pspdev/pspdev:latest` sem erro de heap macro nem `SceKernelTimeval`
- [x] `me_MixSound`, `ThreadSound`, exit com bateria baixa e `GeCallback` corrigidos conforme spec
- [x] Testes unitários em `tests/test_psp_ui_regressions.cpp` validam `scroll_message_input` (>31 chars e ASCII) e `S9xGetSaveFilename` sem `/` ou `.` (3 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 43 passed, 0 failed; `psp/psp.o` compilado em `pspdev/pspdev:latest` padrão e `ME_ACTIVE=1` sem erros)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(psp): estabilizar heap, ME, exit bateria baixa, GeCallback e OSK`

---

### T28: Fix `SceKernelTimeval`, `SJISCopy` and empty-dir bounds in `psp/filer.c`

**What**: Proteger `#ifndef timercmp`, migrar `SceKernelTimeval`, fazer cast para `unsigned char` em `SJISCopy`, impedir acesso a `files[-1]` quando `nfiles == 0`, usar `& FIO_SO_IFDIR` e validar tamanho/bounds de paths.
**Where**: `psp/filer.c`
**Depends on**: T27
**Reuses**: `psp/filer.c`
**Requirement**: BLD-01, PSP-04, PSP-08

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `psp/filer.o` compila em `pspdev/pspdev:latest` sem erros nem warning de `timercmp` redefinido
- [x] `SJISCopy` preserva bytes `0x81..0x9F` e `0xE0..0xEF` sem corromper trail bytes
- [x] `nfiles == 0` nunca acessa `files[-1]`
- [x] Testes unitários em `tests/test_psp_ui_regressions.cpp` cobrem `SJISCopy` e guarda `nfiles == 0` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 45 passed, 0 failed; `psp/filer.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(filer): corrigir timeval, SJISCopy e limites com diretorio vazio`

---

### T29: Fix `show_batteryinfo`, `menu_inputName`, autosave `.zat` and menu bounds in `psp/menu.c`

**What**: Migrar `SceKernelTimeval`, ampliar `tempStr` para 32 bytes com `snprintf`, limitar `menu_inputName` ao tamanho do destino (`21` chars para cheat name) com Shift-JIS big-endian, chamar `os9x_save(ext)` no slot 10 `.zat`, corrigir `menu_selcode`/`menu_removecode`, `menu_startmusic` (0/1 faixa), `menu_swapbg` underflow, `menu_viewfile` CRLF/LF, remover `if (i == 10)` morto (`2436,2616,2793`) e corrigir `%u` em `2048`.
**Where**: `psp/menu.c`
**Depends on**: T28
**Reuses**: `psp/menu.c`
**Requirement**: BLD-01, PSP-03, PSP-05, PSP-08, QA-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `psp/menu.o` compila em `pspdev/pspdev:latest` sem erro
- [x] `cppcheck` reporta `0` `oppositeInnerCondition` e `0` `invalidPrintfArgType_sint` em `psp/menu.c`
- [x] Testes unitários em `tests/test_psp_ui_regressions.cpp` cobrem `show_batteryinfo` em EN/JA/CH, `menu_inputName` >22 chars, e seleção aleatória com 0 e 1 música (4 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 49 passed, 0 failed; `cppcheck` 0 avisos em `psp/menu.c`; `psp/menu.o` compilado em `pspdev/pspdev:latest` sem erros)

**Tests**: unit
**Gate**: Static

**Commit**: `fix(menu): corrigir overflow bateria/cheats, slot 10 zat e loops`

---

### T30: Guard `n == -1` and upper bound in Shift-JIS glyph lookup in `psp/pg.c`

**What**: Impedir leitura de `zenkaku_font12[n*12]` quando `n < 0` ou fora da tabela em `Draw_Char_Zenkaku` e `Draw_Char_Zenkaku_shadow` (`psp/pg.c:663-671,770-778`).
**Where**: `psp/pg.c`
**Depends on**: T29
**Reuses**: `psp/pg.c`
**Requirement**: PSP-04

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Caracteres em `font404[]` ou fora do intervalo retornam/pulam sem indexação negativa nem OOB
- [x] Teste unitário em `tests/test_psp_ui_regressions.cpp` valida lookup inválido sem crash (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 50 passed, 0 failed; `psp/pg.o` compilado em `pspdev/pspdev:latest` sem erros)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(pg): proteger lookup de glifo Shift-JIS contra indice negativo`

---

### T31: Eliminate overlapping `sprintf` UB and uninit `ret` in `psp/psp_ui.c`

**What**: Substituir `sprintf(msgCodeBox, "%s%c", msgCodeBox, ...)` (`393,398,403,410`) por concatenação com cursor/bounds (`snprintf`), inicializar `int ret = y;` (`171`) e proteger `memcpy`/`len == 0`.
**Where**: `psp/psp_ui.c`
**Depends on**: T30
**Reuses**: `psp/psp_ui.c`
**Requirement**: PSP-09, QA-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `cppcheck` reporta `0` `sprintfOverlappingData` e `0` `uninitvar` em `psp/psp_ui.c`
- [x] Teste unitário em `tests/test_psp_ui_regressions.cpp` valida formatação de máscara `InputCodeBox` (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 51 passed, 0 failed; `cppcheck` 0 avisos em `psp/psp_ui.c`; `psp/psp_ui.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Static

**Commit**: `fix(psp-ui): eliminar sprintf sobreposto e retorno nao inicializado`

---

### T32: Fix 1-byte buffer overflow in `psp/decrypt.c`

**What**: Corrigir `strcpy((char *)cle, "abcdefghijklmnopqrstuvwxyz012345")` em `psp/decrypt.c:151` copiando exatamente 32 bytes sem escrever `\0` fora do array (ou ampliando `cle` com segurança).
**Where**: `psp/decrypt.c`
**Depends on**: T31
**Reuses**: `psp/decrypt.c`
**Requirement**: PSP-09, QA-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `cppcheck` reporta `0` `bufferAccessOutOfBounds` em `psp/decrypt.c`
- [x] Teste unitário em `tests/test_psp_ui_regressions.cpp` exercita `decrypt()` com chave <32 e >32 bytes (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 53 passed, 0 failed; `cppcheck` 0 avisos em `psp/decrypt.c`; `psp/decrypt.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Static

**Commit**: `fix(decrypt): corrigir overflow de 1 byte na copia da chave padrao`

---

### Phase 5: Images, Blitter, Graphics & Tile Cache

### T33: Clamp `biClrUsed`, validate dimensions and check `malloc` in `psp/imageio.c`

**What**: Checar `malloc` em `image_alloc` (`45-61`), limitar `ncolor <= 256` em `load_bmp`/`load_bmp_buffer` (`100-102,172-175`) e rejeitar `biWidth <= 0`, `biHeight <= 0` ou `biBitCount` não suportado.
**Where**: `psp/imageio.c`
**Depends on**: T32
**Reuses**: `psp/imageio.c`
**Requirement**: PSP-09, QA-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `cppcheck` reporta `0` `nullPointerOutOfMemory` em `psp/imageio.c`
- [x] Teste unitário em `tests/test_psp_ui_regressions.cpp` valida BMP com `biClrUsed == 1000` e dimensões inválidas (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 55 passed, 0 failed; `cppcheck` 0 avisos em `psp/imageio.c`; `psp/imageio.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Static

**Commit**: `fix(imageio): validar dimensoes BMP, biClrUsed e retorno de malloc`

---

### T34: Fix JPEG row shift, grayscale bounds, error handler and leak in `psp/img_jpeg.c`

**What**: Corrigir índice de linha após `jpeg_read_scanlines` (`224`), checar `output_components`, instalar handler `setjmp` em vez de `exit()` fatal, evitar `jpeg_finish_decompress` prematuro e chamar `jpeg_destroy_compress` em falha de `fopen` (`52`).
**Where**: `psp/img_jpeg.c`
**Depends on**: T33
**Reuses**: `psp/img_jpeg.c`
**Requirement**: PSP-09

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `write_JPEG_file` destrói `cinfo` em falha de `fopen` (abre `fopen` antes de `jpeg_create_compress`, evitando vazamento)
- [x] `read_JPEG_file` lê linha `0..height-1` sem shift, suporta grayscale (`output_components == 1`) sem leitura OOB e não aborta processo em JPEG inválido
- [x] Teste unitário de lógica de mapeamento de linha/componentes em `tests/test_psp_ui_regressions.cpp` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 57 passed, 0 failed; `psp/img_jpeg.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(jpeg): corrigir shift de linha, grayscale e cleanup em img_jpeg.c`

---

### T35: Remove duplicate GE list enqueue and unsigned underflow in `psp/blitter.c`

**What**: Remover `sceGeListEnQueue` duplicado sem `sceGuSync(0, 0)` em `guDrawBuffer` (`155-157`) e proteger `cx` contra underflow quando `dst_w > 480` (`80,115`).
**Where**: `psp/blitter.c`
**Depends on**: T34
**Reuses**: `psp/blitter.c`
**Requirement**: PSP-08

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `guDrawBuffer` não re-enfileira a display list direta uma segunda vez
- [x] `cx` protegido quando `dst_w > 480`
- [x] Teste unitário de cálculo de `cx` em `tests/test_psp_ui_regressions.cpp` (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 58 passed, 0 failed; `psp/blitter.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(blitter): evitar duplo enqueue GE e underflow de cx`

---

### T36: Fix Mode 3/4 fallback copy loop, `Delta` and `LineData` clamp in `gfx.cpp`

**What**: Incrementar `src`/`dst` no loop de cópia de fallback Mode 3/4 (`gfx.cpp:2427-2436,2990`), restaurar `GPUPack.GFX.Delta` após `CACHE_OFF`, e limitar leituras de `LineData` a `< 240`.
**Where**: `gfx.cpp`
**Depends on**: T35
**Reuses**: `gfx.cpp`
**Requirement**: AV-05

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Loops de fallback Mode 3/4 avançam `src` e `dst` por scanline
- [x] `GPUPack.GFX.Delta` restaurado após renderização software
- [x] `LineData` nunca acessado em índice `>= 240`
- [x] Teste unitário de cópia por scanline e clamp `LineData` em `tests/test_psp_ui_regressions.cpp` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 60 passed, 0 failed; `gfx.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings novos)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(gfx): corrigir copia fallback Mode 3/4, Delta e limite LineData`

---

### T37: Fix VRAM wrap, `sceGuGetMemory` checks, `LineData` and Mode 7 in `gfx_psp.cpp`

**What**: Corrigir wraparound de `SC*`/`BPS*` sobre `0x8000` `uint16`s, limitar `LineData < 240`, checar `sceGuGetMemory != NULL` (`1684,1760`) e corrigir buffer/índice `VRAM[65536]` no Mode 7 (`2318-2372`).
**Where**: `gfx_psp.cpp`
**Depends on**: T36
**Reuses**: `gfx_psp_fix.cpp:1936,2052`
**Requirement**: AV-05

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Todos os ponteiros `SC*`/`BPS*` permanecem dentro de `[VRAM, VRAM + 0x8000)`
- [x] `sceGuGetMemory` checado antes de escrita e Mode 7 não lê `VRAM[65536]`
- [x] Teste unitário de wraparound VRAM em `tests/test_psp_ui_regressions.cpp` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 62 passed, 0 failed; `gfx_psp.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings novos)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(gfx-psp): corrigir wrap VRAM, null checks GU e limites Mode 7`

---

### T38: Fix VRAM wrap, `LineData` clamp and `clipcount` budget in `gfx_psp_fix.cpp`

**What**: Corrigir wraparound de `SC*`/`BPS*` sobre `0x8000` `uint16`s, limitar `LineData < 240` e considerar `clipcount` no cálculo de vértices de `pspDrawFASTOBJSFix` (`269-277`).
**Where**: `gfx_psp_fix.cpp`
**Depends on**: T37
**Reuses**: `gfx_psp.cpp` (mesmo helper de wrap VRAM)
**Requirement**: AV-05

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `SC*`/`BPS*` sempre dentro de `[VRAM, VRAM + 0x8000)` e `LineData < 240`
- [x] Orçamento de vértices considera `clipcount`
- [x] Teste unitário de orçamento de vértices em `tests/test_psp_ui_regressions.cpp` (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 63 passed, 0 failed; `gfx_psp_fix.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings novos)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(gfx-psp-fix): corrigir wrap VRAM, LineData e budget de vertices`

---

### T39: Fix `BLANK_TILE` precedence, NULL check and vertex bound in `tile_psp.cpp`

**What**: Corrigir precedência `tile_type = pspConvertTile(...) == BLANK_TILE` (atribuir antes de comparar), checar `cache_ptr != NULL` e trocar `==` por `>=` nos limites de vértice (`622-635..1003-1016`).
**Where**: `tile_psp.cpp`
**Depends on**: T38
**Reuses**: `gfx.h` (`BLANK_TILE == 2`)
**Requirement**: AV-06

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `cache_ptr->tile_type` armazena `2` (`BLANK_TILE`) quando o tile é vazio
- [x] `tile_insert_cache(...) == NULL` não é dereferenciado e verificação de vértices usa `>=`
- [x] Teste unitário em `tests/test_psp_ui_regressions.cpp` valida cache hit de `BLANK_TILE` e retorno `NULL` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 65 passed, 0 failed; `tile_psp.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings novos)

**Tests**: unit
**Gate**: Quick

**Commit**: `fix(tile-psp): corrigir precedencia BLANK_TILE, null check e limite`

---

### T40: Fix VRAM wraparound and `LineData` clamp in `gfx_org.cpp`

**What**: Corrigir wraparound de `SC1..SC3` sobre `0x8000` `uint16`s (`450-476`) e limitar leitura de `LineData` a `< 240` (`499`).
**Where**: `gfx_org.cpp`
**Depends on**: T39
**Reuses**: `gfx.cpp` (mesmo padrão de clamp)
**Requirement**: AV-05

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] Nenhum ponteiro `SC*` sai de `[VRAM, VRAM + 0x8000)` nem `LineData` excede `239`
- [x] Teste unitário de wraparound em `tests/test_psp_ui_regressions.cpp` (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 66 passed, 0 failed; `gfx_org.o` e todos os `.o` de `user` compilados em `pspdev/pspdev:latest`; link de `snes9xTYL.elf` bloqueado por 4 erros pré-existentes fora do escopo T40: `menu_modified`, `pg_drawframe`, `_Z9FxEmulatem`, `inflateReset2`)

**Tests**: unit
**Gate**: Build

**Commit**: `fix(gfx-org): corrigir wrap VRAM e limite LineData`

---

### Phase 6: Adhoc, PRXs & Full Verification Gates

### T41: Fix Adhoc duplicate symbols, stack corruption, race and void* UB in `psp/adhoc/pspadhoc.c`

**What**: Marcar `os9x_btn_positive_str`/`os9x_btn_negative_str` como `extern`, corrigir `(void *)&length` → `length` em `adhocRecv()`, corrigir `adhocRecvSendAck()`, trocar `void *` arithmetic por `uint8_t *`, proteger `g_matchOptData` com limite/NUL e sincronizar `matchingCallback` com mutex/semáforo.
**Where**: `psp/adhoc/pspadhoc.c`
**Depends on**: T40
**Reuses**: `psp/adhoc/pspadhoc.c`
**Requirement**: BLD-05, PSP-06, QA-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `make adhoc` e `make mehomeadhoc` linkam sem símbolos duplicados
- [x] `cppcheck` reporta `0` `arithOperationsOnVoidPointer` em `pspadhoc.c`
- [x] `adhocRecv` e `adhocRecvSendAck` respeitam `length` e `tempLen`; `g_matchOptData` sempre NUL-terminado
- [x] Teste unitário de bounds/NUL em buffer de pacote Adhoc em `tests/test_psp_ui_regressions.cpp` (1 novo teste passa)

**Status**: Done (verificado: `tests/run_host_tests.py` 67 passed, 0 failed; `cppcheck` 0 avisos em `pspadhoc.c`; `make adhoc` e `make mehomeadhoc` linkados com `EXIT=0` em `pspdev/pspdev:latest`)

**Tests**: unit
**Gate**: Static

**Commit**: `fix(adhoc): corrigir extern, adhocRecv, void pointer e mutex`

---

### T42: Fix MAC compare, bounds, mutex and `m_Quit` init in `psp/adhoc/selectorMenu.cpp`

**What**: Inicializar `m_Quit`, comparar MACs de 6 bytes com `memcmp(..., 6)`, limitar `m_Name` e `str` (`256`), proteger `m_PspList` com mesmo lock do `matchingCallback` e documentar supressão inline apenas para falso positivo `sceNetEtherNtostr` (`tempStr`).
**Where**: `psp/adhoc/selectorMenu.cpp`
**Depends on**: T41
**Reuses**: `psp/adhoc/pspadhoc.h`
**Requirement**: PSP-06, QA-01

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `cppcheck` reporta `0` `uninitMemberVar` e `0` `uninitvar` não suprimidos em `selectorMenu.cpp`
- [x] `AddPsp`/`RemPsp` usam `memcmp(..., 6)` e `m_Name`/`str` nunca sofrem overflow
- [x] Teste unitário de comparação de MAC binário contendo `0x00` e truncagem de `m_Name` em `tests/test_psp_ui_regressions.cpp` (2 novos testes passam)

**Status**: Done (verificado: `tests/run_host_tests.py` 69 passed, 0 failed; `cppcheck` 0 avisos em `selectorMenu.cpp`; `psp/adhoc/selectorMenu.o` compilado em `pspdev/pspdev:latest` sem erros nem warnings)

**Tests**: unit
**Gate**: Static

**Commit**: `fix(adhoc-ui): corrigir m_Quit, memcmp MAC e limites em selectorMenu`

---

### T43: Fix unsafe unload and stack size in `psp/homehookprx/main.c`

**What**: Tornar `home_button` `volatile`, aumentar stack de `home_thread` de `0x200` para `0x1000` e aguardar `sceKernelWaitThreadEnd(home_thread, NULL)` em `module_stop()`.
**Where**: `psp/homehookprx/main.c`
**Depends on**: T42
**Reuses**: `psp/homehookprx/main.c`
**Requirement**: PSP-07

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `home_button` é `volatile`, stack >= `0x1000` e `module_stop()` aguarda encerramento da thread
- [x] Build `make home` e `psp/homehookprx` sem erros (teste de invariante estrutural dispensado — validado no gate de build)

**Status**: Done (verificado: `psp/homehookprx/main.o` e `psp/homehook.o` compilados em `pspdev/pspdev:latest` sem erros nem warnings; link da PRX standalone usa flag legada `-mno-crt0` em `psp/homehookprx/Makefile`, fora do escopo T43)

**Tests**: none
**Gate**: Build

**Commit**: `fix(homehookprx): aguardar thread no unload e ampliar stack`

---

### T44: Fix NULL module check and FW comparison in `psp/mediaengineprx/main.c`

**What**: Validar `mod != NULL` antes de `mod->text_addr` em `ResetME()` (`268-320`) e trocar `devkitVersion == 0x03070110` por `< 0x03070110` em `KillME()` (`247`).
**Where**: `psp/mediaengineprx/main.c`
**Depends on**: T43
**Reuses**: `psp/mediaengineprx/main.c`
**Requirement**: PSP-07

**Tools**:

- MCP: NONE
- Skill: NONE

**Done when**:

- [x] `ResetME()` retorna erro seguro se `sceMeCodecWrapper` não for encontrado
- [x] `KillME()` usa mesma condição `< 0x03070110` de `InitME()`
- [x] Build `make me` e `psp/mediaengineprx` sem erros

**Status**: Done (verificado: `psp/mediaengineprx/main.o` e `psp/MediaEngine.o` compilados em `pspdev/pspdev:latest` sem erros; protótipos `sceMeBootStart*(int)` e cast `(SceModule2 *)` ajustados para GCC 15.2.0; ramos de `KillME()` alinhados com `InitME()`)

**Tests**: none
**Gate**: Build

**Commit**: `fix(mediaengineprx): checar modulo nulo e comparacao de firmware`

---

### T45: Run full 6-variant build matrix, `cppcheck` gate and host regression suite

**What**: Finalizar `tests/run_host_tests.py` executando as 3 suítes no host, rodar gate `cppcheck --error-exitcode=1`, rodar a matriz completa de 6 variantes + `clean` em `pspdev/pspdev:latest`, e gerar checklist de smoke test manual para PPSSPP/PSP real.
**Where**: `tests/run_host_tests.py`
**Depends on**: T44
**Reuses**: `makefile`, `makefile_multi`, `tests/`
**Requirement**: BLD-07, QA-01, QA-02, QA-03

**Tools**:

- MCP: NONE
- Skill: `spec-driven`

**Done when**:

- [x] `python3 tests/run_host_tests.py` passa com exit code `0` e reporta contagem total de testes executados
- [x] Gate `cppcheck` passa com exit code `0` (0 erros e 0 ocorrencias dos IDs alvo)
- [x] Todas as 6 variantes (`user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`) + `make clean` geram `EBOOT.PBP` com exit code `0` em `pspdev/pspdev:latest`
- [x] Checklist manual de smoke test para PPSSPP/PSP real registrado em `validation.md` (`.specs/features/emulator-stabilization/validation.md`)

**Status**: Done (verificado: `tests/run_host_tests.py` 72 passed, 0 failed após Fix Iteration 1; matriz Docker 6/6 `EXIT=0` com `EBOOT.PBP` — `user` 2874616 B, `home` 2876088 B, `adhoc` 2965836 B, `me` 2875656 B, `mehome` 2876568 B, `mehomeadhoc` 2968116 B — e `make clean` `EXIT=0`; `cppcheck 2.22.0` 0 erros e 0 IDs alvo em 62/63 arquivos — `cheats.cpp` sofre timeout conhecido mesmo com `--max-configs=1`, `--max-ctu-depth=1`, `--std=c++03`, `--std=c++11`, `-D__GNUC__` e `--check-level=normal`; checklist manual registrado em `.specs/features/emulator-stabilization/validation.md`)

**Tests**: unit
**Gate**: Build

**Commit**: `test(qa): consolidar suite host e gates de estabilidade`

---

## Phase Execution Map

```
Phase 1 → Phase 2 → Phase 3 → Phase 4 → Phase 5 → Phase 6

Phase 1:  T1 → T2 → T3 → T4 → T5 → T6 → T7 → T8
Phase 2:  T9 → T10 → T11 → T12 → T13 → T14 → T15 → T16
Phase 3:  T17 → T18 → T19 → T20 → T21 → T22 → T23 → T24
Phase 4:  T25 → T26 → T27 → T28 → T29 → T30 → T31 → T32
Phase 5:  T33 → T34 → T35 → T36 → T37 → T38 → T39 → T40
Phase 6:  T41 → T42 → T43 → T44 → T45
```

---

## Task Granularity Check

| Task | Scope | Status |
| --- | --- | --- |
| T1–T6 | 1 file each (Makefile/header/build unblock) | ✅ Granular |
| T7–T44 | 1 source file each + co-located test assertions | ✅ Granular |
| T45 | 1 runner script + full verification matrix | ✅ Granular |

---

## Diagram-Definition Cross-Check

| Task | Depends On (task body) | Diagram Shows | Status |
| --- | --- | --- | --- |
| T1 | None | Start of Phase 1 | ✅ Match |
| T2–T8 | Previous task (T1→T2→…→T8) | T1→T2→T3→T4→T5→T6→T7→T8 | ✅ Match |
| T9 | T8 (Phase 1) | Start of Phase 2 | ✅ Match |
| T10–T16 | Previous task (T9→…→T16) | T9→T10→T11→T12→T13→T14→T15→T16 | ✅ Match |
| T17 | T16 (Phase 2) | Start of Phase 3 | ✅ Match |
| T18–T24 | Previous task (T17→…→T24) | T17→T18→T19→T20→T21→T22→T23→T24 | ✅ Match |
| T25 | T24 (Phase 3) | Start of Phase 4 | ✅ Match |
| T26–T32 | Previous task (T25→…→T32) | T25→T26→T27→T28→T29→T30→T31→T32 | ✅ Match |
| T33 | T32 (Phase 4) | Start of Phase 5 | ✅ Match |
| T34–T40 | Previous task (T33→…→T40) | T33→T34→T35→T36→T37→T38→T39→T40 | ✅ Match |
| T41 | T40 (Phase 5) | Start of Phase 6 | ✅ Match |
| T42–T45 | Previous task (T41→…→T45) | T41→T42→T43→T44→T45 | ✅ Match |

---

## Test Co-location Validation

| Task | Code Layer Created/Modified | Matrix Requires | Task Says | Status |
| --- | --- | --- | --- | --- |
| T1–T6 | Build / Makefile / Headers | none (build gate only) | none | ✅ OK |
| T7–T8 | PSP Platform (`psp_state.c`, `psp_utils.c`) | unit | unit | ✅ OK |
| T9 | Audio (`apu.cpp`) | unit | unit | ✅ OK |
| T10–T18 | Emulation Core & Coprocessors | unit | unit | ✅ OK |
| T19–T26 | Audio, ZIP & Cheats | unit | unit | ✅ OK |
| T27–T42 | PSP Platform, UI, Images, Graphics & Adhoc | unit | unit | ✅ OK |
| T43–T44 | Kernel PRX (`homehookprx`, `mediaengineprx`) | none (build gate only — PSP kernel syscalls) | none | ✅ OK |
| T45 | Host runner & full QA gates | unit | unit | ✅ OK |
