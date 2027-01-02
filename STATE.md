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
3. **Lote 3 — melhorias sem necessidade de ROM específica (2027-01-02) concluído e commitado (`742abd8` / `447ff6b`).**
4. **Lote 4 — auditoria completa (Crítico → Alto → Médio → Baixo, 2027-01-02) implementado e verificado (não commitado):**
   - **Crítico (P0):** `pgFillAllvram()` (`psp/ui/draw_primitives.c` — loop `(2*FRAMESIZE)/4` + replicação 16-bit, elimina 557 KB OOB em VRAM); `exhirom.cpp` (`00-3F`, `40-7D`, `80-BF`, `C0-FF` + guarda `CalculatedSize == 0`); `spc7110` (`memmap.cpp` guarda `40-4F` para `>6 MB`, `programmrom_size` recalculado em `reset()`, `SetSPC7110SRAMMap`, bounds checks, `localtime` NULL check, `2094`, `datarom_addr` wrap); `memmap.cpp` (`strrchr` NULL check, bounds ZIP/raw e `ZeroMemory`); `sdd1.cpp`/`sa1.cpp` bounds; `dsp1.cpp` streaming `DSP1ROM` no comando `0x1F` e `waiting4command`.
   - **Alto (P1):** `menu_inputs.c` off-by-one (`sel>1`/`sel==1`); `font_bitmap.c` `mh_trimlength()` `unsigned char`; `psp_sys.cpp` `getsysparam()` NUL check 4-byte + `iVal = 0` + `load_background()` div0/leak/`malloc`/read checks + `snprintf`; `app_psp_init.cpp` + `psp.cpp` (`exit_callback` + `power_callback` + `StopSoundThread` antes do sleep non-ME); `app_audio_thread.cpp` (`__atomic_exchange_n` em `apu_init_after_load` + espera `mixsample_flag == 0`); `app_audio_me.cpp` (`mixsample_flag = 0` em `me_StartSound()` + redução do spin em pause); `menu_fileviewer.c` (normalização CRLF/CR in-place, sem sentinela `\x00\x01`, zero leak); `obc1.{h,cpp}` (`+0x200` em `$7FF4`, readback `$7FF5`, `S9xOBC1PostLoadState()`, roteado via `MAP_OBC1` em `snes9x.h`, `memmap.{h,cpp}`, `getset.h`, `cpu.cpp`, `snapshot.cpp`); `memmap.h` `uint32 SRAMMask`; `ppu.{h,cpp}` + `cpuexec_opti.cpp` + `snapshot.cpp` (`DeferredRegisterDirty` bitmask + `S9xFlushDeferredPPUWrites()`, `PPU_IGNORE_WINDOW` em `$212E/$212F`, `S9xPackStatus()` antes do break `finishedFrame`); `snapshot.cpp` checagem de `READ_STREAM` em `S9xUnfreezeZSNES()`; `sa1.cpp` I-RAM `0x7FF`; `dma.cpp` guarda `!d->TransferDirection` no SPC7110 DMA.
   - **Performance/Build:** `psp/metadata.c` (`META_CACHE_SLOTS=32` + índice de diretório `covers/*.txt` por pasta); `apu.h` (`UPDATE_APU_COUNTER` sem `msgBoxLines`); `gfx.cpp` (`ComputeClipWindowsFix` apenas quando necessário); `app_s9x_bridge.cpp` (`S9xSyncSpeed` com `sceKernelDelayThread`, `S9xInitUpdate` sem `sceGuSync(0,0)`, `GeCallback` com `sceKernelGetSystemTimeLow()`); `makefile_multi` (`-fno-strict-aliasing`, `PSP_LARGE_MEMORY = 1` → `MEMSIZE = 1` no `PARAM.SFO`, sem `-flto` em `ASFLAGS`); `.github/workflows/build.yml` (matriz 6 variantes).
   - **Médio/Baixo:** bounds/guards em `library_state.c`, `folder_picker.c` (`ef0:/` + `strlen`), `library_ui.c` (`sceKernelDelayThread`), `psp_settings_io.cpp` (`snprintf` + `os9x_padindex < 0`); `psp/help_data.c` (7 `\\x` corrigidos em `HELP_JA`, ASCII OK); `menu_shell.c` (`if (dst != src) memcpy`); `menu_shell_ui.c` (barra `+16` + help box `x=279,w=199`); `soundux.cpp` (hoisting + `E >>= 7` + `SoundData.echo_ptr = echo_ptr` restaurado); `tile_psp.cpp` (insert cabeça O(1)); `memmap.cpp` (`AlphaROMMap` `BlockIsROM[i+0x800]`); `getset.h` (`MAP_RONLY_SRAM`, `MAP_BSX` `CPU.PC`); `fxemu.cpp` (`FxStepOver`); `psp/psp_msg.c` (swap `VIDEO_ENGINE_APPROX`/`ACCUR` em `MSG_CH`); `psp/cover.c` (`COVER_MAX_DIM=512u` + `memcpy`); `unzip.c` (`UNZ_BUFSIZE=65536`); `loadzip.cpp` (guards); `psp/library_meta.c` (truncamento `-Werror`); `tests/test_audit_regressions.cpp` + `tests/test_library_modules.c` registrados em `tests/run_host_tests.py`.
   - **Verificação:** `check_arch.py --strict --check-root` `PASS`; `sync_docs.py --check` zero drift; `6/6` suítes host (`84` testes, `0` falhas — `test_library_modules.c` validado com `-Wall -Wextra -Werror` após ajuste final); clean build Docker **6/6 variantes** (`0` erros, `0` `-Wodr`): `home` `2.913.777` B, `adhoc` `3.003.693` B, `me` `2.914.189` B, `mehome` `2.915.357` B, `mehomeadhoc` `3.006.969` B, `user` `2.912.017` B (`PARAM.SFO`: `MEMSIZE = 1`, `TITLE = ShadowSneS`); smoke test PPSSPP (`ALIVE=True`, `TITLE=[PPSSPP v2.0.2 - ShadowSneS]`, `SAVES_BEFORE=False` → `SAVES_AFTER=True`).
   - **Itens conscientemente preservados / fora de escopo (dependem de ROM ou maior refactor):** Mode 7 `GU_PSM_T8` (`gfx_psp.cpp:2325`), remoção de `gfx_psp.cpp.old.cpp`, `sound_mips.S` (quebrado, mantido desabilitado), DSP-2/3/4/ST-01x, `S9xSA1CharConv2()` 2bpp/4bpp, `LoadSRTC`/`SaveSRTC`, strings JA/CH `SOUND_VOLUME`, clock padrão 300 MHz (trade-off bateria), redução da DL estática de 4 MB (`app_globals.cpp:69`), `PSP` Phat/Slim hardware real e warning `-Waddress` em `gfx_psp_fix.cpp:2086`.
5. Após aprovação visual final do usuário: atualizar `.design/state.json` (`releaseApproved: true`) e `.design/session.json`.
