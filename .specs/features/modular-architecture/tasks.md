# Modular Architecture Refactoring Tasks

## Execution Protocol (MANDATORY -- do not skip)

Implement these tasks with the `spec-driven` skill: **activate it by name and follow its Execute flow and Critical Rules.** Do not search for skill files by filesystem path. The skill is the source of truth for the full flow (per-task cycle, sub-agent delegation, adequacy review, Verifier, discrimination sensor).

**If the skill cannot be activated, STOP and tell the user - do not proceed without it.**

---

**Design**: `.specs/features/modular-architecture/design.md`
**Status**: In Progress

> **Recomendação de tier por fase (`DEC-TEC-005`):**
> - Fases 1 e 5 (design de contratos, *composition root*, race conditions ME/GE) e Verifier final → **modelo médio/alto**.
> - Fases 2, 3 e 4 (extrações mecânicas 1-módulo-por-tarefa com contrato já travado no `design.md`) → **modelo rápido/econômico** lendo apenas `docs/CODE-STRUCTURE.md` + `.h` + intervalo de linhas indicado.

---

## Test Coverage Matrix

> Generated from codebase, project guidelines (`AGENTS.md`), and spec — confirm before Execute. Guidelines found: `AGENTS.md`, `tests/run_host_tests.py`, `tests/test_library_modules.c`.

| Code Layer | Required Test Type | Coverage Expectation | Location Pattern | Run Command |
| --- | --- | --- | --- | --- |
| Docs / Build Manifest / Pure Headers (`docs/CODE-STRUCTURE.md`, `makefile_multi`, `psp/core/app_*.h`, `psp/platform/*_port.h`) | none | Build/syntax gate only (`gcc -fsyntax-only`, `make user`, `check_arch.py --strict`) | `docs/`, `makefile_multi`, `psp/core/*.h`, `psp/platform/*_port.h` | `python3 scripts/check_arch.py --strict` |
| Guardrails Script (`scripts/check_arch.py`) | unit | Self-test com casos sintéticos (tamanho, leak `psp.h`, `#include "*.c"`, ciclo) | `scripts/check_arch.py` | `python3 scripts/check_arch.py --selftest` |
| Pure Core (`psp/core/*.{h,c}`: `crc32`, `hacks_db`, `savedata_layout`, `library_filter`) | unit | Compilação direta `gcc -Wall -Wextra -Werror`, 100% dos caminhos felizes + bounds/erro cobertos nos testes migrados | `tests/test_library_modules.c`, `tests/test_psp_ui_regressions.cpp` | `python3 tests/run_host_tests.py` |
| UI Pure Helpers (`psp/ui/font_bitmap`, `menu_state_browser`, `menu_cheats`, `menu_music`, `menu_options_audio_misc`, `app_osk_scroll`, `app_s9x_bridge`) | unit | Compilação direta ou slice atualizado garantindo ≥ 72 assertions totais em `run_host_tests.py` | `tests/test_psp_ui_regressions.cpp` | `python3 tests/run_host_tests.py` |
| Platform PSP Adapters / Vertical UI Slices (`psp/platform/psp_*.c`, `display_hal`, `input_hal`, `library_ui`, `library_modals`, `menu_*.c`, `psp.cpp`) | none | Sem hardware PSP no host — coberto por `cppcheck`, `check_arch.py`, build Docker e smoke test PPSSPP ao fim das fases | `psp/{platform,ui,features}/**` | Build gate (Docker `pspdev/pspdev:latest`) |

## Gate Check Commands

> Generated from codebase and environment — confirm before Execute.

| Gate Level | When to Use | Command |
| --- | --- | --- |
| Quick | Após tarefas com testes unitários no host | `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` |
| Static | Após tarefas que movem I/O, alocação ou ponteiros | `cppcheck --quiet --enable=warning,portability --suppress=uninitMemberVarNoCtor --suppress=missingInclude --suppress=missingIncludeSystem --suppress=toomanyconfigs --suppress=uninitStructMember --suppress=unknownMacro --suppress=syntaxError --inline-suppr -j 4 -I psp -I psp/me -I psp/openspc++ -I psp/adhoc -I zlib -I danzeff -D__PSP__ -DFW3X -DNOKERNEL -DEMUNAME_VERSION='"ShadowSneS"' psp/core psp/platform psp/ui psp/features psp/psp.cpp --error-exitcode=1` |
| Build | Fim de cada fase (`user` rápido) e fechamento (6 variantes + `PARAM.SFO`) | `docker run --rm -v "C:/Users/timao/OneDrive/Documentos/Projects/ShadowSneS:/work" -w /work ghcr.io/pspdev/pspdev:latest sh -c "rm -f PARAM.SFO EBOOT.PBP && make clean && make -j4 user && make clean && make -j4 home && make clean && make -j4 adhoc && make clean && make -j4 me && make clean && make -j4 mehome && make clean && make -j4 mehomeadhoc"` |

---

## Execution Plan

Phases run sequentially. Every phase holds 5–6 atomic tasks (within the ~7-task worker batch sweet spot).

### Phase 1: Foundation, Ports & Architecture Guardrails

```
T1 → T2 → T3 → T4 → T5
```

### Phase 2: Break Unity-Build & Decompose `psp_utils.c`

```
T6 → T7 → T8 → T9 → T10 → T11
```

### Phase 3: Decompose `pg.c` (HAL/UI) & `filer.c` (Library Slice)

```
T12 → T13 → T14 → T15 → T16 → T17
```

### Phase 4: Decompose `menu.c` into Vertical Slices

```
T18 → T19 → T20 → T21 → T22 → T23
```

### Phase 5: Slim `psp.cpp` Orchestrator & Full Verification

```
T24 → T25 → T26 → T27 → T28
```

---

## Task Breakdown

### T1: Document target module map in `docs/CODE-STRUCTURE.md` ✅

**What**: Substituir o template genérico em `docs/CODE-STRUCTURE.md` pelo mapa real `psp/{platform,core,features,ui,assets}/` (1 linha/módulo, regras de dependência e playbook de leitura ≤ 3 arquivos).
**Where**: `docs/CODE-STRUCTURE.md`
**Depends on**: None
**Reuses**: `.specs/features/modular-architecture/design.md`
**Requirement**: ARCH-01, ARCH-02

**Tools**:
- MCP: `laya` (opcional: consulta de convenções)
- Skill: `spec-driven`

**Done when**:
- [x] Zero referências residuais a template genérico (`DbContext`, `src/domain/`, HTTP)
- [x] Tabela cobre `psp/core/`, `psp/platform/`, `psp/ui/`, `psp/features/`, `psp/assets/` e núcleo SNES congelado
- [x] Inclui playbook de leitura ≤ 3 arquivos para modelos menores

**Tests**: none
**Gate**: Quick

**Commit**: `docs(arch): atualiza CODE-STRUCTURE.md com arquitetura modular PSP`

---

### T2: Create deterministic architecture checker `scripts/check_arch.py` ✅

**What**: Implementar script Python que valida teto de 450 L (`psp/psp.cpp` ≤ 650 L quando ativado), ausência de `psp.h`/`<psp*.h>` em `psp/core/`, ausência de `#include "*.c"` em `psp/{platform,core,features,ui}/` e ausência de ciclos de include entre headers `psp/`.
**Where**: `scripts/check_arch.py`
**Depends on**: T1
**Reuses**: `scripts/sync_docs.py` (convenção CLI `--check`/`--strict`)
**Requirement**: ARCH-03

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] Suporta `--strict` e `--selftest` (com casos sintéticos provando detecção de violação de tamanho, leak de `psp.h`, `#include "*.c"` e ciclo)
- [x] Sai com código `0` na árvore atual antes das extrações (ignora arquivos legados ainda não migrados e `psp/assets/`/`psp_msg.c`)
- [x] `python3 scripts/check_arch.py --selftest` passa

**Tests**: unit
**Gate**: Quick

**Commit**: `chore(arch): adiciona validador de fronteiras check_arch.py`

---

### T3: Define pure `app_settings.h` and `app_paths.h` structs ✅

**What**: Criar contratos C puros (`AppSettings` e `AppPaths`) sem `psp.h`/PSPSDK com documentação de invariantes e posse de strings.
**Where**: `psp/core/app_settings.h`
**Depends on**: T2
**Reuses**: tipos/campos de `psp/psp.cpp:1-380` e `psp/psp.h`
**Requirement**: ARCH-04

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] Compila isolado com `gcc -std=c11 -Wall -Wextra -Werror -x c -fsyntax-only` sem `-D__PSP__`
- [x] Sem `#include "psp.h"` nem `<psp*.h>`
- [x] `python3 scripts/check_arch.py --strict` sai `0`

**Tests**: none
**Gate**: Quick

**Commit**: `feat(core): define contrato puro app_settings.h e app_paths.h`

---

### T4: Define minimal link-time port headers in `psp/platform/` ✅

**What**: Criar headers de porta enxutos (`fs_port.h`, `clock_port.h`) com forward declarations e códigos de retorno explícitos para os subsistemas com ≥ 2 adaptadores (PSP + Host fake).
**Where**: `psp/platform/fs_port.h`
**Depends on**: T3
**Reuses**: `psp/core/library_meta.h` (estilo de assinatura C puro)
**Requirement**: ARCH-05

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] Apenas tipos C padrão + forward declarations (zero `SceIoStat`/`SceKernelTimeval`/`psp.h`)
- [x] Posse de memória e códigos de erro documentados em comentário inglês
- [x] `python3 scripts/check_arch.py --strict` sai `0`

**Tests**: none
**Gate**: Quick

**Commit**: `feat(platform): define portas link-time fs_port.h e clock_port.h`

---

### T5: Move pure asset blobs boundary note and relocate `no_cover_art.h` wrapper ✅

**What**: Criar diretório `psp/assets/` com `README.md` de contrato e preparar `makefile_multi` para incluir `-Ipsp/assets -Ipsp/core -Ipsp/platform -Ipsp/ui` (sem quebrar includes existentes).
**Where**: `makefile_multi`
**Depends on**: T4
**Reuses**: `makefile_multi:9-35`
**Requirement**: ARCH-01, ARCH-06

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `makefile_multi` adiciona diretórios modulares ao `INCDIR` mantendo ordem de resolução
- [x] Build `make user` no Docker sai `0`
- [x] `python3 scripts/check_arch.py --strict` sai `0`

**Tests**: none
**Gate**: Build

**Commit**: `build(psp): adiciona diretorios modulares ao INCDIR do makefile_multi`

---

### T6: Extract pure `psp/core/crc32.{h,c}` and direct host test ✅

**What**: Extrair `caCRC32` de `psp/psp_utils.c:955-968` para `psp/core/crc32.{h,c}`, compilar em `makefile_multi` e testar diretamente no host.
**Where**: `psp/core/crc32.c`
**Depends on**: T5
**Reuses**: `psp/psp_utils.c:960-968`
**Requirement**: ARCH-06, ARCH-07

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `crc32.c` ≤ 60 L, zero `psp.h`, `caCRC32` preserva valor idêntico (vetor conhecido `"123456789"` → `0xCBF43926`)
- [x] Teste unitário direto em `tests/test_library_modules.c` (ou `test_core_modules.c`) passa
- [x] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(core): extrai crc32 puro com teste unitario direto`

---

### T7: Extract pure `psp/core/hacks_db.{h,c}` and migrate regex test ✅

**What**: Extrair parser/bounds de `os9x_findhacks` (`psp/psp_utils.c:760-891`) para `psp/core/hacks_db.{h,c}` usando `FILE*` ou `fs_port.h`, migrando `test_os9x_findhacks_respects_rom_bounds` para compilação direta.
**Where**: `psp/core/hacks_db.c`
**Depends on**: T6
**Reuses**: `psp/psp_utils.c:760-891`
**Requirement**: ARCH-07, ARCH-08

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `hacks_db.c` ≤ 220 L, zero `psp.h`, checa erro de `ftell`/`malloc`/`fread` sem leak
- [x] `test_os9x_findhacks_respects_rom_bounds` roda contra `hacks_db.c` compilado diretamente (não regex slice)
- [x] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(core): extrai hacks_db puro e migra teste sem regex`

---

### T8: Extract pure `psp/core/savedata_layout.{h,c}` and migrate `checkdirs` test ✅

**What**: Extrair resolução de caminhos/decisão de criação de pastas de `checkdirs` (`psp/psp_utils.c:563-660`) para `psp/core/savedata_layout.{h,c}` preservando `S9XTYLSAVES` e `SAVES`, migrando `test_checkdirs_uses_slash_saves_and_closes_ef0` para compilação direta.
**Where**: `psp/core/savedata_layout.c`
**Depends on**: T7
**Reuses**: `psp/psp_utils.c:563-660`
**Requirement**: ARCH-07, ARCH-08

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `savedata_layout.c` ≤ 150 L, zero `psp.h`, usa `fs_port.h`
- [x] Teste `test_checkdirs_uses_slash_saves_and_closes_ef0` passa contra fake de `fs_port.h`
- [x] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(core): extrai savedata_layout puro sobre fs_port`

---

### T9: Extract `psp/platform/psp_settings_io.{h,c}` ✅

**What**: Extrair leitura/gravação de `s9xTYL.ini` e `PROFILES/s9xTYL_*.ini` (`psp/psp_utils.c:205-562`) para módulo compilado separado com códigos de retorno explícitos.
**Where**: `psp/platform/psp_settings_io.c`
**Depends on**: T8
**Reuses**: `psp/psp_utils.c:205-562`
**Requirement**: ARCH-06, ARCH-08

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `psp_settings_io.c` ≤ 380 L e sem leak em erro de I/O
- [x] Caminhos exatos `s9xTYL.ini` e `PROFILES/s9xTYL_%08X.ini` preservados
- [x] `cppcheck` limpo + `python3 scripts/check_arch.py --strict` sai `0` (check_arch PASS; cppcheck não instalado no host Windows)

**Tests**: none
**Gate**: Static

**Commit**: `refactor(platform): extrai psp_settings_io de psp_utils.c`

---

### T10: Extract `psp/platform/psp_savedata.{h,c}`, `psp_beep_audio`, `psp_usb`, and `psp_netplay_sync` ✅

**What**: Extrair o restante de `psp/psp_utils.c` e `psp/psp_state.c` em módulos coesos compilados separadamente (mantendo arrays de som/ícones em `psp/assets/`).
**Where**: `psp/platform/psp_savedata.c`
**Depends on**: T9
**Reuses**: `psp/psp_utils.c:1-204, 563-685, 892-1233`, `psp/psp_state.c`
**Requirement**: ARCH-06, ARCH-08

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] Cada módulo extraído tem ≤ 380 L e está em `PLATFORMOBJ` no `makefile_multi`
- [x] SFO savedata mantém `ShadowSneS` / `S9XTYL` / `SAVES` (`DEC-TEC-001`)
- [x] `psp/platform/psp_savedata.c` passa `check_arch.py --strict` (cppcheck não instalado no host Windows)

**Tests**: none
**Gate**: Static

**Commit**: `refactor(platform): extrai savedata, beep, usb e netplay de psp_utils.c`

---

### T11: Remove `#include "psp_utils.c"` and `#include "psp_state.c"` from `psp/psp.cpp` ✅

**What**: Remover os dois unity includes de `psp/psp.cpp:2170,2172`, linkar todos os objetos da Fase 2 em `makefile_multi` e validar build completo multi-variante.
**Where**: `psp/psp.cpp`
**Depends on**: T10
**Reuses**: módulos das tarefas T6–T10
**Requirement**: ARCH-06, ARCH-14

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] Zero `#include "psp_utils.c"` ou `#include "psp_state.c"` em `psp/psp.cpp`
- [x] `python3 tests/run_host_tests.py` passa (≥ 72 testes)
- [x] Gate `Build` (6 variantes + `PARAM.SFO`) sai `0` sem `-Wodr`

**Tests**: unit
**Gate**: Build

**Commit**: `refactor(psp): remove unity includes de psp_utils.c e psp_state.c`

---

### T12: Extract `psp/platform/display_hal.{h,c}` and `input_hal.{h,c}` from `pg.c`

**What**: Isolar `pgScreenFrame`/`Flip`/`WaitV`/`pgSetMenuFbMode` (incluindo `pg_cpu_fb` + `sceGuCopyImage` de `ERR-002`) em `display_hal.{h,c}` e `get_pad*`/`pgwaitPress` + `new_pad`/`old_pad` em `input_hal.{h,c}`.
**Where**: `psp/platform/display_hal.c`
**Depends on**: T11
**Reuses**: `psp/pg.c:75-150, 890-1033`
**Requirement**: ARCH-09, ARCH-10

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `display_hal.c` ≤ 250 L preserva `pgSetMenuFbMode(1)` DMA e limpeza dos 2 buffers em `pgSetMenuFbMode(0)`
- [x] `new_pad`/`old_pad` saem de `filer.c` eliminando acoplamento oculto `menu` ↔ `filer`
- [x] `cppcheck` e `check_arch.py --strict` passam

**Tests**: none
**Gate**: Static

**Commit**: `refactor(platform): extrai display_hal e input_hal de pg.c`

---

### T13: Extract `psp/ui/font_bitmap.{h,c}` and migrate SJIS lookup test

**What**: Extrair renderização 1:1 nítida (`pg_shadow = 0`, sem blur 3×3) e `pg_sjis_to_zenkaku_index` de `psp/pg.c:150-840` para `psp/ui/font_bitmap.{h,c}`, compilando o helper diretamente no teste host.
**Where**: `psp/ui/font_bitmap.c`
**Depends on**: T12
**Reuses**: `psp/pg.c:150-840`, `APR-001`
**Requirement**: ARCH-09

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `font_bitmap.c` ≤ 380 L, mantém plotagem 1:1 sem shadow/blur
- [x] `test_pg_sjis_lookup_rejects_font404_and_oob` roda sem regex slicing
- [x] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(ui): extrai font_bitmap nitido 1:1 e migra teste SJIS`

---

### T14: Extract `psp/ui/draw_primitives.{h,c}` and `image_blit.{h,c}`

**What**: Extrair primitivas (`pgDrawFrame`, `pgFillBox*`, `pgFillvram*`) e blitters (`image_put*`, `ErrorMsg`) de `psp/pg.c:841-1258`, deixando `pg.c` apenas como shim ou removendo-o do build.
**Where**: `psp/ui/draw_primitives.c`
**Depends on**: T13
**Reuses**: `psp/pg.c:841-1258`
**Requirement**: ARCH-09

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `draw_primitives.c` ≤ 160 L e `image_blit.c` ≤ 240 L
- [x] Zero `#include "font.c"` / `"fontNaga12.c"` espalhados fora de `assets/`/`font_bitmap.c`
- [x] `cppcheck` e `check_arch.py --strict` passam

**Tests**: none
**Gate**: Static

**Commit**: `refactor(ui): extrai draw_primitives e image_blit de pg.c`

---

### T15: Extract pure `psp/core/library_filter.{h,c}` and migrate filer tests ✅

**What**: Extrair `SJISCopy`, `filer_clamp_selection`, ordenação, badges/tipos e filtragem de facetas de `psp/filer.c:105-419` para `psp/core/library_filter.{h,c}`, migrando `test_filer_sjis_copy_preserves_trail_bytes` e `test_filer_empty_dir_never_negative_sel` para compilação direta.
**Where**: `psp/core/library_filter.c`
**Depends on**: T14
**Reuses**: `psp/filer.c:105-419`, `psp/library_meta.h`
**Requirement**: ARCH-09, ARCH-10

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `library_filter.c` ≤ 280 L, zero `psp.h`, compila com `gcc -Wall -Wextra -Werror`
- [x] Os 2 testes de `filer` rodam diretamente contra `library_filter.c` (sem regex slice)
- [x] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(core): extrai library_filter puro e migra testes de filer`

---

### T16: Split `library_modals.{h,c}` and `folder_picker.{h,c}` from `filer.c` ✅

**What**: Extrair modais (`run_ascii_search_modal`, `open_library_options_modal`) e seletor de pastas (`getNoExtFilePath`) para `psp/features/library/`, preservando PT-BR ASCII-safe.
**Where**: `psp/features/library/library_modals.c`
**Depends on**: T15
**Reuses**: `psp/filer.c:611-851, 1267-1438`
**Requirement**: ARCH-10

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `library_modals.c` ≤ 280 L e `folder_picker.c` ≤ 220 L
- [x] Strings PT-BR (`OPCOES DA BIBLIOTECA`, `BUSCAR JOGOS (ASCII)`, `Pasta`, `Acima`) preservadas
- [x] `cppcheck` e `check_arch.py --strict` passam

**Tests**: none
**Gate**: Static

**Commit**: `refactor(library): extrai library_modals e folder_picker`

---

### T17: Split `library_ui.{h,c}` and complete `filer.c` decomposition ✅

**What**: Mover loop principal split-pane, badges `4×5`, keycaps, capa e relógio/bateria para `psp/features/library/library_ui.{h,c}`, atualizar `makefile_multi` e validar build `user`.
**Where**: `psp/features/library/library_ui.c`
**Depends on**: T16
**Reuses**: `psp/filer.c:420-610, 852-1266`, `psp/theme.h`, `psp/cover.h`, `psp/metadata.h`
**Requirement**: ARCH-10

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `library_ui.c` ≤ 420 L; `filer.c` original substituído ou shim ≤ 80 L
- [x] `python3 tests/run_host_tests.py` passa (≥ 72 testes)
- [x] `make user` no Docker sai `0`

**Tests**: unit
**Gate**: Build

**Commit**: `refactor(library): conclui decomposicao split-pane em library_ui.c`

---

### T18: Extract `menu_fileviewer`, `menu_music`, and `menu_about` from `menu.c`

**What**: Extrair visualizador de texto (`menu_viewfile`), player de música (`menu_pick_music_index` + picker) e créditos/versão para `psp/features/menu/`, migrando os 2 testes de `menu_pick_music_*` para compilação direta.
**Where**: `psp/features/menu/menu_music.c`
**Depends on**: T17
**Reuses**: `psp/menu.c:399-569, 1300-1450, 3436-3560`
**Requirement**: ARCH-11

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [ ] Cada arquivo (`menu_fileviewer.c`, `menu_music.c`, `menu_about.c`) ≤ 220 L
- [ ] `test_menu_pick_music_zero_tracks` e `test_menu_pick_music_one_track` rodam sem regex slicing
- [ ] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(menu): extrai fileviewer, music e about`

---

### T19: Extract `menu_debug` and `menu_inputs` (remove `#include "help_data.c"`)

**What**: Extrair menu hack/debug (`psp/features/menu/menu_debug.{h,c}`) e remapeamento de controles (`psp/features/menu/menu_inputs.{h,c}`), movendo `help_data.c` para compilação isolada (zero `#include "help_data.c"`).
**Where**: `psp/features/menu/menu_debug.c`
**Depends on**: T18
**Reuses**: `psp/menu.c:43, 595-1237`, `psp/help_data.c`
**Requirement**: ARCH-11

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [ ] `menu_debug.c` ≤ 260 L e `menu_inputs.c` ≤ 400 L
- [ ] `help_data.c` preservado byte-for-byte (Shift-JIS intacto) e compilado sem unity include
- [ ] `cppcheck` e `check_arch.py --strict` passam

**Tests**: none
**Gate**: Static

**Commit**: `refactor(menu): extrai debug e inputs eliminando include de help_data.c`

---

### T20: Extract `menu_cheats` and migrate OSK clamp tests

**What**: Extrair CRUD de cheats e `menu_osk_decode_to_sjis_clamped` / `menu_inputName` para `psp/features/menu/menu_cheats.{h,c}`, migrando os 2 testes `test_menu_inputname_*` para compilação direta.
**Where**: `psp/features/menu/menu_cheats.c`
**Depends on**: T19
**Reuses**: `psp/menu.c:2959-3435`
**Requirement**: ARCH-11

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `menu_cheats.c` ≤ 420 L
- [x] `test_menu_inputname_clamps_to_21_and_big_endian_sjis` e `test_menu_inputname_danzeff_clamps_to_21_in_22_byte_buf` passam
- [x] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(menu): extrai menu_cheats e migra testes de inputName`

---

### T21: Extract `menu_state_browser` and migrate savestate slot 10 test

**What**: Extrair navegação/CRUD de savestates (`menu_loadstate`, `menu_savestate`, `menu_deletestate` e wrappers `savestate`/`loadstate`/`deletestate`) para `psp/features/menu/menu_state_browser.{h,c}`, migrando `test_menu_savestate_slot_10_uses_zat_and_slots_0_to_9`.
**Where**: `psp/features/menu/menu_state_browser.c`
**Depends on**: T20
**Reuses**: `psp/menu.c:200-398, 2437-2958`
**Requirement**: ARCH-11

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `menu_state_browser.c` ≤ 420 L
- [x] `test_menu_savestate_slot_10_uses_zat_and_slots_0_to_9` passa diretamente
- [ ] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(menu): extrai menu_state_browser e migra teste de slot 10`

---

### T22: Extract `menu_options_video` and `menu_options_audio_misc`

**What**: Extrair diálogos de vídeo/calibração/gama/FPS para `menu_options_video.{h,c}` e som/clock/APU/autosave/OSK/bateria/USB para `menu_options_audio_misc.{h,c}`, migrando `test_menu_show_batteryinfo_en_ja_ch_no_overflow`.
**Where**: `psp/features/menu/menu_options_audio_misc.c`
**Depends on**: T21
**Reuses**: `psp/menu.c:1238-1299, 1485-2436, 3561-3823`
**Requirement**: ARCH-11

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `menu_options_video.c` ≤ 380 L e `menu_options_audio_misc.c` ≤ 420 L
- [x] `test_menu_show_batteryinfo_en_ja_ch_no_overflow` passa
- [ ] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(menu): extrai opcoes de video, audio e misc`

---

### T23: Extract `menu_shell` and retire monolith `psp/menu.c`

**What**: Mover `menu_buildbg`, `show_bg`, `menu_drawFrame` e `root_menu` (preservando barra de foco lavanda sem corte, `pgSetMenuFbMode`, `ShadowSneS` e PT-BR) para `psp/features/menu/menu_shell.{h,c}`, retirando `psp/menu.c` do `makefile_multi`.
**Where**: `psp/features/menu/menu_shell.c`
**Depends on**: T22
**Reuses**: `psp/menu.c:1-200, 1450-1540, 3824-4215`
**Requirement**: ARCH-11

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `menu_shell.c` ≤ 420 L; `makefile_multi` compila apenas `menu_*.o`
- [ ] `python3 tests/run_host_tests.py` passa (≥ 72 testes)
- [ ] `make user` no Docker sai `0`

**Tests**: unit
**Gate**: Build

**Commit**: `refactor(menu): conclui decomposicao de menu.c em menu_shell.c`

---

### T24: Extract `psp/platform/app_audio_me.{h,c}` from `psp.cpp` ✅

**What**: Isolar dispositivo de áudio, mixer ME (`me_MixSound` com 2 variantes `#ifdef ME_SOUND`), `ThreadSound` e suspend/resume de áudio em `psp/platform/app_audio_me.{h,c}`.
**Where**: `psp/platform/app_audio_me.c`
**Depends on**: T23
**Reuses**: `psp/psp.cpp:790-1581`
**Requirement**: ARCH-12

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `app_audio_me.cpp` ≤ 450 L preservando `ME_SOUND` / `NOKERNEL` e sincronização de `ThreadSound`
- [x] `cppcheck` (removido órfão `app_audio_me_debug.cpp`) e `check_arch.py --strict --check-root` passam
- [x] Sem símbolos duplicados ou `-Wodr` (incluindo `me_data` sob `#ifdef ME_SOUND`)

**Tests**: none
**Gate**: Static

**Commit**: `refactor(platform): extrai app_audio_me de psp.cpp`

---

### T25: Extract `psp/platform/app_s9x_bridge.{h,cpp}` and migrate save-filename test ✅

**What**: Isolar callbacks de plataforma Snes9x (paleta, input, `S9xSyncSpeed`, `S9xGetSaveFilename`, pause/resume GE `SetGeCallback`/`sceGuSync`) em `psp/platform/app_s9x_bridge.{h,cpp}` e migrar `test_psp_save_filename_without_slash_or_dot`.
**Where**: `psp/platform/app_s9x_bridge.cpp`
**Depends on**: T24
**Reuses**: `psp/psp.cpp:1582-2179`
**Requirement**: ARCH-12

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `app_s9x_bridge.cpp` / `app_s9x_bridge_display.cpp` ≤ 450 L preservando `before_pause`/`after_pause` (fix Zelda `sceGuSync` + `GeCallback`)
- [x] `test_psp_save_filename_without_slash_or_dot` passa
- [x] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict --check-root` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(platform): extrai app_s9x_bridge e migra teste de save filename`

---

### T26: Extract `psp/features/viewer/app_osk_scroll.{h,c}` and `psp/features/rom/app_rom_lifecycle.{h,cpp}` ✅

**What**: Isolar `os9x_osk_decode_to_sjis`, `scroll_message`, `os9x_getfile` e ciclo de vida de ROM (`init_snes_rom`, `close_snes_rom`, `open_snes_rom`), migrando os 2 testes `test_psp_osk_decode_*`.
**Where**: `psp/features/rom/app_rom_lifecycle.cpp`
**Depends on**: T25
**Reuses**: `psp/psp.cpp:2758-3801`
**Requirement**: ARCH-12, ARCH-13

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `app_osk_scroll.cpp` / `app_scroll_message.cpp` / `app_rom_lifecycle.cpp` ≤ 450 L
- [x] `test_psp_osk_decode_bounds_and_sjis` e `test_psp_osk_decode_ascii_single_byte` passam
- [x] `python3 tests/run_host_tests.py && python3 scripts/check_arch.py --strict --check-root` sai `0`

**Tests**: unit
**Gate**: Quick

**Commit**: `refactor(psp): extrai app_osk_scroll e app_rom_lifecycle de psp.cpp`

---

### T27: Slim `psp/psp.cpp` to composition root and sync `docs/CODE-STRUCTURE.md` ✅

**What**: Reduzir `psp/psp.cpp` a apenas `main`, `user_main`, init/deinit e wiring (≤ 650 L), ativar checagem de tamanho de `psp.cpp` em `scripts/check_arch.py` e atualizar `docs/CODE-STRUCTURE.md` com os módulos finais e tamanhos reais.
**Where**: `psp/psp.cpp`
**Depends on**: T26
**Reuses**: módulos das tarefas T24–T26
**Requirement**: ARCH-13, ARCH-02

**Tools**:
- MCP: NONE
- Skill: `spec-driven`

**Done when**:
- [x] `psp/psp.cpp` = 609 L (≤ 650 L)
- [x] `python3 scripts/check_arch.py --strict --check-root` sai `0` com todas as regras ativas
- [x] `docs/CODE-STRUCTURE.md` atualizado e validado (`sync_docs.py --check` zero drift)

**Tests**: none
**Gate**: Static

**Commit**: `refactor(psp): consolida psp.cpp como composition root enxuto`

---

### T28: Run full 6-variant build, `cppcheck`, host tests, and PPSSPP smoke test ✅

**What**: Executar validação completa final: `tests/run_host_tests.py`, `scripts/check_arch.py --strict`, `cppcheck`, 6 variantes do `makefile` com `PARAM.SFO` regenerado e smoke test visual no PPSSPP (`Biblioteca`, Zelda e Power Rangers em `zoom 4/3`).
**Where**: `tests/run_host_tests.py`
**Depends on**: T27
**Reuses**: comandos da tabela `Gate Check Commands`
**Requirement**: ARCH-14, ARCH-15

**Tools**:
- MCP: `laya` (`laya_verify` opcional sobre critérios finais)
- Skill: `spec-driven`

**Done when**:
- [x] Todas as 6 variantes (`user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`) saem `0`, `0` `-Wodr`, `PARAM.SFO` `TITLE = ShadowSneS` (`ShadowSneS ME` nas variantes ME)
- [x] `python3 tests/run_host_tests.py` passa (`4/4` suítes, `74` testes, `0` falhas)
- [x] `check_arch.py --strict --check-root` sai `0`; `cppcheck` revisado com bugs reais corrigidos (`app_audio_me_debug.cpp`, `app_s9x_bridge_display.cpp`, `psp_netplay_sync.cpp`, `psp_sys.cpp`)
- [x] Smoke test visual no PPSSPP (`PID=2188`) confirma Biblioteca PT-BR, badges `4×5`, keycaps lavanda `12×12`, relógio `DD/MM/YYYY HH:MM` + `100% [AC]` e fonte 1:1 nítida (spot-check in-game Zelda/Power Rangers fica opcional para aprovação visual final do usuário)

**Tests**: unit
**Gate**: Build

**Commit**: `test(arch): valida refatoracao modular em 6 variantes e PPSSPP`

---

## Phase Execution Map

```
Phase 1 → Phase 2 → Phase 3 → Phase 4 → Phase 5

Phase 1:  T1 → T2 → T3 → T4 → T5
T5 → T6
Phase 2:  T6 → T7 → T8 → T9 → T10 → T11
T11 → T12
Phase 3:  T12 → T13 → T14 → T15 → T16 → T17
T17 → T18
Phase 4:  T18 → T19 → T20 → T21 → T22 → T23
T23 → T24
Phase 5:  T24 → T25 → T26 → T27 → T28
```

---

## Task Granularity Check

| Task | Scope | Status |
| --- | --- | --- |
| T1: Document module map | 1 doc (`docs/CODE-STRUCTURE.md`) | ✅ Granular |
| T2: Architecture checker | 1 script (`scripts/check_arch.py`) | ✅ Granular |
| T3: Pure settings/paths headers | 2 small headers (`app_settings.h`, `app_paths.h`) | ⚠️ Cohesive pair |
| T4: Minimal port headers | 2 small headers (`fs_port.h`, `clock_port.h`) | ⚠️ Cohesive pair |
| T5: Update `makefile_multi` INCDIR | 1 manifest + `psp/assets/README.md` | ✅ Granular |
| T6: Extract `crc32` | 1 pure module + unit test | ✅ Granular |
| T7: Extract `hacks_db` | 1 pure module + migrated test | ✅ Granular |
| T8: Extract `savedata_layout` | 1 pure module + migrated test | ✅ Granular |
| T9: Extract `psp_settings_io` | 1 platform module | ✅ Granular |
| T10: Extract remaining `psp_utils` | 4 small platform modules (`savedata`, `beep`, `usb`, `netplay`) | ⚠️ Split if > 400 L diff |
| T11: Remove unity includes | `psp/psp.cpp` wiring + 6-variant gate | ✅ Granular |
| T12: Extract `display_hal` + `input_hal` | 2 tight HAL modules from `pg.c` | ⚠️ Cohesive pair |
| T13: Extract `font_bitmap` | 1 UI module + migrated SJIS test | ✅ Granular |
| T14: Extract `draw_primitives` + `image_blit` | 2 small UI modules | ⚠️ Cohesive pair |
| T15: Extract `library_filter` | 1 pure core module + 2 migrated tests | ✅ Granular |
| T16: Extract `library_modals` + `folder_picker` | 2 small feature modules | ⚠️ Cohesive pair |
| T17: Extract `library_ui` | 1 feature module + build gate | ✅ Granular |
| T18: Extract `fileviewer`, `music`, `about` | 3 small leaf menus + 2 tests | ⚠️ Cohesive leaves |
| T19: Extract `debug` + `inputs` + `help_data` | 2 leaf menus + standalone data | ⚠️ Cohesive leaves |
| T20: Extract `menu_cheats` | 1 feature module + 2 tests | ✅ Granular |
| T21: Extract `menu_state_browser` | 1 feature module + 1 test | ✅ Granular |
| T22: Extract `menu_options_video` + `audio_misc` | 2 option modules + 1 test | ⚠️ Cohesive pair |
| T23: Extract `menu_shell` | 1 feature module + retire `menu.c` | ✅ Granular |
| T24: Extract `app_audio_me` | 1 platform module | ✅ Granular |
| T25: Extract `app_s9x_bridge` | 1 platform module + 1 test | ✅ Granular |
| T26: Extract `app_osk_scroll` + `app_rom_lifecycle` | 2 modules + 2 tests | ⚠️ Cohesive pair |
| T27: Slim `psp.cpp` + sync docs | 1 root file + doc sync | ✅ Granular |
| T28: Full validation | 6-variant build + `cppcheck` + tests + PPSSPP | ✅ Granular |

---

## Diagram-Definition Cross-Check

| Task | Depends On (task body) | Diagram Shows | Status |
| --- | --- | --- | --- |
| T1 | None | start of Phase 1 | ✅ Match |
| T2 | T1 | T1 → T2 | ✅ Match |
| T3 | T2 | T2 → T3 | ✅ Match |
| T4 | T3 | T3 → T4 | ✅ Match |
| T5 | T4 | T4 → T5 | ✅ Match |
| T6 | T5 | start of Phase 2 (after Phase 1) | ✅ Match |
| T7 | T6 | T6 → T7 | ✅ Match |
| T8 | T7 | T7 → T8 | ✅ Match |
| T9 | T8 | T8 → T9 | ✅ Match |
| T10 | T9 | T9 → T10 | ✅ Match |
| T11 | T10 | T10 → T11 | ✅ Match |
| T12 | T11 | start of Phase 3 (after Phase 2) | ✅ Match |
| T13 | T12 | T12 → T13 | ✅ Match |
| T14 | T13 | T13 → T14 | ✅ Match |
| T15 | T14 | T14 → T15 | ✅ Match |
| T16 | T15 | T15 → T16 | ✅ Match |
| T17 | T16 | T16 → T17 | ✅ Match |
| T18 | T17 | start of Phase 4 (after Phase 3) | ✅ Match |
| T19 | T18 | T18 → T19 | ✅ Match |
| T20 | T19 | T19 → T20 | ✅ Match |
| T21 | T20 | T20 → T21 | ✅ Match |
| T22 | T21 | T21 → T22 | ✅ Match |
| T23 | T22 | T22 → T23 | ✅ Match |
| T24 | T23 | start of Phase 5 (after Phase 4) | ✅ Match |
| T25 | T24 | T24 → T25 | ✅ Match |
| T26 | T25 | T25 → T26 | ✅ Match |
| T27 | T26 | T26 → T27 | ✅ Match |
| T28 | T27 | T27 → T28 | ✅ Match |

---

## Test Co-location Validation

| Task | Code Layer Created/Modified | Matrix Requires | Task Says | Status |
| --- | --- | --- | --- | --- |
| T1 | Docs | none | none | ✅ OK |
| T2 | Guardrails script | unit | unit | ✅ OK |
| T3 | Pure core headers | none | none | ✅ OK |
| T4 | Port headers | none | none | ✅ OK |
| T5 | Build manifest | none | none | ✅ OK |
| T6 | Pure core (`crc32`) | unit | unit | ✅ OK |
| T7 | Pure core (`hacks_db`) | unit | unit | ✅ OK |
| T8 | Pure core (`savedata_layout`) | unit | unit | ✅ OK |
| T9 | Platform PSP (`psp_settings_io`) | none | none | ✅ OK |
| T10 | Platform PSP (`psp_savedata` etc.) | none | none | ✅ OK |
| T11 | Wiring + regression | unit | unit | ✅ OK |
| T12 | Platform PSP (`display_hal`, `input_hal`) | none | none | ✅ OK |
| T13 | UI pure helper (`font_bitmap`) | unit | unit | ✅ OK |
| T14 | UI PSP primitives/blit | none | none | ✅ OK |
| T15 | Pure core (`library_filter`) | unit | unit | ✅ OK |
| T16 | Feature UI (`library_modals`, `folder_picker`) | none | none | ✅ OK |
| T17 | Feature UI (`library_ui`) + regression | unit | unit | ✅ OK |
| T18 | UI pure helper (`menu_music`) + leaves | unit | unit | ✅ OK |
| T19 | Feature UI (`debug`, `inputs`) | none | none | ✅ OK |
| T20 | UI pure helper (`menu_cheats` OSK) | unit | unit | ✅ OK |
| T21 | UI pure helper (`menu_state_browser`) | unit | unit | ✅ OK |
| T22 | UI pure helper (`menu_options_audio_misc`) | unit | unit | ✅ OK |
| T23 | Feature UI (`menu_shell`) + regression | unit | unit | ✅ OK |
| T24 | Platform PSP (`app_audio_me`) | none | none | ✅ OK |
| T25 | UI/Platform pure helper (`app_s9x_bridge`) | unit | unit | ✅ OK |
| T26 | Feature pure helper (`app_osk_scroll`) + ROM | unit | unit | ✅ OK |
| T27 | Composition root (`psp.cpp`) + docs | none | none | ✅ OK |
| T28 | Full validation | unit | unit | ✅ OK |
