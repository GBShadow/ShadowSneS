# Modular Architecture Refactoring Specification

## Problem Statement

A camada PSP do **ShadowSneS** concentra responsabilidades demais em poucos arquivos monolíticos (`psp/menu.c` com 4.215 linhas / 144 KB, `psp/psp.cpp` com 4.060 linhas / 124 KB, `psp/filer.c` com 1.438 linhas / 42 KB, `psp/pg.c` com 1.258 linhas / 30 KB e `psp/psp_utils.c` com 1.233 linhas / 37 KB), além de usar includes estilo unity-build (`psp.cpp:2172` inclui `psp_utils.c`; `psp.cpp:2170` inclui `psp_state.c`; `menu.c:43` inclui `help_data.c`; `psp_utils.c:686` inclui `utf8_sjis.c`) e ~83 variáveis globais em `psp.cpp`. Esse acoplamento obriga qualquer agente ou desenvolvedor — especialmente modelos menores — a ler dezenas de milhares de tokens por tarefa e faz `tests/run_host_tests.py` extrair funções por regex/chaveamento frágil. O objetivo desta especificação é refatorar **apenas a camada PSP** (`psp/`) para uma arquitetura modular de **Core–Frontend + Link-Time Ports & Adapters + Deep Vertical Slices**, preservando integralmente o núcleo SNES, o comportamento visual Indigo Pixel PT-BR, a compatibilidade de saves/configs e o build multi-variante.

## Goals

- [ ] **Contexto mínimo por tarefa (target ≤ 10k tokens):** todo módulo de lógica/UI refatorado sob `psp/{platform,core,features,ui}/` deve respeitar orçamento de **≤ 450 linhas** por arquivo `.c/.cpp` (exceção explícita: tabelas de dados estáticos, `psp_msg.c` e `psp/psp.cpp` como *composition root* ≤ 650 linhas).
- [ ] **Zero unity-build oculto em lógica PSP:** eliminar todos os `#include "*.c"` de arquivos de código executável em `psp/` (`psp_utils.c`, `psp_state.c`, `help_data.c`), mantendo apenas includes explícitos de arrays de dados puros isolados em `psp/assets/` (quando justificado).
- [ ] **Ports & Adapters em tempo de link (zero overhead MIPS):** isolar dependências PSPSDK (`sceIo*`, `sceCtrl*`, `sceDisplay*`, `sceGu*`, `scePower*`, `sceAudio*`) atrás de headers de contrato enxutos em `psp/platform/`, permitindo compilar e testar a lógica de negócio diretamente no host GCC sem `psp.h`.
- [ ] **Eliminação gradual do recorte por regex nos testes:** migrar testes de funções extraídas de `psp_utils.c`, `filer.c`, `menu.c`, `pg.c` e `psp.cpp` para compilação direta de módulos `.c` puros (sem perder nenhum dos 72 testes existentes nem `test_library_modules.c`).
- [ ] **Navegação otimizada para modelos menores:** substituir o template genérico `docs/CODE-STRUCTURE.md` por um mapa real de módulos (`1 linha/módulo`) e adicionar um script determinístico de fronteiras arquiteturais (`scripts/check_arch.py`).
- [ ] **Paridade comportamental total:** manter as 6 variantes do `makefile` verdes (`user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`), `cppcheck` limpo nos arquivos tocados, `ShadowSneS` em `PARAM.SFO`, UI Indigo Pixel PT-BR nítida e compatibilidade com `s9xTYL.ini` e `S9XTYLSAVES`.

## Out of Scope

Explicitamente excluído desta especificação para controlar risco e tamanho do diff.

| Feature | Reason |
| --- | --- |
| Refatorar o núcleo de emulação SNES na raiz (`cpu*.cpp`, `ppu.cpp`, `tile*.cpp`, `gfx*.cpp`, `sa1*.cpp`, `spc7110*.cpp`, `dsp1*.cpp`) | Separação Core–Frontend mantém os 40 objetos estáveis do núcleo congelados nesta etapa; mexer neles traz alto risco de regressão sem reduzir o custo das tarefas de UI/plataforma. |
| Migrar o ShadowSneS para API `libretro.h` | Exige reescrever laço principal, áudio, ME, GU (`gfx_psp`/`tile_psp`) e sistema de menus inteiro. |
| Introduzir framework OOP/DI em runtime (vtables globais para tudo, containers, singletons dinâmicos) | Custo de indireção e memória desnecessário no PSP (333 MHz MIPS) e mais arquivos rasos para modelos menores lerem. |
| Renomear identificadores/caminhos internos (`TARGET = snes9xTYL`, `s9xTYL.ini`, `S9XTYLSAVES`, `PSP_MODULE_INFO(snes9xTYL, ...)`) | Quebraria saves e perfis existentes; já travado em `DEC-TEC-001`. |
| Novas funcionalidades de usuário, tradução de `MSG_JA`/`MSG_CH` ou mudança visual do tema Indigo Pixel | Refatoração estrutural pura com paridade funcional. |
| Ativar `bsx.cpp` (`_BSX_151_`) | Fora do runtime compilado (conforme `AD-003`). |

---

## Assumptions & Open Questions

Todas as decisões abertas ou assumidas estão registradas abaixo (nada fica implicitamente indefinido).

| Assumption / decision | Chosen default | Rationale | Confirmed? |
| --- | --- | --- | --- |
| Padrão arquitetural alvo | **Core–Frontend + Link-Time Ports & Adapters + Deep Vertical Slices** (híbrido inspirado em mGBA/libretro + `SKL-073` Deep Modules + HAL em C) | Supera Clean Architecture corporativa em C embarcado: zero overhead de vtable com `-flto`, módulos de 150–450 linhas, testabilidade nativa no host e mínimo de arquivos lidos por mudança. | n |
| Escopo inicial | Apenas camada `psp/` (frontend, plataforma, biblioteca, menus, gráfico/input, utilitários); núcleo SNES na raiz permanece intacto | Maior concentração de mudanças e maior bloat (`menu.c` + `psp.cpp` = 8.275 linhas / 268 KB). | n |
| Orçamento máximo de tamanho por módulo | Alvo 150–400 linhas; teto **450 linhas** para módulos `.c/.cpp` refatorados (`psp/psp.cpp` composition root ≤ 650 linhas; `psp_msg.c` e tabelas de assets isentos) | Permite que um modelo menor carregue `header + implementação + teste` em ~4k–10k tokens sem estourar o contexto. | n |
| Injeção de dependência em C | **Link-time seams** (`.h` de porta + `.c` PSP em `makefile_multi` vs `.c` fake em `tests/`) — `const` struct de callbacks apenas onde houver múltiplas instâncias em runtime | Recomendação consolidada para firmware/emulador C: zero RAM extra, zero `jalr` em hot paths e compatível com `-flto -fwhole-program`. | n |
| Estratégia de migração | **Strangler Fig incremental em 5 fases** — cada tarefa deixa o projeto compilável e com todos os testes verdes | Permite commits atômicos revertíveis e delegação segura em lotes curtos (`~5–6` tarefas/fase). | n |
| Compatibilidade de `tests/run_host_tests.py` | Preservar `72/72` testes + `test_library_modules.c` durante toda a transição; migrar de recorte por regex para compilação direta conforme cada módulo puro for extraído | Evita janela cega sem testes durante a refatoração (`laya_triage` priorizou `tests` como papel principal). | n |
| Consulta ao Laya MCP | Registrado que `laya_memory_status` operou em `local-fallback` (`265` notas, `qdrantConnected: false`), `laya_route` deu timeout e `laya_rag_query` ficou degradado (`ECONNREFUSED`) | Transparência total de evidência: não assumimos resultados de RAG offline; usamos `SKL-073` e `DEC-TEC-005` retornados localmente + auditoria direta do código. | y |
| Status de `docs/CODE-STRUCTURE.md` | Substituir o template genérico (`src/domain/...`) pela árvore real `psp/{platform,core,features,ui,assets}/` e índice `1 linha/módulo` | O template atual induz modelos menores a procurar pastas que não existem. | n |
| Regra de cabeçalhos e estado global | Headers públicos usam forward declarations (`struct X;`), zero `extern os9x_*` espalhado fora de `app_state.h` / `app_settings.h` (migração progressiva) | Reduz recompilação, elimina ciclos de `#include` e previne corrupção de ordem de inicialização. | n |
| `PARAM.SFO` no build | O gate de build final remove `PARAM.SFO` antes de empacotar (`ERR-002`) | Evita regressão silenciosa de título antigo cacheado pelo `make`. | y |

**Open questions:** none - all resolved or logged above.

---

## Implicit-Requirement Dimensions Sweep

| Dimension | Resolution |
| --- | --- |
| Input validation & bounds | Coberto por `ARCH-04` e `ARCH-09` (preservação das validações de bounds de `os9x_findhacks`, `checkdirs`, `SJISCopy`, `filer_clamp_selection`, `menu_osk_decode_to_sjis_clamped`, `ui_format_code_box` e `pg_sjis_to_zenkaku_index`). |
| Failure / partial-failure states | Coberto por `ARCH-05` e `ARCH-11` (contratos de erro explícitos em I/O/USB/settings/cover e rollback limpo em falha de `init_snes_rom` / `open_snes_rom`). |
| Idempotency / retry / duplicate handling | Coberto por `ARCH-08` (extração de `settings_io` e `savedata_dirs` mantendo chamadas repetidas a `checkdirs`/`ensure_library_init` seguras e idempotentes). |
| Auth boundaries & rate limits | N/A because aplicativo homebrew PSP offline/local sem autenticação ou endpoints remotos. |
| Concurrency / ordering | Coberto por `ARCH-12` (isolamento claro de `app_audio_me`, `ThreadSound`, `GeCallback` e ordem de init/deinit entre `pgSetMenuFbMode`, áudio e display conforme `ERR-002` e `AD-004`). |
| Data lifecycle / expiry | Coberto por `ARCH-07` e `ARCH-11` (documentação explícita de posse de memória — *caller-allocated* ou par `init/free` — nos headers de todos os módulos extraídos e limpeza de buffers em `close_snes_rom`). |
| Observability | Coberto por `ARCH-02`, `ARCH-13` e `ARCH-14` (`scripts/check_arch.py` reporta violações de tamanho/include/dependência com `file:line`; gates de `cppcheck`, host tests e build 6 variantes). |
| External-dependency failure | Coberto por `ARCH-03` e `ARCH-14` (portas `platform/` isolam PSPSDK e permitem fakes determinísticos no host; `ME_ACTIVE`, `HOME_HOOK_ON`, `USE_ADHOC` preservados). |
| State-transition integrity | Coberto por `ARCH-06` e `ARCH-10` (módulos `menu_shell` e `app_rom_lifecycle` preservam transições explícitas de pausa/menu/jogo/exit sem estado implícito escondido). |

---

## User Stories

### P1: Fundações, Fronteiras e Guardrails Arquiteturais ⭐ MVP

**User Story**: As a mantenedor do ShadowSneS usando modelos menores, I want fronteiras arquiteturais documentadas, contratos de porta limpos e um verificador estático automático so that cada tarefa seguinte possa ser executada lendo poucos arquivos sem violar dependências.

**Why P1**: Sem mapa real de módulos e checagem automática, a refatoração pode reintroduzir includes circulares, vazamentos de `psp.h` no domínio e arquivos inflados.

**Acceptance Criteria**:

1. The repository SHALL organize newly extracted PSP modules under `psp/platform/`, `psp/core/`, `psp/features/`, `psp/ui/`, and `psp/assets/` with cohesive headers (`.h`) and implementations (`.c`/`.cpp`).  <!-- ubiquitous -->
2. The `docs/CODE-STRUCTURE.md` file SHALL list every module under `psp/` with its layer, single-sentence responsibility, public header path, allowed dependencies, and host-testability status (zero leftover generic template text such as `DbContext` or `src/domain/`).  <!-- ubiquitous -->
3. WHEN `python3 scripts/check_arch.py` runs THEN the system SHALL verify and exit non-zero if any new/refactored `.c`/`.cpp` file under `psp/{platform,core,features,ui}/` exceeds 450 lines, if any file in `psp/core/` includes `<psp*.h>` or `psp.h`, if any `.c`/`.cpp` file in `psp/{platform,core,features,ui}/` uses `#include "*.c"`, or if a circular `#include` exists among `psp/` headers.  <!-- event-driven -->
4. The `psp/core/app_settings.h` and `psp/core/app_paths.h` headers SHALL define portable C structs grouping configuration and directory path fields without including `psp.h` or PSPSDK headers.  <!-- ubiquitous -->
5. IF a header under `psp/platform/` declares a port interface THEN the header SHALL contain only pure C/POSIX-compatible types and forward declarations (zero PSPSDK register or GU types).  <!-- unwanted-behavior -->

**Independent Test**: Executar `python3 scripts/check_arch.py --strict` e compilar um teste host mínimo que inclui `psp/core/app_settings.h`, `psp/core/app_paths.h` e os headers de `psp/platform/` sem `-D__PSP__`.

---

### P1: Quebra de Unity-Build e Extração de `psp/psp_utils.c` ⭐ MVP

**User Story**: As a desenvolvedor/modelo menor, I want que `psp/psp_utils.c` deixe de ser `#include`d dentro de `psp/psp.cpp` e seja dividido em módulos pequenos e compilados separadamente so that eu possa alterar configurações, saves, hacks ou CRC32 lendo apenas 1 par `.h/.c` e testando direto no host.

**Why P1**: `psp_utils.c` (1.233 L) mistura 8 domínios diferentes, depende de todo o escopo de `psp.cpp` por `#include` textual e puxa arrays gigantes (`snd_beep*.c`, `data/icon_*.c`, `utf8_sjis.c`) para dentro da mesma unidade de tradução.

**Acceptance Criteria**:

1. The `psp/psp.cpp` file SHALL NOT contain `#include "psp_utils.c"` or `#include "psp_state.c"`; each extracted module SHALL be compiled as its own object in `makefile_multi`.  <!-- ubiquitous -->
2. WHEN `psp/core/crc32.{h,c}` and `psp/core/hacks_db.{h,c}` and `psp/core/savedata_layout.{h,c}` are built on the host THEN the system SHALL compile them directly via `gcc`/`g++` with zero `psp.h` dependency and pass all assertions migrated from `test_psp_ui_regressions.cpp` (`caCRC32`, `os9x_findhacks`, `checkdirs` path logic).  <!-- event-driven -->
3. WHEN `psp/platform/psp_settings_io.{h,c}`, `psp/platform/psp_savedata.{h,c}`, `psp/platform/psp_beep_audio.{h,c}`, and `psp/platform/psp_usb.{h,c}` are compiled inside `pspdev/pspdev:latest` THEN the system SHALL preserve exact file paths (`s9xTYL.ini`, `PROFILES/s9xTYL_*.ini`, `ms0:/PSP/SAVEDATA/S9XTYLSAVES`, `ef0:/PSP/SAVEDATA/S9XTYLSAVES`) and `ShadowSneS` SFO display title.  <!-- event-driven -->
4. IF an allocation, file open, `ftell`, or `fread` fails inside `psp/core/hacks_db.c` or `psp/platform/psp_settings_io.c` THEN the function SHALL return an explicit error code without leaking memory or file handles.  <!-- unwanted-behavior -->
5. Each extracted module SHALL document memory ownership (caller-allocated buffer or matching `free`/destroy function) in its `.h` header comment.  <!-- ubiquitous -->
6. The `psp/assets/` directory SHALL isolate pure embedded data arrays (`utf8_sjis.c`, `snd_beep*.c`, `savedata_res.h`, `no_cover_art.h`, or thin loader wrappers) so logic files never embed multi-thousand-line arrays directly.  <!-- ubiquitous -->

**Independent Test**: Rodar `python3 tests/run_host_tests.py` (com módulos puros compilados diretamente sem regex slicing) + `make user` no Docker confirmando `0` erros e zero `#include "psp_utils.c"`.

---

### P2: Decomposição da Camada Gráfica (`pg.c`) e da Biblioteca (`filer.c`)

**User Story**: As a desenvolvedor trabalhando na UI Indigo Pixel, I want que `psp/pg.c` (1.258 L) e `psp/filer.c` (1.438 L) sejam divididos em módulos pequenos e focados (`display_hal`, `font_bitmap`, `input_hal`, `draw_primitives`, `library_filter`, `library_ui`, `library_modals`, `folder_picker`) so that ajustes visuais ou de filtro exijam ler apenas 1 arquivo de ~150–350 linhas.

**Why P2**: São as duas áreas mais modificadas recentemente (fonte nítida 1:1, `pgSetMenuFbMode` / `sceGuCopyImage`, badges `4×5`, modal `OPCOES DA BIBLIOTECA`, busca ASCII).

**Acceptance Criteria**:

1. The `psp/platform/display_hal.{h,c}` module SHALL encapsulate `pgScreenFrame`, `pgScreenFlip`, `pgScreenFlipV2`, `pgWaitV`, and `pgSetMenuFbMode` (preserving the `pg_cpu_fb` + `sceGuCopyImage` DMA fix and dual-buffer clear on exit from `ERR-002`).  <!-- ubiquitous -->
2. The `psp/ui/font_bitmap.{h,c}` module SHALL render `hankaku_font12` / `zenkaku_font12` / 8×8 font crisp 1:1 (`pg_shadow = 0`, no 3×3 antialias blur) and expose `pg_sjis_to_zenkaku_index` directly to host unit tests without regex extraction.  <!-- ubiquitous -->
3. WHEN `psp/core/library_filter.{h,c}` filters or clamps entries (`SJISCopy`, `filer_clamp_selection`, view/genre/year/query matching) THEN the module SHALL execute purely on host GCC without `psp.h` and preserve all existing boundary guarantees (empty directory never yields negative `sel`).  <!-- event-driven -->
4. WHEN `psp/features/library/` renders the split-pane library, search modal, options modal, and folder picker THEN every `.c` file under `psp/features/library/` SHALL be ≤ 450 lines and preserve exact PT-BR ASCII-safe strings, Indigo Pixel tokens from `psp/theme.h`, and `covers/<rom>.png` → `NO_COVER` behavior.  <!-- event-driven -->
5. WHILE `pg_menu_fb_mode` is active (`1`), the `display_hal` module SHALL route `pgGetVramAddr` to `pg_cpu_fb` and DMA-copy to the target VRAM frame on every flip; WHEN disabled (`0`), it SHALL zero and DMA-copy `pg_cpu_fb` to both `0x04000000` and `0x04044000` before returning to gameplay.  <!-- state-driven -->

**Independent Test**: Rodar `python3 tests/run_host_tests.py` (incluindo `test_library_modules.c` e testes diretos de `library_filter` e `font_bitmap`), compilar `make user` e capturar screenshot da biblioteca no PPSSPP confirmando paridade visual.

---

### P2: Decomposição de `psp/menu.c` em Fatias Verticais

**User Story**: As a desenvolvedor/modelo menor corrigindo um bug de menu (ex.: cheats, savestates, controles ou vídeo), I want abrir apenas a fatia vertical correspondente (~200–400 linhas) em vez de `psp/menu.c` (4.215 linhas / 144 KB).

**Why P2**: `menu.c` é o maior gargalo de contexto de todo o projeto (sozinho equivale a ~35k tokens em leitura integral).

**Acceptance Criteria**:

1. The `psp/features/menu/` directory SHALL split `psp/menu.c` into cohesive vertical-slice modules each ≤ 450 lines: `menu_shell`, `menu_state_browser`, `menu_options_video`, `menu_options_audio_misc`, `menu_inputs`, `menu_cheats`, `menu_fileviewer`, `menu_music`, `menu_about`, and `menu_debug` (plus `help_data.c` compiled as a standalone object or header data table, no `#include "help_data.c"` in logic files).  <!-- ubiquitous -->
2. WHEN `menu_pick_music_index`, `menu_osk_decode_to_sjis_clamped`, `menu_savestate_slot_path` (slot 10 `.zat`, slots 0–9), and `menu_format_battery_info` are extracted THEN host tests SHALL compile and verify them directly with zero regex slicing of `menu.c`.  <!-- event-driven -->
3. WHERE `menu_shell` draws the XMB strip, topbar, footer, and sliding right panel THEN the system SHALL keep Indigo Pixel colors, `EMUNAME_VERSION` (`ShadowSneS`), long-option focus bar coverage, and PT-BR labels unchanged.  <!-- optional-feature -->
4. IF `psp/menu.c` remains as a thin compatibility entrypoint or is replaced by `psp/features/menu/menu_shell.c` THEN `makefile_multi` SHALL link all `menu_*.o` modules with zero duplicate symbols and zero `-Wodr` warnings.  <!-- unwanted-behavior -->

**Independent Test**: Executar `python3 scripts/check_arch.py --strict`, `python3 tests/run_host_tests.py`, `make user`, e validar abertura/navegação/saída do menu no PPSSPP (incluindo *A Link to the Past* em `zoom 4/3`).

---

### P3: Emagrecimento do Orquestrador `psp/psp.cpp` e Fechamento Multi-Variante

**User Story**: As a mantenedor preparando evoluções futuras (ex.: `ku_bridge.prx` / HOME real, netplay, otimização ME), I want que `psp/psp.cpp` atue apenas como *composition root* enxuto (≤ 650 linhas) com subsistemas isolados (`app_audio_me`, `app_rom_lifecycle`, `app_s9x_bridge`, `app_osk_scroll`) e todas as 6 variantes de build verificadas.

**Why P3**: Fecha o ciclo arquitetural sobre o segundo maior monólito (`4.060` L) mantendo baixo risco depois que utilitários, gráficos, biblioteca e menu já estiverem modularizados.

**Acceptance Criteria**:

1. The `psp/psp.cpp` file SHALL serve solely as the composition root (`main`, `user_main`, module init/deinit wiring, and subsystem registration) and SHALL contain ≤ 650 lines.  <!-- ubiquitous -->
2. The `psp/platform/app_audio_me.{h,c}`, `psp/features/rom/app_rom_lifecycle.{h,cpp}`, `psp/platform/app_s9x_bridge.{h,cpp}`, and `psp/features/viewer/app_osk_scroll.{h,c}` modules SHALL each be ≤ 450 lines, preserving `ME_SOUND` / `HOME_HOOK` / `USE_ADHOC` `#ifdef` behavior.  <!-- ubiquitous -->
3. WHEN `make clean` and all 6 variants (`user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`) run in `pspdev/pspdev:latest` (with `PARAM.SFO` regenerated) THEN every variant SHALL exit with status `0`, emit `EBOOT.PBP`, and produce zero `-Wodr` warnings.  <!-- event-driven -->
4. WHEN `cppcheck` runs with the repository suppression set across all new and modified files under `psp/` THEN the command SHALL exit with status `0`.  <!-- event-driven -->
5. WHEN the final `user` `EBOOT.PBP` runs in PPSSPP THEN `ShadowSneS` SHALL display in the window title and topbar, load the split-pane library (`Biblioteca`), open/close the in-game menu cleanly in *Zelda* and *Power Rangers*, and preserve crisp 1:1 PT-BR rendering.  <!-- event-driven -->

**Independent Test**: Executar o gate `Build` completo (6 variantes), `Static` (`cppcheck`), `Quick` (`run_host_tests.py`), `python3 scripts/check_arch.py --strict`, e smoke test visual no PPSSPP.

---

## Edge Cases

- IF `HOME_HOOK_ON=1`, `ME_ACTIVE=1`, or `USE_ADHOC=1` is toggled in `makefile_multi` THEN the build SHALL include the exact variant-specific objects and flags without broken includes or missing symbols in split modules.
- IF `psp/psp_msg.c` is moved or referenced from any extracted module THEN its raw Shift-JIS bytes (`MSG_JA`, `MSG_CH`, `0x81 0x8E` `℃`) SHALL remain byte-for-byte intact.
- IF an extracted module allocates temporary memory (ex.: `filer_bg`, `menu_bg`, `hacks_db` buffer, `cover` PNG decode) and hits an error or cancel path THEN it SHALL release that buffer before returning.
- IF a directory is empty or contains non-ASCII/long filenames (`> 256` chars) THEN `library_filter` and `folder_picker` SHALL clamp selection to `>= 0` and never overflow fixed buffers or split Shift-JIS lead/trail bytes.
- IF `psp/pg.c` compatibility shim is temporarily kept during migration THEN callers SHALL be updated phase by phase so no duplicate symbol definitions survive across `pg.c` and `display_hal.c`.
- WHEN `scripts/check_arch.py` scans the repository THEN it SHALL exclude third-party/legacy core files outside `psp/` and pure asset tables in `psp/assets/` (and `psp/psp_msg.c`) so the gate reports zero false positives.
- WHEN `tests/run_host_tests.py` migrates a function from regex slicing to direct `.c` compilation THEN the test assertion count SHALL remain `>= 72` (plus `test_library_modules.c` assertions) — zero silently dropped tests.

---

## Requirement Traceability

| Requirement ID | Story | Phase | Status |
| --- | --- | --- | --- |
| ARCH-01 | P1: Fundações, Fronteiras e Guardrails | Phase 1 | Pending |
| ARCH-02 | P1: Fundações, Fronteiras e Guardrails | Phase 1 | Pending |
| ARCH-03 | P1: Fundações, Fronteiras e Guardrails | Phase 1 | Pending |
| ARCH-04 | P1: Fundações, Fronteiras e Guardrails | Phase 1 | Pending |
| ARCH-05 | P1: Fundações, Fronteiras e Guardrails | Phase 1 | Pending |
| ARCH-06 | P1: Quebra de Unity-Build e `psp_utils.c` | Phase 2 | Pending |
| ARCH-07 | P1: Quebra de Unity-Build e `psp_utils.c` | Phase 2 | Pending |
| ARCH-08 | P1: Quebra de Unity-Build e `psp_utils.c` | Phase 2 | Pending |
| ARCH-09 | P2: Decomposição de `pg.c` e `filer.c` | Phase 3 | Pending |
| ARCH-10 | P2: Decomposição de `pg.c` e `filer.c` | Phase 3 | Pending |
| ARCH-11 | P2: Decomposição de `menu.c` | Phase 4 | Pending |
| ARCH-12 | P3: Emagrecimento de `psp.cpp` | Phase 5 | Pending |
| ARCH-13 | P3: Emagrecimento de `psp.cpp` | Phase 5 | Pending |
| ARCH-14 | P3: Emagrecimento de `psp.cpp` | Phase 5 | Pending |
| ARCH-15 | P3: Emagrecimento de `psp.cpp` | Phase 5 | Pending |

**ID format:** `ARCH-XX`
**Status values:** Pending → In Design → In Tasks → Implementing → Verified
**Coverage:** 15 total, 15 mapped to tasks, 0 unmapped.

---

## Coverage (Join)

| Surface Route / Interface | Requirement IDs |
| --- | --- |
| `docs/CODE-STRUCTURE.md` (mapa real de módulos para agentes) | ARCH-01, ARCH-02 |
| `scripts/check_arch.py` (guardrail automático de fronteiras/tamanho/ciclos) | ARCH-03 |
| `psp/core/app_settings.h`, `psp/core/app_paths.h`, `psp/platform/*.h` (portas C puras) | ARCH-04, ARCH-05 |
| `psp/core/{crc32,hacks_db,savedata_layout}.{h,c}` + `psp/platform/psp_*.{h,c}` + `psp/assets/` | ARCH-06, ARCH-07, ARCH-08 |
| `psp/platform/{display_hal,input_hal}.{h,c}` + `psp/ui/{font_bitmap,draw_primitives,image_blit}.{h,c}` | ARCH-09, ARCH-10 |
| `psp/core/library_filter.{h,c}` + `psp/features/library/*.{h,c}` | ARCH-09, ARCH-10 |
| `psp/features/menu/menu_*.{h,c}` + `help_data` standalone | ARCH-11 |
| `psp/psp.cpp` (composition root) + `app_audio_me`, `app_rom_lifecycle`, `app_s9x_bridge`, `app_osk_scroll` | ARCH-12, ARCH-13 |
| `makefile_multi` (6 variantes + `PARAM.SFO` + `-flto`) | ARCH-06, ARCH-14 |
| `tests/run_host_tests.py` + `tests/test_library_modules.c` | ARCH-07, ARCH-09, ARCH-11, ARCH-14 |
| Runtime PPSSPP (`Biblioteca`, menu in-game em Zelda/Power Rangers, `zoom 4/3`) | ARCH-10, ARCH-11, ARCH-15 |

---

## Success Criteria

- [ ] Nenhum arquivo de lógica refatorado em `psp/{platform,core,features,ui}/` ultrapassa **450 linhas** (`psp/psp.cpp` ≤ **650 linhas**).
- [ ] **0** `#include "*.c"` de código executável em `psp/` (unity-build eliminado).
- [ ] **0** includes de `<psp*.h>` ou `psp.h` dentro de `psp/core/`.
- [ ] `python3 scripts/check_arch.py --strict` sai com código `0`.
- [ ] `python3 tests/run_host_tests.py` passa com **≥ 72 testes** (mais `test_library_modules.c`) e menos dependências de regex slicing (módulos puros compilados diretamente).
- [ ] Todas as **6 variantes** do `makefile` (`user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`) compilam em `pspdev/pspdev:latest` com exit `0` e `0` `-Wodr`, com `PARAM.SFO` `TITLE = ShadowSneS`.
- [ ] `cppcheck` sai com código `0` nos arquivos novos/modificados.
- [ ] Smoke test visual no PPSSPP confirma Biblioteca, menu in-game e retorno limpo no modo `zoom 4/3` com fonte 1:1 nítida em PT-BR.
- [ ] Redução estimada de leitura para tarefas típicas de feature/bug (ex.: alterar opções de vídeo ou filtro da biblioteca) de **~4.000 linhas (~30k–35k tokens)** para **≤ 600 linhas (~4k–6k tokens)**.
