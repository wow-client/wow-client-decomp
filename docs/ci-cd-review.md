# Revisão de CI/CD

Repositório: `wow-client/wow-client-decomp` (privado). Data: 2026-12-22.
Branch analisada: `develop`. Nenhum commit foi feito; as mudanças estão no
working tree.

## Matriz: workflow -> gatilho -> jobs -> artefatos -> problemas -> decisão

| Workflow | Gatilho | Jobs | Artefatos | Problemas | Decisão |
|---|---|---|---|---|---|
| `ci.yml` | push/PR em `develop`, dispatch | `build` (VS2022 Release + ctest + checagem PE), `sonarqube` (Ninja Coverage + OpenCppCoverage + scanner CLI) | `WowClient64` (exe), `test-results`, `coverage-report` | Sonar mascarado (`continue-on-error` + `exit 0`); análise duplicada (CLI + Automatic Analysis); build 2x | **Corrigido**: falha do Sonar agora propaga (`throw`). Mantida **uma** fonte: CLI. Automatic Analysis deve ser desligado. Os 2 builds ficam (Release/testes vs. cobertura) por servirem a propósitos distintos. |
| `security-scan.yml` | `workflow_run` do CI em `develop`, dispatch | `codeql` (CodeQL C++ + build Ninja) | `wowclient-sha256` | Artifact chamado "sha256" subia o `.exe`; checksum só ia para env | **Corrigido**: grava `WowClient64.exe.sha256` e sobe esse arquivo. |
| `version.yml` | `workflow_run` do Security Scan em `develop`, dispatch | `check-quality`, `tag` (next-version.sh), `release` (chama `release.yml`) | tag `vX.YY.ZZ` | Cadeia frágil (CI -> Security -> Version); esquema `v0.02.01` diverge do CHANGELOG `0.4.0` | **Desativado automaticamente**: só `workflow_dispatch`. A versão de release passa a vir do CHANGELOG em `release-main.yml`. Arquivo mantido (legado manual). |
| `release.yml` | tag `v*`, `workflow_call`, dispatch | `check-approval`, `prepare`, `release` | zip + GitHub Release | Não rodava testes; notas fixas; colidia com tag criada por `version.yml`/main | **Ajustado**: sem gatilho de tag; `ENABLE_TESTS=ON` + `ctest`; notas do CHANGELOG com fallback; release idempotente (upload/edit se já existir). |
| `release-main.yml` (**novo**) | push em `main` (somente) | `release` | zip (exe + DLLs + README/CHANGELOG) + GitHub Release | Não existia release ao dar push em main | **Criado**: build Release com testes, versão/notas do CHANGELOG, tag e release idempotentes. |
| `code-review.yml` | PR em `main`/`develop` | `code-review` | comentário no PR | Postiço: checklist estático "⏳ Verificando..." sem verificar nada | **Reescrito**: coleta checks/status reais do commit e atualiza um único comentário. |
| `setup-protection.yml` | dispatch | configura branch protection | - | Utilitário administrativo | Mantido. |
| `team-management.yml` | dispatch | gestão de time | - | Utilitário administrativo | Mantido. |

## Decisão sobre o SonarQube

Duas fontes competiam: o **SonarScanner CLI** no CI e o **Automatic Analysis**
do SonarQube Cloud. O scanner CLI foi escolhido porque:

- é o único caminho que envia **cobertura** (`coverage.xml` do ctest +
  OpenCppCoverage) e usa `compile_commands.json`;
- roda no mesmo commit do build testado;
- o Automatic Analysis não tem cobertura e, ligado, faz o scanner CLI falhar.

Consequências:

- O job `sonarqube` do `ci.yml` não mascara mais falha: se o scan falhar, o
  workflow fica vermelho.
- **Ação manual pendente**: desligar o Automatic Analysis no SonarQube Cloud
  (Administration -> Analysis Method) e manter apenas o scan via CI.
- Sem o segredo `SONAR_TOKEN`, o job apenas valida o build Ninja e avisa; o
  restante do CI continua verde.

## Versionamento (fonte única)

- **Fonte oficial de release**: `CHANGELOG.md` na `main`, no formato
  `## [X.Y.Z] - data`. A tag correspondente é `vX.Y.Z` (ex.: `v0.4.0`).
- `release-main.yml` pega a primeira seção versionada (ignora `Unreleased`),
  extrai as notas dessa seção e usa `X.Y.Z` como versão. É determinístico:
  mesmo commit/CHANGELOG -> mesma tag.
- **Idempotência**: se a GitHub Release da tag já existe, o workflow encerra
  sem rebuildar. Se a tag existe mas a release não, reaproveita a tag.
- O esquema legado `vX.YY.ZZ` (`tools/version/next-version.sh`, tags
  `v0.02.01`) **não** é apagado nem reinterpretado; releases novas ignoram
  essas tags. `version.yml` ficou manual justamente para não gerar tags
  concorrentes. O CHANGELOG também só existe na `main`, o que casa com o
  gatilho do `release-main.yml`.

## Pendências / riscos

- Desligar Automatic Analysis no painel do SonarQube Cloud (exige admin).
- Configurar `SONAR_TOKEN` para habilitar o scan.
- Meta de cobertura (98%) é aspiracional; não há quality gate bloqueante.
- `XvidDecoder.dll` e demais DLLs são empacotadas se presentes; licença de
  redistribuição precisa ser confirmada.
- O release em main depende do CHANGELOG atualizado no PR que entra na main.
- `setup-protection.yml`/`team-management.yml` não foram alterados.
