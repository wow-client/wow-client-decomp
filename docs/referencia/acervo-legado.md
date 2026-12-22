# Acervo legado: o que está atual, parcial ou histórico

> **Objetivo:** dar contexto a cada documento antigo de `docs/` para que ninguém
> leia uma meta como se fosse resultado ou um plano como se fosse código.
>
> **Público:** todos.
>
> **Regra:** nada foi apagado. Documentos úteis foram preservados; os que
> envelheceram estão marcados aqui.

## 1. Legenda

| Status | Significado |
|---|---|
| **Atual** | Reflete o estado de hoje; use como referência |
| **Parcial** | Ainda útil, mas com partes desatualizadas ou contraditórias |
| **Histórico** | Registro de um momento passado; não use como estado atual |
| **Plano** | Proposta/checklist; nada (ou pouco) implementado |

## 2. Documentos

| Documento | Status | Por quê | Substituído/complementado por |
|---|---|---|---|
| `00-overview.md` | Parcial | Identidade do binário e inventário são válidos; caminhos de instalação e estado dos dados são de 2026-12-16 | [../arquitetura/visao-geral.md](../arquitetura/visao-geral.md) |
| `01-pe-layout.md` | Atual | Layout do PE do original, imports e recursos | [../subsistemas/arquivos-mpq.md](../subsistemas/arquivos-mpq.md) para a parte de dados |
| `02-client-bases.md` | Parcial | Comparação das bases e registro de build/smoke test; o parágrafo inicial "nada foi compilado" é anterior aos resultados do mesmo documento | [../arquitetura/visao-geral.md](../arquitetura/visao-geral.md), [build-e-execucao.md](../guias/build-e-execucao.md) |
| `02-engine-map.md` | Atual | Mapa do engine por RTTI/caminhos do binário | [../arquitetura/mapa-de-diretorios.md](../arquitetura/mapa-de-diretorios.md) |
| `03-connecting.md` | Histórico | Primeiro teste de conexão; validou TCP, não o mundo | [conexao-com-servidor.md](../guias/conexao-com-servidor.md), [rede-e-protocolo.md](../subsistemas/rede-e-protocolo.md) |
| `04-roadmap-melhorias.md` | Plano | Trilhas de melhorias; nada implementado | Backlog do projeto |
| `05-ci.md` | Parcial | Descreve workflows, mas foi escrito antes da desativação do `version.yml` e da criação do `release-main.yml` | [ci-cd-review.md](../ci-cd-review.md), [testes-ci-qualidade.md](../guias/testes-ci-qualidade.md) |
| `06-sonar-improvement.md` | Histórico | Fala em tag `v0.02.01` e "0% de cobertura, nenhum teste"; hoje existem testes e o esquema de versão é outro | [09-next-steps.md](../09-next-steps.md), [testes-ci-qualidade.md](../guias/testes-ci-qualidade.md) |
| `07-testing-strategy.md` | Plano | Estratégia para 98%+; a meta não é cobertura atual | [testes-ci-qualidade.md](../guias/testes-ci-qualidade.md) |
| `08-quality-action-plan.md` | Plano | Plano de ação de qualidade | [testes-ci-qualidade.md](../guias/testes-ci-qualidade.md) |
| `09-next-steps.md` | Histórico | Snapshot de 2026-12-21 com números do Sonar e bloqueio de push | [testes-ci-qualidade.md](../guias/testes-ci-qualidade.md) |
| `10-rust-para-jogos.md` | Plano/pesquisa | Estudo; nenhuma migração executada | — |
| `11-fidelidade-comportamental.md` | Parcial | Métricas úteis, mas usa outro denominador e tem números internos divergentes (ver §3) | [../arquitetura/visao-geral.md](../arquitetura/visao-geral.md) §7 |
| `12-substituicao-dlls-proprietarias.md` | Plano (parcialmente iniciado) | O backend OpenAL já existe como opção de CMake; o suporte a Linux não existe | [audio.md](../subsistemas/audio.md) |
| `ci-cd-review.md` | Atual | Revisão da matriz de workflows em 2026-12-22 | [testes-ci-qualidade.md](../guias/testes-ci-qualidade.md) |
| `CTO_STATUS.md` | Histórico | Status de gestão de equipe/CI; cita workflow `auto-merge-develop.yml` que não está mais em `.github/workflows` | [ci-cd-review.md](../ci-cd-review.md) |
| `PIPELINE_STATUS.md` | Histórico | Status antigo do pipeline e do esquema de versão | [ci-cd-review.md](../ci-cd-review.md) |
| `TESTING_GUIDE.md` | Parcial | Guia anterior; cita ~2.289 linhas de teste (hoje ~1.202) e workflows antigos | [testes-ci-qualidade.md](../guias/testes-ci-qualidade.md) |
| `sonar-critical-files.md` | Parcial | Triagem útil de arquivos críticos; métricas são estimativas | [06-sonar-improvement.md](../06-sonar-improvement.md) |
| `sonarqube-guide.md` | Atual | Como usar os resultados do Sonar | [testes-ci-qualidade.md](../guias/testes-ci-qualidade.md) |
| `template-mapping-status.md` | Histórico | Varredura de 2026-12-21 de instâncias de template | [simbolos-e-wow-dbd.md](simbolos-e-wow-dbd.md) |
| `_plan.md` | Histórico | Checklist original do estudo do binário; muitos itens já foram cobertos | [../README.md](../README.md) |

## 3. Inconsistências conhecidas (e como ler)

Estas divergências são reais nos documentos antigos. Elas são registradas aqui
em vez de "corrigidas" silenciosamente.

### 3.1 Cobertura: meta de 98% vs. medido

`README.md` (raiz), `06-sonar-improvement.md`, `07-testing-strategy.md` e
`08-quality-action-plan.md` falam em **98%+**. É uma **meta**. O
`09-next-steps.md` registra o estado real de 2026-12-21: cobertura ausente no
job do Sonar (falha antes de gerar), e milhares de achados no relatório
automático. Não leia "98%" como cobertura atual.

### 3.2 Cobertura do binário: 90,3% vs. 87,89%

| Documento | Números | Denominador | Data |
|---|---|---|---|
| `README.md` / `client/README.md` | 24.515 de 27.157 (90,3%) | funções "decompiláveis" (exclui CRT e thunks) | 2026-10-15 |
| `11-fidelidade-comportamental.md` | 24.788 de 28.202 (87,89%) | todas as funções do índice (`decomp/decompile-index.json`) | sem data explícita |

Os dois medem coisas parecidas com recortes diferentes. **Não compare
diretamente.** Além disso, o §"Plano para fechar a lacuna" do `11` fala em
"7.152 funções restantes", enquanto a métrica do mesmo documento diz 3.414
faltando (28.202 − 24.788). O número 7.152 está inconsistente com a própria
conta e deve ser tratado como erro de redação.

### 3.3 Versão: `v0.02.01` vs. `v0.4.0`

`06-sonar-improvement.md`, `CTO_STATUS.md` e `PIPELINE_STATUS.md` falam do
esquema `vX.YY.ZZ` (`v0.02.01`, `v0.02.02`). O esquema atual de release é
`vX.Y.Z` a partir do `CHANGELOG.md` na `main` (`v0.4.0` em 2026-12-21). O
esquema antigo é legado manual (`version.yml`), não a fonte de release. Ver
[ci-cd-review.md](../ci-cd-review.md).

### 3.4 Toolchain: "nada instalado" vs. build concluído

`02-client-bases.md` começa dizendo "nada foi compilado nesta máquina: não há
MSVC nem CMake", mas mais adiante no mesmo arquivo registra builds x64
concluídos com sucesso. O parágrafo inicial é de uma análise anterior; os
resultados do fim são posteriores. Leia o documento como um diário com datas.

### 3.5 CMake: 3.10+ vs. 3.21

O `README.md` e o `client/README.md` citam "CMake 3.10+". O
`client/CMakeLists.txt` exige `cmake_minimum_required(VERSION 3.21)`. Vale o
valor do código: **3.21**.

### 3.6 Linhas de teste: 2.400+ vs. ~1.202

`TESTING_GUIDE.md` e `CTO_STATUS.md` citam ~2.400 linhas em 9 arquivos. A
medição atual de `client/Tests/*.cpp` é ~1.202 linhas: 9 arquivos de teste mais
o `TestStubs.cpp` de apoio. Números antigos ou de outro recorte; confie na
contagem local.

### 3.7 Estado do remoto

`09-next-steps.md` diz que o push para o `origin` está bloqueado (repositório
arquivado/read-only). `release-main.yml` pressupõe push para `main`. As duas
coisas podem ser verdade em momentos diferentes: confira o estado do remoto
antes de depender de um release automático.

### 3.8 Linux

`12-substituicao-dlls-proprietarias.md` descreve um cliente "fora do Windows".
O build atual é **Windows-only** por decisão do `CMakeLists.txt`. O documento é
um plano, não um estado. O estudo atual de portabilidade e Vulkan está em
[vulkan-migracao.md](../vulkan-migracao.md), que complementa (não substitui) o
plano de substituição de DLLs.

## 4. Como decidir o que ler

```mermaid
flowchart TD
    Q["Preciso de..."] --> A["Entender o projeto"]
    Q --> B["Compilar/rodar"]
    Q --> C["Conectar no servidor"]
    Q --> D["Mexer no CI"]
    Q --> E["Um subsistema específico"]

    A --> A1["arquitetura/visao-geral.md"]
    B --> B1["guias/build-e-execucao.md"]
    C --> C1["guias/conexao-com-servidor.md"]
    D --> D1["ci-cd-review.md + guias/testes-ci-qualidade.md"]
    E --> E1["subsistemas/*.md"]
```

Documentos antigos continuam valiosos como evidência (endereços, medições,
decisões). Quando um deles for a única fonte de um fato, cite-o com a data.
