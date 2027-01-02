# Modular Architecture Refactoring Design

**Spec**: `.specs/features/modular-architecture/spec.md`
**Status**: Approved

---

## Contexto de Governança (Restrições Ativas)

Conformidade verificada com `.specs/STATE.md` (`AD-001`..`AD-004`) e `docs/decisoes-tecnicas/DEC-TEC-001`:

- **AD-001 (Conform):** build oficial via Docker `pspdev/pspdev:latest` (GCC 15.2.0) cobrindo as 6 variantes do `makefile`.
- **AD-002 (Conform):** `cppcheck --enable=warning,portability` obrigatório nos arquivos tocados.
- **AD-003 (Conform):** `bsx.cpp` (`_BSX_151_`) permanece fora do escopo.
- **AD-004 (Conform):** manter `PSP_HEAP_THRESHOLD_SIZE_KB(4096)`, `SceKernelTimeval` e `SceIoStat::sce_st_mtime` ao extrair módulos de plataforma.
- **DEC-TEC-001 (Conform):** tema Indigo Pixel (`psp/theme.h`), branding visível `ShadowSneS`, PT-BR ASCII-safe, identificadores internos (`s9xTYL.ini`, `S9XTYLSAVES`, `snes9xTYL.prx`) preservados.
- **ERR-002 (Conform):** preservar `pg_cpu_fb` + `sceGuCopyImage` DMA em `display_hal` (entrada e limpeza dos dois buffers na saída) e regeneração de `PARAM.SFO`.
- **APR-001 (Conform):** manter renderização 1:1 nítida (`pg_shadow = 0`) e bytes Shift-JIS de `psp_msg.c` intactos.
- **Memória Laya MCP:** `laya_memory_status` operou em `local-fallback` (Qdrant offline / `rag-service-unavailable`); aproveitados `SKL-073` (Deep Modules, Deletion Test, regra dos 2 adaptadores) e `DEC-TEC-005` (roteamento de modelo por carga cognitiva); `laya_triage` sinalizou `primaryRole: "tests"`.

---

## Exploração de Abordagens (3 Padrões Avaliados)

| Abordagem | Como funciona em C/C++ PSP | Prós | Contras | Veredito |
| --- | --- | --- | --- | --- |
| **A. Clean Architecture Clássica (4 camadas OOP + DI em runtime)** | `domain/`, `application/`, `infrastructure/`, `presentation/` com structs de function pointers (vtables) e DTOs entre cada camada | Familiar para devs web/.NET | Cria wrappers rasos (reprova no *Deletion Test* de `SKL-073`), aumenta nº de arquivos abertos por mudança (piora contexto para modelos menores!), custo de indireção/RAM no MIPS 333 MHz | Rejeitada |
| **B. Extração Total Libretro (`libretro.h`)** | Transformar o núcleo SNES (40 arquivos na raiz) em biblioteca plugável com callbacks `retro_*` e frontend separado | Padrão ouro para portabilidade multi-SO | Blast radius enorme sobre `tile_psp`, `gfx_psp`, ME e `makefile_multi`; alto risco de regressão sem benefício imediato para tarefas de UI/plataforma | Rejeitada (para agora) |
| **C. Híbrido: Core–Frontend + Link-Time Ports & Adapters + Deep Vertical Slices** | Congela o núcleo SNES; organiza `psp/` em `platform/` (HAL/portas C link-time), `core/` (lógica C pura zero-`psp.h`), `ui/` (render/tema/widgets), `features/` (fatias verticais ≤ 450 L) e `assets/` (dados estáticos). | **Zero overhead** em runtime (`-flto`), segue o modelo já validado em `metadata.{h,c}` e `library_meta.{h,c}`, reduz leitura por tarefa em **5×–8×**, permite testes host diretos sem regex slicing, migração segura via Strangler Fig | Requer disciplina de fronteiras (resolvida por `scripts/check_arch.py`) e cuidado inicial com globals (`psp.cpp`) | **Recomendada** |

> **Resumo da decisão:** **NÃO** use Clean Architecture corporativa com 4 camadas cheias de repasses em C embarcado. O padrão **C (Core–Frontend + Link-Time Ports & Adapters + Deep Vertical Slices)** entrega o mesmo isolamento e testabilidade da Clean Architecture, mas com **interface estreita, zero indireção em runtime e contexto mínimo para modelos menores**.

---

## Architecture Overview

```mermaid
flowchart TD
    subgraph CORE_SNES["Nucleo SNES (congelado nesta spec)"]
        SNES["cpu*, ppu, apu, gfx*, tile*, sa1*, spc7110*, dsp1*"]
    end

    subgraph PSP_ROOT["psp/psp.cpp (Composition Root <= 650 L)"]
        MAIN["main() / user_main() / init & teardown"]
    end

    subgraph FEATURES["psp/features/ (Fatias Verticais <= 450 L)"]
        LIB["library/ (split-pane, modals, picker)"]
        MENU["menu/ (shell, video, audio_misc, inputs, states, cheats, music, viewer, about, debug)"]
        ROM["rom/ (app_rom_lifecycle)"]
        VIEW["viewer/ (app_osk_scroll)"]
    end

    subgraph UI["psp/ui/ (Primitivas Visuais Compartilhadas)"]
        THEME["theme.h (Indigo Pixel BGR555)"]
        FONT["font_bitmap.{h,c} (1:1 nitida)"]
        DRAW["draw_primitives.{h,c} / image_blit.{h,c} / psp_ui.{h,c}"]
    end

    subgraph DOMAIN["psp/core/ (C puro — ZERO psp.h, testavel no host)"]
        META["metadata.{h,c} + library_meta.{h,c} (ja existem)"]
        FILT["library_filter.{h,c}"]
        CFG["app_settings.h + app_paths.h"]
        HACK["crc32.{h,c} + hacks_db.{h,c} + savedata_layout.{h,c}"]
    end

    subgraph PLATFORM["psp/platform/ (Link-Time Ports & PSP Adapters)"]
        PORTS["fs_port.h / clock_port.h / display_hal.h / input_hal.h"]
        PSP_IMPL["psp_settings_io / psp_savedata / psp_beep_audio / psp_usb / app_audio_me / app_s9x_bridge"]
    end

    subgraph ASSETS["psp/assets/ (Dados Estaticos / Blobs)"]
        BLOBS["fontNaga12.c, font.c, utf8_sjis.c, snd_beep*.c, savedata_res.h, no_cover_art.h, help_data.c"]
    end

    MAIN --> FEATURES
    MAIN --> PLATFORM
    FEATURES --> UI
    FEATURES --> DOMAIN
    FEATURES --> PLATFORM
    UI --> THEME
    UI --> FONT
    UI --> PLATFORM
    PLATFORM --> DOMAIN
    PLATFORM --> ASSETS
    PLATFORM --> SNES
    ROM --> SNES
```

### Regra de Dependência (direção única, verificada por `scripts/check_arch.py`)
1. `psp/core/` → **não depende de nada** (somente libc padrão C99/C11; zero `psp.h`, zero `<psp*.h>`).
2. `psp/assets/` → dados puros (tabelas const).
3. `psp/platform/*.h` (portas) → depende apenas de `psp/core/` e libc.
4. `psp/platform/*.c|cpp` (adapters PSP) → implementa portas usando PSPSDK; pode depender de `core/`, `assets/` e núcleo SNES (apenas em `app_s9x_bridge` e `app_audio_me`).
5. `psp/ui/` → depende de `theme.h`, `core/`, `assets/` e `platform/{display_hal,input_hal}`.
6. `psp/features/` → depende de `ui/`, `core/`, `platform/` e `psp/psp_msg.h`.
7. `psp/psp.cpp` (composition root) → único ponto que conecta inicialização de todos os subsistemas.

### Regra dos Dois Adaptadores (`SKL-073`)
Somente criar interface de porta (`*_port.h`) quando há **2 adaptadores reais**:
- **Filesystem / Savedata** (`PSP sceIo*` vs `Host stdio/fake` para `checkdirs`, `settings_io`, `library_meta`)
- **Display / Framebuffer** (`PSP sceGuCopyImage/sceDisplay` vs `Host RAM buffer stub`)
- **Clock / Battery / Power** (`PSP sceRtc/scePower` vs `Host fake`)
- **Input** (`PSP sceCtrl` vs `Host injected pad state`)

Não criar portas abstratas para `beep_audio`, `usb`, `credits` ou `menu_music` — eles são módulos profundos de implementação única atrás de um header `.h` enxuto.

---

## Target Directory Structure & Extraction Map

| Novo Módulo | Origem (linhas reais auditadas) | Camada | Teto L | Teste Host |
| --- | --- | --- | --- | --- |
| `psp/core/app_settings.h` | Globais `os9x_*` de `psp.cpp:1-380` + `psp.h` | core | 180 | header puro |
| `psp/core/app_paths.h` | `LaunchDir`, `SaveDir`, `romPath`, `lastRom`, `LastPath` | core | 80 | header puro |
| `psp/core/crc32.{h,c}` | `psp_utils.c:892-968` (`caCRC32`) | core | 100 | direto `gcc` |
| `psp/core/hacks_db.{h,c}` | `psp_utils.c:563-891` (`os9x_findhacks`) | core | 220 | direto `gcc` |
| `psp/core/savedata_layout.{h,c}` | lógica de path de `checkdirs` (`psp_utils.c:563-660`) | core | 150 | direto `gcc` |
| `psp/core/library_filter.{h,c}` | `filer.c:105-419` (`SJISCopy`, `filer_clamp_selection`, sort, filter) | core | 280 | direto `gcc` |
| `psp/core/metadata.{h,c}` | **já existe** (`33/303 L`) | core | — | `test_library_modules.c` |
| `psp/core/library_meta.{h,c}` | **já existe** (`53/384 L`) | core | — | `test_library_modules.c` |
| `psp/platform/display_hal.{h,c}` | `pg.c:75-150, 890-980` (`pgScreen*`, `pgWaitV`, `pgSetMenuFbMode`) | platform | 250 | fake stub |
| `psp/platform/input_hal.{h,c}` | `pg.c:980-1033` (`get_pad*`, `pgwaitPress`) | platform | 150 | fake stub |
| `psp/platform/psp_settings_io.{h,c}` | `psp_utils.c:205-562` (global + per-ROM CRC32 ini) | platform | 380 | build + lógica |
| `psp/platform/psp_savedata.{h,c}` | `psp_utils.c:563-685, 969-1233` (`checkdirs`, `os9x_savecheats`, `psp_state.c`) | platform | 380 | `savedata_layout` |
| `psp/platform/psp_beep_audio.{h,c}` | `psp_utils.c:1-204, 892-920` (sem arrays inline) | platform | 200 | build |
| `psp/platform/psp_usb.{h,c}` | `psp_utils.c:1150-1233` (USB PRX loader) | platform | 160 | build |
| `psp/platform/psp_netplay_sync.{h,c}` | `psp_utils.c:969-1100` (netplay state/settings sync) | platform | 200 | build |
| `psp/platform/app_audio_me.{h,c}` | `psp.cpp:790-1581` (`me_MixSound`, `ThreadSound`, suspend/resume) | platform | 420 | build 6 var. |
| `psp/platform/app_s9x_bridge.{h,cpp}` | `psp.cpp:1582-2179` (callbacks S9x, `S9xGetSaveFilename`, pause/GE) | platform | 420 | direto parcial |
| `psp/ui/font_bitmap.{h,c}` | `pg.c:150-840` (`pgPrint*`, `mh_print*`, `pg_sjis_to_zenkaku_index`) | ui | 380 | direto `gcc` |
| `psp/ui/draw_primitives.{h,c}` | `pg.c:841-920` (`pgDrawFrame`, `pgFillBox*`, `pgFillvram*`) | ui | 160 | direto RAM buf |
| `psp/ui/image_blit.{h,c}` | `pg.c:1034-1258` (`image_put*`, `ErrorMsg`) | ui | 240 | build |
| `psp/features/library/library_ui.{h,c}` | `filer.c:420-610, 852-1266` (split-pane, badges, cover, clock/bat) | features | 420 | build + PPSSPP |
| `psp/features/library/library_modals.{h,c}` | `filer.c:611-851` (busca ASCII + modal `OPCOES DA BIBLIOTECA`) | features | 280 | build + PPSSPP |
| `psp/features/library/folder_picker.{h,c}` | `filer.c:1267-1438` (`getNoExtFilePath`) | features | 220 | build |
| `psp/features/menu/menu_shell.{h,c}` | `menu.c:1-200, 1450-1540, 3824-4215` (topbar, XMB, `root_menu`) | features | 420 | build + PPSSPP |
| `psp/features/menu/menu_state_browser.{h,c}` | `menu.c:2437-2958` + wrappers `savestate`/`loadstate`/`deletestate` | features | 420 | direto helper |
| `psp/features/menu/menu_options_video.{h,c}` | `menu.c` opções de vídeo, calibração, gama, FPS limit | features | 380 | build |
| `psp/features/menu/menu_options_audio_misc.{h,c}` | `menu.c` som, clock, APU ratio, bg swap, autosave, OSK, bat/USB info | features | 420 | direto bat/fmt |
| `psp/features/menu/menu_inputs.{h,c}` | `menu.c:820-1237` (`os9xpsp_inputsmenu`, `show_inputsmenu`) | features | 400 | build |
| `psp/features/menu/menu_cheats.{h,c}` | `menu.c:2959-3435` (OSK helper + CRUD cheats) | features | 420 | direto OSK clamp |
| `psp/features/menu/menu_fileviewer.{h,c}` | `menu.c:399-569` (`menu_viewfile`) | features | 220 | build |
| `psp/features/menu/menu_music.{h,c}` | `menu.c:1300-1450` (music picker/player) | features | 220 | direto picker |
| `psp/features/menu/menu_about.{h,c}` | `menu.c:3436-3560` (créditos + versão) | features | 160 | build |
| `psp/features/menu/menu_debug.{h,c}` | `menu.c:595-819` (`os9xpsp_debugmenu`, `show_debugmenu`) | features | 260 | build |
| `psp/features/rom/app_rom_lifecycle.{h,cpp}` | `psp.cpp:3456-3801` (`init_snes_rom`, `close_snes_rom`, `open_snes_rom`) | features | 380 | build |
| `psp/features/viewer/app_osk_scroll.{h,c}` | `psp.cpp:2758-3455` (`os9x_osk_decode_to_sjis`, `scroll_message`, `os9x_getfile`) | features | 420 | direto OSK dec |
| `psp/psp.cpp` | `main`, `user_main`, `low_level_init/deinit`, wiring | root | ≤ 650 | build 6 var. |

*(Arquivos puros existentes `cover.{h,c}`, `blitter.{h,c}`, `decrypt.{h,c}`, `imageio.{h,c}`, `img_jpeg.{h,c}`, `psp_ui.{h,c}`, `theme.h`, `psp_msg.{h,c}` permanecem onde estão nesta etapa para evitar churn desnecessário; serão catalogados em `docs/CODE-STRUCTURE.md` e movidos apenas em spec futura se desejado.)*

---

## Code Reuse Analysis

| Componente existente | Localização | Como reutilizar |
| --- | --- | --- |
| `metadata.{h,c}` & `library_meta.{h,c}` | `psp/metadata.*`, `psp/library_meta.*` | Modelo de referência para todo novo módulo em `psp/core/` (C puro, zero `psp.h`, API pequena, cache LRU fixo) |
| `theme.h` | `psp/theme.h` | Única fonte de tokens BGR555 e métricas `480×272` para `psp/ui/` e `psp/features/` |
| `test_library_modules.c` | `tests/test_library_modules.c` | Padrão de compilação direta `gcc -Wall -Wextra -Werror` para novos testes de `psp/core/` |
| `run_host_tests.py` | `tests/run_host_tests.py` | Runner já existente; remover funções do regex extractor conforme virarem objetos `.c` compilados diretamente |
| `makefile_multi` | `makefile_multi` | Reaproveitar `PLATFORMOBJ`, `ME_ACTIVE`, `HOME_HOOK_ON`, `USE_ADHOC`, `-flto`, `-fwhole-program` apenas adicionando os novos `.o` |

---

## Playbook para Modelos Menores (Baixo Contexto)

Toda tarefa de implementação desta spec segue um contrato fixo para que um modelo menor (`flash` / tier econômico conforme `DEC-TEC-005`) acerte de primeira:

1. **Orçamento de leitura:** ler **no máximo 3 arquivos** antes de editar — (1) linha do módulo em `docs/CODE-STRUCTURE.md`, (2) header `.h` do módulo alvo (≤ 80 L), (3) arquivo `.c` / trecho exato com intervalo de linhas dado na tarefa (≤ 450 L).
2. **Um módulo por tarefa:** nunca misturar movimentação de arquivo + mudança de lógica no mesmo commit.
3. **Contratos de memória explícitos:** todo header em `psp/core/`/`psp/platform/` indica quem aloca e quem libera cada buffer (*caller-owned* ou par `create/destroy`).
4. **Zero `extern` ad-hoc:** usar structs `AppSettings*` / `AppPaths*` ou getters explícitos; forward declarations (`struct Foo;`) em headers.
5. **Verificação imediata e curta:** rodar o comando exato de `Gate` da tarefa e reportar apenas `PASS/FAIL` + linhas de erro (sem despejar stdout gigante).

---

## Error Handling Strategy

| Cenário de erro | Tratamento | Impacto ao usuário / dev |
| --- | --- | --- |
| Falha de alocação / arquivo em `hacks_db` ou `psp_settings_io` | Retornar código `< 0` (`int`), fechar fd/free antes do retorno | Mensagem PT-BR existente preservada; zero leak |
| Ciclo de `#include` ou vazamento de `psp.h` em `psp/core/` | `scripts/check_arch.py` falha com `file:line` | Bloqueado antes do commit |
| Quebra de símbolo ou `-Wodr` com `-flto -fwhole-program` | Gate Docker `make` detecta imediatamente ao linkar | Corrigido na própria tarefa |
| Regressão de regex em `tests/run_host_tests.py` | Migrar o teste para compilação direta do `.c` extraído na mesma tarefa | Gate `Quick` mantém ≥ 72 testes |
| `PARAM.SFO` antigo cacheado | Gate `Build` apaga `PARAM.SFO` antes de `make user` (`ERR-002`) | Título `ShadowSneS` preservado |

---

## Risks & Concerns

| Concern | Location (file:line) | Impact | Mitigation |
| --- | --- | --- | --- |
| `run_host_tests.py` extrai funções por regex e `.index()` | `tests/run_host_tests.py` (368 L) | Mover/renomear `checkdirs`, `os9x_findhacks`, `SJISCopy`, `filer_clamp_selection`, `savestate`, `show_batteryinfo`, `menu_pick_music_index`, `menu_osk_decode_to_sjis_clamped`, `menu_inputName`, `pg_sjis_to_zenkaku_index`, `S9xGetSaveFilename`, `os9x_osk_decode_to_sjis` quebra os testes | Na **mesma tarefa** de cada extração, trocar o slice regex pela compilação direta do `.c`/helper ou atualizar o caminho do slicer (mantendo contagem ≥ 72) |
| Unity-build `#include "*.c"` oculta escopo compartilhado | `psp/psp.cpp:159,2170,2172`; `psp/psp_utils.c:7-18,686`; `psp/menu.c:43`; `psp/pg.c:8-9` | Variáveis globais de `psp.cpp` deixam de ser visíveis automaticamente ao separar `psp_utils.c` | Criar `psp/core/app_settings.h` / `app_paths.h` na Fase 1 e passar ponteiros ou declarar `extern` centralizado em único header de estado durante a transição |
| Macros `#ifdef ME_SOUND`, `HOME_HOOK`, `USE_ADHOC`, `FW3X` | `makefile_multi`, `psp/psp.cpp`, `psp/psp_msg.c` | Quebra silenciosa em variantes não testadas | Gate de `Build` valida todas as 6 variantes ao final da Fase 2 e Fase 5 |
| Bytes Shift-JIS crus em `psp_msg.c` e `help_data.c` | `psp/psp_msg.c` (1.220 L), `psp/help_data.c` (78 L) | Editar como UTF-8 corrompe `MSG_JA`, `MSG_CH` e `℃` (`0x81 0x8E`) | Não reencodar `psp_msg.c`/`help_data.c`; manter leitura/movimentação em bytes (`latin1`) ou `git mv` |
| Colisão de VRAM / cache GE no PPSSPP | `psp/pg.c` (`pgSetMenuFbMode`), `memmap.cpp:277-281` | Regressão de tela congelada/fantasma em Zelda (`ERR-002`) | Isolar `pg_cpu_fb` + `sceGuCopyImage` integralmente em `psp/platform/display_hal.c` e validar no PPSSPP na Fase 3 e Fase 5 |
| Flags `-flto -fwhole-program` + símbolos duplicados | `makefile_multi:12-14` | Warnings `-Wodr` ou símbolos não resolvidos após divisão em vários `.o` | Compilar com `extern` único em `.h` e `static` para helpers internos; checar saída do linker em cada fase |
| Estado global `new_pad`/`old_pad` definido em `filer.c` e usado por `menu.c` | `psp/filer.c`, `psp/menu.c` | Ciclo oculto `menu` ↔ `filer` | Mover `new_pad`/`old_pad` para `psp/platform/input_hal.c` na Fase 3 |

---

## Tech Decisions

| Decision | Choice | Rationale |
| --- | --- | --- |
| Arquitetura alvo | Core–Frontend + Link-Time Ports & Adapters + Deep Vertical Slices | Menor overhead no MIPS 333 MHz e menor leitura de contexto por tarefa do que Clean Architecture OOP 4 camadas |
| Estratégia de abstração | Link-time seams (`.h` + `.c` swapável) apenas onde há 2 adaptadores (PSP + Host) | Zero custo em runtime, evita wrappers rasos (`SKL-073`) |
| Tamanho alvo por arquivo | 150–400 linhas (teto rígido 450 L; `psp.cpp` ≤ 650 L) | Permite que um modelo menor carregue interface + implementação + teste em < 10k tokens |
| Verificação de fronteiras | Script Python determinístico (`scripts/check_arch.py`) | Enforced by code, não por memória do agente |
| Co-migração de testes | Substituir regex slicing por compilação direta do `.c` puro na mesma tarefa da extração | Mantém rede de segurança contínua e reduz fragilidade de `run_host_tests.py` |

> **Decisões de projeto propostas (`AD-005`..`AD-007`):** ao aprovar esta spec, adicionar a `.specs/STATE.md` `## Decisions`:
> - `AD-005`: Arquitetura oficial da camada PSP = Core–Frontend + Link-Time Ports & Adapters + Deep Vertical Slices (`psp/{platform,core,features,ui,assets}/`).
> - `AD-006`: Orçamento de módulo ≤ 450 linhas (`psp.cpp` ≤ 650 L) verificado por `scripts/check_arch.py --strict`.
> - `AD-007`: Todo novo módulo em `psp/core/` deve ser C puro (zero `psp.h`/PSPSDK) e compilado diretamente em `tests/run_host_tests.py`.
