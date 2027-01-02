---
id: "ERR-002"
title: "Cache de framebuffer GE no PPSSPP e PARAM.SFO desatualizado"
date: "2027-01-02"
evidence: "verificado"
source_refs:
  - "psp/pg.c"
  - "psp/menu.c"
  - "makefile_multi"
---

## Sintoma

1. Mesmo após a correção de `ERR-001`, o menu ainda não aparecia em *The Legend of Zelda: A Link to the Past (USA)* no PPSSPP até alternar tela cheia; após corrigir a abertura, restava fantasma do menu nas laterais pretas do modo `zoom 4/3`.
2. Após alterar `EMUNAME_VERSION` em `makefile_multi` para `ShadowSneS`, o título da janela no PPSSPP permaneceu `Snes9xTYLcm 0.4.2 Mod`.

## Causa comprovada

1. **Framebuffer caching do PPSSPP:** depois que o jogo renderiza via `sceGu`, o PPSSPP mantém `0x04000000`/`0x04044000` em cache de textura GPU e ignora escritas diretas da CPU em `0x44000000` até ocorrer reset da swapchain ou transferência GE explícita (`sceGuCopyImage`). Na saída do menu, o mesmo cache preservava o último frame do menu nas barras laterais de `zoom 4/3`.
2. **`PARAM.SFO` cacheado:** o `make user` não regenerou o `PARAM.SFO` já existente em disco ao mudar `EMUNAME_VERSION`/`PSP_EBOOT_TITLE` em `makefile_multi`.

## Correção aplicada

- Adicionado `pgSetMenuFbMode(int enabled)` em `psp/pg.c` usando buffer dedicado em RAM principal (`pg_cpu_fb[LINESIZE * 272]`, sem colidir com `tile_texture[0..2]` em VRAM) transferido via `sceKernelDcacheWritebackRange` + `sceGuCopyImage` em cada `pgScreenFlip()`.
- Na saída (`pgSetMenuFbMode(0)`), `pg_cpu_fb` é zerado e copiado via `sceGuCopyImage` para os dois buffers de exibição (`0x04000000` e `0x04044000`).
- Regeneração explícita com `rm -f PARAM.SFO EBOOT.PBP && make user` no Docker; `strings PARAM.SFO` confirmou `TITLE = ShadowSneS` e a janela do PPSSPP exibiu `PPSSPP v2.0.2 - ShadowSneS`.
