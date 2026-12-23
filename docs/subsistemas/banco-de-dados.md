# Banco de dados do cliente (DBC/DB2)

> **Objetivo:** explicar como o cliente carrega e consulta as tabelas de dados
> do jogo (`Map.dbc`, `ChrRaces.dbc`, `Spell.dbc`, …) e onde os registros são
> tipados.
>
> **Público:** desenvolvedores de jogo.
>
> **Conceitos:** DBC/DB2, string table, record, ID de mapa, cache.

## 1. Conceitos

- **DBC/DB2** são tabelas binárias da Blizzard, guardadas nos MPQs
  (`dbc.MPQ`). Cada linha é um *record*; o primeiro campo costuma ser o ID.
- **String table:** DBCs guardam ponteiros/offsets para strings em um bloco
  separado.
- **Cache do cliente:** o `DBCache` mantém as tabelas carregadas e expõe
  handlers por ID.
- **Tabela tipada:** cada `.dbc` tem uma struct C++ correspondente em
  `client/WoW/Source/DB/Rec/`.

## 2. Arquitetura

```mermaid
flowchart TB
    MPQ["dbc.MPQ<br/>via SFile"] --> WDB["WowClientDB_Common&lt;T&gt;<br/>carga e registros"]
    WDB --> REC["Rec/T.hpp<br/>layout de cada tabela"]
    WDB --> CACHE["DBCache / DBCacheInstances<br/>tabelas carregadas"]
    CACHE --> DB["DBClient<br/>handlers e consultas"]
    DB --> GAME["Jogo<br/>g_mapDB, g_cfg_ConfigsDB ..."]
    DB --> UI["Ui<br/>frames e dados exibidos"]
```

## 3. Arquivos-chave

| Caminho | Papel |
|---|---|
| `client/WoW/Source/DB/WowClientDB.cpp/.h` | Templates de carga de DBC (`WowClientDB_Base`, `WowClientDB_Common<T>`, `DecompressRow`, `CompressRow`) |
| `DB/DBClient/DBClient.cpp/.h` | Cliente de banco, handlers |
| `DB/DBClient/DBCache.cpp/.h` | Cache das tabelas |
| `DB/DBClient/DBCacheInstances.cpp/.h` | Instâncias globais tipadas (`g_mapDB`, `g_cfg_ConfigsDB`, …) |
| `DB/DBClient/CreatureStats_C.cpp`, `GameObjectStats_C.cpp`, `Lights.cpp`, `sdbItemSubclass.cpp` | Tabelas específicas com lógica própria |
| `DB/Rec/` | 482 arquivos com as structs de cada tabela (`MapRec.h`, `Cfg_ConfigsRec.h`, …) |
| `DB/Types.h` | Tipos comuns |

## 4. Uso no código

Exemplos reais em `client/WoW/Source/Client.cpp`:

- `MapRec* map = g_mapDB.GetRecord(zoneID);` para descobrir o diretório do
  mapa ao receber `SMSG_NEW_WORLD` / `SMSG_LOGIN_VERIFY_WORLD`;
- `g_cfg_ConfigsDB` para decidir se o reino é PvP;
- `g_startup_StringsDB.Load(__FILE__, __LINE__)` para mensagens de erro do
  startup (lidas antes de o mundo existir).

O template `WowClientDB_Common<T>` recebe um `SFileImpl*` e carrega os
registros do MPQ, validando contagem e IDs (o `CHANGELOG.md` registra
endurecimentos recentes: `DecompressRow` limitado ao destino, `m_numRecords` e
intervalo de IDs validados).

## 5. Como adicionar uma tabela

1. Identifique o DBC e o layout (campos, tamanho de record).
2. Crie/ajuste a struct em `client/WoW/Source/DB/Rec/` seguindo o padrão
   `XxxRec`.
3. Instancie `WowClientDB<XxxRec>` onde ela precisa existir (normalmente em
   `DBCacheInstances.cpp`).
4. Registre o handler no `DBCache` se a tabela for carregada sob demanda.
5. Use `GetRecord(id)` no código de jogo.
6. Se mudar layout de struct, valide contra o binário original (build Win32 e
   comparação de offsets).

## 6. Como testar/validar

- **Compilar:** `.\build.ps1 -Test` compila os testes que ligam `DB`.
- **Rodar:** as tabelas vêm dos MPQs; sem `Data/` não há como validar carga em
  runtime.
- **Depurar:** carregue com `-console` e observe mensagens de erro de DBC;
  `ClientDBInitialize()` roda no startup.
- **Comparação:** o build Win32 serve para conferir o layout das structs de
  record contra o binário 32 bits.
