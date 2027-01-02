# `psp/assets/` — Fronteira de Dados Estáticos

Esta pasta define a fronteira para **blobs de dados puros** usados pelo frontend PSP.

## O que pode entrar aqui

- Tabelas `const` e arrays estáticos (fontes, imagens, sons, metadados embutidos).
- Headers de dados gerados (`*.h`) sem lógica de runtime.
- Documentação curta do formato/origem do asset.

## O que NÃO pode entrar aqui

- Código com lógica de negócio, estado global mutável ou fluxo de execução.
- Chamadas PSPSDK (`sce*`) ou dependência de `psp.h`.
- Includes de código-fonte (`#include "*.c"`).

## Regras

- Assets devem ser **somente dados**: compiláveis como unidades de dados ou incluídos como header de tabela.
- Comentários técnicos em inglês quando necessário; documentação da pasta em português.
- Arquivos legados de asset que ainda estão em `psp/` (ex.: `fontNaga12.c`, `utf8_sjis.c`, `help_data.c`, `no_cover_art.h`) serão migrados em fases futuras; não mover sem a tarefa correspondente.
- `psp/psp_msg.c` e `psp/help_data.c` contêm bytes Shift-JIS crus: **não reencodar**.
