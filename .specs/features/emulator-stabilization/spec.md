# Emulator Stabilization Specification

## Problem Statement

O emulador **ShadowSneS** (`Snes9xTYLcm/mecm 0.4.2 Mod` para PSP) não compila no toolchain atual (`pspdev/pspdev:latest`, GCC 15.2.0 — 35 linhas de erro e 392 warnings) e acumula falhas críticas de estabilidade em execução: regressões dos backports parciais do Snes9x 1.53 (savestates quebrados para todos os jogos e SA-1), overflows de pilha/heap/BSS, loops infinitos, dereferências nulas, corrupção de memória em Adhoc/ZIP/C4/OpenSPC++/Cheats, condições de corrida entre CPU/ME/GE e vazamentos de memória/descritores. O objetivo desta especificação é estabilizar o build multi-variante, eliminar os defeitos de memória/crash/regressão comprovados e instituir gates automatizados (`pspdev` Docker + `cppcheck` + testes de regressão no host).

## Goals

- [ ] **Build verde multi-variante**: compilar e linkar sem erros as 6 variantes do `makefile` (`user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`) e executar `make clean` limpo em `pspdev/pspdev:latest` (GCC 15.2.0).
- [ ] **Zero regressões de savestate e crashes críticos no núcleo**: restaurar sincronização de `Registers.PCw`/`SA1Registers.PCw`, serializar `Memory.C4RAM` e eliminar loops infinitos, overflows e dereferências nulas em C4, SPC7110, DMA, `CMemory::Init` e `snapshot.cpp`.
- [ ] **Segurança de memória e concorrência na camada PSP, áudio, gráficos e I/O**: eliminar todos os overflows de buffer, acessos OOB, race conditions (`me_MixSound`, `ThreadSound`, `APU_EXECUTE2`, `guDrawBuffer`, `matchingCallback`, `homehookprx`), use-after-free e vazamentos críticos comprovados.
- [ ] **Gate estático `cppcheck` limpo**: zerar os achados `error` e os achados `warning`/`portability` de segurança de memória e UB (`bufferAccessOutOfBounds`, `sprintfOverlappingData`, `uninitvar`, `nullPointerOutOfMemory`, `arithOperationsOnVoidPointer`, `shiftNegativeLHS`, `uninitMemberVar`) reportados pelo `cppcheck 2.22.0`.
- [ ] **Verificação determinística**: cobrir os caminhos lógicos isoláveis com testes automatizados no host (GCC/G++) e registrar checklist de smoke test para validação em PPSSPP/PSP real.

## Out of Scope

Explicitamente excluído desta especificação para evitar escopo descontrolado.

| Feature | Reason |
| --- | --- |
| Ativar ou finalizar o backport de BS-X (`bsx.cpp`, `bsx.h`, `_BSX_151_`) | `bsx.o` não está em `makefile_multi` e `_BSX_151_` não é definido em nenhum alvo; é código morto fora do runtime atual. |
| Completar o backport integral para Snes9x 1.53 | O objetivo é estabilizar a base existente corrigindo regressões e bugs comprovados, não migrar o núcleo inteiro. |
| Novas funcionalidades de UI, traduções ou melhorias visuais | Fora do escopo de estabilização e correção de erros. |
| Refatoração estética dos 328 warnings legados (`-Wregister`, `-Wold-style-definition`) | Ruído de código legado Snes9x 1.39 sem impacto direto em crash ou corrupção de memória; tratar apenas warnings de alto risco (UB, bounds, format, restrict, indentation onde houver bug real). |
| Correção de compatibilidade específica de jogos listados em `PROBLEMS.TXT` (Snes9x 1.39 histórico) | Problemas históricos do emulador upstream não reproduzidos/verificados no fork atual. |

---

## Assumptions & Open Questions

Todas as ambiguidades de escopo e trade-offs estão registradas abaixo (o usuário instruiu prosseguir mantendo também o `cppcheck`).

| Assumption / decision | Chosen default | Rationale | Confirmed? |
| --- | --- | --- | --- |
| Variantes de build obrigatórias | Todas as 6 variantes (`user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`) + `clean` | Erros reais afetam `FW3X` off, `USE_ADHOC=1`, `HOME_HOOK_ON=1` e `ME_ACTIVE=1`; validar todas evita que correções em uma variante quebrem outra. | n |
| Toolchain oficial de verificação | Container Docker `pspdev/pspdev:latest` (GCC 15.2.0) | Única toolchain PSP disponível localmente e mais rígida para detectar bugs reais de tipo/layout (`SceKernelTimeval*`, `narrowing`, `restrict`). | n |
| Estratégia de heap (`PSP_HEAP_SIZE_MAX()`) | Substituir por `PSP_HEAP_SIZE_KB` explícito (ou `PSP_HEAP_THRESHOLD_SIZE_KB` suportado pelo PSPSDK) deixando folga para threads (512 KB + 256 KB), OSK, Savedata e Adhoc | `PSP_HEAP_SIZE_MAX()` quebra sintaxe no PSPSDK atual e reserva toda a user partition, causando falha em alocações do sistema/threads. | n |
| Estratégia de `-flto -fwhole-program` | Manter `-flto` e avaliar/ajustar `-fwhole-program` caso entre em conflito com símbolos PRX/ASM/internos do PSPSDK (`gu_list`) | `-flto` já traz ganhos, mas `-fwhole-program` exige todos os símbolos visíveis resolvidos sem colisões ou remoções indevidas. | n |
| Escopo de `cppcheck` | Incluir `cppcheck --enable=warning,portability` com supressões explícitas apenas para ruído estrutural (`uninitMemberVarNoCtor`, `missingInclude`, `missingIncludeSystem`, `toomanyconfigs`, `uninitStructMember`, `unknownMacro`, `syntaxError` externo) | O usuário pediu explicitamente para seguir com o `cppcheck`; as 36 ocorrências atuais têm bugs reais comprovados (`decrypt.c:151`, `psp_ui.c:171,393-410`, `dsp.cpp:580`, `unzip.c:430`, `imageio.c:48-58`, `os9xZ_openspc.cpp:135`). | y |
| Testes de runtime PSP | Smoke test manual em PPSSPP/PSP real fora da automação local; automação local cobre build PSP, `cppcheck` e testes unitários de lógica isolável no host | Não há hardware PSP nem emulador PPSSPP automatizado configurado no ambiente. | n |
| Limite de escopo para `os9x_findhacks` | Corrigir apenas checagem de bounds/erros de I/O (`adr + 1 < Memory.MAX_ROM_SIZE`, `ftell`/`malloc`/`fread`) | Mantém compatibilidade com `snesadvance.dat` existente sem remover feature. | n |

**Open questions:** none - all resolved or logged above.

---

## Implicit-Requirement Dimensions Sweep

| Dimension | Resolution |
| --- | --- |
| Input validation & bounds | Coberto por `CORE-06`, `CORE-07`, `CORE-09`, `PSP-03`, `PSP-04`, `PSP-06`, `PSP-08`, `PSP-09`, `AV-01`, `AV-02`, `AV-03`, `AV-04`, `AV-05`, `AV-06`. |
| Failure / partial-failure states | Coberto por `CORE-08`, `CORE-09`, `PSP-02`, `PSP-05`, `PSP-09`, `AV-01`, `AV-03`, `AV-04`. |
| Idempotency / retry / duplicate handling | N/A because emulador local single-session não expõe API de requisição com retry/idempotência; reset/reload de ROM e savestate são cobertos em `CORE-05` e `CORE-08`. |
| Auth boundaries & rate limits | N/A because aplicativo homebrew PSP offline/local sem autenticação ou endpoints remotos. |
| Concurrency / ordering | Coberto por `PSP-01` (`me_MixSound`, `ThreadSound`, `APU_EXECUTE2`), `PSP-02` (`GeCallback`, exit), `PSP-06` (`matchingCallback` mutex), `PSP-07` (`homehookprx`), `PSP-08` (`guDrawBuffer`). |
| Data lifecycle / expiry | Coberto por `CORE-05` (`C4RAM` no savestate), `CORE-08` (cleanup em `init_snes_rom`), `PSP-05` (savestate slot 10, `checkdirs`, `os9x_getstate`), `AV-03` (`OSPC_Close`), `AV-04` (`S9xDeinitAPU`). |
| Observability | Coberto por `BLD-07`, `QA-01`, `QA-02`, `QA-03` (diagnósticos determinísticos de build, `cppcheck`, regressão e checklist de smoke test; sem telemetria remota em PSP). |
| External-dependency failure | Coberto por `BLD-01`..`BLD-07` (PSPSDK/newlib/GCC 15.2.0) e `PSP-07` (`sceKernelFindModuleByName` / firmware check). |
| State-transition integrity | Coberto por `CORE-01`, `CORE-02`, `CORE-03`, `CORE-05`, `PSP-01`, `PSP-02`, `PSP-05`, `AV-01`, `AV-02`. |

---

## User Stories

### P1: Build Multi-Variante e Compatibilidade PSPSDK/GCC 15.2.0 ⭐ MVP

**User Story**: As a desenvolvedor/mantenedor do ShadowSneS, I want todas as variantes de build compilando e linkando sem erros no PSPSDK atual (GCC 15.2.0) so that eu possa gerar binários reproduzíveis e validar correções de estabilidade.

**Why P1**: Hoje nenhuma variante compila (`make user` falha com 35 linhas de erro); sem build verde não há verificação real do emulador.

**Acceptance Criteria**:

1. WHEN `sceKernelLibcGettimeofday` is called in `psp/filer.c`, `psp/menu_fx.c`, `psp/menu.c`, `psp/psp.cpp`, `psp/psp_utils.c`, or `psp/openspc++/os9xZ_openspc.cpp` THEN the system SHALL pass a `SceKernelTimeval *` (not `struct timeval *`) so struct layout matches the PSPSDK ABI.
2. The `psp/psp.cpp` module SHALL declare heap sizing using a valid PSPSDK macro (replacing the failing `PSP_HEAP_SIZE_MAX();` at line 142) that reserves headroom in user partition for the 512 KB user thread, 256 KB sound thread, OSK, Savedata, and Adhoc allocations.
3. WHEN `os9x_getstate()` reads file timestamps in `psp/psp_state.c:12` THEN the system SHALL use the `SceIoStat` member defined by the active PSPSDK headers (`sce_st_mtime` or equivalent portable field) without compile errors.
4. The build SHALL compile `apu.cpp:621-633`, `danzeff/danzeff.c:368`, and `psp/openspc++/*.cpp` with zero narrowing errors (`~0UL`), zero implicit `memcpy` declarations (`#include <string.h>`), and zero `uint32`/`u32` typedef conflicts between `port.h:171` and `psp/openspc++/spc.h:10`.
5. WHERE `FW3X` is disabled, `USE_ADHOC=1` is enabled, or `LSB_FIRST` is undefined THEN the system SHALL compile cleanly without missing brackets (`psp/psp_msg.c:57,836`), stray characters (`ppu.h:289`), or duplicate symbol definitions (`psp/adhoc/pspadhoc.c:31-32` marked `extern`).
6. WHEN `make clean` is invoked THEN `makefile_multi` SHALL remove generated objects across `PLATFORMOBJ`, `PSP_OBJECTS`, `ZLIBOBJ`, `SPCOBJ`, `DANZOBJ`, `MEOBJ`, `NETOBJ`, and `HOMEHOOKOBJ` without rule syntax errors after `include $(PSPSDK)/lib/build.mak`.
7. WHEN `make user`, `make home`, `make adhoc`, `make me`, `make mehome`, and `make mehomeadhoc` run inside `pspdev/pspdev:latest` THEN the system SHALL exit with status `0` and emit `EBOOT.PBP` for each variant.

**Independent Test**: Executar `make clean` e cada um dos 6 alvos dentro do container `pspdev/pspdev:latest` em cópia limpa e confirmar código de saída `0` e geração de `EBOOT.PBP`.

---

### P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 ⭐ MVP

**User Story**: As a jogador/usuário do emulador, I want savestates confiáveis e coprocessadores (C4, SA-1, SPC7110, S-DD1) livres de loops infinitos, overflows e corrupção de estado so that meus jogos não travem nem percam progresso ao salvar/carregar estado.

**Why P1**: A regressão do commit `d68eaa3` quebra 100% dos savestates (e dos savestates SA-1), e bugs em C4/SPC7110/DMA/`CMemory::Init` causam crash e corrupção imediata de heap.

**Acceptance Criteria**:

1. WHEN `S9xMainLoop` exits in `cpuexec_opti.cpp:281` THEN the system SHALL synchronize `Registers.PCw = (uint16)(CPU.PC - CPU.PCBase)` (when `CPU.PCBase != NULL`) before any snapshot freeze or netplay CRC calculation.
2. WHEN `Freeze_Internal` saves SA-1 state in `snapshot.cpp:653` THEN the system SHALL synchronize `SA1Registers.PCw = (uint16)(SA1.PC - SA1.PCBase)` (when `SA1.PCBase != NULL`) prior to writing `SnapSA1Registers`.
3. WHEN `S9xSetPCBase` handles `MAP_SPC7110_ROM` in `getset.h:841` THEN the system SHALL assign `CPU.PC = CPU.PCBase + (Address & 0xffff)` after updating `CPU.PCBase`, and IF `S9xGetBasePointerC4` returns `NULL` at `getset.h:848-852` THEN the system SHALL guard against forming a NULL-page `CPU.PC`.
4. WHEN `C4DrawWireFrame` iterates backward in `c4emu.cpp:501-502` THEN the system SHALL inspect `tmp[2]` and `tmp[3]` with a lower-bound check instead of `line[2]`/`line[3]`, IF `C4Op0D` has `C41FXVal == 0 && C41FYVal == 0` THEN the system SHALL avoid division by zero, and the VFPU code in `c4.cpp:221,291` SHALL NOT partially overlap source and destination registers (`C020`/`C021`).
5. WHEN a snapshot is saved or loaded for a C4 game THEN `snapshot.cpp` and `c4emu.cpp` SHALL serialize and restore `Memory.C4RAM` (`0x2000` bytes) instead of discarding it and zeroing it on load.
6. IF guest-controlled C4 parameters exceed `Memory.C4RAM` bounds (`0x2000`) or `S9xGetMemPointer` returns `NULL` in `S9xSetC4` (`c4emu.cpp:1004-1006`), `C4DoScaleRotate` (`383-391`), `C4SprDisintegrate` (`685-698`), `C4ConvOAM` (`287-288`), or `C4TransformLines` (`544-580`) THEN the system SHALL clamp/reject the operation without writing past `0x2000` or dereferencing `NULL`.
7. IF `memory_cartrom_size() <= 0x100000` or `addr + adjust` underflows in `SPC7110::datarom_addr` (`spc7110emu.cpp:97-101,240,275`) THEN the system SHALL return a bounded offset without looping infinitely, and `S9xSPC7110PostLoadState` (`spc7110.cpp:473-478`) SHALL check `decomp_buffer[i] != NULL` and mask ring-buffer offsets by `decomp_buffer_size - 1`.
8. WHEN `CMemory::Init` executes in `memmap.cpp:261-334` THEN the system SHALL check `ROM_GLOBAL`, `ROM`, `TileCache8[TILE_2BIT/4BIT/8BIT]`, and `TileCached[TILE_2BIT/4BIT/8BIT]` for `NULL` before dereferencing them and SHALL zero the full allocated byte length (`* 2`) of `TileCached`; IF `Memory.LoadROM()` or `S9xGraphicsInit()` fails in `init_snes_rom` (`psp/psp.cpp:3525-3590`) THEN the system SHALL call `Memory.Deinit()` before returning `-1`.
9. IF `S9xDoDMA` encounters `d->ABank < 0xc0` in S-DD1 mode (`dma.cpp:146`), `malloc` failure in SPC7110 DMA (`dma.cpp:252`), or `NULL` from `GetBasePointer` in SA-1 char-conv DMA (`dma.cpp:314`), OR IF `snapshot.cpp` encounters `malloc` failure or negative `len` in `UnfreezeBlock` (`snapshot.cpp:1011,1043,1110,1134,1504,1152-1168`) THEN the system SHALL abort that operation cleanly without OOB access or `NULL` dereference.

**Independent Test**: Executar testes unitários no host para `C4DrawWireFrame`, bounds de `C4RAM`, `SPC7110::datarom_addr`, `UnfreezeBlock` com `len < 0` e round-trip de `Registers.PCw`/`SA1Registers.PCw`/`C4RAM`; validar boot e save/load state em jogos normais, C4 e SA-1 no PPSSPP/PSP.

---

### P1: Segurança de Memória, Threading e Saves na Camada PSP ⭐ MVP

**User Story**: As a jogador no PSP, I want áudio/ME estável, encerramento seguro mesmo com bateria baixa, textos Shift-JIS sem crash e savestates/diretórios funcionando corretamente so that o emulador não congele, não corrompa dados nem feche inesperadamente.

**Why P1**: Inclui crashes diretos no menu/bateria (regressão de `4d847c0`), use-after-free ao sair com bateria baixa, congelamento potencial do thread ME/som sob `-O2 -flto` e perda silenciosa de autosave `.zat`.

**Acceptance Criteria**:

1. WHILE `me_MixSound` runs in `psp/psp.cpp:871,944` the system SHALL re-read `os9x_apuenabled_ptr` and `os9x_paused_ptr` inside the loop with no uninitialized variable UB (`j`), `Settings.ThreadSound` SHALL be `volatile` (`psp/psp.cpp:1380,1461`), and `APU_EXECUTE2` (`spc700.h:298-303`) SHALL perform `volatile` reads with a bounded wait/timeout and proper memory synchronization with ME.
2. WHEN exiting with low battery (`os9x_lowbat != 0`) in `psp/psp.cpp:3891-3899` THEN the system SHALL stop the sound thread (`StopSoundThread()`/`close_snes_rom()`) before calling `low_level_deinit()`; IF `sceKernelCreateThread` fails (`psp/psp.cpp:2634-2640`) THEN the system SHALL NOT call `sceKernelStartThread` or `sceKernelWaitThreadEnd` on an invalid ID; and `GeCallback` (`psp/psp.cpp:1880`) SHALL NOT invoke non-async-safe `sprintf()`/`pgPrintBG()` inside the GE interrupt callback.
3. WHEN `show_batteryinfo()` formats battery temperature (`psp/menu.c:1254,1273`), `menu_inputName()` edits cheat names (`psp/menu.c:2990,3100-3101`), or `scroll_message_input()` converts OSK text (`psp/psp.cpp:2933-2934,2955`) THEN the system SHALL size buffers and clamp writes strictly to destination capacity (including `\0`), encoding Shift-JIS big-endian and avoiding leading NUL bytes for ASCII.
4. IF a Shift-JIS character matches `font404[]` or falls outside valid bounds in `Draw_Char_Zenkaku` / `Draw_Char_Zenkaku_shadow` (`psp/pg.c:663-671,770-778`) THEN the system SHALL skip or substitute a safe glyph without indexing `zenkaku_font12` negatively or past its end, and `SJISCopy` (`psp/filer.c:81-94`) SHALL cast bytes to `unsigned char` before range comparisons.
5. WHEN saving to `state_slot == 10` (`.zat`) in `psp/menu.c:351-364` THEN the system SHALL invoke `os9x_save(ext)`, `checkdirs()` (`psp/psp_utils.c:578-589`) SHALL append `"/SAVES"` and capture/close the `sceIoDopen(SaveDir)` descriptor on `ef0:`, and `os9x_getstate`/`os9x_loadfname`/`S9xGetSaveFilename`/`ErrorExit` SHALL guard against `NULL` `strrchr`/`fopen` returns and avoid closing uninitialized `file` handles.

**Independent Test**: Testar `show_batteryinfo()` em EN/JA/CH com temperatura de 2-3 dígitos, `menu_inputName()` com >22 chars, `scroll_message_input()` com >31 chars/ASCII, `Draw_Char_Zenkaku` com par inválido (`font404`), `SJISCopy` com bytes `0x81..0xEF`, autosave slot 10 `.zat` e encerramento com `os9x_lowbat = 1`.

---

### P1: Segurança de ZIP, Cheats, OpenSPC++ e Som (`soundux`/`apu`) ⭐ MVP

**User Story**: As a jogador que carrega ROMs ZIP, arquivos SPC, cheats e som emulado, I want leitura robusta de arquivos comprimidos/áudio/cheats so that arquivos truncados, grandes ou com tags binárias não travem nem corrompam a memória.

**Why P1**: Bugs verificados incluem buffer overflow direto em `unzip.c:1234`, BSS overflow em `cheats2.cpp:336`, OOB write em `openspc++/dsp.cpp` e crash em SPCs com tag ID666 binária.

**Acceptance Criteria**:

1. WHEN `unzGetLocalExtrafield` reads extra data in `unzip.c:1234` THEN the system SHALL read at most `read_now` bytes (`min(len, size_to_read)`), IF a ZIP entry is truncated or `inflate` stops making progress in `unzReadCurrentFile` (`unzip.c:1070-1120`) THEN the system SHALL terminate and return an error instead of looping infinitely, and `unzip.c` SHALL always NUL-terminate filename/comment buffers (`603,788`), check `ALLOC`/`szComment` for `NULL` (`429,1306`), and return an error code if `inflateInit2` fails (`940-980`).
2. IF a `.cht` file contains more than `MAX_CHEATS` (150) entries THEN `S9xLoadCheatFile` (`cheats2.cpp:336`) SHALL stop loading at `MAX_CHEATS` without overflowing `Cheat.c`, `S9xAddCheat` SHALL reset `saved` when `save_current_value == FALSE`, and `S9xSearchFor*` (`cheats.cpp`) SHALL clear trailing bits in `IRAM_BITS`.
3. WHEN `dsp::update` processes echo or BRR samples (`psp/openspc++/dsp.cpp:383-384,488,667-670,720-730`) THEN the system SHALL wrap `mem_ptr` and `echo_base` within `0x0000..0xFFFF` (byte-safe without reading/writing past `SPC_RAM[65536]`) and guard `src_dir` indexing; `spc::WriteByte` (`spc.cpp:385-390`) SHALL include `break` on `case 0xF6:`; and `os9xZ_openspc.cpp` (`100-138,180,281`) SHALL handle `OSPC_GetID666() == NULL`, reset `i = 0` before `fadetime`, check `ftell`/`malloc`/`fread`, and call `OSPC_Close()` on load failure.
4. WHEN `soundux.cpp` mixes audio THEN the system SHALL clamp `ch->sample_pointer` with `>= SOUND_DECODE_LENGTH` (`890`), wrap `READ_WORD` for BRR loop/start addresses within `IAPU.RAM[0x10000]` (`1062`), normalize negative `echo_ptr % echo_buffer_size` (`365-369`), validate `sample_count <= SOUND_BUFFER_SIZE` (`1445,1481`), and check `DummyEchoBuffer != NULL` (`1110`); `S9xInitAPU` (`apu.cpp:858-875`) SHALL check allocations for `NULL` and `S9xDeinitAPU` (`133-155`) SHALL free allocated APU buffers safely.

**Independent Test**: Executar testes unitários no host com ZIP truncado e extra field > `len`, `.cht` com 200 entradas, SPC com tag ID666 binária e `echo_base = 0xFFFE`, e BRR loop em `0xFFFF` + `sample_pointer == SOUND_DECODE_LENGTH`.

---

### P2: Estabilidade de Adhoc, PRXs (`homehookprx`/`mediaengineprx`), Blitter, Menu e Gráficos

**User Story**: As a usuário de multiplayer Adhoc, Home Hook, Media Engine e modos gráficos 0–4, I want subsistemas auxiliares livres de corrupção de pilha, race conditions e leituras OOB de VRAM so that todas as opções do emulador sejam utilizáveis sem travamentos.

**Why P2**: São caminhos de uso relevantes, mas isolados em subsistemas opcionais ou fallbacks gráficos específicos.

**Acceptance Criteria**:

1. WHEN `adhocRecv()` or `adhocRecvSendAck()` receives packets in `psp/adhoc/pspadhoc.c:650-657,722,735-755` THEN the system SHALL pass `length` (not `&length`), track received chunk sizes safely without `void *` arithmetic, synchronize `matchingCallback` mutations of `m_PspList` with a mutex, bounds-check and NUL-terminate `g_matchOptData` and `PspEntry::m_Name`, compare 6-byte MACs with `memcmp(..., 6)`, and initialize `PspSelector::m_Quit` (`selectorMenu.cpp:73`).
2. WHEN `homehookprx` unloads (`psp/homehookprx/main.c:31,87,103`) THEN the system SHALL declare `home_button` as `volatile`, allocate at least `0x1000` bytes of kernel thread stack, and call `sceKernelWaitThreadEnd(home_thread, NULL)` before returning; `mediaengineprx` (`psp/mediaengineprx/main.c:247,268-320`) SHALL check `sceKernelFindModuleByName(...) != NULL` and compare `devkitVersion < 0x03070110` in `KillME()`.
3. WHEN `guDrawBuffer` submits a GE list in `psp/blitter.c:155-157` THEN the system SHALL NOT re-enqueue the direct display list a second time without sync; `filer.c` SHALL guard against `files[-1]` when `nfiles == 0` and use `& FIO_SO_IFDIR`; `menu.c` SHALL clamp `cheats_first`/`sel`, avoid div-by-zero/infinite loop in `menu_startmusic` for 0–1 tracks, avoid underflow in `menu_swapbg`, and respect line bounds in `menu_viewfile`.
4. WHEN `psp/psp_ui.c:171,393-410`, `psp/decrypt.c:151`, `psp/imageio.c:45-61,100-102,172-175`, and `psp/img_jpeg.c:52,190-194,224-230` execute THEN the system SHALL eliminate overlapping `sprintf` UB, initialize `ret`, size `cle` to hold 32 bytes plus `\0` (or copy without NUL overflow), clamp `biClrUsed <= 256` with positive dimension checks and `image_alloc` NULL checks, and fix JPEG row indexing, grayscale bounds, `setjmp` error handling, and `cinfo` cleanup.
5. WHEN rendering VRAM backgrounds or Mode 3/4/7 in `gfx_psp.cpp`, `gfx_psp_fix.cpp`, `gfx_org.cpp`, and `gfx.cpp` THEN the system SHALL wrap `SC*`/`BPS*` pointers within the `0x8000` `uint16` elements of `VRAM[0x10000]`, clamp `LineData` reads to `< 240`, check `sceGuGetMemory(...) != NULL`, allocate distinct vertices per Mode 7 scanline without reading `VRAM[65536]`, increment `src`/`dst` in Mode 3/4 fallback copy loops (`gfx.cpp:2427-2436,2990`), and restore `GPUPack.GFX.Delta`.
6. WHEN `tile_psp.cpp` inserts or checks cached tiles (`622-635,684-695,747-759,806-818,868-880,938-950,1003-1016`) THEN the system SHALL assign `tile_type = pspConvertTile(...)` before comparing `== BLANK_TILE`, check `cache_ptr != NULL` before dereferencing, and guard vertex capacity with `>=`.

**Independent Test**: Compilar variantes `home`, `adhoc` e `mehomeadhoc` sem erros e validar em teste unitário/smoke test: `decrypt.c`, `psp_ui.c`, `imageio.c`, `tile_psp.cpp` cache hit de `BLANK_TILE`, wraparound de VRAM e troca entre Modes 0–4.

---

### P1: Gate Estático `cppcheck` e Regressão Automatizada ⭐ MVP

**User Story**: As a mantenedor do repositório, I want `cppcheck` e testes de regressão no host atuando como gates determinísticos junto ao build Docker so that defeitos de memória e UB corrigidos não voltem silenciosamente.

**Why P1**: O usuário solicitou explicitamente incluir o `cppcheck`; sem gates automatizados, regressões como as de `d68eaa3` e `4d847c0` passam despercebidas.

**Acceptance Criteria**:

1. WHEN `cppcheck --enable=warning,portability` runs across the compiled source set (with baseline noise suppressions documented) THEN the system SHALL report `0` `error` findings and `0` occurrences of `bufferAccessOutOfBounds`, `sprintfOverlappingData`, `uninitvar`, `nullPointerOutOfMemory`, `arithOperationsOnVoidPointer`, `shiftNegativeLHS`, and `uninitMemberVar` (with any external PSPSDK false positive such as `sceNetEtherNtostr` explicitly suppressed and documented inline/command).
2. WHEN the host regression test suite runs via GCC/G++ THEN the system SHALL execute assertions derived directly from `CORE-01`..`CORE-09`, `PSP-03`..`PSP-05`, `PSP-09`, and `AV-01`..`AV-06` and exit with status `0`.
3. WHEN the full build verification matrix runs in `pspdev/pspdev:latest` THEN the system SHALL produce clean `0`-error logs for all 6 variants (`user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`) and `make clean`.

**Independent Test**: Executar o comando `cppcheck` padronizado, a suíte de testes no host e a matriz de build Docker em sequência e confirmar exit code `0` em todos.

---

## Edge Cases

- IF `scePowerGetBatteryTemp()` falha no PSP Go/HBL (retornando `< 0` ou temperatura de 3 dígitos) THEN `show_batteryinfo()` SHALL formatar sem overflow em `tempStr` (cobrir EN, JA e CH).
- IF `Memory.ROM` ou `Memory.C4RAM` não puderem ser alocados (ex.: PSP-1000 com RAM limitada) THEN `CMemory::Init` e `init_snes_rom` SHALL falhar de forma controlada, liberar recursos já alocados e retornar erro sem crash.
- IF o arquivo ZIP contiver `size_filename >= 256`, `extra_field > len`, método de compressão não suportado ou EOF prematuro THEN `unzip.c` SHALL encerrar com código de erro `UNZ_*` sem overflow, sem NUL ausente e sem loop infinito.
- IF um arquivo `.spc` possuir tag ID666 binária (`buf[0x23] == 27`) ou tamanho `0`/ilegível THEN `os9xZ_openspc.cpp` SHALL rejeitar ou tocar sem dereferenciar `NULL` e chamar `OSPC_Close()`.
- IF `menu_startmusic` for chamado com `0` ou `1` faixa em modo aleatório THEN o sistema SHALL retornar ou tocar a única faixa sem divisão por zero nem loop infinito.
- IF `nfiles == 0` no file browser (`psp/filer.c`) THEN pressionar UP/DOWN/SELECT SHALL não acessar `files[-1]`.
- IF `UnfreezeBlock` receber `len <= 0` de um savestate corrompido THEN `snapshot.cpp` SHALL rejeitar o bloco sem alocar tamanho inválido nem chamar `READ_STREAM` negativo.
- IF `soundux.cpp` executar com `sample_count` ímpar ou `echo_ptr < 0` vindo de savestate corrompido THEN `S9xMixSamples` SHALL não escrever fora de `Buffer` nem indexar `Echo` negativamente.

---

## Requirement Traceability

| Requirement ID | Story | Phase | Status |
| --- | --- | --- | --- |
| BLD-01 | P1: Build Multi-Variante e Compatibilidade PSPSDK/GCC 15.2.0 | T6, T8, T23, T27, T28, T29 | Verified |
| BLD-02 | P1: Build Multi-Variante e Compatibilidade PSPSDK/GCC 15.2.0 | T27 | Verified |
| BLD-03 | P1: Build Multi-Variante e Compatibilidade PSPSDK/GCC 15.2.0 | T7 | Verified |
| BLD-04 | P1: Build Multi-Variante e Compatibilidade PSPSDK/GCC 15.2.0 | T3, T4, T9 | Verified |
| BLD-05 | P1: Build Multi-Variante e Compatibilidade PSPSDK/GCC 15.2.0 | T2, T5, T41 | Verified |
| BLD-06 | P1: Build Multi-Variante e Compatibilidade PSPSDK/GCC 15.2.0 | T1 | Verified |
| BLD-07 | P1: Build Multi-Variante e Compatibilidade PSPSDK/GCC 15.2.0 | T1, T45 | Verified |
| CORE-01 | P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 | T10 | Verified |
| CORE-02 | P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 | T11 | Verified |
| CORE-03 | P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 | T12 | Verified |
| CORE-04 | P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 | T13, T14 | Verified |
| CORE-05 | P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 | T11 | Verified |
| CORE-06 | P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 | T14 | Verified |
| CORE-07 | P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 | T15, T16 | Verified |
| CORE-08 | P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 | T17 | Verified |
| CORE-09 | P1: Integridade do Núcleo SNES e Regressões dos Backports 1.53 | T11, T18 | Verified |
| PSP-01 | P1: Segurança de Memória, Threading e Saves na Camada PSP | T19, T27 | Verified |
| PSP-02 | P1: Segurança de Memória, Threading e Saves na Camada PSP | T27 | Verified |
| PSP-03 | P1: Segurança de Memória, Threading e Saves na Camada PSP | T27, T29 | Verified |
| PSP-04 | P1: Segurança de Memória, Threading e Saves na Camada PSP | T28, T30 | Verified |
| PSP-05 | P1: Segurança de Memória, Threading e Saves na Camada PSP | T7, T8, T27, T29 | Verified |
| PSP-06 | P2: Estabilidade de Adhoc, PRXs, Blitter, Menu e Gráficos | T41, T42 | Verified |
| PSP-07 | P2: Estabilidade de Adhoc, PRXs, Blitter, Menu e Gráficos | T43, T44 | Verified |
| PSP-08 | P2: Estabilidade de Adhoc, PRXs, Blitter, Menu e Gráficos | T28, T29, T35 | Verified |
| PSP-09 | P2: Estabilidade de Adhoc, PRXs, Blitter, Menu e Gráficos | T31, T32, T33, T34 | Verified |
| AV-01 | P1: Segurança de ZIP, Cheats, OpenSPC++ e Som | T24 | Verified |
| AV-02 | P1: Segurança de ZIP, Cheats, OpenSPC++ e Som | T25, T26 | Verified |
| AV-03 | P1: Segurança de ZIP, Cheats, OpenSPC++ e Som | T21, T22, T23 | Verified |
| AV-04 | P1: Segurança de ZIP, Cheats, OpenSPC++ e Som | T9, T20 | Verified |
| AV-05 | P2: Estabilidade de Adhoc, PRXs, Blitter, Menu e Gráficos | T36, T37, T38, T40 | Verified |
| AV-06 | P2: Estabilidade de Adhoc, PRXs, Blitter, Menu e Gráficos | T39 | Verified |
| QA-01 | P1: Gate Estático `cppcheck` e Regressão Automatizada | T21, T33, T41, T42, T45 | Verified |
| QA-02 | P1: Gate Estático `cppcheck` e Regressão Automatizada | T45 | Verified |
| QA-03 | P1: Gate Estático `cppcheck` e Regressão Automatizada | T45 | Verified |

**ID format:** `[CATEGORY]-[NUMBER]` (`BLD`, `CORE`, `PSP`, `AV`, `QA`)

**Status values:** Pending → In Design → In Tasks → Implementing → Verified

**Coverage:** 34 total, 34 mapped to tasks, 0 unmapped (smoke test manual em PPSSPP/PSP real pendente fora da automação local)

---

## Coverage (Join)

| Surface Route / Interface | Requirement IDs |
| --- | --- |
| Build CLI (`make user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`, `clean`) | BLD-01, BLD-02, BLD-03, BLD-04, BLD-05, BLD-06, BLD-07, QA-03 |
| Loop de emulação CPU / SA-1 / SPC7110 / C4 / DMA | CORE-01, CORE-02, CORE-03, CORE-04, CORE-06, CORE-07, CORE-09 |
| Savestate Save/Load (`os9x_save`, `os9x_load`, `os9x_getstate`, `Freeze`/`Unfreeze`) | BLD-03, CORE-01, CORE-02, CORE-05, CORE-07, CORE-09, PSP-05 |
| Carregamento de ROM / ZIP / IPS / Speedhacks (`init_snes_rom`, `CMemory::Init`, `unzip.c`, `checkdirs`) | CORE-08, PSP-05, AV-01 |
| Subsistema de Áudio / ME / OpenSPC++ (`me_MixSound`, `APU_EXECUTE2`, `soundux`, `apu`, `openspc++`) | BLD-04, PSP-01, PSP-02, AV-03, AV-04 |
| Subsistema Gráfico / Blitter / Tile Cache (`gfx.cpp`, `gfx_psp*.cpp`, `tile_psp.cpp`, `blitter.c`) | PSP-02, PSP-08, AV-05, AV-06 |
| UI / Menu / File Browser / Fontes / Cheats / OSK / Imagens / Decrypt | BLD-01, BLD-05, PSP-03, PSP-04, PSP-05, PSP-08, PSP-09, AV-02 |
| Multiplayer Adhoc (`USE_ADHOC=1`) & PRXs (`homehookprx`, `mediaengineprx`) | BLD-05, BLD-07, PSP-06, PSP-07 |
| Gate estático `cppcheck` & suíte de regressão no host | QA-01, QA-02 |

---

## Success Criteria

- [ ] `make user`, `make home`, `make adhoc`, `make me`, `make mehome`, `make mehomeadhoc` e `make clean` concluem com exit code `0` em `pspdev/pspdev:latest`.
- [ ] `cppcheck --enable=warning,portability` (com supressões de ruído documentadas) retorna `0` erros e `0` achados de `bufferAccessOutOfBounds`, `sprintfOverlappingData`, `uninitvar`, `nullPointerOutOfMemory`, `arithOperationsOnVoidPointer`, `shiftNegativeLHS` e `uninitMemberVar`.
- [ ] Suíte de testes de regressão no host cobre todos os bugs isoláveis listados em `QA-02` e passa com exit code `0`.
- [ ] Nenhuma regressão pendente de `d68eaa3` (`PCw`), `7b1878f` (`checkdirs`) ou `4d847c0` (`show_batteryinfo`).
- [ ] Checklist de smoke test manual para PPSSPP/PSP real gerado na validação cobrindo boot, Mode 0–4, savestates (normal, C4, SA-1, slot 10 `.zat`), áudio/ME, bateria baixa, Shift-JIS e Adhoc.
