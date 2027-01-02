# 🗺️ Estrutura de Código e Arquitetura — ShadowSneS

> Este mapa orienta humanos e agentes de IA sobre a responsabilidade de cada diretório e as fronteiras arquiteturais do projeto. Mantenha este arquivo sincronizado sempre que criar ou mover módulos.

---

## 🏗️ Visão Geral da Arquitetura

- **Padrão Arquitetural:** Core–Frontend + Portas Link-Time (Ports & Adapters em tempo de link) + Fatias Verticais (Deep Modules) na camada `psp/`.
- **Linguagem & Runtime:** C/C++ no PSP (PSPSDK, GCC MIPS) + C puro portátil nos módulos de `psp/core/`.
- **Ponto de Entrada:** `psp/psp.cpp` (*composition root*: `main()` / `user_main()` / init e teardown).
- **Núcleo SNES (congelado nesta refatoração):** arquivos de emulação na raiz (`cpu*.cpp`, `ppu*.cpp`, `gfx*.cpp`, `tile*.cpp`, `sa1*.cpp`, `spc7110*.cpp`, `dsp1*.cpp`, `memmap.cpp`, `apu.cpp`, etc.). Não mover nem refatorar sem spec própria.
- **Build oficial:** `makefile_multi` (variantes `user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`). Nome de exibição no XMB: `ShadowSneS` (`EMUNAME_VERSION`).

---

## 📂 Mapa de Diretórios e Responsabilidades

```
ShadowSneS/
├── *.cpp/*.h               # Núcleo SNES (congelado): CPU/PPU/APU/GFX/SA1/SPC7110/DSP
├── psp/                    # Frontend PSP (alvo da refatoração modular)
│   ├── psp.cpp             # Composition root (<= 650 L no alvo): wiring e ciclo de vida
│   ├── core/               # C PURO (zero psp.h / PSPSDK): lógica e contratos testáveis no host
│   ├── platform/           # Portas (*.h) + adapters PSP (*.c/*.cpp): I/O, HAL, bridge S9x
│   ├── ui/                 # Render/tema/widgets: fonte, primitivas, blit de imagem
│   ├── features/           # Fatias verticais por funcionalidade (menu, library, rom, viewer)
│   ├── assets/             # Dados estáticos puros (tabelas/fontes/blobs/headers de dados)
│   ├── me/                 # Media Engine (PSP) — código específico de ME
│   ├── openspc++/          # Integração OpenSPC++
│   ├── adhoc/              # Netplay/ad-hoc (condicional USE_ADHOC)
│   └── *.c/*.h legados     # Módulos ainda não extraídos (em migração Strangler Fig)
├── tests/                  # Testes host (GCC) — run_host_tests.py + test_library_modules.c
├── scripts/                # Guardrails e utilitários (check_arch.py, sync_docs.py)
├── data/                   # Ícones/assets de EBOOT/PBP
└── docs/                   # Governança, decisões, erros e estrutura
```

### Mapa de Módulos (1 linha por módulo)

| Módulo | Responsabilidade | Camada | Estado |
| :--- | :--- | :--- | :--- |
| `cpu*.cpp`, `ppu*.cpp`, `gfx*.cpp`, `tile*.cpp`, `sa1*.cpp`, `spc7110*.cpp`, `dsp1*.cpp` | Núcleo de emulação SNES (congelado) | core SNES (raiz) | congelado |
| `psp/psp.cpp` | Composition root: init/loop/teardown e ligação de subsistemas | raiz PSP | legado (alvo ≤ 650 L) |
| `psp/core/app_settings.h` | Contrato puro de configuração (`AppSettings`) agrupando opções de runtime | core | novo (T3) |
| `psp/core/app_paths.h` | Contrato puro de caminhos (`AppPaths`: LaunchDir/SaveDir/romPath) | core | novo (T3) |
| `psp/core/crc32.{h,c}` | CRC32 puro para hacks/saves | core | planejado (T6) |
| `psp/core/hacks_db.{h,c}` | Parser/bounds de hacks (sem I/O PSP) | core | planejado (T7) |
| `psp/core/savedata_layout.{h,c}` | Decisão de caminhos de save/S9XTYLSAVES | core | planejado (T8) |
| `psp/core/library_filter.{h,c}` | Filtro/ordenação/seleção da biblioteca (puro) | core | planejado (T14) |
| `psp/metadata.{h,c}` | Parser de metadados de ROM (`covers/*.txt`) | core (legado na raiz psp) | existente, puro |
| `psp/library_meta.{h,c}` | Favoritos, recentes, playtime e filtros persistidos | core (legado na raiz psp) | existente, puro |
| `psp/platform/fs_port.h` | Porta link-time de filesystem (`fs_port_*`) | platform (porta) | novo (T4) |
| `psp/platform/clock_port.h` | Porta link-time de relógio/tempo (`clock_port_*`) | platform (porta) | novo (T4) |
| `psp/platform/display_hal.{h,c}` | HAL de display/framebuffer (`pgScreen*`, `pgSetMenuFbMode`) | platform | planejado (T12) |
| `psp/platform/input_hal.{h,c}` | HAL de input (`get_pad*`, `pgwaitPress`) | platform | planejado (T13) |
| `psp/platform/psp_settings_io.{h,c}` | Leitura/escrita de INI global e por ROM (CRC32) | platform | planejado (T10) |
| `psp/platform/psp_savedata.{h,c}` | Saves/cheats/state e `checkdirs` (adapter PSP) | platform | planejado (T11) |
| `psp/platform/psp_beep_audio.{h,c}` | Beeps/áudio de menu | platform | planejado |
| `psp/platform/psp_usb.{h,c}` | USB storage (PRX) | platform | planejado |
| `psp/platform/app_audio_me.{h,c}` | Thread de áudio/ME e sincronização | platform | planejado (T24) |
| `psp/platform/app_s9x_bridge.{h,cpp}` | Callbacks/ponte com núcleo S9x | platform | planejado (T26) |
| `psp/ui/font_bitmap.{h,c}` | Fonte 1:1 e render de texto (`pgPrint*`, SJIS/zenkaku) | ui | planejado (T12) |
| `psp/ui/draw_primitives.{h,c}` | Primitivas de desenho (`pgDrawFrame`, `pgFillBox*`) | ui | planejado |
| `psp/ui/image_blit.{h,c}` | Blit de imagem/erro (`image_put*`, `ErrorMsg`) | ui | planejado |
| `psp/ui/psp_ui.{h,c}` | Widgets de UI compartilhados (já existente) | ui | existente |
| `psp/theme.h` | Tokens de cor/métrica Indigo Pixel (BGR555, 480×272) | ui | existente |
| `psp/features/library/*` | Fatias da biblioteca (split-pane, modais, picker) | features | planejado (T15–T17) |
| `psp/features/menu/*` | Fatias do menu in-game (vídeo, áudio, inputs, states, cheats, etc.) | features | planejado (T18–T23) |
| `psp/features/rom/app_rom_lifecycle.*` | Ciclo de vida de ROM (init/open/close) | features | planejado (T25) |
| `psp/features/viewer/app_osk_scroll.*` | OSK/scroll de texto e viewer | features | planejado (T27) |
| `psp/assets/*` | Blobs de dados puros (fontes, sons, `no_cover_art.h`, `savedata_res.h`, etc.) | assets | fronteira definida (T5) |
| `psp/psp_msg.{c,h}` | Tabelas de mensagens PT-BR/EN (Shift-JIS preservado) | assets/mensagens | existente (NÃO reencodar) |
| `psp/filer.c` | Browser de arquivos/biblioteca (legado monolítico) | legado | em migração |
| `psp/menu.c` | Menu in-game (legado monolítico) | legado | em migração |
| `psp/pg.c` | Vídeo/input/font primitivos (legado monolítico) | legado | em migração |
| `psp/psp_utils.c` | Utilitários mistos (legado; unity-build via `psp.cpp`) | legado | em migração |

> **Regra prática:** módulos marcados como "planejado" só devem ser criados na tarefa indicada. Módulos "legado" permanecem até a tarefa de extração correspondente.

---

## 🔒 Regras de Dependência (Direção Única)

1. `psp/core/` **não depende de nada** do PSP: apenas libc C padrão. **Proibido** `#include "psp.h"` e `#include <psp*.h>`.
2. `psp/assets/` contém **dados puros** (tabelas/const). Não contém lógica de runtime.
3. `psp/platform/*.h` (portas) depende apenas de `psp/core/` e libc (tipos C padrão / forward declarations).
4. `psp/platform/*.c|cpp` (adapters PSP) implementa portas usando PSPSDK; pode depender de `core/`, `assets/` e do núcleo SNES apenas nos bridges explícitos (`app_s9x_bridge`, `app_audio_me`).
5. `psp/ui/` depende de `theme.h`, `core/`, `assets/` e portas HAL (`platform/display_hal.h`, `platform/input_hal.h`).
6. `psp/features/` depende de `ui/`, `core/`, `platform/` e `psp/psp_msg.h`. Não inclui adapters PSP diretamente quando existir porta.
7. `psp/psp.cpp` (composition root) é o **único** ponto que liga inicialização de todos os subsistemas.
8. **Sem unity-build** em código executável: proibido `#include "*.c"` em `psp/{platform,core,features,ui}/`.
9. **Regra dos 2 adaptadores:** só criar porta (`*_port.h`) quando houver 2 consumidores reais (PSP + host/test fake). Sem wrapper raso de 1 linha.

Essas regras são verificadas por `python scripts/check_arch.py --strict`.

---

## 📏 Orçamento e Limites

- Teto de **450 linhas** por arquivo `.c/.cpp` refatorado em `psp/{platform,core,features,ui}/`.
- `psp/psp.cpp` (composition root): teto **≤ 650 linhas** (ativado no gate da Fase 5).
- Isentos do teto de tamanho (dados/legado congelado): `psp/assets/*`, `psp/psp_msg.c`, núcleo SNES na raiz e arquivos legados ainda não extraídos.

---

## 📊 Módulos da Fase 5 (extraídos em `psp/platform` e `psp/features`)

| Módulo | Linhas | Camada |
| :--- | :--- | :--- |
| `psp/psp.cpp` | 609 | composition root (≤ 650) |
| `psp/platform/app_globals.cpp` | 188 | platform |
| `psp/platform/app_globals.h` | 158 | platform |
| `psp/platform/app_psp_input.cpp` | 385 | platform |
| `psp/platform/app_psp_init.cpp` | 100 | platform |
| `psp/platform/app_audio_me.cpp` | 332 | platform |
| `psp/platform/app_audio_me.h` | 42 | platform |
| `psp/platform/app_audio_debug.cpp` | 228 | platform |
| `psp/platform/app_audio_thread.cpp` | 237 | platform |
| `psp/platform/app_s9x_bridge.cpp` | 403 | platform |
| `psp/platform/app_s9x_bridge_display.cpp` | 418 | platform |
| `psp/platform/app_s9x_bridge.h` | 28 | platform |
| `psp/features/viewer/app_osk_scroll.cpp` | 351 | features/viewer |
| `psp/features/viewer/app_osk_scroll.h` | 17 | features/viewer |
| `psp/features/viewer/app_scroll_message.cpp` | 350 | features/viewer |
| `psp/features/rom/app_rom_lifecycle.cpp` | 443 | features/rom |
| `psp/features/rom/app_rom_lifecycle.h` | 17 | features/rom |
| `psp/message.c` | 124 | assets/mensagens |

> Todos os arquivos acima respeitam o teto de 450 linhas (exceto `psp/psp.cpp`, cujo teto é ≤ 650). Build Docker `make -j4 user` exit 0, zero `-Wodr`/duplicate symbols; `check_arch --strict --check-root` PASS; host tests 4/4 PASS.

## 🧭 Playbook de Leitura (≤ 3 arquivos) para Modelos Menores

Antes de editar, leia **no máximo 3 arquivos**:

1. **Este mapa** (`docs/CODE-STRUCTURE.md`) — localize o módulo e a camada.
2. **O header/contrato** do módulo alvo (`.h`, ≤ 80–150 L) — entenda a interface e a posse de memória.
3. **A implementação ou o trecho exato** indicado pela tarefa (`.c/.cpp`, ≤ 450 L) — edite só ali.

Regras de execução:
- **1 módulo por tarefa/commit**; não misture mover arquivo + mudar lógica.
- **Contratos de memória explícitos**: todo header diz quem aloca e quem libera (*caller-owned* ou par `create/destroy`).
- **Zero `extern` ad-hoc** espalhado: prefira structs de contexto (`AppSettings`/`AppPaths`) ou getters.
- **Verificação curta**: rode o gate da tarefa e reporte apenas `PASS/FAIL` + linhas de erro.

---

## ✅ Guardrails

- `python scripts/check_arch.py --selftest` — valida o próprio verificador.
- `python scripts/check_arch.py --strict` — valida fronteiras/tamanho/includes proibidos/ciclos.
- `python tests/run_host_tests.py` — testes host (manter contagem >= baseline).
- Build PSP: `docker run --rm -v "<repo>:/work" -w /work ghcr.io/pspdev/pspdev:latest sh -c "make user"`.
