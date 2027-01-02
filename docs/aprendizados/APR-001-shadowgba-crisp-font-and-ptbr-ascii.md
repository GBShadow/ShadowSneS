---
id: "APR-001"
title: "Aprendizado: Fonte nítida estilo ShadowGBA e PT-BR ASCII-safe no PSP"
date: "2027-01-02"
category: "aprendizados"
tags: ["aprendizado", "ui", "psp", "fonte", "i18n"]
transferivel: "projeto"
---

# APR-001: Fonte nítida estilo ShadowGBA e PT-BR ASCII-safe no PSP

## Contexto
Ao alinhar a identidade visual do ShadowSneS com o ShadowGBA e traduzir a interface para português brasileiro (PT-BR), o texto parecia borrado/diferente do ShadowGBA e precisava evitar caracteres quebrados na fonte embutida.

## Lição / Padrão Identificado
1. **Glifos idênticos, renderizador diferente:** a comparação byte a byte dos 95 caracteres ASCII (`0x20–0x7E`) entre `shinonomefont.c`/`gbkfont.c` (ShadowGBA) e `hankaku_font12` em `psp/fontNaga12.c` (ShadowSneS) mostrou **0/95 diferenças**. A diferença visual vinha exclusivamente do filtro 3×3 (`ANTIALIAS_CODE`) e da sombra projetada (`pg_shadow = 1`) em `psp/pg.c`, que borravam e escureciam especialmente texto escuro sobre fundo lavanda.
2. **PT-BR obrigatoriamente ASCII-safe:** `hankaku_font12` possui apenas 160 glifos (`0x20–0x7F` ASCII e `0xA0–0xDF` katakana). Bytes em `0x80–0x9F` ou `>= 0xE0` são tratados como lead bytes Shift-JIS em `mh_print_buff` / `mh_length`. Qualquer acento UTF-8 ou Latin-1 quebra a renderização.
3. **Preservação de Shift-JIS em `psp_msg.c`:** `psp/psp_msg.c` mistura inglês com `MSG_JA`, `MSG_CH` e o símbolo `℃` (`0x81 0x8E`). Edições automatizadas devem operar em `latin1`/bytes puros com verificação de paridade de chaves e especificadores `printf`.

## Como Aplicar na Prática
- Plotar `hankaku_font12`, `zenkaku_font12` e `pgPutChar` em 1:1 nítido (`vr[y1*pitch + x1] = (unsigned short)col`), com `pg_shadow = 0`.
- Manter todas as strings PT-BR sem acentuação (`Opcoes`, `Configuracoes`, `Audio`, `Nao`, `Padrao`) e validar ausência de bytes `> 0x7F` (exceto `0x81 0x8E`).
