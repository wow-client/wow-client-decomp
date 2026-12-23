# Testes, CI/CD e qualidade

> **Objetivo:** explicar como o projeto é testado, quais workflows existem,
> como o SonarQube entra e o que é meta versus o que é medido.
>
> **Público:** DevOps, QA e contribuidores.
>
> **Conceitos:** GoogleTest, CTest, cobertura, SonarQube, quality gate,
> CodeQL, release por tag.

## 1. Testes automatizados

A suíte fica em `client/Tests/` e é compilada quando `ENABLE_TESTS=ON`:

| Arquivo | Linhas | Área |
|---|---:|---|
| `WowServices_tests.cpp` | 514 | Auth, conexão, HMAC, SRP6, WDataStore, IDBITS |
| `Net_tests.cpp` | 199 | Rede, pacotes, sockets, endereço IPv4 |
| `Base_tests.cpp` | 125 | `CDataStore`, ObjectAlloc, tipos, handles |
| `WowSvcs_tests.cpp` | 92 | ClientServices, FriendList, AccountData, Grunt, BigInteger |
| `Object_tests.cpp` | 67 | WGUID, Object, Player, Item |
| `WorldClient_tests.cpp` | 55 | Estado do mundo, reino, criação de personagem |
| `Game_time_tests.cpp` | 51 | GameTime, ClientGameTime, ValidateName |
| `Game_tests.cpp` | 45 | Mecânicas de jogo, posição, feitiços, itens |
| `Movement_tests.cpp` | 40 | CMoveSpline, ClientMoveUpdate, flags |
| `TestStubs.cpp` | 14 | Stubs de símbolos para o link |
| `CMakeLists.txt` | — | `wow_tests`, GoogleTest v1.14.0 (SHA fixado) |

Total atual: ~1.202 linhas de teste. (Documentos antigos falam de "2.400+
linhas" e "9 arquivos"; o valor medido hoje é este.)

```powershell
cmake -S client -B build/tests -G "Visual Studio 17 2022" -A x64 -DENABLE_TESTS=ON
cmake --build build/tests --config Debug --target wow_tests --parallel
ctest --test-dir build/tests -C Debug --output-on-failure
# ou direto:
.\build\tests\Debug\wow_tests.exe
```

O GoogleTest vem por `FetchContent` (precisa de rede no primeiro configure) e
cai para um GTest instalado se existir (`FIND_PACKAGE_ARGS`).

### Cobertura

O job `sonarqube` do CI compila em `CMAKE_BUILD_TYPE=Coverage` (MSVC `/Od /Zi`,
link `/DEBUG:FULL /PROFILE`), roda `ctest` e gera `coverage.xml` com
OpenCppCoverage, medindo `client/WoW/Source` e `client/Engine/Source` (exclui
`fmodex` e `ThirdParty`).

## 2. Workflows (`.github/workflows/`)

| Workflow | Gatilho | Faz | Observação |
|---|---|---|---|
| `ci.yml` | push/PR em `develop`, manual | Build x64 Release + testes + checagem PE; job Sonar com Ninja, cobertura e scanner | Fonte principal de qualidade |
| `security-scan.yml` | após CI bem-sucedido em `develop`, manual | CodeQL C++ + build | Publica checksum do executável |
| `release-main.yml` | push em `main` | Versão/notas do `CHANGELOG.md`, build+testes, zip, tag e GitHub Release | Idempotente |
| `release.yml` | `workflow_call`, manual | Build+testes e release reutilizável | Sem gatilho por tag |
| `version.yml` | manual | Esquema antigo `vX.YY.ZZ` | Desativado automaticamente, legado |
| `code-review.yml` | PR em `main`/`develop` | Comenta o status real dos checks | Não é revisão de código |
| `setup-protection.yml` | manual | Configura proteção de branch | Administrativo |
| `team-management.yml` | PR em `develop`, manual | Verifica/configura proteção e equipe | Administrativo |

```mermaid
flowchart LR
    DEV["push/PR develop"] --> CI["ci.yml<br/>build + testes + Sonar"]
    CI --> SEC["security-scan.yml<br/>CodeQL"]
    SEC -. "manual/legado" .-> VER["version.yml<br/>tag vX.YY.ZZ"]
    VER -. "manual" .-> REL["release.yml"]
    MAIN["push main"] --> RMAIN["release-main.yml<br/>CHANGELOG → tag → release"]
```

## 3. SonarQube

- Instância: SonarQube Cloud US (`https://sonarqube.us`), organização
  `wow-client`, projeto `wow-client_wow-client-decomp`.
- Configuração: `sonar-project.properties`.
  - `sonar.sources=client/Engine/Source,client/WoW/Source,client/Tools`
  - `sonar.tests=client/Tests`
  - exclui `ThirdParty`, `bin`, `build`, `refs`, `docs`, `Win32`, `*_Autogen.cpp`.
- **Fonte única de análise:** o SonarScanner CLI rodando no CI. O *Automatic
  Analysis* do SonarQube Cloud deve ficar **desligado**, senão as duas análises
  competem e a CLI falha (detalhes em [../ci-cd-review.md](../ci-cd-review.md)).
- Sem o segredo `SONAR_TOKEN`, o job valida o build Ninja mas não analisa.
- A falha do scan não é mais mascarada: se o Sonar falhar, o job fica vermelho.

### Meta vs. medido

| Métrica | Meta declarada | Situação documentada |
|---|---|---|
| Cobertura | 98%+ | aspiracional; sem quality gate bloqueante |
| Bugs críticos | 0 | o relatório de 2026-12-21 citou milhares de achados; são majoritariamente do código decompilado e precisam de triagem |
| Vulnerabilidades | 0 | em triagem |
| Code smells | mínimo no legado | em triagem |

Não trate a meta de 98% como cobertura atual. O documento
[../09-next-steps.md](../09-next-steps.md) registra o estado real de 2026-12-21
e [../07-testing-strategy.md](../07-testing-strategy.md) a estratégia.

## 4. Releases e versionamento

- **Fonte oficial:** `CHANGELOG.md` na `main`, no formato `## [X.Y.Z] - data`.
- `release-main.yml` pega a primeira seção versionada (ignora `Unreleased`),
  usa `vX.Y.Z` como tag e publica o zip
  `dist/wow-client-v<versao>-win64.zip` com executável, DLLs presentes e
  README/CHANGELOG.
- Se a GitHub Release da tag já existe, nada é rebuildado.
- O esquema antigo `vX.YY.ZZ` (`tools/version/next-version.sh`) continua no
  repositório como legado manual, mas não é mais a fonte de release.
- O `CHANGELOG.md` descreve o histórico (0.4.0 em 2026-12-21, seções
  `Unreleased` com correções de login/render e da revisão de código).

## 5. Qualidade de código e revisão

- Achados da revisão linha a linha: `docs/_review/findings-batch1.json` e
  `findings-batch2.json`, com um card por caso (JSON).
- Auditoria de render: `docs/_review/rendering-artifacts-audit.md`.
- Investigação de conexão: `docs/_review/realm-connection-investigation.md`.
- Regras de Sonar que são falso positivo em decompilação (ex.: SHA1 do SRP6 é
  exigido pelo protocolo) devem ser justificadas, não "corrigidas" às cegas.

## 6. Como validar a configuração

```powershell
# lista workflows
Get-ChildItem .github/workflows

# valida YAML localmente (se tiver yq/python)
# e confira os gatilhos no topo de cada arquivo
Select-String -Path .github/workflows/*.yml -Pattern '^on:'

# Sonar local, se tiver token no ambiente
# sonar-scanner -Dsonar.host.url=https://sonarqube.us
```

Teste local da suíte:

```powershell
.\build.ps1 -Test
```

## 7. Limitações conhecidas

- Sem `Data/`, o CI não testa login, render ou mundo. A validação de runtime é
  manual.
- Win32 não roda no CI (precisa de `DivxDecoder.dll`).
- Repositório privado: minutos de Actions contam na cota.
- O release depende de o `CHANGELOG.md` estar atualizado no PR que entra na
  `main`.
- O push para o remoto já foi bloqueado em um momento (repositório
  arquivado/read-only); se o CI não rodar, verifique o estado do remoto antes de
  culpar o workflow.
