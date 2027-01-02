# Plano de Design System & UX — ShadowSneS (Indigo Pixel)

> **Status:** Aguardando aprovação explícita do usuário para **Identidade (tokens)** e **Plano de UX** antes de qualquer implementação.

## 1. Identidade Visual — Indigo Pixel (Aprovada como Direção A)

| Token | Hex | BGR555 (`RGB_555`) | Uso |
| :--- | :--- | :--- | :--- |
| `background` | `#0d0c18` | `(1, 1, 3)` `0x0c21` | Fundo principal e canvas |
| `surface` | `#151326` | `(2, 2, 4)` `0x1042` | Topbar, rodapé, painéis, modais |
| `surfaceAlt` | `#1e1a36` | `(3, 3, 6)` `0x1863` | Ícone ativo, hover/destaque secundário |
| `border` | `#2e294d` | `(5, 5, 9)` `0x24a5` | Bordas de 1px, divisórias, grade sutil |
| `text` | `#f2eef7` | `(30, 29, 30)` `0x7bbe` | Texto principal (16.9:1 sobre fundo) |
| `mutedText` | `#b4adc9` | `(22, 21, 25)` `0x66b6` | Legendas, metadados secundários (8.5:1) |
| `primary` | `#9b72ff` | `(19, 14, 31)` `0x7dd3` | Barra selecionada, títulos, ícones de botão (5.4:1) |
| `primaryStrong` | `#7e52e8` | `(15, 10, 29)` `0x754f` | Ênfase, borda ativa dupla |
| `onPrimary` | `#120b24` | `(2, 1, 4)` `0x1022` | Texto sobre barra lavanda (5.68:1) |
| `ok` | `#7bc96f` | `(15, 25, 13)` `0x372f` | Sucesso, carregador AC, favorito salvo (9.0:1) |
| `danger` | `#e05545` | `(28, 10, 8)` `0x215c` | Alertas, confirmações destrutivas (4.82:1) |

## 2. Arquitetura de Telas (480×272 nativo PSP)

### A. Biblioteca / Lista de Jogos (`psp/filer.c`) — Split-Pane igual ao ShadowGBA
- **Topbar (`y: 0..23`):** `ShadowSneS` (esquerda, `primary`) | `Library` + chip `[FAV]`/`[REC]`/`[FLT]` quando ativo (direita, `text`).
- **Lista à esquerda (`x: 0..215`, `y: 24..249`):**
  - 16–18 linhas legíveis com badge em caixa `[SNES]`, `[ZIP]`, `[DIR]` (largura fixa `32px`), nome truncado com `...` e marcador `■` em lavanda quando favorito.
  - Item focado: faixa cheia `#9b72ff` com texto escuro `#120b24`.
- **Divisória vertical (`x: 216`):** 1px `#2e294d`.
- **Painel de detalhes à direita (`x: 218..479`, `y: 24..249`):**
  - Caixa de capa `124×84` (`covers/<rom_basename>.png` com aspect-fit e borda `#2e294d`; fallback `NO_COVER` embutido — sem misturar `.jpg` de `SaveDir/`).
  - Ao lado da capa: `Played:` + `Xh Ym` (`primary`) quando houver tempo registrado.
  - Abaixo da capa: título da ROM (`primary`), `Type: ROM SNES` (ou `ZIP`), linha resumida `Year | Genre | Players`, `Dev / Publisher` e até 3 linhas de `Description` (lidas de `covers/<rom_basename>.txt`, mesmo formato do ShadowGBA).
  - Rodapé interno do painel direito: relógio/data + status da bateria.
- **Rodapé (`y: 250..271`):** atalhos com badges coloridos em lavanda (`O Open`, `X Back`, `^ Folder`, `[] Options`) + contagem de itens à direita.
- **Modal `LIBRARY OPTIONS` (`□`):** caixa `#151326` com borda `#9b72ff`:
  - `View: All / Favorites / Recent`
  - `Favorite: Add [*] / Remove [*]`
  - `Genre: All / ...`
  - `Year: All / ...`
  - `Search: (none)` (teclado ASCII simples via `danzeff` ou seletor rápido)
  - `Clear filters`
  - `Close`

### B. Menu XMB & Painel Lateral (`psp/menu.c`)
- **Estrutura preservada:** barra horizontal de categorias no topo + painel lateral deslizante à direita (`x: 280..479`).
- **Estilo atualizado:** tokens Indigo Pixel em todas as constantes (`TITLE_COL`, `PATH_COL`, `FILE_COL`, `DIR_COL`, `SEL_COL`, `INFOBAR_COL`, `MENU_VAL_COL`, `CHEATS_*`).
- **Ícones (`data/icon_*.c` / `.bmp`):** recoloridos para a paleta lavanda/creme/índigo mantendo as silhuetas atuais.
- **Efeito de fundo (`psp/menu_fx.c`):** substitui a malha 3D arco-íris por grade pixelada `16×16` em `#2e294d` suave com varredura vertical discreta em lavanda (muito leve na CPU/GU, respeita `os9x_menufx`).

### C. Modais, Confirmações e Alertas (`psp/psp_ui.c`)
- Substitui `BOX_COLOR` vermelho antigo e `FRAME_COLOR` por `surface` (`#151326`) com moldura `#9b72ff` (ou `#e05545` em alertas destrutivos).
- Substitui o efeito pisca-pisca branco RGB em `menu_alertmsg` por barra lavanda com pulso calmo.

### D. Kit de Artes Pixel-Art (`data/`)
- `icon0.png` (`144×80`) — cartucho SNES com borda lavanda, emblema `S` e cantoneiras.
- `pic0.png` (`310×180`, RGBA) — logo `ShadowSneS / FOR PSP` sobre fundo transparente.
- `pic1.png` (`480×272`) — wallpaper escuro `#0d0c18` com grade sutil à esquerda e console SNES US à direita.
- `splash.png` (`480×272`) — tela de abertura `ShadowSneS / PSP HOMEBREW EDITION`.
- `no_cover.png` (`124×84`) + `psp/no_cover_art.h` (BGR555 embutido).

## 3. Controles, Estados e Resiliência

- **Controles na Biblioteca:** `▲▼` navegar, `L/R` pular página, `O` abrir/executar (respeita `os9x_btn_positive_code`), `X` voltar (respeita `os9x_btn_negative_code`), `△` alternar pasta/ROMs, `□` `LIBRARY OPTIONS`, `Select` alternar `All -> Favorites -> Recent`.
- **Estado vazio / filtro sem resultado:** painel exibe `No matching ROMs` / `Empty folder` e orienta pressionar `[] Options` ou `Select`.
- **Carregamento seguro:** capa PNG limitada a `2 MB` / `2048×2048` com cache LRU de 8 slots (`~166 KB` RAM BGR555) e `.txt` limitado a `4 KB` com cache LRU de 8 slots (`~3 KB`). Leitura adiada enquanto o usuário segura botões (`nopress`) para rolagem sem engasgos.
- **Compatibilidade com ShadowGBA:** mesma estrutura `covers/<rom_basename>.png` e `covers/<rom_basename>.txt` para reutilizar diretamente o ecossistema de scraper.
- **Build:** atualização de `makefile_multi` (e `makefile` se aplicável) para embutir `PSP_EBOOT_ICON`, `PSP_EBOOT_PIC0`, `PSP_EBOOT_PIC1` e compilar os novos módulos `psp/cover.c`, `psp/metadata.c`, `psp/library_meta.c`.
