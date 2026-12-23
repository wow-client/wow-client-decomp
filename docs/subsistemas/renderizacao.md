# Renderização

> **Objetivo:** dar o mapa do pipeline gráfico: device, buffers, texturas,
> shaders, modelos M2, terreno/WMO, fontes e 2D.
>
> **Público:** desenvolvedores de engine.
>
> **Conceitos:** Gx, backend gráfico, M2, WMO, ADT, BLP, draw call, shader.

## 1. Visão em camadas

```mermaid
flowchart TB
    GAME["Jogo<br/>WorldClient, Object, Ui"] --> SCENE["Cena<br/>WorldScene, M2Scene, CSimpleFrame"]
    SCENE --> GXU["Gxu / Scrn<br/>2D, fontes, tela"]
    SCENE --> M2["Model2<br/>M2 models"]
    SCENE --> MAP["Map* / MapObj*<br/>terreno e WMO"]
    M2 --> GX["Gx<br/>CGxDevice, CGxBuf, CGxTex, shaders"]
    MAP --> GX
    GXU --> GX
    GX --> D3D9["CGxDeviceD3d / D3d9Ex<br/>Direct3D 9"]
    GX --> OGL["CGxDeviceOpenGL<br/>OpenGL"]
    SHADER["ShaderEffect<br/>permutações e efeitos"] --> GX
    TEX["Services/Texture* + BLPFile"] --> GX
```

O `Gx` é a única camada que fala com a API gráfica. O resto do cliente desenha
através dele.

## 2. Backends

| Backend | Arquivos | Observações |
|---|---|---|
| Direct3D 9 | `client/Engine/Source/Gx/CGxDeviceD3d/CGxD3dDevice.cpp`, `CGxDeviceD3d.cpp` | Caminho clássico do 3.3.5a |
| Direct3D 9Ex | `client/Engine/Source/Gx/CGxDeviceD3d9Ex/CGxDeviceD3d9Ex.cpp` | Variante Ex (Vista+), presente no original |
| OpenGL | `client/Engine/Source/Gx/CGxDeviceOpenGL/CGxDeviceOpenGl.cpp` | Importado estaticamente (`OPENGL32.dll`, 70 funções no PE) |
| Device comum | `client/Engine/Source/Gx/CGxDevice/CGxDevice.cpp/.h` + `Win32/`, `Win64/` | Interface e partes por arquitetura |

O `d3d9.dll` é carregado dinamicamente; o OpenGL é import estático. A escolha
do backend é configuração do cliente (`gxApi` no `Config.wtf`, conforme
[../01-pe-layout.md](../01-pe-layout.md)).

## 3. Peças do Gx

| Caminho | Responsabilidade |
|---|---|
| `Gx/Gx.cpp/.h` | Fronteira do subsistema gráfico, tipos e estados |
| `Gx/CGxBuf.cpp/.h` | Buffers de vértice/índice |
| `Gx/CGxTex.cpp/.h`, `CGxTexFlags.*` | Texturas e flags |
| `Gx/CGxShaderPermute.*` | Permutações de shader |
| `Gx/CGxFormat.*` | Formatos de vértice/textura |
| `Gx/CGxPool.*` | Pools de memória gráfica |
| `Gx/CGxLight.*`, `CGxGammaRamp.*`, `CGxMatrixStack.*` | Luz, gamma, pilha de matrizes |
| `Gx/Blit.cpp/.h` | Blit/transferência de imagens |
| `Gx/Buffer.cpp/.h` | Buffers genéricos |
| `Engine/Source/ShaderEffect/*` | Efeitos e shaders (`ShaderEffectManager`, `EffectGlow`, `FFXEffects`) |
| `Engine/Source/Gxu/*` | Camada de desenho 2D e fontes (`GxuFont*`, `GxuLight`, `GxuScene`) |
| `Engine/Source/Scrn/*` | Tela/layers (`Scrn.cpp`, `Layer.cpp`, `Stock.cpp`) |
| `Engine/Source/Services/Texture*.cpp`, `ModelBlob.*`, `ParticleSystem*.cpp` | Texturas, blobs de modelo, partículas |
| `Engine/Source/BLPFile/*` | Decodificação de texturas BLP |

## 4. Modelos M2

| Caminho | Responsabilidade |
|---|---|
| `client/Engine/Source/Model2/M2Model.cpp/.h` | Modelo M2 |
| `Model2/M2Scene.cpp/.h`, `CM2SceneRender.cpp/.h` | Cena e render de modelos |
| `Model2/M2Data.cpp/.h`, `M2Cache.cpp/.h` | Dados e cache |
| `Model2/M2Light.cpp/.h`, `M2ModelLight.*` | Iluminação |
| `Model2/M2Shared.cpp/.h` | Infraestrutura compartilhada |

M2 é usado para personagens, criaturas, itens no chão, montarias e vários
efeitos. Os arquivos vêm dos MPQs (`model.MPQ`, `lichking.MPQ`, …).

## 5. Terreno e WMO

O terreno e o WMO (World Model Object) ficam no `WorldClient` e no `Map*`:

| Caminho | Responsabilidade |
|---|---|
| `WoW/Source/WorldClient/Map.cpp/.h` | Mapa carregado, consultas e área |
| `MapLoad.cpp`, `MapMem.cpp`, `MapArea.cpp`, `MapChunk.cpp` | Carga e memória de tiles/chunks |
| `MapRenderChunk.cpp`, `MapLowDetail.cpp` | Render de terreno |
| `MapObj*.cpp` (`MapObj`, `MapObjDef`, `MapObjGroup`, `MapObjRead`) | WMO |
| `MapDoodadDef.cpp`, `DetailDoodad.cpp` | Doodads e detalhes |
| `MapChunkLiquid.cpp`, `Liquid*` no módulo `LiquidSystem` | Líquidos |
| `MapLight.cpp`, `DayNight*`, `MapWeather*`, `Mists.cpp`, `Rain.cpp`, `Snow.cpp` | Luz, ciclo dia/noite, clima |
| `MapShadow.cpp`, `ShadowQuery.cpp`, `shadow.cpp` | Sombras |

O detalhamento de mundo e colisão está em
[mundo-e-colisao.md](mundo-e-colisao.md).

## 6. Pipeline de um frame (simplificado)

```mermaid
sequenceDiagram
    participant Loop as Event loop
    participant Scene as WorldScene / UI
    participant M2 as M2Scene
    participant Map as CMap
    participant Gx as CGxDevice
    participant GPU as D3D9/OpenGL

    Loop->>Scene: EVENT_ID_UPDATE (FrameTime)
    Loop->>Scene: desenhar frame
    Scene->>Map: render terreno/WMO visível
    Scene->>M2: render modelos
    Map->>Gx: batches, texturas, estados
    M2->>Gx: batches, texturas, estados
    Gx->>GPU: draw calls
    GPU-->>Loop: presenta
```

O loop de eventos é descrito em [../arquitetura/inicializacao.md](../arquitetura/inicializacao.md).

## 7. Depuração de render

- `WOW_RENDER_DEBUG=1` (variável de ambiente) gera `Logs/render-debug.log`.
  Isso foi adicionado na rodada de correções registrada no `CHANGELOG.md`.
- `Logs/gx.log` é gerado em execução normal.
- Problemas conhecidos e auditoria de artefatos visuais:
  `docs/_review/rendering-artifacts-audit.md`.
- O crash em `CShaderEffect::SetDefaultShaders` acontece quando o conjunto de
  dados está incompleto/misturado (falta `Shaders\Effects\Particle.wfx`).

## 8. Como testar/validar

1. Compile x64 Release (`.\build.ps1`).
2. Rode com `Data/` completo; observe a janela e o `Logs/gx.log`.
3. Ative `WOW_RENDER_DEBUG=1` para instrumentação extra.
4. Compare com o `Wow.exe` original usando o mesmo conjunto de dados (é o
   controle usado em [../02-client-bases.md](../02-client-bases.md)).
5. Para mudanças no código decompilado, compare a função com o binário
   (`// OFFSET:`) antes de considerar a mudança fiel.
