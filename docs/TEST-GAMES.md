# Lista de Jogos para Teste — ShadowSneS

Checklist de ROMs recomendadas para validar em PPSSPP e PSP real as correções, otimizações e melhorias portadas (referência técnica em [`docs/decisoes-tecnicas/DEC-TEC-002-upstream-ports-and-credits.md`](./decisoes-tecnicas/DEC-TEC-002-upstream-ports-and-credits.md)).

## 1. Já ativos neste build

### Input lag (Brunnis) + Autofire (issue #24)
- [ ] **Super Mario World** — resposta de pulo e `Autofire: A / B`
- [ ] **Mega Man X** — disparo contínuo com `Autofire`
- [ ] **Contra III: The Alien Wars** — disparo contínuo com `Autofire`
- [ ] **Super Metroid** — resposta de controles e ajuste de volume

### Deferred PPU Register Writes (`$212C–$2131`)
- [ ] **Final Fantasy VI** (FF III US) — ganho de FPS e transparências em scanline
- [ ] **Chrono Trigger** — janelas, blending e efeitos de tela
- [ ] **Donkey Kong Country 2** — fases aquáticas (issue #21)

### Offset-Per-Tile otimizado (`gfx_psp.cpp`)
- [ ] **Super Mario World 2: Yoshi's Island** — camadas móveis e efeitos de fundo
- [ ] **Donkey Kong Country** / **Donkey Kong Country 2**

### SuperFX (`ForCheck`/`ForUse` em `fxemu.cpp`)
- [ ] **Star Fox** / **Star Fox 2**
- [ ] **Stunt Race FX**
- [ ] **Super Mario World 2: Yoshi's Island**

### SPC7110 / Tengai Makyou Zero
- [ ] **Tengai Makyou Zero** (JP ou tradução EN)
- [ ] **Far East of Eden Zero** / **Momotarou Dentetsu Happy**

### ExHiROM (`> 6 MB`, issue #20)
- [ ] **Fire Emblem: Seisen no Keifu** (tradução/hack expandida de 8 MB)
- [ ] **Tales of Phantasia** (6 MB — regressão de `TalesROMMap`)
- [ ] **Daikaijuu Monogatari II**

### Volume de áudio (`0–100%`), `SAVES/` automático e regressão GE/menu
- [ ] **The Legend of Zelda: A Link to the Past** — abrir/fechar menu `HOME` em `zoom 4/3` sem travar nem manter frame antigo; testar ajuste de volume
- [ ] **Mighty Morphin Power Rangers: The Movie** — regressão geral e áudio
- [ ] Confirmar criação automática silenciosa de `SAVES/` ao apagar a pasta antes do boot (issue #17)

### Fonte Latin-1 (`0xA0–0xFF`)
- [ ] Qualquer ROM renomeada com acentos PT-BR (ex.: `Ação e Aventura (BR).sfc`)

---

## 2. Próximo lote (chips pendentes de roteamento/port)

### OBC1 (módulo já compilado; falta rotear `MAP_OBC1` em `memmap.cpp`)
- [ ] **Metal Combat: Falcon's Revenge**

### DSP-3 / DSP-4 (lote dedicado futuro)
- [ ] **SD Gundam GX** (DSP-3)
- [ ] **Top Gear 3000** (DSP-4)

### Regressão DSP-1 (quando portar DSP-3/4)
- [ ] **Super Mario Kart**
- [ ] **Pilotwings**
- [ ] **F-Zero**
