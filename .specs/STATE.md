# ShadowSneS — Project State

**Last updated:** 2027-01-01
**Active feature:** `emulator-stabilization` ([spec.md](.specs/features/emulator-stabilization/spec.md))
**Phase:** Complete (Verifier Round 2 **PASS**, `validate_state` exit `0`)

## Decisions Log

| ID | Date | Decision | Rationale |
| --- | --- | --- | --- |
| AD-001 | 2027-01-01 | Usar `pspdev/pspdev:latest` (GCC 15.2.0) no Docker como gate oficial de build para as 6 variantes do `makefile`. | Toolchain PSP disponível localmente; já detectou 35 linhas de erro reais incluindo incompatibilidade de ABI `SceKernelTimeval*`. |
| AD-002 | 2027-01-01 | Incluir `cppcheck --enable=warning,portability` como gate estático obrigatório (`QA-01`). | Solicitado explicitamente pelo usuário; detectou 36 ocorrências incluindo `decrypt.c:151`, `psp_ui.c:171,393-410`, `dsp.cpp:580`, `unzip.c:430`, `imageio.c:48-58` e `os9xZ_openspc.cpp:135`. |
| AD-003 | 2027-01-01 | Manter `bsx.cpp` (`_BSX_151_`) fora do escopo desta spec. | Código não compilado em `makefile_multi`; foco na estabilização do runtime ativo. |
| AD-004 | 2027-01-01 | Substituir `PSP_HEAP_SIZE_MAX()` por `PSP_HEAP_THRESHOLD_SIZE_KB(4096)` e usar `SceKernelTimeval` + `SceIoStat::sce_st_mtime`. | Confirmado diretamente em `pspmoduleinfo.h:99`, `psputils.h:39-58` e `pspiofilemgr_stat.h:112` do `pspdev/pspdev:latest`. |
| AD-005 | 2027-01-02 | Arquitetura oficial da camada PSP = **Core–Frontend + Link-Time Ports & Adapters + Deep Vertical Slices** (`psp/{platform,core,features,ui,assets}/`). | Aprovado pelo usuário em `.specs/features/modular-architecture/`; zero overhead com `-flto`, menor contexto por tarefa que Clean Architecture OOP 4 camadas. |
| AD-006 | 2027-01-02 | Orçamento máximo de módulo ≤ 450 linhas (`psp/psp.cpp` composition root ≤ 650 L) verificado por `scripts/check_arch.py --strict`. | Permite que modelos menores carreguem header + implementação + teste em < 10k tokens. |
| AD-007 | 2027-01-02 | Todo novo módulo em `psp/core/` deve ser C puro (zero `psp.h`/PSPSDK) e compilado diretamente em `tests/run_host_tests.py`. | Substitui gradualmente o recorte frágil por regex sem perder testes existentes. |

## Handoff Snapshot

- **Concluído:** feature `emulator-stabilization` finalizada e retestada ao vivo no **PPSSPP v2.0.2** com **59 commits atômicos** (`0f82df6..HEAD`), incluindo 5 correções reais descobertas em execução/build (`e01f428` `time_t` 64-bit, `9e399db` proteção de `".."` no filer, `e483d15` eliminação dos 2 `-Wodr`, `bb71c4f` remoção de `-mno-crt0` nos PRXs standalone, e fix de `GeCallback`/`sceGuFinishId(1)` + `volatile int apu_init_after_load;`).
- **Verificado ao vivo no PPSSPP v2.0.2:**
  - **Vulkan:** retoma gameplay nítido após fechar menu sem salvar, `Save state` (slot 2) e `Load state` (slot 1) — tela preta 100% resolvida.
  - **`SoftwareRenderer = True` (VRAM fiel ao PSP):** menu nítido (`22:57 Bat.:Plg. 100%`), `Save state` slot 4 (`smw_zipped.za4`, `28.087` B não-zero na miniatura + `sce_st_mtime` `2027/01/01 19:57:56`), `Load state` slot 4, modos `0–4` (`L+START`), `zelda.sfc` (`Triforce`), `Disclaimer` rolado/aceito e `SELECT` em `".."` bloqueado.
- **Gates:** **72/72 testes host** (`0` warnings), `cppcheck` limpo nos arquivos modificados (`EXIT=0`), `user` `EBOOT.PBP` (`2874584` B) com `0` erros e `0` `-Wodr`, e `validate_state.py` exit `0`.
- **Pendente para PSP real:** ROMs C4/SA-1, áudio ME (`me_t2img.img` ausente no PPSSPP), Shift-JIS/cheats > 150, bateria baixa e pareamento Adhoc. Observação: no Vulkan padrão do PPSSPP v2.0.2, FBOs GPU escondem escritas CPU do menu e da miniatura de savestate (`SoftwareRenderer = True` evita isso; no PSP real não ocorre). Nenhum `git push` foi executado.
