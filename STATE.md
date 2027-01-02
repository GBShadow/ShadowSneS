# STATE — ShadowSneS

> Estado ativo para continuidade entre sessões e após compactação (SKI-GER-003).

## Objetivo atual
Refatoração **`modular-architecture`** (`.specs/features/modular-architecture/`, 28 tarefas em 5 fases) **concluída e verificada** com identidade **Indigo Pixel**, fonte 1:1 nítida (paridade ShadowGBA), branding **`ShadowSneS`** e UI em PT-BR (ASCII-safe).

## Decisões travadas
- Arquitetura **Core–Frontend + Link-Time Ports & Adapters + Deep Vertical Slices** (`psp/{platform,core,features,ui,assets}/`), com núcleo SNES congelado na raiz.
- Orçamento arquitetural imposto por `scripts/check_arch.py --strict --check-root`: módulos `.c/.cpp` `<= 450` L; `psp/psp.cpp` `<= 650` L (`609` L atual); zero unity includes `#include "*.c"`; `psp/core/` puro em C.
- Tema **Indigo Pixel** BGR555 centralizado em `psp/theme.h` (WCAG >= 4.82:1).
- Biblioteca split-pane (`psp/features/library/`) carrega exclusivamente `covers/<rom_basename>.png` → `psp/no_cover_art.h`.
- Glifos `4×5` mini bitmap em caixas `24×11`, keycaps pixel-art `12×12` lavanda e HUD `DD/MM/YYYY HH:MM` + `pct% [AC]` em `psp/features/library/library_glyphs.c`.
- Renderização de texto 1:1 nítida em `psp/ui/font_bitmap.c` (`pg_shadow = 0`, sem kernel 3×3 de antialias), idêntica ao ShadowGBA (`0/95` diferenças ASCII).
- PT-BR estritamente **ASCII-safe** (sem acentos), seguindo o glossário do ShadowGBA (`DEC-TEC-001`, `APR-001`).
- Branding visível unificado em **`ShadowSneS`** (`ShadowSneS ME` nas variantes ME), com quoting seguro em `makefile_multi` (`"-DEMUNAME_VERSION=\"$(EMUNAME_VERSION)\""`); identificadores internos (`TARGET = snes9xTYL`, `s9xTYL.ini`, `S9XTYLSAVES`, `PSP_MODULE_INFO(snes9xTYL, ...)`) preservados.
- `releaseApproved` permanece `false` em `.design/state.json` até aprovação visual explícita do usuário no PPSSPP/PSP.

## Tentativas descartadas / lições
- Escrita direta em VRAM `0x44000000` sem `sceGuCopyImage`: ignorada pelo cache de framebuffer GPU do PPSSPP após jogos `sceGu` (Zelda). Resolvido com `pg_cpu_fb` + `sceGuCopyImage` em `pgSetMenuFbMode` (`ERR-002`).
- `make user` incremental após mudar `EMUNAME_VERSION`: não regenera `PARAM.SFO` cacheado; usar `rm -f PARAM.SFO EBOOT.PBP && make -j4 <variante>`.
- `EMUNAME_VERSION = ShadowSneS ME` sem aspas externas em `CFLAGS` quebrava `-DEMUNAME_VERSION` em `me`, `mehome` e `mehomeadhoc`; corrigido com `"-DEMUNAME_VERSION=\"$(EMUNAME_VERSION)\""`.
- Na Fase 5, a limpeza de `#ifdef ME_SOUND` removeu a definição de `me_data` (reintroduzida em `psp/platform/app_globals.cpp` sob `#ifdef ME_SOUND`).

## Verificação mais recente (T28 — completa)
- **Arquitetura (`python scripts/check_arch.py --strict --check-root`):** `PASS` (`psp/psp.cpp` = `609` L `<= 650`; todos os módulos `<= 450` L).
- **Host tests (`python tests/run_host_tests.py`):** `4/4` suítes passaram, `0` falhas (`core` 18/18, `io_audio` 18/18, `psp_ui` 36/36, `core_modules` 2/2 = `74` testes).
- **Análise estática (`cppcheck`):** removido órfão `psp/platform/app_audio_me_debug.cpp`, corrigidos `invalidLifetime` em `app_s9x_bridge_display.cpp` (`_str[64]` → `static` + `snprintf`), `fopen` sem checagem `NULL` em `psp_netplay_sync.cpp` e `malloc` de `bg_img`/`bg_img->pixels` em `psp_sys.cpp`.
- **Build PSP 6 variantes (Docker `ghcr.io/pspdev/pspdev:latest`, `0` erros, `0` `-Wodr`, `0` símbolos duplicados):**
  - `home`: `2.916.609` B (`TITLE = ShadowSneS`)
  - `adhoc`: `3.006.805` B (`TITLE = ShadowSneS`)
  - `me`: `2.916.701` B (`TITLE = ShadowSneS ME`)
  - `mehome`: `2.917.549` B (`TITLE = ShadowSneS ME`)
  - `mehomeadhoc`: `3.009.097` B (`TITLE = ShadowSneS ME`)
  - `user`: `2.915.193` B (`TITLE = ShadowSneS`)
- **Smoke test PPSSPP (`PID=2188`):** janela `PPSSPP v2.0.2 - ShadowSneS`, topbar `ShadowSneS / Biblioteca`, badges `DIR`/`SFC` em `4×5` centralizados em caixas `24×11`, keycaps `12×12` lavanda (`× Abrir`, `△ Pasta`, `□ Opcoes`), relógio `02/01/2027 11:07` e `100% [AC]`, fonte 1:1 nítida.
- **Docs (`python scripts/sync_docs.py --check`):** zero drift.

## Pendências / próximos passos
1. **Lote upstream (2027-01-02) implementado e validado localmente (não commitado):**
   - Criação automática silenciosa de `SAVES` em `psp/platform/psp_savedata.cpp` (sem prompt `ASK_SAVEDIR` / `sceUtilitySavedata`).
   - Core/compatibilidade: **Brunnis input lag fix** (`cpuexec.h`, `cpuexec_opti.cpp`, `gfx.cpp`), **SPC7110 / Tengai Makyou Zero** (`spc7110dec.{h,cpp}`, `spc7110emu.{h,cpp}`, `map_mirror` em `memmap.cpp`).
   - Performance: **Deferred PPU register writes `$212C-$2131`** (`ppu.h`, `ppu.cpp`, `cpuexec_opti.cpp`), **SuperFX `ForCheck`/`ForUse`** (`fxemu.cpp`).
   - UX/Features: **fonte Latin-1** (`psp/fontLatin1.c` + `psp/ui/font_bitmap.c`, UTF-8 `0xC2`/`0xC3`, 1:1 nítida), **Volume de áudio** `0–100%` (`psp/core/input_autofire.{h,c}`, `app_audio_thread.cpp`, `menu_options_audio_misc.c`, `menu_shell.c`), **Autofire presets** (`Desl.`, `A/B`, `X/Y`, `A/B/X/Y`, `L/R`, `Todos` em `app_psp_input.cpp` + `menu_inputs.c`), **Favoritos** já existente com guard de string vazia em `psp/library_meta.c`.
   - Verificação: `check_arch.py --strict --check-root` `PASS`; `run_host_tests.py` `4/4` suítes (`76` testes, `0` falhas); clean rebuild Docker `user` (`EBOOT.PBP` `2.892.705` B, `0` erros, `0` `-Wodr`).
2. **Lote 2 + documentação/créditos (2027-01-02) concluído e validado localmente (não commitado):**
   - Documentação e créditos: criado `docs/decisoes-tecnicas/DEC-TEC-002-upstream-ports-and-credits.md`, atualizados `README.md` e `docs/INDEX.md` (`sync_docs.py --check` zero drift, 5 registros).
   - **ExHiROM** (`exhirom.cpp`, `memmap.h`, `memmap.cpp`, `makefile_multi`): ativo para ROMs ExHiROM `> 6 MB` (issue `#20`), preservando `TalesROMMap` para `<= 6 MB`.
   - **OBC1** (`obc1.{h,cpp}`, `makefile_multi`): módulo compilado e atribuído (pendente roteamento `MAP_OBC1` no `memmap.cpp` para ativar *Metal Combat*).
   - **Offset-Per-Tile** (`gfx_psp.cpp`): agrupamento multi-scanline (`Lines` até 8) em `pspDrawBackgroundOffset()` com `subVA`/`drawLines` preservando `psp_vram_wrap_u16` e clipping.
   - **DSP-3 / DSP-4**: deliberadamente adiado para branch/lote próprio (substituiria `dsp1.cpp` + `dsp1emu.c` com `+5.2K/-3.0K` linhas; risco de regressão sem ROMs de teste DSP-1/3/4).
   - Verificação final: `check_arch.py --strict --check-root` `PASS`; `sync_docs.py --check` zero drift; `run_host_tests.py` `4/4` (`76` testes, `0` falhas); clean rebuild Docker `user` (`EBOOT.PBP` `2.894.001` B, `0` erros, `0` `-Wodr`).
3. **Lote 3 — melhorias sem necessidade de ROM específica (2027-01-02) concluído e validado localmente (não commitado):**
   - **Persistência de `os9x_audio_volume` e `os9x_autofire_preset`** + clamping em `psp/platform/psp_settings_io.cpp` (retrocompatível com INIs antigos).
   - **Label próprio `MENU_ICONS_SOUND_VOLUME` / `MENU_ICONS_SOUND_VOLUME_HELP`** em `psp/psp_msg.h`, `psp/psp_msg.c` (PT-BR/JA/CH) e `psp/features/menu/menu_shell.c:118`.
   - **Blindagem de encoding Shift-JIS → ASCII `\xNN` puro** em `psp/psp_msg.c` (`9.895` bytes) e `psp/help_data.c` (`2.004` bytes), validado com `decode('ascii')`.
   - **Fix `getsysparam()`** em `psp/platform/psp_sys.cpp`: decodificação UTF-8 variável (ASCII 1-byte + 2/3/4-byte com bounds checks), evitando perda/corrupção de nicknames.
   - **Biblioteca `qsort()` + raiz `ef0:/` (PSP Go / Category Lite)** em `psp/features/library/library_state.c`.
   - **CI GitHub Actions** (`.github/workflows/build.yml`: `check_arch`, `sync_docs`, `run_host_tests`, Docker build `user` & `me`) + `__pycache__/` e `*.pyc` no `.gitignore`.
   - Verificação final: `check_arch.py --strict --check-root` `PASS`; `sync_docs.py --check` zero drift; `run_host_tests.py` `4/4` (`76` testes, `0` falhas); clean rebuild Docker `user` (`EBOOT.PBP` `2.893.977` B, `0` erros, `0` `-Wodr`).
4. Após aprovação visual final do usuário: atualizar `.design/state.json` (`releaseApproved: true`) e `.design/session.json`.
