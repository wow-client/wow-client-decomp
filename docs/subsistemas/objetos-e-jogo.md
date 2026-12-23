# Objetos e lógica de jogo

> **Objetivo:** mapear o modelo de objetos do cliente (o "mundo de entidades"),
> os subsistemas de jogador/unit/item e as regras de jogo básicas.
>
> **Público:** desenvolvedores de jogo.
>
> **Conceitos:** GUID, object manager, update fields, unit, player, item,
> container, aura, feitiço, combate.
>
> **Relacionado:** [mundo-e-colisao.md](mundo-e-colisao.md),
> [ui-e-framescript.md](ui-e-framescript.md).

## 1. Dois mundos de objetos

O cliente tem duas visões complementares:

- **Objetos de rede/mundo** (`CGObject_C` e derivados): o que o servidor
  descreve, com update fields e GUID.
- **Objetos do motor** (`Object/*.cpp` sem sufixo `_C`, como `Player`, `Unit`,
  `Item`): estruturas de dados internas do cliente.

```mermaid
flowchart TB
    NET["Opcode do servidor<br/>SMSG_UPDATE_OBJECT"] --> OMG["ClntObjMgr<br/>hash GUID → objeto"]
    OMG --> OBJ["CGObject_C<br/>base"]
    OBJ --> UNIT["CGUnit_C"]
    OBJ --> PLAYER["CGPlayer_C"]
    OBJ --> ITEM["CGItem_C"]
    OBJ --> CONTAINER["CGContainer_C"]
    OBJ --> GO["CGGameObject_C"]
    OBJ --> DYN["CGDynamicObject_C"]
    OBJ --> CORPSE["CGCorpse_C"]
    PLAYER --> UI["Ui / WorldFrame"]
    UNIT --> UI
    OMG --> VIS["m_visibleObjects / m_reenabledObjects"]
    OMG --> LAZY["m_lazyCleanupObjects / FIFO"]
```

`ClntObjMgr` está declarado em `client/WoW/Source/Net/NetClient/NetClient.h`:
ele mantém tabelas hash de GUID para objeto, listas de objetos visíveis, de
reativação e de limpeza preguiçosa, além do jogador ativo (`m_activePlayer`),
tipo de player, mapa (`m_mapID`) e a conexão (`m_net`).

## 2. Arquivos-chave

| Caminho | Papel |
|---|---|
| `client/WoW/Source/Object/Object.h/.cpp` | Estruturas base do jogador/objeto |
| `Object/WGUID.cpp/.h` | GUID de 64 bits do mundo |
| `Object/Unit.cpp/.h`, `Player.cpp/.h`, `Item.cpp/.h`, `Container.cpp/.h` | Entidades e inventário |
| `Object/GameObject.cpp/.h`, `DynamicObject.cpp/.h`, `Corpse.cpp/.h` | Objetos do mundo |
| `Object/Movement.cpp/.h`, `CMoveSpline.cpp`, `Collide.cpp` | Movimento e colisão |
| `Object/Combat.cpp/.h` | Combate |
| `Object/ObjectClient/` | 116 arquivos com as classes `*_C` (visão do cliente) |
| `Object/ObjectClient/Object_C.h` | `CGObject_C` |
| `Object/ObjectClient/Unit_C.cpp`, `Player_C.cpp`, `Item_C.cpp` | Implementações principais |
| `Magic/MagicClient/Spell_C.cpp`, `Object/ObjectClient/AuraData.cpp` | Feitiços e dados de aura no cliente |
| `Object/ObjectClient/UnitCombat_C.cpp`, `UnitCombatLog_C.cpp` | Combate e log |
| `Object/ObjectClient/UnitSound_C.cpp`, `UnitVehicle_C.cpp`, `Vehicle*.cpp` | Som de unit, veículos |
| `Object/ObjectClient/UnitMissileTrajectory_C.cpp` | Trajetória de mísseis |
| `ObjectMgrClient/ObjectMgrClient.cpp/.h` | Gerência global dos objetos do cliente |
| `client/WoW/Source/Magic/Spell.cpp`, `SpellCast.cpp` | Regras de feitiço e lançamento |
| `client/WoW/Source/Game/GameTime.cpp`, `ValidateName.cpp`, `NameGen.cpp` | Tempo, nomes válidos, geração de nomes |
| `client/WoW/Source/Game/DeclinedWords.cpp`, `ViolenceLevels.cpp` | Filtros e níveis de violência |

## 3. Ciclo de vida de um objeto

```mermaid
sequenceDiagram
    participant Server as Servidor
    participant Net as NetClient
    participant Mgr as ClntObjMgr
    participant Obj as CGObject_C
    participant UI as Ui

    Server-->>Net: SMSG_UPDATE_OBJECT (create/update)
    Net->>Mgr: cria/atualiza por GUID
    Mgr->>Obj: aloca, aplica update fields
    Obj->>UI: evento (ex.: UNIT_HEALTH)
    Server-->>Net: update de campos
    Net->>Mgr: aplica campos
    Server-->>Net: destroy
    Net->>Mgr: marca para limpeza
    Mgr->>Obj: destrói fora do frame (lazy cleanup)
```

O uso de listas de limpeza preguiçosa evita destruir um objeto enquanto ele
ainda está sendo usado no frame atual.

## 4. Update fields e sincronização

Os update fields são os campos que o servidor envia (vida, mana, posição,
inventário, auras etc.). O cliente mantém o layout por tipo de objeto e o
`ClntObjMgr` aplica as atualizações. O `CHANGELOG.md` registra correções de
segurança em várias funções relacionadas (`alloca` de waypoints e chain
targets limitado por dados do servidor, por exemplo).

## 5. Jogador e personagem

- `CharacterComponent` (`client/WoW/Common/ComponentCore/`) e
  `CharacterModelBase` (`Ui/`) cuidam de aparência e modelo do personagem.
- `Player_C.cpp` liga o objeto do jogador à UI, ao movimento e ao inventário.
- `Glue/CharacterSelection.cpp` e `CharacterCreation.cpp` cuidam das telas
  antes do mundo.

## 6. Feitiços, auras e combate

- `client/WoW/Source/Magic/Spell.cpp/.h`: tabela e regras de feitiço.
- `Magic/SpellCast.cpp/.h`: lançamento, targeting, cooldowns.
- `Object/ObjectClient/Spell_C.cpp`: visão do cliente.
- `Object/Combat.cpp` e `UnitCombat_C.cpp`: estado de combate.
- Efeitos visuais de feitiço ficam em `SpellVisuals` (referenciado em
  `Client.cpp`).

## 7. Como testar/validar

- Testes automatizados: `client/Tests/Object_tests.cpp`, `Game_tests.cpp`,
  `Movement_tests.cpp`.
- Build: `.\build.ps1 -Test`.
- Em jogo: selecionar alvo, andar, atacar, abrir inventário e ver se a UI
  reflete os update fields.
- Comparar comportamento com o cliente original em situações conhecidas.
