# Mundo, terreno e colisão

> **Objetivo:** explicar como o cliente carrega um mapa 3.3.5a (ADT/WMO),
> desenha o mundo e responde a consultas de colisão e movimento.
>
> **Público:** desenvolvedores de jogo.
>
> **Conceitos:** ADT, WMO, doodad, chunk, BSP, colisão, altura de líquido,
> frustum, movimento.

## 1. Do `Map.dbc` ao mundo carregado

```mermaid
sequenceDiagram
    participant Net as Servidor
    participant Cli as Client.cpp
    participant World as CWorld
    participant Map as CMap
    participant Chunk as CMapChunk / CMapObjGroup

    Net-->>Cli: SMSG_LOGIN_VERIFY_WORLD (zoneID, posição)
    Cli->>Cli: g_mapDB.GetRecord(zoneID) → diretório
    Cli->>World: CWorld::LoadMap(diretório, posição, zoneID)
    World->>Map: carrega WDT/ADT do tile
    Map->>Chunk: decodifica chunks, WMO, doodads, líquidos
    Chunk->>Map: registra colisão e render
    Map-->>World: mapa pronto
    World-->>Cli: callback de progresso (LoadingScreen)
```

Em `client/WoW/Source/Client.cpp`, `LoadNewWorld()` e
`ClientInitializeGame()` chamam `CWorld::LoadMap(...)` e registram callbacks de
progresso para a tela de carregamento.

## 2. Organização do `WorldClient`

| Área | Arquivos |
|---|---|
| Mapa e carga | `Map.cpp/.h`, `MapLoad.cpp`, `MapMem.cpp`, `MapArea.cpp`, `MapChunk.cpp`, `MapRenderChunk.cpp`, `MapLowDetail.cpp` |
| WMO | `MapObj.cpp`, `MapObjDef.cpp`, `MapObjGroup.cpp`, `MapObjRead.cpp`, `CMapBaseObjLink.cpp` |
| Doodads | `MapDoodadDef.cpp`, `DetailDoodad.cpp`, `CDetailDoodadData.cpp`, `CDetailDoodadInstBatch.cpp` |
| Líquidos | `MapChunkLiquid.cpp`, `LiquidEnvironment.cpp`, `LiquidWaveManager.cpp`, `LiquidGeomFactories.cpp` |
| Luz/clima | `MapLight.cpp`, `DayNight.cpp`, `DayNightRender.cpp`, `MapWeather.cpp`, `Mists.cpp`, `Rain.cpp`, `Snow.cpp` |
| Sombras | `MapShadow.cpp`, `ShadowQuery.cpp`, `shadow.cpp` |
| Colisão/BSP | `BspQuery_SegmentLink.cpp`, `Barrier.cpp`, `ClipInfo.cpp`, `CWorldMath.cpp`, `CWorldOcclusion.cpp`, `CPortalView.cpp` |
| Cena/câmera | `WorldScene.cpp`, `WorldSceneRender.cpp`, `WorldView.cpp`, `World.cpp` |
| Zonas | `Zones.cpp`, `AreaList.cpp` |
| Parâmetros | `WorldParam.cpp`, `WorldParam_CVar.cpp`, `WorldConstants.h`, `WorldLightingConstants.h` |

## 3. Terreno (ADT)

Um mapa é dividido em tiles (ADT) de 64×64 unidades de chunk. Cada chunk tem:

- geometria de terreno;
- camadas de textura (difuse);
- doodads (modelos M2/WMO espalhados);
- líquidos (água, lava, lama…);
- dados de colisão/altura.

`MapChunk` guarda vértices, índices e textura; `MapRenderChunk` agrupa o que
será desenhado; `MapLowDetail` é a versão simplificada para distância.

## 4. WMO

WMO (World Model Object) são construções grandes (casas, masmorras, cidades)
com grupos de geometria e portais. `MapObjGroup` é um grupo, `MapObjDef` uma
instância posicionada, e `CMapBaseObjLink` liga entidades a objetos do mapa.
A oclusão usa portais (`CPortalView`, `CWorldOcclusion`).

## 5. Colisão e movimento

```mermaid
flowchart LR
    POS["Posição do jogador/unit"] --> MOVE["Movement.cpp<br/>CMoveSpline"]
    MOVE --> COL["Consulta de colisão<br/>WorldClient + Collide.cpp"]
    COL --> BSP["BSP do mapa<br/>BspQuery_SegmentLink"]
    COL --> BARRIER["Barriers<br/>Barrier.cpp"]
    COL --> HEIGHT["Altura de terreno/líquido"]
    BSP --> RESULT["Resultado: livre/colide, ajuste de Z"]
    BARRIER --> RESULT
    HEIGHT --> RESULT
    RESULT --> MOVE
```

| Caminho | Papel |
|---|---|
| `client/WoW/Source/Object/Movement.cpp/.h` | Estado e atualização de movimento do jogador |
| `Object/MovementShared.cpp/.h` | Flags e helpers comuns |
| `Object/CMoveSpline.cpp/.h` | Interpolação de trajetória |
| `Object/CClientMoveUpdate.cpp/.h` | Atualização de movimento vinda do servidor |
| `Object/CPlayerMoveEvent.cpp/.h` | Eventos de movimento |
| `Object/Collide.cpp/.h` | Colisão de modelo/terreno |
| `WorldClient/BspQuery_SegmentLink.cpp` | Consulta de segmento na BSP |
| `WorldClient/Barrier.cpp` | Barreiras de colisão estática |
| `WorldClient/ClipInfo.cpp` | Informações de recorte |
| `Engine/Source/Tempest/CAaBox.cpp`, `C3Ray.cpp`, `C3Segment.cpp`, `C4Plane.cpp`, `CFrustum.cpp` | Matemática de caixas, raios, segmentos, planos e frustum |

## 6. Líquidos

`MapChunkLiquid` descreve a superfície e a altura do líquido; `LiquidSystem`
faz a geometria e a animação; `LiquidEnvironment.cpp` e
`LiquidWaveManager.cpp` cuidam de ambiente e ondas. `CWorldParam` expõe CVars
de qualidade.

## 7. Como testar/validar

1. Precisa de `Data/` completo (mapas e WMO vêm dos MPQs).
2. Rode o cliente, entre no mundo e observe carregamento, texturas, líquidos e
   colisão.
3. `Logs/gx.log` mostra erros de assets.
4. Compare com o `Wow.exe` original usando o mesmo conjunto de dados.
5. Testes automatizados de matemática/movimento: `client/Tests/Movement_tests.cpp`.
6. Para depuração de área, os comandos de console `port`, `worldport` e
   `setrawpos` (registrados em `GameClientCommands::Install`) teleportam o
   jogador.
