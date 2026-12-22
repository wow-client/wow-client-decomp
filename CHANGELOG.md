# Changelog

Todas as mudancas relevantes deste projeto. Formato inspirado em
[Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/); o historico completo
de portes de funcoes fica em `symbols/wow.dbd` e no `git log`.

Este arquivo existe apenas na `main` (branch de release). A `develop` recebe o
trabalho em andamento e o historico detalhado.

## [Unreleased] - correcoes de login e renderizacao

- **Rede/login** (PR #124): restaurada a referencia da conexao entregue ao worker
  de rede. O login nao trava mais em `AUTHENTICATING` e nao ha use-after-free ao
  cancelar.
- **MPQ/texturas** (PR #125): o limite de hardening da tabela de hash foi
  elevado; o `common.MPQ` (131072 entradas) nao e mais descartado, o que
  restaura texturas de criaturas, itens, personagem e sombra.
- **Render** (PR #125): operacao de decal D3D9/D3D9Ex conforme o binario
  original; composicao de textura do personagem por mip com clamp; embalagem de
  combos M2 sem overflow; fallback procedural da sombra; cor na chave do cache
  de texturas solidas.
- **Realm Settings** (PR #123): o teste de conexao usa `%u` e o parser de
  printf do Storm aceita o modificador `l` isolado.
- Adicionada instrumentacao opt-in de render (`WOW_RENDER_DEBUG=1` gera
  `Logs/render-debug.log`).

## [Unreleased] - code review (PR #3, branch `feature/code-review-normalization`)

Revisao linha a linha do projeto (3 revisores: Engine, WoW, infraestrutura).
Achados registrados em `docs/_review/findings-batch1.json` (criticos/altos) e
`docs/_review/findings-batch2.json` (medios/baixos), com um card por caso.

### Seguranca / correcao de defeitos

- **Storm/Mopaq**: `RLEZeroDecompress` valida a capacidade do destino e o fim do
  stream comprimido (antes um MPQ corrompido causava heap overflow).
- **MPQ**: underflow de tamanhos das tabelas hash/bloco validado; shift de
  `m_sectorSize` validado; alocacoes checadas.
- **SStr**: off-by-one em `Int64ToString`; `SStrCopy`/`SStrCopyUTF8` seguros com
  `destsize == 0`.
- **SComp**: `CBitInput` limitado ao fim do stream; IMA ADPCM valida canais e
  tamanho minimo; `hint` do Huffman limitado a tabela.
- **Frame**: `CSimpleEditBox` usa `memmove` em vez de `memcpy` sobreposto.
- **Storm/Os**: `IOFileUnit::Read` usa a quantidade realmente lida;
  `SLTCPCONN::ContinueRead` nao escreve no fim do buffer; `OsVersionHash`
  limita a varredura de thunks ao `SizeOfImage`.
- **ObjectAlloc**: caminho de erro libera a secao critica (deadlock).
- **WowClientDB**: `DecompressRow` limitado ao destino; `m_numRecords` e
  intervalo de ids validados; `Free` zera o estado.
- **WMO**: caminhada de chunks limitada; indice de material e `vertexEnd`
  validados.
- **Rede**: `NETEVENTQUEUE::Poll` sem use-after-free; `NetClient` valida porta e
  ponteiros; `WowConnection` trata `send` negativo; `RealmConnection` sem
  underflow de tamanho.
- **Pacotes**: `alloca` de `waypoints`/`chain targets` limitado por dados do
  servidor.
- **Diversos**: `AccountData` limita tamanho e checa alocacao; `WDataStore`,
  `DBClient`, `Blit` e `MonitorDSPCallback` com nulos/indices/limites tratados.

### Testes

- `Base_tests.cpp`: tautologias substituidas por testes reais de `CDataStore`.
- `Game_time_tests.cpp`: tautologias substituidas por testes reais de `WowTime`.

### Processo

- `main` protegida (PR obrigatorio, sem force-push/delete); `develop` integra e a
  branch de execucao e apagada apos o merge.

## [0.4.0] - 2026-12-21

- `main` promovida a partir da `develop` (PR #2), consolidando o cliente x64 com
  build Release e suite de testes verde.
- Repositorio normalizado para `wow-client/wow-client-decomp`.
