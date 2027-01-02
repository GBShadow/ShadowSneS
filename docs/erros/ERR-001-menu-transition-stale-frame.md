---
id: "ERR-001"
title: "Transição legada de root_menu() deixava frame congelado no PPSSPP"
date: "2027-01-02"
evidence: "verificado"
source_refs:
  - "psp/menu.c"
  - "psp/psp.cpp"
---

## Sintoma

Ao abrir o menu em *The Legend of Zelda: A Link to the Past (USA)* no PPSSPP, a tela parecia congelada no gameplay até forçar redesenho da janela (duplo clique / tela cheia).

## Causa comprovada

O trace instrumentado (`zmenu.log`) confirmou que `before_pause()`, `StopSoundThread()`, `menu_buildbg()`, `fx_init()` e o primeiro `menu_basic()` executavam normalmente sem travamento. A causa era a transição legada `switch (rand() & 1)` na entrada e saída de `root_menu()` em `psp/menu.c`, que alternava `pg_drawframe ^= 1` diretamente sem chamar `pgScreenFlipV2()` para atualizar o framebuffer exibido no PPSSPP.

## Correção aplicada

- Substituídas as transições legadas de entrada e saída em `root_menu()` por sincronização direta de duplo buffer (`menu_basic(0); pgScreenFlipV2(); pgCopyScreen();` na entrada e `pgFillAllvram(COLOR_PIXEL_GROUND); pgScreenFlipV2();` na saída).
- Removido todo o trace temporário `[DEBUG-zmenu]` de `psp/psp.cpp` e `psp/menu.c`.
- Testes de regressão host (`3/3` suítes, `0` falhas) e build PSP (`make user`) validados com exit code `0`.
