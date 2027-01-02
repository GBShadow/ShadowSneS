---
id: "DEC-TEC-002"
title: "Decisão Técnica: Ports seletivos do ecossistema snes9xTYL e atribuição de créditos"
date: "2027-01-02"
status: "vigente"
superseded_by: null
category: "decisoes-tecnicas"
tags: ["decisao-tecnica", "upstream", "creditos", "core", "performance"]
immutable: true
---

# DEC-TEC-002: Ports seletivos do ecossistema snes9xTYL e atribuição de créditos

## Contexto e Problema
O repositório de origem do fork (`173210/snes9xTYL`, HEAD `0f82df6`) está inativo desde `2015-10-03`, mas concentra 10 issues abertas relevantes e o PR #25 (`2026-04-08`), que consolida melhorias históricas de `esmjanus/snes9xTYL` (até 2018) e `OniMock/snes9xTYL` (até 2026). Fazer merge direto do PR #25 conflitaria com a arquitetura modular (`psp/{core,platform,ui,features}/`), com o tema **Indigo Pixel** e com a sanitização UTF-8/ASCII de `memmap.cpp`.

## Alternativas Avaliadas

| Alternativa | Prós | Contras | Veredito |
| :--- | :--- | :--- | :--- |
| **Merge direto do PR #25** | Traz tudo de uma vez | Quebra arquitetura modular, reescreve `psp/filer.c`/`psp/psp_msg.c`, reintroduz Shift-JIS bruto em `memmap.cpp` | Rejeitada |
| **Port seletivo por lotes respeitando `check_arch.py` e testes host** | Mantém modularidade, baixo risco de regressão, rastreabilidade clara por commit e autor | Requer adaptação manual em alguns pontos | **Escolhida** |

## Decisão e Justificativa
As melhorias são portadas de forma seletiva em módulos isolados, com validação por `scripts/check_arch.py --strict --check-root`, `tests/run_host_tests.py` e clean build Docker (`0` erros, `0` `-Wodr`).

### Referências de Código e Créditos

| Melhoria / Arquivo | Origem / Referência | Autores / Créditos |
| :--- | :--- | :--- |
| **Base do emulador PSP** | `173210/snes9xTYL` (`0f82df6`) | `yoyofr`, `173210`, equipe Snes9x / LJP |
| **Brunnis input lag fix** (`cpuexec.h`, `cpuexec_opti.cpp`, `gfx.cpp`) | `esmjanus/snes9xTYL` via `173210/snes9xTYL#25` (`25d6504`, `f947b55`), originário de `snes9x2010` | `Brunnis`, `esmjanus` |
| **SPC7110 / Tengai Makyou Zero** (`spc7110dec.*`, `spc7110emu.*`, `map_mirror` em `memmap.cpp`) | `esmjanus/snes9xTYL` (`4c925fd`) | `byuu`, `neviksti`, `DougRPG`, `esmjanus` |
| **Deferred PPU register writes `$212C–$2131`** (`ppu.h`, `ppu.cpp`, `cpuexec_opti.cpp`) | `esmjanus/snes9xTYL` (`fec7d0b`), baseado em `snes9x_3ds` | `bubble2k16`, `esmjanus` |
| **Otimização SuperFX `ForCheck`/`ForUse`** (`fxemu.cpp`) | `esmjanus/snes9xTYL` (`4641dd4`) | `esmjanus` |
| **Tabela de fonte Latin-1 (`0xA0–0xFF`)** (`psp/fontLatin1.c`) | `OniMock/snes9xTYL` (`46c3685`) | `OniMock` |
| **Otimização Offset-Per-Tile** (`gfx_psp.cpp`) | `esmjanus/snes9xTYL` (`f572cf6`), baseado em `snes9x_3ds` | `bubble2k16`, `esmjanus` |
| **Suporte a ExHiROM (`exhirom.cpp`, issue #20)** | `esmjanus/snes9xTYL` / `OniMock/snes9xTYL` (PR #25) | `esmjanus`, `OniMock` |
| **Suporte a OBC1 (`obc1.{h,cpp}`)** | `esmjanus/snes9xTYL` / `OniMock/snes9xTYL` (PR #25) | `zsKnight`, `pagefault`, `Kris Bleakley`, `sanmaiwashi` |
| **Suporte a DSP-3 / DSP-4 (`dsp3emu.c`, `dsp4.{h,cpp}`)** | `esmjanus/snes9xTYL` (`03085d1`) | `Snes9x team`, `esmjanus` |
| **Criação automática silenciosa de `SAVES`** (`psp/platform/psp_savedata.cpp`) | Issue `173210/snes9xTYL#17` (design próprio ShadowSneS) | `ShadowSneS` |
| **Controle de volume (`0–100%`) e Autofire (issue #24)** | `psp/core/input_autofire.{h,c}` (inspirado em `66c3820` e issue `#24`) | `ShadowSneS` |

## Consequências e Impactos
- **Pontos Positivos:** atribuição transparente de autores e commits, menor latência de entrada, melhor FPS em jogos pesados em PPU/SuperFX, suporte a acentos Latin-1 UTF-8, controle de volume, autofire e criação automática da pasta de saves.
- **Trade-offs / Riscos:** mudanças em headers do core (ex.: `struct InternalPPU` em `ppu.h`) exigem `make clean` antes do link `-flto` para evitar violações de ODR (`-Wodr`).
