---
id: "DEC-TEC-001"
title: "Decisão Técnica: Identidade Indigo Pixel, branding ShadowSneS e PT-BR"
date: "2027-01-02"
status: "vigente"
superseded_by: null
category: "decisoes-tecnicas"
tags: ["decisao-tecnica", "ui", "branding", "pt-br"]
immutable: true
---

# DEC-TEC-001: Identidade Indigo Pixel, branding ShadowSneS e PT-BR

## Contexto e Problema
Era necessário dar coesão visual entre o ShadowSneS e o aplicativo irmão ShadowGBA no PSP (`480×272`, BGR555), atualizar o nome visível da aplicação (removendo `Snes9xTYLcm 0.4.2 Mod`) e traduzir a interface para PT-BR sem quebrar saves nem configurações existentes.

## Alternativas Avaliadas

| Alternativa | Prós | Contras | Veredito |
| :--- | :--- | :--- | :--- |
| **Renomear tudo (inclusive `TARGET`, `s9xTYL.ini`, `S9XTYLSAVES`)** | Nome único em todo o código | Quebra compatibilidade de saves/perfis/testes e exige migração | Rejeitada |
| **Manter `Snes9xTYL` visível e adicionar idioma separado só para locale PT** | Menor diff | PPSSPP em inglês continuaria exibindo inglês e nome antigo | Rejeitada |
| **Indigo Pixel + branding visível `ShadowSneS` + PT-BR ASCII-safe no bloco padrão + internos preservados** | Coesão imediata com ShadowGBA, zero quebra de saves/configs, legibilidade nítida 1:1 | Mantém nomes legados apenas internamente (`s9xTYL.ini`, `snes9xTYL.prx`) | **Escolhida** |

## Decisão e Justificativa
- Paleta centralizada **Indigo Pixel** BGR555 em `psp/theme.h` com biblioteca split-pane (`psp/filer.c`, `psp/cover.{h,c}`, `psp/metadata.{h,c}`, `psp/library_meta.{h,c}`) carregando exclusivamente `covers/<rom>.png` → `no_cover_art.h`.
- Renderização bitmap 1:1 nítida em `psp/pg.c` (`pg_shadow = 0`, sem antialias 3×3) igual ao ShadowGBA.
- Branding visível unificado em `ShadowSneS` (`makefile_multi`, `PARAM.SFO`, `psp/psp_msg.c`, `psp/psp_utils.c`, artes `data/pic0.png`, `data/pic1.png`, `data/icon0.png`, `data/splash.png`, `data/no_cover.png` e ícones XMB pixel-art 16×16).
- Tradução PT-BR ASCII-safe aplicada ao bloco padrão (`MSG_EN` em `psp/psp_msg.c`), `psp/filer.c`, `psp/menu.c`, `psp/help_data.c` e `psp/psp.cpp`, mantendo `MSG_JA` e `MSG_CH` intactos (exceto atualização do nome para `ShadowSneS`).

## Consequências e Impactos
- **Pontos Positivos:** UI nítida e coesa com o ShadowGBA, título `ShadowSneS` no PPSSPP/XMB e compatibilidade preservada com saves (`S9XTYLSAVES`) e configs (`s9xTYL.ini`).
- **Trade-offs / Riscos:** `PARAM.SFO` precisa ser apagado ao alterar `EMUNAME_VERSION` no `makefile_multi`; caracteres acentuados não devem ser usados em strings de UI enquanto `hankaku_font12` for a fonte ativa.
