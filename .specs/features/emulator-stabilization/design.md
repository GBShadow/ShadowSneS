# Emulator Stabilization Design

**Spec**: `.specs/features/emulator-stabilization/spec.md`
**Status**: Draft

---

## Architecture Overview

A estabilização atua de forma cirúrgica sobre os 5 subsistemas já existentes no repositório — **sem alterar a separação entre núcleo SNES, plataforma PSP (`psp/`), PRXs e bibliotecas incorporadas** (`AGENTS.md`). A ordem de intervenção segue uma cadeia de dependências estrita para que cada fase destrave a verificação da próxima:

1. **Build & ABI Foundation** (`makefile_multi`, headers e compatibilidade PSPSDK/GCC 15.2.0).
2. **Core & Backport 1.53 Fixes** (`apu`, `cpuexec_opti`, `snapshot`, `getset`, `c4`/`c4emu`, `spc7110*`).
3. **Memory, DMA, Audio & ZIP Safety** (`memmap`, `dma`, `spc700.h`, `soundux`, `openspc++`, `unzip.c`).
4. **Cheats, PSP Runtime & UI Safety** (`cheats*`, `psp.cpp`, `filer.c`, `menu.c`, `pg.c`, `psp_ui.c`, `decrypt.c`).
5. **Images, Blitter, Graphics & Tile Cache** (`imageio.c`, `img_jpeg.c`, `blitter.c`, `gfx*.cpp`, `tile_psp.cpp`).
6. **Adhoc, PRXs & Full Gates** (`pspadhoc.c`, `selectorMenu.cpp`, `homehookprx`, `mediaengineprx`, matriz Docker + `cppcheck` + testes no host).

```mermaid
graph TD
    A["Phase 1: Build & ABI<br/>(makefile_multi, SceKernelTimeval, headers)"] --> B["Phase 2: SNES Core & 1.53 Backports<br/>(PCw, C4RAM, SPC7110, snapshot)"]
    B --> C["Phase 3: Memory, DMA, Audio & ZIP<br/>(memmap, dma, soundux, openspc++, unzip)"]
    C --> D["Phase 4: Cheats, PSP Runtime & UI<br/>(heap, ME loop, exit UAF, Shift-JIS, menu)"]
    D --> E["Phase 5: Images, Blitter & Graphics<br/>(BMP/JPEG, GE list, VRAM wrap, tile_psp)"]
    E --> F["Phase 6: Adhoc, PRXs & Gates<br/>(mutex, PRX unload, 6-variant build, cppcheck)"]
```

### Exploracao de Abordagens (Large/Complex)

| Abordagem | Descrição | Prós | Contras | Recomendação |
| --- | --- | --- | --- | --- |
| **A. Correções cirúrgicas por arquivo + gates determinísticos (Recomendada)** | Corrigir cada defeito verificado preservando layout de structs legadas, migrar apenas ABI quebrada do PSPSDK (`SceKernelTimeval`, `sce_st_mtime`, `PSP_HEAP_THRESHOLD_SIZE_KB`) e rodar `pspdev` Docker + `cppcheck` + testes host isolados. | Baixo risco de regressão em código assembly/offset-sensitive; diffs atômicos revisáveis e reversíveis por tarefa; destrava as 6 variantes rapidamente. | Mantém warnings cosméticos legados (`-Wregister`, `-Wold-style-definition`). | **Escolhida** — alinhada ao escopo de estabilização e às regras de `AGENTS.md`. |
| **B. Completar port integral para Snes9x 1.53 + modernizar C++** | Migrar o núcleo inteiro para Snes9x 1.53 e refatorar camada PSP em C++ moderno. | Elimina dívida técnica histórica de uma vez. | Explosão de escopo, alto risco de perda de performance no PSP (Allegrex 333 MHz) e quebra das otimizações `gfx_psp`/`tile_psp`/`me`. | Descartada (fora do escopo). |
| **C. Mascarar erros via flags permissivas (`-fpermissive -Wno-*`)** | Desativar diagnósticos do GCC 15.2.0 para fazer compilar sem corrigir tipos. | Compila rápido. | **Inaceitável**: esconde corrupção real de layout (`struct timeval` 64-bit vs `SceKernelTimeval` 32-bit) e deixa crashes/overflows intactos. | Descartada. |

---

## Code Reuse Analysis

### Existing Components to Leverage

| Component | Location | How to Use |
| --- | --- | --- |
| Build variants & flags | `makefile`, `makefile_multi` | Manter os 6 alvos públicos (`user`, `home`, `adhoc`, `me`, `mehome`, `mehomeadhoc`) e `clean` sem renomear interface de build. |
| PSPSDK dynamic heap macro | `/usr/local/pspdev/psp/sdk/include/pspmoduleinfo.h:99` | Usar `PSP_HEAP_THRESHOLD_SIZE_KB(4096)` em vez da macro removida `PSP_HEAP_SIZE_MAX()`. |
| PSPSDK time & stat ABIs | `psputils.h:39-58`, `pspiofilemgr_stat.h:102-115` | Usar `SceKernelTimeval` e `SceIoStat::sce_st_mtime` diretamente nas chamadas PSP. |
| Snapshot block protocol | `snapshot.cpp` (`FreezeBlock` / `UnfreezeBlock`) | Reutilizar o formato chunked existente para serializar `Memory.C4RAM` com tag própria (ex.: `"C4R"`, `0x2000` bytes) retrocompatível com savestates antigos sem a tag. |
| `gfx_psp_fix.cpp` NULL checks | `gfx_psp_fix.cpp:1936,2052` | Replicar o mesmo padrão de checagem de `sceGuGetMemory(...) != NULL` em `gfx_psp.cpp:1684,1760`. |
| `cmpFile()` dir flag check | `psp/filer.c` | Reutilizar `(st_attr & FIO_SO_IFDIR)` em vez de igualdade exata `== TYPE_DIR`. |
| Docker `pspdev/pspdev:latest` | Ambiente local | Executar builds de todas as 6 variantes copiando para `/tmp/build` no container (sem sujar o host) ou com limpeza via `make clean`. |

### Integration Points

| System | Integration Method |
| --- | --- |
| `makefile_multi` ↔ sub-PRXs | Preservar `MEOBJ`, `HOMEHOOKOBJ`, `NETOBJ`, corrigir regra `clean:` após `build.mak` e validar flags `-flto`/`-fwhole-program`. |
| `psp/psp.cpp` ↔ `cpuexec_opti.cpp` / `snapshot.cpp` | `Registers.PCw` sincronizado ao sair de `S9xMainLoop` alimenta tanto `Freeze_Internal` quanto o CRC de netplay. |
| `psp/psp.cpp` ↔ `me_MixSound` / `spc700.h` | Leitura `volatile` + `sceKernelDcacheWritebackInvalidateRange`/barreira garante coerência entre CPU principal e Media Engine. |
| Host test harness (`tests/`) ↔ módulos C/C++ | Compilar rotinas puras/extraídas com `gcc`/`g++` do host (MinGW64) e stubs mínimos de PSPSDK apenas onde necessário, validando casos de borda sem exigir hardware PSP. |

---

## Components

### 1. Build & PSPSDK ABI Layer (`BLD-01..07`)

- **Purpose**: Restaurar compilação limpa em GCC 15.2.0 nas 6 variantes preservando compatibilidade de ABI.
- **Location**: `makefile_multi`, `ppu.h`, `danzeff/danzeff.c`, `psp/openspc++/spc.h`, `psp/psp_msg.c`, `psp/menu_fx.c`, `psp/psp_state.c`, `psp/psp_utils.c`, `psp/psp.cpp`, `psp/filer.c`, `psp/menu.c`, `psp/openspc++/os9xZ_openspc.cpp`, `apu.cpp`, `psp/adhoc/pspadhoc.c`.
- **Key Decisions**:
  - `timercmp` em `psp/filer.c:73`: envolver em `#ifndef timercmp`.
  - `PSP_HEAP_SIZE_MAX()` em `psp/psp.cpp:142`: substituir por `PSP_HEAP_THRESHOLD_SIZE_KB(4096);` — funciona em PSP-1000 (32 MB) e PSP-2000/3000 (64 MB, `MEMSIZE=2`), reservando 4 MB fora do heap newlib para User Thread (512 KB), Sound Thread (256 KB), OSK, Savedata e Adhoc.
  - `SceKernelTimeval`: usar `SceKernelTimeval` onde o struct só é passado a `sceKernelLibcGettimeofday`, eliminando mismatch de `time_t` 64-bit vs `uint32_t`.
  - `port.h:171` vs `psp/openspc++/spc.h:10`: proteger `typedef unsigned int uint32;` em `spc.h` com `#ifndef uint32` (ou usar `stdint.h` `uint32_t` quando `port.h` já definiu `uint32`).
  - `makefile_multi:91-92`: remover o `clean:` quebrado após `include $(PSPSDK)/lib/build.mak` e adicionar `EXTRA_CLEAN` / `OBJS` de forma válida antes do `include` (ou target `clean_all` consistente).
  - `-fwhole-program`: testar linkagem das 6 variantes; se o linker remover símbolos de ASM/PRX ou falhar em `gu_list`, remover `-fwhole-program` mantendo `-flto` (e registrar decisão em `STATE.md`).

### 2. Core & Coprocessor Safety (`CORE-01..09`)

- **Purpose**: Restaurar corretude de savestate (`PCw` e `C4RAM`) e blindar C4, SPC7110, `CMemory::Init`, DMA e `snapshot.cpp` contra loops infinitos, overflows e `NULL` derefs.
- **Location**: `cpuexec_opti.cpp`, `snapshot.cpp`, `getset.h`, `c4.cpp`, `c4emu.cpp`, `spc7110emu.cpp`, `spc7110.cpp`, `memmap.cpp`, `dma.cpp`.
- **Key Contracts**:
  - `cpuexec_opti.cpp:281`: `if (CPU.PCBase) Registers.PCw = (uint16)(CPU.PC - CPU.PCBase);` antes do retorno de `S9xMainLoop`.
  - `snapshot.cpp:653`: `if (SA1.PCBase) SA1Registers.PCw = (uint16)(SA1.PC - SA1.PCBase);` antes de gravar `SnapSA1Registers`.
  - `snapshot.cpp`: gravar bloco `"C4R"` contendo `Memory.C4RAM` (`0x2000` bytes) quando `Settings.C4 && Memory.C4RAM` e restaurar após `S9xReset()` em `Unfreeze()` (savestates legados sem `"C4R"` continuam carregando sem erro).
  - `c4.cpp:221,291`: trocar destino VFPU de `C021` para coluna não sobreposta (ex.: `C030`, preservando `C020` intacto como fonte) e checar `tanval > 0.0f` em `C4Op0D`.
  - `c4emu.cpp`: em `C4DrawWireFrame`, testar `while (tmp >= Memory.ROM && tmp[2] == 0xff && tmp[3] == 0xff)` (ou piso seguro do buffer base); validar `offset + len <= 0x2000` e `src != NULL` em `S9xSetC4`, `C4DoScaleRotate`, `C4SprDisintegrate`, `C4ConvOAM` e `C4TransformLines`.
  - `spc7110emu.cpp:97-101,240,275`: retornar `0` se `memory_cartrom_size() <= 0x100000`; substituir `while (addr >= size)` por aritmética modular segura `((int64_t)addr + adjust) % size` normalizada para `[0, size)`.
  - `snapshot.cpp:1011..1504`: checar retorno de `malloc` e rejeitar `len <= 0` em `UnfreezeBlock` antes de `READ_STREAM` / `malloc`.

### 3. Audio, Sound, OpenSPC++ & ZIP Safety (`AV-01..04`, `PSP-01`)

- **Purpose**: Eliminar overflows, loops infinitos, crashes de ID666 binária e race conditions/deadlocks CPU↔ME.
- **Location**: `apu.cpp`, `spc700.h`, `soundux.cpp`, `psp/openspc++/dsp.cpp`, `psp/openspc++/spc.cpp`, `psp/openspc++/os9xZ_openspc.cpp`, `unzip.c`.
- **Key Contracts**:
  - `spc700.h:298-303`: fazer leitura `volatile int32 *` de `APU_Cycles` / `apu_event1`, adicionar limite de iterações (timeout bounded) para nunca travar permanentemente a thread principal se o ME atrasar.
  - `psp/psp.cpp`: ler `Settings.ThreadSound` via acesso `volatile` sem mudar o layout de `SSettings` em `snes9x.h` (zero risco a offsets assembly).
  - `psp/openspc++/dsp.cpp`: usar máscara `& 0xFFFF` byte-a-byte para `echo_base`, `echo_base + 1`, `echo_base + 2`, `echo_base + 3`, `mem_ptr` e `src_dir`, eliminando casts `*(unsigned long *)` desalinhados e OOB além de `SPC_RAM[65536]`. Corrigir `shiftNegativeLHS` (`dsp.cpp:580`) usando cast para `uint32_t` ou multiplicação segura.
  - `unzip.c`: usar `read_now` em `unzGetLocalExtrafield:1234`, detectar falta de progresso (`uDoCopy == 0` / `avail_in == 0 && rest_read_compressed == 0 && avail_out > 0`) em `unzReadCurrentFile`, garantir `\0` em `szCurrentFileName`/`szComment`, checar `ALLOC`/`szComment`, e liberar/retornar erro quando `inflateInit2` falhar ou método != 0 e != `Z_DEFLATED`.

### 4. PSP Platform, UI, Cheats, Images & Adhoc/PRXs (`PSP-02..09`, `AV-02`, `AV-05..06`)

- **Purpose**: Eliminar overflows de UI, bugs Shift-JIS, perda de autosave, use-after-free no exit, crashes de imagens, corrupção em Adhoc/PRXs e glitches/OOB de VRAM/tile cache.
- **Location**: `cheats.cpp`, `cheats2.cpp`, `psp/psp.cpp`, `psp/filer.c`, `psp/menu.c`, `psp/pg.c`, `psp/psp_ui.c`, `psp/decrypt.c`, `psp/imageio.c`, `psp/img_jpeg.c`, `psp/blitter.c`, `gfx.cpp`, `gfx_psp.cpp`, `gfx_psp_fix.cpp`, `gfx_org.cpp`, `tile_psp.cpp`, `psp/adhoc/pspadhoc.c`, `psp/adhoc/selectorMenu.cpp`, `psp/homehookprx/main.c`, `psp/mediaengineprx/main.c`.
- **Key Contracts**:
  - `show_batteryinfo()` (`psp/menu.c:1254`): ampliar `tempStr` para `char tempStr[32]` e usar `snprintf` (suporta EN/JA/CH + temperatura negativa/3 dígitos com folga).
  - `menu_inputName()` (`psp/menu.c:2957,2990,3100-3101`) e `scroll_message_input()` (`psp/psp.cpp:2933-2934,2955`): respeitar estritamente `limit` (`sizeof(Cheat.c[i].name) - 1 == 21` para cheats e `limit == 31` para busca) e gravar Shift-JIS big-endian (1 byte para `<= 0xFF`, 2 bytes para `> 0xFF`).
  - `psp/psp_ui.c:393-410`: usar `strncat` / tracking de `pos` com `snprintf` em vez de `sprintf(msgCodeBox, "%s%c", msgCodeBox, ...)`; inicializar `int ret = y;` em `psp_ui.c:171`.
  - `psp/decrypt.c:151`: declarar `unsigned char cle[33]` (ou `memcpy(cle, "abcdefghijklmnopqrstuvwxyz012345", 32)` se `cle` precisar ter exatamente 32 bytes — verificar referências antes de editar).
  - `psp/adhoc/pspadhoc.c` + `selectorMenu.cpp`: proteger `m_PspList` com `SceUID` sema/mutex (`sceKernelCreateSema`/`sceKernelWaitSema`/`sceKernelSignalSema` ou `sceKernelCreateMutex`), corrigir `adhocRecv` passando `length`, trocar `void *` arithmetic por `uint8_t *`, `memcmp` para MAC de 6 bytes e inicializar `m_Quit = 0`.
  - `gfx_psp.cpp`, `gfx_psp_fix.cpp`, `gfx_org.cpp`: usar helper/macro de wraparound sobre `uint16 *` dentro de `0x8000` elementos (`VRAM + ((ptr - VRAM) & 0x7FFF)`).

### 5. Verification Gates (`QA-01..03`)

- **Host Test Suite**: criar `tests/test_stabilization.cpp` (+ script `tests/run_host_tests.py` ou `tests/run_host_tests.ps1`) compilado com `g++`/`gcc` (MinGW64), testando diretamente `unzip.c`, `cheats2.cpp` / parsers e réplicas isoladas com assertions de spec (`CORE-01..09`, `PSP-03..05`, `PSP-09`, `AV-01..06`).
- **`cppcheck` Gate**: comando padronizado `cppcheck --enable=warning,portability` com supressões explícitas documentadas apenas para ruído estrutural; zero `error` e zero dos IDs alvo.
- **Docker Build Matrix**: script/comando executando `make clean` + as 6 variantes em `pspdev/pspdev:latest`.

---

## Error Handling Strategy

| Error Scenario | Handling | User Impact |
| --- | --- | --- |
| Falha de alocação (`malloc` / `CMemory::Init` / `imageio` / `openspc++` / `snapshot` / `dma`) | Checar `NULL` imediatamente, liberar recursos já alocados (`Memory.Deinit()`, `OSPC_Close()`, `fclose`), retornar código de erro | Mensagem de erro ou falha limpa em vez de crash/tela preta/corrupção. |
| Arquivo ZIP/SPC/BMP/JPEG/savestate corrompido ou truncado | Validar limites/EOF/progresso/`len > 0` e encerrar com código de erro | Emulador retorna ao menu/browser sem loop infinito nem crash. |
| Timeout de sincronização CPU↔ME em `APU_EXECUTE2` | Limitar spin-wait com contador e leitura `volatile` | Emulador degrada som temporariamente em vez de congelar o PSP. |
| Cheats > 150 ou texto OSK > buffer destino | Truncar no limite seguro com `\0` | Nenhuma corrupção de cheats vizinhos nem overflow de pilha. |
| Saída com bateria baixa (`os9x_lowbat != 0`) | Parar sound thread antes de `low_level_deinit()` | Desligamento limpo sem use-after-free. |

---

## Risks & Concerns

| Concern | Location (`file:line`) | Impact | Mitigation |
| --- | --- | --- | --- |
| Fragilidade de `-fwhole-program` com `gu_list`, PRXs e stubs ASM | `makefile_multi:14`, `psp/blitter.c:155-157` | Falha de link ou remoção indevida de símbolos usados por stubs/assembly | Validar todas as 6 variantes no Docker; se houver conflito, remover `-fwhole-program` mantendo `-flto` e registrar `AD-004` em `STATE.md`. |
| Layout de structs observado por código assembly (`SCPUState`, `SSettings`) | `snes9x.h`, `psp/psp.cpp:1380` | Alterar campos/tamanhos pode quebrar offsets MIPS | Não alterar layout de `SCPUState`/`SSettings`; usar acesso `volatile` nos loops em `psp/psp.cpp` e `spc700.h`. |
| Concorrência em `matchingCallback` (Adhoc) | `psp/adhoc/pspadhoc.c:72-97` | Deadlock se mutex não for liberado ou criado antes do callback | Criar semáforo/mutex em `adhocInit()` antes de iniciar matching e liberar em todos os retornos e em `adhocTerm()`. |
| Ausência de PPSSPP/hardware PSP automatizado no host | Ambiente local | Regressões puramente visuais ou de hardware VFPU/ME exigem smoke test manual | Cobrir lógica pura com testes automatizados no host, compilar todas as 6 variantes em Docker e gerar checklist detalhado de smoke test. |
| Retrocompatibilidade de savestates antigos vs novo bloco `"C4R"` | `snapshot.cpp` | Savestates antigos não possuem `"C4R"` | Tornar a leitura do bloco `"C4R"` opcional (se ausente, mantém zero-init sem falhar load). |
| Código morto `bsx.cpp` e warnings legados | `bsx.cpp`, 328 warnings `-Wregister`/`-Wold-style-definition` | Tentação de refatoração fora do escopo | Explicitamente fora do escopo (`Out of Scope` + `AD-003`). |

---

## Tech Decisions

| Decision | Choice | Rationale |
| --- | --- | --- |
| Heap sizing no PSPSDK atual | `PSP_HEAP_THRESHOLD_SIZE_KB(4096)` | Macro oficial presente em `pspmoduleinfo.h:99`; substitui `PSP_HEAP_SIZE_MAX()` removida e funciona tanto em 32 MB quanto em 64 MB preservando 4 MB para sistema/threads/OSK/Adhoc. |
| Timestamp de `SceIoStat` | `stat.sce_st_mtime` | Verificado diretamente em `pspiofilemgr_stat.h:112` do PSPSDK instalado no Docker. |
| `SceKernelTimeval` vs `struct timeval` | `SceKernelTimeval` nos call sites de `sceKernelLibcGettimeofday` | `struct timeval` usa `time_t` 64-bit em newlib atual, enquanto `SceKernelTimeval` tem dois `uint32_t` (8 bytes). |
| Serialização de `Memory.C4RAM` | Novo bloco opcional `"C4R"` (`0x2000` bytes) em `snapshot.cpp` | Preserva retrocompatibilidade com snapshots antigos e impede zerar C4RAM no load. |
| Volatilidade de `Settings.ThreadSound` | Leitura via ponteiro `volatile bool8 *` nos loops de `psp/psp.cpp` | Evita hoisting pelo `-O2 -flto` sem alterar definição/layout de `SSettings`. |
| Supressões do `cppcheck` | Suprimir apenas ruído estrutural + `uninitvar` externo de `sceNetEtherNtostr` (`selectorMenu.cpp:156`) | Mantém o gate acionável sem falsos positivos do SDK externo. |
