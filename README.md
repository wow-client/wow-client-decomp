<!-- Para o Logo Horizontal no topo do README -->
<p align=""center"">
  <img src=""logo-extended.webp"" alt=""WOW CLIENT Logo"" width=""550"">
</p>

# wow-client

Reconstrução do cliente **World of Warcraft 3.3.5a (build 12340)** em C++, para uso em servidor privado.

## Origem

- Base: snapshot do projeto \SatyPardus/wowdecomp\ (commit \20f9120\, 2026-10-23),
  decompilação do \Wow.exe\ 3.3.5a. A árvore base está em \client/\ com seus
  \// OFFSET:\ preservados.
- O upstream foi descontinuado em 2026-10-29 (cease-and-desist da Blizzard; o
  repositório original foi esvaziado).
- Modificações locais:
  - \client/WoW/Source/Win32/Win32Stubs.cpp\ - stubs inertes para o link Win32
    (o Win32 serve para conferir layouts de struct contra o binário 32 bits).
  - \docs/\ - estudo do binário, comparativo de bases, conexão e roadmap.

## Estado atual

- x64 Release compila e roda com os dados originais 3.3.5a.
- Login validado contra servidor privado 3.3.5a (auth 3724 + world 8085).
- Win32 compila e linka com os stubs, mas não abre janela; é alvo de conferência
  de layouts.
- Cobertura da base: 24.515 de 27.157 funções (90,3%) e 93,2% dos bytes de código
  do binário original.

## Qualidade do Código

[![SonarQube](https://sonarqube.us/api/badges/global_report?projectKey=wow-client_wow-client-decomp)](https://sonarqube.us/dashboard?id=wow-client_wow-client-decomp)

O projeto é analisado automaticamente via GitHub Actions com foco em **TOLERÂNCIA ZERO**.

**Objetivos de qualidade:**
- Bugs críticos: **ZERO**
- Vulnerabilidades: **ZERO**
- Code smells: mínimos em código legado
- Cobertura: **98%+** 

### Pipeline de CI/CD

O pipeline é executado em etapas:

1. **Build** - Compilação do executável x64 Release
2. **SonarQube Analysis** - Análise de qualidade de código
3. **Security Scan** - Verificação de segurança
4. **Release** - Publicação automática

**Branch Strategy (Fluxo de Branches):**

| Branch | Descrição | CI |
|--------|-----------|-----|
| \
ext/main\ | Branch final de release | ✅ Ativo (Linux + Windows) |
| \
ext/<feature>\ | Trabalho em progresso | ✅ Ativo |
| \
ext/<fix/bugfix/chore>\ | Correções menores | ✅ Ativo |
| \
ext-develop\ | Branch de desenvolvimento para próxima release | ✅ Ativo (Linux) |
| \develop\ | Branch de desenvolvimento principal | ✅ Ativo (Windows) |
| \main\ | Branch protegida (recebe merges de \develop\) | ✅ Ativo |
| \
ext\ | Branch de beta/next release | ✅ Ativo |

**Fluxo de Merge:**
- Trabalho em progresso: \
ext/<feature>\ → \
ext-develop\ → \
ext/main\
- Ou alternativamente: \
ext/<fix>\ → \
ext-develop\ → \develop\ → \main\

**Build Support:**
- **Windows**: Full build com WowClient executável (x64 Release)
- **Linux**: Build dos libraries portáveis (libwow, jpeg, Osal) via CMake/Ninja
- CI/CD para Linux configurado em \.github/workflows/build-linux.yml\

**Pull Requests:**
- Todos os PRs exigem CI bem-sucedido
- Apenas merges aprovados chegam ao \main\/\
ext/main\

O código é uma decompilação do binário original \Wow.exe 3.3.5a\. Testes de unidade
foram adicionados para garantir a qualidade da refatoração e melhoria contínua.

- Testes automatizados: \client/Tests/\ - GoogleTest com cobertura
- CI/CD: build + testes + SonarQube + cobertura automática

Ver \docs/06-sonar-improvement.md\ para o plano de melhoria.

Ver \docs/07-testing-strategy.md\ para estratégia de testes 98%+.

Ver \docs/sonar-critical-files.md\ para entender quais arquivos são críticos.

## Build

Pré-requisitos: Visual Studio 2022 (workload C++), CMake 3.21+ (recomendado
CMake 3.31 para third-party antigo), NASM e \DivxDecoder.dll\ do cliente
original apenas para Win32.

\\\powershell
# x64 (alvo principal)
cmake -S client -B build/x64 -G \"Visual Studio 17 2022\" -A x64
cmake --build build/x64 --config Release --target WowClient --parallel

# Win32 (conferência de layouts)
cmake -S client -B build/win32 -G \"Visual Studio 17 2022\" -A Win32 -DNASM_EXECUTABLE=<nasm.exe>
cmake --build build/win32 --config Release --target WowClient --parallel

# Testes de unidade (Debug, cobertura 98%+)
cmake -S client -B build/tests -G \"Visual Studio 17 2022\" -A x64 -DENABLE_TESTS=ON
cmake --build build/tests --config Debug --target wow_tests --parallel
.\build\tests\Debug\wow_tests.exe
\\\

Saída em \client/bin/Win/\. Para rodar, copie a pasta \Data\ de um cliente
3.3.5a para o lado do executável e ajuste \Data/<locale>/realmlist.wtf\.

## Build Linux

Pré-requisitos: CMake 3.21+, GCC ou Clang, Ninja build.

\\\ash
# Build Linux (libraries portáveis)
cmake -S client -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON -DWOWDECOMP_PORTABLE_LIBS_ONLY=ON
cmake --build build/linux --parallel

# Executar testes
cd build/linux
ctest --output-on-failure
\\\

**Notas Linux:**
- O build completo (WowClient) é Windows-only devido a dependências Win32
- Linux constrói apenas libraries portáveis: jpeg, Osal
- Executáveis gerados em \uild/linux/\ e \client/bin/Release/\

## Dados e segredos

Nenhum dado de jogo, MPQ, DLL proprietária, credencial ou artefato de build é
versionado - ver \.gitignore\.

## Documentação

**Índice principal e trilhas de leitura: [\docs/README.md\](docs/README.md).**

Documentos de referência (alguns históricos; status em
\docs/referencia/acervo-legado.md\):

- \docs/00-overview.md\ - identidade do alvo e inventário
- \docs/01-pe-layout.md\ - seções e imports do PE
- \docs/02-client-bases.md\ - comparação das bases e testes de build
- \docs/03-connecting.md\ - conexão ao servidor privado
- \docs/04-roadmap-melhorias.md\ - roadmap de melhorias (planejado)
- \docs/05-ci.md\ - configuração da esteira de CI/CD
- \docs/06-sonar-improvement.md\ - plano de melhoria de qualidade do código
- \docs/07-testing-strategy.md\ - estratégia de testes 98%+
- \docs/sonar-critical-files.md\ - análise de arquivos críticos
- \docs/sonarqube-guide.md\ - guia de uso do SonarQube

## Licença

Nenhuma licença. É uma decompilação de obra da Blizzard Entertainment; ver
\client/NOTICE.md\. Uso local/privado, sem garantias.
