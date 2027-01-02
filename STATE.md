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
1. Revisão final do usuário e aprovação para commit (todas as mudanças permanecem **não commitadas** e **sem `git push`** conforme solicitado).
2. Após aprovação visual final do usuário: atualizar `.design/state.json` (`releaseApproved: true`) e `.design/session.json`.
3. Opcional: confirmar botão `HOME` no PSP real 6.60/6.61 com variante `make home` / `make mehome`.
