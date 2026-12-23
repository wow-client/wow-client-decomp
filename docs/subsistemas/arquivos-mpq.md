# Arquivos virtuais e MPQ

> **Objetivo:** explicar como o cliente encontra, abre e lê os dados do jogo
> dentro dos arquivos MPQ, e onde isso está implementado.
>
> **Público:** desenvolvedores de engine.
>
> **Conceitos:** MPQ, arquivo virtual, prioridade de arquivo, hash table,
> block table, assinatura, streaming.

## 1. Conceitos

- **MPQ** é o formato de arquivo da Blizzard: um contêiner com tabela de hash,
  tabela de blocos e arquivos comprimidos individualmente. O cliente 3.3.5a
  distribui os dados em vários MPQs (`common.MPQ`, `lichking.MPQ`, patches,
  locale etc.).
- **Arquivo virtual (SFile):** o código chama `SFile::LoadFile("Interface\\...")`
  sem saber em qual MPQ o arquivo está. O SFile resolve o caminho na pilha de
  arquivos abertos, respeitando prioridade.
- **Prioridade:** arquivos abertos depois podem sobrescrever os anteriores.
  Patches têm prioridade maior que os MPQs base.
- **Assinatura:** o cliente verifica MD5 dos arquivos e a assinatura do
  `signaturefile` com RSA. Isso existe para garantir que os dados são os
  originais da Blizzard.

## 2. Onde está o código

```mermaid
flowchart TB
    A["Jogo / Engine<br/>SFile::LoadFile"] --> B["SFile2-Core.cpp<br/>fachada do cliente"]
    B --> C["Mopaq/SFile.cpp<br/>pilha de arquivos virtuais"]
    C --> D["SFileArchives.cpp<br/>abrir/fechar MPQ e prioridade"]
    C --> E["IOMpqUnit.cpp<br/>leitura de blocos MPQ"]
    E --> F["iounit/IOUnit + IOFileUnit<br/>bytes do arquivo"]
    C --> G["SComp.cpp<br/>descompressão"]
    C --> H["SFileSignatures.cpp<br/>MD5/assinatura"]
    C --> I["Streaming/*<br/>Storage, Manifests, Tracker"]
    F --> J["Win32/Win64 IOFileUnit<br/>ReadFile"]
```

### Arquivos-chave

| Caminho | Papel |
|---|---|
| `client/Engine/Source/BlizzardCore/SFile2-Core.cpp/.h` | Fachada usada pelo resto do cliente |
| `client/Engine/Source/BlizzardCore/Source/Packages/Mopaq/SFile.cpp/.h` | Núcleo do sistema de arquivos virtual |
| `client/Engine/Source/BlizzardCore/Source/Packages/Mopaq/SFileArchives.cpp/.h` | Abertura/fechamento de MPQ, prioridades |
| `client/Engine/Source/BlizzardCore/Source/Packages/Mopaq/SFileSignatures.cpp/.h` | Verificação de assinatura/MD5 |
| `client/Engine/Source/BlizzardCore/Source/Packages/Mopaq/IOMpqUnit.cpp/.h` | Leitura de um MPQ como `IOUnit` |
| `client/Engine/Source/BlizzardCore/Source/Packages/Mopaq/MPQEncrypt.cpp/.h` | Criptografia interna do formato MPQ |
| `client/Engine/Source/BlizzardCore/Source/Packages/Mopaq/SComp.cpp/.h` | Descompressão (zlib, bzip2, lzma…) |
| `client/Engine/Source/BlizzardCore/Source/Packages/iounit/*` | Camada de I/O (`IOUnit`, `IOFileUnit`, `IOAlignUnit`, `IOChecksumUnit`, `IOUnitContainer`) |
| `client/Engine/Source/BlizzardCore/Source/Packages/Streaming/*` | `Storage`, `Manifests`, `StreamingManager`, `Tracker` (dados por streaming) |
| `client/Engine/Source/Storm/Source/SMem.cpp` | Alocadores/containers de memória usados pelo SFile |
| `client/Engine/Source/Storm/Source/SSignature.cpp`, `RSA.cpp`, `MD5.cpp`, `Sha1.cpp`, `SArc4.cpp` | Primitivas criptográficas |
| `client/WoW/Source/Client.cpp` | Lista de MPQs, caminhos de dados e abertura no startup |

## 3. A pilha de arquivos no startup

Em `client/WoW/Source/Client.cpp`:

- O array estático `s_archives[28]` (no topo de `Client.cpp`, consumido por
  `OpenArchives`) lista, em ordem, os MPQs que o cliente conhece:
  `alternate.MPQ`, `interface.MPQ`, `misc.MPQ`, `model.MPQ`, `texture.MPQ`,
  `terrain.MPQ`, `wmo.MPQ`, `sound.MPQ`, `fonts.MPQ`, `dbc.MPQ`, `speech.MPQ`,
  os de expansão (`expansion*.MPQ`, `lichking*.MPQ`), `common.MPQ`,
  `common-2.MPQ`, os de locale (`****\\locale-****.MPQ` etc.),
  `development.MPQ` e `streaming*.MPQ`.
- `s_dataDirectories[3] = { "Data\\", "..\\Data\\", "Data\\" }`: o cliente
  procura os dados ao lado do executável, no diretório pai e na instalação
  registrada.
- `OpenArchives()`:
  1. descobre a disponibilidade dos dados (`CheckDataFilesExist()`);
  2. abre os patch MPQs primeiro, em ordem decrescente, com prioridade
     crescente;
  3. abre os MPQs base com prioridade decrescente;
  4. abre os MPQs de streaming quando o modo streaming está ativo;
  5. define `s_expansionLevel` conforme a presença de `expansion.MPQ` /
     `lichking.MPQ`.

```mermaid
sequenceDiagram
    participant Init as InitializeGlobal
    participant SFile
    participant Disk as Data/

    Init->>SFile: SetBasePath + SetDataPath("Data\\")
    Init->>SFile: SetDataPathAlternate("Data/enUS")
    Init->>SFile: RebuildHash()
    Init->>SFile: OpenArchive(patch-*.MPQ, prioridade alta)
    Init->>SFile: OpenArchive(common.MPQ, ...)
    Init->>SFile: OpenArchive(locale-enUS.MPQ, ...)
    Init->>SFile: OpenArchive(expansion.MPQ, ...)
    Init->>SFile: OpenArchive(lichking.MPQ, ...)
    SFile-->>Disk: leitura sob demanda
```

## 4. Assinatura e integridade

- `LoadMopaqFileSigningData(locale)` (em `Client.cpp`) carrega o arquivo
  `signaturefile`, verifica a assinatura RSA e registra os MD5 esperados por
  arquivo/MPQ.
- A opção de build `WOWDECOMP_DISABLE_SIGNATURE_CHECKS` (padrão `OFF`, em
  `client/CMakeLists.txt`) compila com `DISABLE_SIGNATURE_CHECKS=1` e pula
  essas checagens. Use apenas com dados modificados e lembre que isso reduz a
  fidelidade.
- O `CHANGELOG.md` registra um endurecimento recente no limite da tabela de
  hash: `common.MPQ` tem 131.072 entradas e não pode ser descartado por um
  limite baixo.

## 5. Streaming

O cliente suporta dados por streaming (`WoW.mfil`, `Storage`, `Manifests`,
`StreamingManager`). No startup, `LoadMFIL("WoW.mfil")` inicializa esse modo se
o manifesto existir. Isso é herdado do cliente original e só é relevante se
você usar uma instalação com streaming.

## 6. Como testar/validar

1. **Build:** `.\build.ps1` (x64 Release).
2. **Dados:** copie a pasta `Data/` de um cliente 3.3.5a completo para o lado
   do executável. Não misture MPQs base de uma instalação com o locale de
   outra: isso causa crash em `CShaderEffect::SetDefaultShaders` (ver
   [../02-client-bases.md](../02-client-bases.md)).
3. **Execução:** o cliente deve abrir a janela de login. Se um MPQ obrigatório
   faltar, aparece "Failed to open archive …" / "Missing or corrupted data".
4. **Logs:** verifique `Logs/gx.log` e `Logs/cpu.log`; não deve haver
   `Errors/`.
5. **Assinatura:** para testar com dados modificados, compile com
   `-DWOWDECOMP_DISABLE_SIGNATURE_CHECKS=ON` e compare o comportamento.
6. **Não há alvo `MpqTest` definido hoje:** o nome aparece apenas em um
   `foreach` protegido por `if (TARGET ...)` em `client/CMakeLists.txt`.
