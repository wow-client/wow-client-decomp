# Documentação do wow-client

> Ponto de entrada da documentação do cliente **World of Warcraft 3.3.5a
> (build 12340)** reconstruído em C++.
>
> Público: novos contribuidores, engenheiros de engine, engenheiros de jogo,
> DevOps e curiosos que querem entender o cliente.
>
> Idioma: português. Os nomes de arquivos, classes e símbolos permanecem como
> estão no código (inglês).

## O que é este projeto, em uma frase

Uma **decompilação** do `Wow.exe` 3.3.5a transformada em uma árvore C++ que
compila (x64 é o alvo principal; Win32 serve para conferir layouts), roda com os
dados originais e conversa com um servidor privado 3.3.5a.

Não é um cliente escrito do zero nem um emulador de servidor. Cada função
reconstruída guarda o endereço de origem em um comentário `// OFFSET:`, o que
permite comparar o nosso código com o binário original.

## Trilhas de leitura

Cada trilha é uma ordem sugerida. Você não precisa ler tudo.

### 1. Novo contribuidor

1. [Visão geral da arquitetura](arquitetura/visao-geral.md)
2. [Mapa de diretórios](arquitetura/mapa-de-diretorios.md)
3. [Build e execução](guias/build-e-execucao.md)
4. [Convenções de código](guias/convencoes-de-codigo.md)
5. [Glossário](referencia/glossario.md)

### 2. Desenvolvedor de engine

1. [Visão geral](arquitetura/visao-geral.md)
2. [Inicialização do cliente](arquitetura/inicializacao.md)
3. [Processo de port e engenharia reversa](arquitetura/processo-de-port.md)
4. [Arquivos e MPQ](subsistemas/arquivos-mpq.md)
5. [Renderização](subsistemas/renderizacao.md)
6. [Migração para Vulkan e portabilidade](vulkan-migracao.md)
7. [Áudio](subsistemas/audio.md)
8. [Banco de dados e DBC](subsistemas/banco-de-dados.md)

### 3. Desenvolvedor de jogo

1. [Visão geral](arquitetura/visao-geral.md)
2. [Objetos e lógica de jogo](subsistemas/objetos-e-jogo.md)
3. [Mundo e colisão](subsistemas/mundo-e-colisao.md)
4. [UI e FrameScript](subsistemas/ui-e-framescript.md)
5. [Rede e protocolo](subsistemas/rede-e-protocolo.md)

### 4. DevOps / infraestrutura

1. [Build e execução](guias/build-e-execucao.md)
2. [Testes, CI/CD e qualidade](guias/testes-ci-qualidade.md)
3. [Revisão de CI/CD](ci-cd-review.md)
4. [Conexão com servidor](guias/conexao-com-servidor.md)

## Mapa da documentação

### Documentação nova (mantida)

| Documento | Conteúdo | Público |
|---|---|---|
| [arquitetura/visao-geral.md](arquitetura/visao-geral.md) | Peças do cliente, dependências, fluxo de dados | todos |
| [arquitetura/inicializacao.md](arquitetura/inicializacao.md) | De `WinMain` ao mundo: ordem real das chamadas | engine |
| [arquitetura/mapa-de-diretorios.md](arquitetura/mapa-de-diretorios.md) | Inventário de pastas e padrões de nomes | todos |
| [arquitetura/processo-de-port.md](arquitetura/processo-de-port.md) | Ciclo de portar uma função, validar e registrar | engine |
| [subsistemas/arquivos-mpq.md](subsistemas/arquivos-mpq.md) | MPQ, SFile, arquivos virtuais, assinaturas | engine |
| [subsistemas/renderizacao.md](subsistemas/renderizacao.md) | Gx, D3D9/OpenGL, M2, WMO, terreno, fontes | engine |
| [vulkan-migracao.md](vulkan-migracao.md) | Estudo da migração para Vulkan e portabilidade (Windows, Linux, macOS Intel/M) | engine |
| [subsistemas/ui-e-framescript.md](subsistemas/ui-e-framescript.md) | Frames, XML, Lua 5.1, bindings | jogo |
| [subsistemas/rede-e-protocolo.md](subsistemas/rede-e-protocolo.md) | Auth 3724, world 8085, SRP6, opcodes | jogo |
| [subsistemas/audio.md](subsistemas/audio.md) | SoundEngine, SoundInterface2, backends | engine |
| [subsistemas/banco-de-dados.md](subsistemas/banco-de-dados.md) | DBC/DB2, DBCache, tabelas `Rec/` | jogo |
| [subsistemas/mundo-e-colisao.md](subsistemas/mundo-e-colisao.md) | Terreno, WMO, BSP, colisão, movimento | jogo |
| [subsistemas/objetos-e-jogo.md](subsistemas/objetos-e-jogo.md) | `CGObject_C`, jogador, units, itens, magia | jogo |
| [guias/build-e-execucao.md](guias/build-e-execucao.md) | MSVC/CMake, presets, opções, como rodar | todos |
| [guias/conexao-com-servidor.md](guias/conexao-com-servidor.md) | realmlist, portas, protocolo, validação | jogo/DevOps |
| [guias/testes-ci-qualidade.md](guias/testes-ci-qualidade.md) | GoogleTest, `ctest`, workflows, Sonar | DevOps |
| [guias/convencoes-de-codigo.md](guias/convencoes-de-codigo.md) | Estilo, tags, nomenclatura, commits | contribuidores |
| [referencia/glossario.md](referencia/glossario.md) | Termos do WoW e do projeto | todos |
| [referencia/simbolos-e-wow-dbd.md](referencia/simbolos-e-wow-dbd.md) | Banco `symbols/wow.dbd` e artefatos `_rea/` | engine |
| [referencia/acervo-legado.md](referencia/acervo-legado.md) | Docs antigos: o que é atual, parcial ou histórico | todos |

### Documentos legados preservados

Eles continuam válidos como evidência histórica, mas alguns foram escritos
antes de mudanças do projeto. O status de cada um está em
[referencia/acervo-legado.md](referencia/acervo-legado.md).

| Documento | Assunto |
|---|---|
| [00-overview.md](00-overview.md) | Identidade do binário original e inventário da instalação |
| [01-pe-layout.md](01-pe-layout.md) | Seções, imports e recursos do PE |
| [02-client-bases.md](02-client-bases.md) | Comparação das bases de decompilação e smoke test |
| [02-engine-map.md](02-engine-map.md) | Mapa do engine a partir de RTTI e caminhos do binário |
| [03-connecting.md](03-connecting.md) | Registro do primeiro teste de conexão |
| [04-roadmap-melhorias.md](04-roadmap-melhorias.md) | Roadmap de melhorias (nada implementado) |
| [05-ci.md](05-ci.md) | Esteira de CI/CD |
| [06-sonar-improvement.md](06-sonar-improvement.md) | Plano de qualidade (versão antiga do esquema de tags) |
| [07-testing-strategy.md](07-testing-strategy.md) | Estratégia de testes e meta de 98% |
| [08-quality-action-plan.md](08-quality-action-plan.md) | Plano de ação de qualidade |
| [09-next-steps.md](09-next-steps.md) | Resultados do Sonar e próximos passos (2026-12-21) |
| [10-rust-para-jogos.md](10-rust-para-jogos.md) | Pesquisa sobre Rust (não executada) |
| [11-fidelidade-comportamental.md](11-fidelidade-comportamental.md) | O que o servidor consegue perceber |
| [12-substituicao-dlls-proprietarias.md](12-substituicao-dlls-proprietarias.md) | Plano de substituição de DLLs proprietárias |
| [ci-cd-review.md](ci-cd-review.md) | Revisão da matriz de workflows (2026-12-22) |
| [CTO_STATUS.md](CTO_STATUS.md) | Status de gestão de equipe/CI (histórico) |
| [PIPELINE_STATUS.md](PIPELINE_STATUS.md) | Status do pipeline (histórico) |
| [TESTING_GUIDE.md](TESTING_GUIDE.md) | Guia de testes/CI (versão anterior) |
| [sonar-critical-files.md](sonar-critical-files.md) | Triagem de arquivos críticos para o Sonar |
| [sonarqube-guide.md](sonarqube-guide.md) | Como usar os resultados do Sonar |
| [template-mapping-status.md](template-mapping-status.md) | Mapeamento de instâncias de template |
| [_plan.md](_plan.md) | Checklist de estudo do binário original |

### Dados brutos (não são leitura linear)

| Caminho | Conteúdo |
|---|---|
| `docs/_rea/` | Artefatos de análise do binário: índice de funções, opcodes, RTTI, imports, recursos, manifesto de decompilação |
| `docs/_review/` | Achados da revisão de código e auditorias de render/realms |
| `docs/_strings_all.txt` | Strings ASCII extraídas do binário original |
| `symbols/wow.dbd` | Banco de símbolos em JSON Lines (um registro por endereço) |
| `symbols/dbd.py` | Utilitário para consultar/registrar no banco |

## Como esta documentação se relaciona com o código

- As afirmações foram tiradas do código em `client/`, do `CMakeLists.txt`, dos
  workflows em `.github/workflows/` e de `symbols/wow.dbd`; não de suposição.
- Números de funções e de arquivos vêm do próprio repositório e são datados no
  texto quando podem envelhecer.
- Quando dois documentos antigos discordam, a divergência é apontada em
  [referencia/acervo-legado.md](referencia/acervo-legado.md) em vez de ser
  escondida.

## Convenções usadas nos documentos

- Caminhos de código aparecem em `backticks`, relativos à raiz do repositório
  (ex.: `client/WoW/Source/Client.cpp`).
- "Cliente" = nosso executável reconstruído. "Original" = `Wow.exe` 3.3.5a.
- "Servidor" = servidor privado 3.3.5a usado para teste (ver
  [guias/conexao-com-servidor.md](guias/conexao-com-servidor.md)).
- Credenciais, senhas e tokens não são documentados. O repositório também não
  versiona dados de jogo, MPQs nem DLLs proprietárias.
