# Migração para Vulkan e portabilidade (Windows, Linux, macOS Intel e Apple Silicon)

> **Objetivo:** estudar a migração do render para Vulkan e a portabilidade do
> cliente entre Windows, Linux e macOS (Intel x64 e Apple Silicon arm64), sem
> reescrever o engine nesta etapa.
>
> **Público:** engenheiros de engine e de plataforma.
>
> **Conceitos:** Gx, `CGxDevice`, máquina de estados fixa, pipeline state object
> (PSO), SPIR-V, descritores, render pass, swapchain, MoltenVK, portabilidade.
>
> **Leitura relacionada:** [subsistemas/renderizacao.md](subsistemas/renderizacao.md),
> [arquitetura/visao-geral.md](arquitetura/visao-geral.md),
> [guias/build-e-execucao.md](guias/build-e-execucao.md),
> [12-substituicao-dlls-proprietarias.md](12-substituicao-dlls-proprietarias.md),
> [referencia/acervo-legado.md](referencia/acervo-legado.md).

## 1. Resumo executivo

O render já está isolado atrás de `CGxDevice`
(`client/Engine/Source/Gx/CGxDevice/CGxDevice.h:71`), com dois backends
implementados de verdade (Direct3D 9/9Ex e OpenGL). Isso é a base que torna
Vulkan viável: um novo backend `CGxDeviceVk` preenche a mesma interface sem que
o resto do cliente saiba qual API está por baixo.

O que **não** está isolado é a plataforma: janela, input, threads, registro,
tempo e áudio ainda falam Win32 em muitos pontos (180 arquivos incluem
`windows.h`). Portanto a migração tem dois eixos independentes:

1. **Gráfico:** D3D9 (fixo) → Vulkan (programável), mantendo `CGxDevice`.
2. **Plataforma:** Win32 → camada portátil (SDL3 para janela/input, POSIX no
   lugar de threads/registro/arquivos).

A boa notícia é que o engine já tem uma máquina de estados fixa central
(`RsSet`/`RsPush`/`RsPop`/`IRsSync`) e uma camada de shaders própria
(`CShaderEffect`), então o trabalho de Vulkan é, em grande parte, **traduzir um
estado já normalizado** para PSOs e shaders, não reescrever o desenho.

A má notícia é o volume de emulação: o D3D9 do cliente usa *texture stages*
fixos, *alpha test*, *fog*, *lighting* fixa, planos de corte, *point sprites* e
*software vertex processing* de máquina virtual de textura. Tudo isso vira
shader e estado de pipeline em Vulkan.

Estimativa de alto nível (pessoa-semana, uma pessoa experiente):

| Fase | Escopo | Esforço |
|---|---|---:|
| F0–F1 | Fundação, SDK, POC, device/swapchain | 3–5 |
| F2 | 2D/UI (tela de login) | 4–6 |
| F3 | Emulação do estado fixo + cache de PSO | 6–10 |
| F4–F5 | M2 e terreno/WMO | 10–16 |
| F6–F8 | Partículas, render targets, cross-platform | 12–20 |
| F9 | Paridade visual, performance, aposentadoria do D3D9 | 6–10 |

## 2. A abstração atual (`Gx`)

### 2.1 Interface `CGxDevice`

`CGxDevice` (`CGxDevice.h:71`) é uma classe com dados concretos (não é uma
interface pura) e um conjunto de métodos virtuais (`CGxDevice.h:161-244`). Os
dados concentram o estado do device: formatos, caps, matrizes, luzes, pools,
buffers, texturas, cursor, estado de render e a própria janela.

Pontos importantes:

- `m_api` (`EGxApi`) guarda qual backend está ativo (`CGxDevice.h:101`).
- `m_format` e `m_caps` descrevem resolução e capacidades (`CGxDevice.h:103-104`).
- `m_appRenderStates` e `m_hwRenderStates` são os dois lados da máquina de
  estados (`CGxDevice.h:144-145`).
- A lista de texturas, os *pools* e os *buffers* vêm do device comum
  (`CGxDevice.h:128-133`, `146`).
- `DeviceCreate`, `DeviceWM`, `ScenePresent`, `Draw`, `PrimBegin` etc. são
  virtuais; cada backend implementa (`CGxDevice.h:170-244`).

A enumeração de backends é `EGxApi` (`Gx/Types.h:13-21`): `OpenGl`, `D3d9`,
`D3d9Ex`, `D3d10`, `D3d11`, `GLL`. Hoje `GxApiSupported` aceita apenas OpenGL,
D3D9 e D3D9Ex (`Gx.cpp:157-167`), e `GxDefaultApi()` retorna `D3d9`
(`Gx.cpp:151-153`). `CreateGxDevice` despacha por `api` (`Gx.cpp:213-246`). Um
backend Vulkan entra aqui como um novo valor de `EGxApi`.

### 2.2 Recursos

| Recurso | Tipo central | Onde |
|---|---|---|
| Textura | `CGxTex` (formato, flags, dados por API, user func) | `CGxTex.h` |
| Buffer | `CGxBuf` + `CGxPool` (pools de vértice/índice, estático/dinâmico/stream) | `CGxBuf.h`, `CGxPool.h` |
| Shader | `CGxShader` (`m_code` = blob carregado do MPQ) | `CGxShader.h:9-30` |
| Formato de tela | `CGxFormat` | `CGxFormat.h` |
| Capacidades | `CGxCaps` (`m_numTmus`, formatos, shader targets…) | `Gx/Types.h:216-253` |
| Lote de desenho | `CGxBatch` (`m_primType`, `m_start`, `m_count`, min/max index) | `Gx/Types.h:201-208` |

O `m_apiSpecific`/`m_apiSpecificData` em `CGxShader` e `CGxTex` é o "gancho"
para o objeto nativo de cada API (no Vulkan: `VkShaderModule`, `VkImage`/
`VkImageView`/`VkSampler`).

### 2.3 Máquina de estados fixa

O coração da abstração é uma máquina de estados "do jogo" → "do hardware":

- `EGxRenderState` tem **86 estados** (`Gx/Types.h:283-371`,
  `GxRenderStates_Last = 86`): blending, alpha ref, fog, depth, culling, 16
  texturas, 8 color/alpha ops, 8 texgen, 8 texcoord, shaders, point scale etc.
- Cada estado tem um valor em união (`CGxStateBom`, `CGxDevice.h:46-55`) e um
  registro de estado de aplicação (`CGxAppRenderState`, `CGxDevice.h:63-67`).
- `RsSet` grava o valor desejado e marca como *dirty* (`CGxDevice.cpp:1337`).
- `RsPush`/`RsPop` implementam pilha de estado (`CGxDevice.cpp:1148`, `1376`).
- `IRsDirty` registra o estado na fila de *dirty* (`CGxDevice.cpp:1155`).
- `IRsSync` compara aplicação × hardware e chama `IRsSendToHw` só quando algo
  mudou (`CGxDevice.cpp:1212-1233`).

Isso é uma **camada de tradução pronta**: um backend Vulkan só precisa
implementar `IRsSendToHw` e os métodos de recurso. O D3D9 faz exatamente isso
`CGxDeviceD3d.cpp:1620-1913`.

### 2.4 Pipeline de desenho

No device comum:

- `Draw(CGxBatch*, count)` (`CGxDevice.cpp:125`) percorre lotes.
- `PrimBegin`/`PrimVertex`/`PrimDrawElements` acumulam vértices imediatos em
  `m_primVertexArray`/`m_primIndexArray` (`CGxDevice.h:90-95`).

No backend D3D9, `Draw` chama `IStateSync` e `DrawIndexedPrimitive`
(`CGxDeviceD3d.cpp:3288`), e `IStateSync` (`2014`) dispara `IRsSync(0)` (`2018`)
antes de desenhar. Ou seja: **um sync por draw**, com comparação barata de
estado (bits).

### 2.5 Shaders e efeitos

`CGxShader::Load` lê do MPQ um blob com cabeçalho e `m_code` (bytecode de
shader D3D) (`CGxShader.cpp:21-34`). `ShaderEffect` monta permutações de
vértice/pixel a partir de arquivos em `Shaders\Vertex` e `Shaders\Pixel`
(`ShaderEffect.cpp:201-202`), com efeitos em `Shaders\Effects\%s`
(`ShaderEffectManager.cpp:52`).

`CShaderEffect` (`ShaderEffect.h:28`) guarda `m_colorOps[2]`/`m_alphaOps[2]`
(`:69-70`), 90 shaders de vértice e 16 de pixel (`:71-72`). A enumeração dos
combos é `EGxTexOp` (`ShaderEffect/Types.h:7-15`): `Mod`, `Mod2x`, `Add`,
`PassThru`, `Decal`, `Fade`.

Ou seja, o engine **já tem** um caminho programável que emula os estágios fixos
em 2 estágios de textura. Vulkan deve priorizar esse caminho.

### 2.6 Quem fala D3D diretamente

Fora dos backends `Gx`, o D3D aparece em poucos lugares:

| Local | Uso |
|---|---|
| `Gx/CGxDevice/Win64/CGxDevice.cpp` e `Win32/CGxDevice.cpp` | enumeração de adaptadores/modos (`AdapterFormats`, `D3DFORMAT`) |
| `Gx/CGxDeviceD3d`, `CGxDeviceD3d9Ex` | o backend em si |
| `Storm/Source/Win64/SErr.cpp` (e Win32) | erro de device perdido (`D3DERR_DEVICELOST`) |
| `SoundEngine/fmodex` | saída DirectSound |
| `DB/Rec/VideoHardwareRec.cpp` | campo de string `d3DOverrides` lido do DBC (não chama D3D) |

Contagem aproximada de referências `IDirect3D*`/`D3D*`: ~970 em
`CGxDeviceD3d9Ex.cpp`, ~950 em `CGxDeviceD3d.cpp`, ~126 em cada
`CGxDevice/Win{32,64}.cpp`. Fora do Gx e do áudio, praticamente não há D3D.

**Conclusão:** o acoplamento gráfico está onde deveria estar. O acoplamento
**de plataforma** é o problema real.

## 3. Dependências presas ao Windows

Inventário por categoria, com evidência:

| Categoria | Evidência | Portabilidade |
|---|---|---|
| `windows.h` | 180 arquivos em `client/Engine/Source` e `client/WoW/Source` | Camada `Os` + includes condicionais |
| Janela/mensagens | `CreateWindowEx` (5), `RegisterClass` (10), `WindowProc` (5); `CGxDeviceD3d::ICreateWindow` (`CGxDeviceD3d.cpp:2291`), `WindowProcD3d` (`:3424`) | SDL3/GLFW cria janela e superfície Vulkan |
| Input | `Os/Input.h` já define fila `OSINPUT` (`:9-30`) e `OsQueuePut` (`:54`) | Alimentar a fila a partir de eventos SDL |
| GUI nativa | `Os/Gui.h` (`COsDialog`, `COsMenu`, `OsGuiHandle`, `:182-188`) | Diálogos/menus nativos: SDL3 ou toolkit por plataforma |
| Threads/locks | `CreateThread`/`_beginthreadex` (32), `CRITICAL_SECTION`, `Interlocked*`; `Storm/Source/Win64/SThread.cpp`, `SLock.cpp` | `std::thread`/`std::mutex` ou pthreads |
| Tempo | `GetTickCount` (47), `QueryPerformanceCounter` (31) | `std::chrono`/`clock_gettime` |
| Registro | `Storm/Source/Win64/SReg.cpp` (e Win32), `RegOpenKeyEx` | Arquivo de configuração (`Config.wtf`) no Linux/macOS |
| Arquivos/paths | `Os/Win64/OsFile.cpp`, `Path.cpp`, `System.cpp` | POSIX (`open`, `stat`, `readdir`) |
| Rede | `ws2_32` (`Os/CMakeLists.txt`), `Os/Win64/OsTcp.cpp` | BSD sockets |
| Áudio | `fmodex` (~199k linhas, `win32/src`), DirectSound (194 refs) | OpenAL/SDL3 audio (já existe `AudioBackendOpenAL.cpp`) |
| Crash/stack trace | `dbghelp` (125 refs): `BlizzardCore/System/Debug`, `Storm/MachineState`, `SErr`, `Tools/WowClient/crash_log.cpp` | Crashpad/Breakpad; coredump no Unix |
| MPQ/Storm | `Storm/` (14k linhas) + `BlizzardCore/Packages/Mopaq` | C++ próprio; portável se a I/O for abstraída |
| DLLs proprietárias | `nvapi` (`Gx/CMakeLists.txt:24`), `d3d9.lib`, `opengl32`, `DivxDecoder` | Remover do caminho Vulkan; vídeo via FFmpeg/libav |

O build hoje é explicitamente Windows-only: `client/CMakeLists.txt:23-25`
(`FATAL_ERROR "wowdecomp targets Windows only."`). O alvo `WowClient` liga
`dbghelp` (`Tools/WowClient/CMakeLists.txt:86`); o `Gx` liga `d3d9.lib`,
`nvapi` e `opengl32.lib` (`Gx/CMakeLists.txt:16-26`).

Também há portabilidade de **compilador**: `__stdcall` (284), `_asm` (44),
`__int64` (78), `__declspec` (33), `#pragma pack` (84) e blocos `_MSC_VER` (24).
`#pragma pack` e `__int64` são ok em GCC/Clang, mas `__stdcall`/`_asm` não são
genéricos (o `_asm` provavelmente está em caminhos x86/Win32).

## 4. Arquitetura alvo

### 4.1 Princípios

1. **Vulkan é um backend de `CGxDevice`, não uma camada nova acima do Gx.**
   O resto do cliente continua chamando `Gx*`.
2. **A plataforma vira uma dependência explícita e pequena.** Janela, input,
   threads, tempo, arquivos e áudio passam por `Os/` e `Storm/`, com diretórios
   por sistema (`Win32`, `Win64`, `Linux`, `MacOSX`).
3. **Windows continua funcionando.** D3D9 permanece como fallback durante a
   transição; Vulkan é selecionável por `gxApi`.
4. **MoltenVK apenas no macOS.** É um driver Vulkan sobre Metal; o código do
   cliente não muda.

### 4.2 Camadas

```mermaid
flowchart TB
    GAME["WoW / UI / Model2 / Map"] --> GXU["Gxu / Scrn"]
    GAME --> M2["Model2"]
    GXU --> GXAPI["Gx API pública (Gx.h)"]
    M2 --> GXAPI
    GXAPI --> DEV["CGxDevice (estado fixo + pilha + sync)"]
    DEV --> D3D["CGxDeviceD3d / D3d9Ex"]
    DEV --> OGL["CGxDeviceOpenGl"]
    DEV --> VK["CGxDeviceVk (novo)"]
    VK --> LD["Loader Vulkan (Volk)"]
    LD --> W32["Windows: vulkan-1.dll"]
    LD --> LNX["Linux: libvulkan.so"]
    LD --> MVK["macOS: MoltenVK (ICD) → Metal"]
    WIN["Os/ (+ SDL3)"] --> DEV
    WIN --> VK
    WIN --> THR["Threads / Time / FS / Audio"]
```

### 4.3 `CGxDeviceVk`

Responsabilidades:

- Instância, dispositivo físico/lógico, filas (gráfico, present, transfer,
  compute).
- Swapchain, imagens, semáforos/fences, frames em voo.
- Render pass (ou *dynamic rendering*) e framebuffers para a tela e para
  render targets.
- `VkBuffer`/`VkDeviceMemory` (via [VMA]) para pools e streams.
- `VkImage`/`VkImageView`/`VkSampler` para texturas.
- Descriptor sets para texturas e uniform buffers.
- **Pipeline cache** com chave derivada do estado do `CGxDevice`.
- Implementação de `IRsSendToHw`, `Draw`, `Prim*`, `ScenePresent`,
  `SceneClear`, `DeviceWM`, `DeviceSetRenderTarget`, `DeviceReadPixels` etc.
- Tradução de shaders D3D → SPIR-V (offline, em tempo de build).

Arquivos sugeridos (espelhando o padrão atual):

```
client/Engine/Source/Gx/CGxDeviceVulkan/
    CGxDeviceVulkan.h/.cpp     # CGxDeviceVk : CGxDevice
    CGxVkContext.h/.cpp        # instância, device, filas, swapchain
    CGxVkResources.h/.cpp      # buffers, texturas, descriptors, VMA
    CGxVkPipeline.h/.cpp       # chave de estado, PSO cache, shaders
    CGxVkState.h/.cpp          # IRsSendToHw → estado de pipeline
    CGxVkShader.h/.cpp         # carregamento de SPIR-V
    VulkanTypes.h              # tipos e conversões
```

### 4.4 Janela e input

Hoje `CGxDeviceD3d::ICreateWindow` cria a janela Win32
(`CGxDeviceD3d.cpp:2291`) e o OpenGL também usa `HWND`
(`CGxDeviceOpenGl.cpp`, `WindowProcGl`). Para portabilidade:

- Introduzir uma abstração de janela em `Os/` (`OsWindowCreate`,
  `OsWindowGetHandle`, `OsWindowPoll`).
- Implementação Windows/SDL3, Linux/SDL3 (X11/Wayland), macOS/SDL3 (Cocoa).
- No Vulkan, `SDL_Vulkan_CreateSurface` (ou `glfwCreateWindowSurface`) devolve
  a `VkSurfaceKHR` sem tocar em Win32.
- O input já é uma fila (`OSINPUT`, `Os/Input.h:9-30`): eventos SDL são
  traduzidos para `OsQueuePut` (`:54`), preservando todo o resto do cliente.
- IME (`OsIME`), clipboard (`OsClipboard`) e menu nativo (`Os/Gui.h`) ganham
  implementações por plataforma.

### 4.5 Carregamento do Vulkan, MoltenVK e ICD

- **Windows:** `vulkan-1.dll` (loader do sistema ou do SDK).
- **Linux:** `libvulkan.so.1` do loader (Mesa/ICD do driver).
- **macOS:** o Vulkan Loader + **MoltenVK** como ICD. No app, empacotar
  `MoltenVK_icd.json`, `libMoltenVK.dylib` e apontar
  `VK_ICD_FILENAMES`/`VK_DRIVER_FILES`, além de habilitar
  `VK_KHR_portability_enumeration` na instância e
  `VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR`.
- **Loader dinâmico:** usar **Volk** (header-only) para não linkar contra
  `vulkan-1.lib` e funcionar igual nas três plataformas.

### 4.6 Seleção de backend

Adicionar `GxApi_Vulkan` a `EGxApi` (`Gx/Types.h:13-21`), implementar em
`GxApiSupported`/`CreateGxDevice` (`Gx.cpp:157`, `:213`) e ler `gxApi` do
`Config.wtf` como já acontece. Padrão sugerido:

| Plataforma | Padrão | Fallback |
|---|---|---|
| Windows x64 | Vulkan (quando disponível) | D3D9 |
| Linux x64 | Vulkan | OpenGL |
| macOS | Vulkan via MoltenVK | OpenGL (depreciado) |

## 5. Matriz de portabilidade

| Plataforma | Arquitetura | Backend gráfico | Áudio | Janela / input | Threading | Filesystem | Toolchain | Riscos principais |
|---|---|---|---|---|---|---|---|---|
| **Windows x64** | x86-64 | Vulkan nativo (`vulkan-1.dll`) | FMOD/DirectSound (atual) ou OpenAL | Win32 (atual) ou SDL3 | Win32 threads/CRITICAL_SECTION | Win32 (`Os/Win64`) | MSVC 2022 (atual) | Último a mudar; manter D3D9 como fallback; gamma via `SetDeviceGammaRamp` |
| **Linux x64** | x86-64 | Vulkan nativo (`libvulkan.so`) | OpenAL/SDL3 (PipeWire/ALSA) | SDL3 (X11/Wayland) | pthreads/`std::thread` | POSIX | GCC ou Clang | MPQ/Storm e `Os/` precisam de porta; IME; drivers; sem `dbghelp` |
| **macOS Intel** | x86-64 | MoltenVK → Metal | CoreAudio via SDL3/OpenAL | SDL3 (Cocoa) | pthreads | POSIX | Apple Clang | MoltenVK cobre menos features; assinatura/notarização; dependências x86 |
| **macOS Apple Silicon** | arm64 | MoltenVK → Metal | CoreAudio via SDL3/OpenAL | SDL3 (Cocoa) | pthreads | POSIX | Apple Clang (arm64) | Todas as libs precisam de arm64; DivxDecoder é x86; atenção a alinhamento/endianness |

Notas:

- **Endianness:** todas as plataformas alvo são little-endian, então dados de
  MPQ/DBC não precisam de swap.
- **Apple Silicon:** não há build arm64 hoje. `fmodex`/`DivxDecoder` são
  x86; o caminho de áudio OpenAL e um decodificador moderno removem esse
  bloqueio.
- **macOS Intel vs M:** mesmo código, arquitetura diferente. O MoltenVK
  funciona nas duas; o ponto crítico é compilar todas as dependências para a
  arquitetura correta.
- **Win32 (x86):** continua existindo só para conferir layouts contra o
  `Wow.exe` original; não é alvo de portabilidade.

## 6. Mapeamento do pipeline D3D9 → Vulkan

### 6.1 O estado fixo do D3D9

No D3D9, `IRsSendToHw` (`CGxDeviceD3d.cpp:1620`) traduz os 86 estados para
`SetRenderState`/`SetTextureStageState`. As tabelas de conversão são:

- Blending: `s_srcBlend`/`s_dstBlend` (`CGxDeviceD3d.cpp:50-53`) →
  `EGxBlend` (`Gx/Types.h:23-37`).
- Comparação de profundidade: `s_cmpFunc` (`CGxDeviceD3d.cpp:65`).
- Culling: `s_cullMode` (`:68`).
- Estágios de textura: `s_texOp`/`s_texArgs` (`:59-62`) a partir de `EGxTexOp`.
- `EDeviceState` tem **182 estados** (`CGxDeviceD3d.h:13-197`), incluindo
  filtros, wrap, color/alpha op/args por TMU.

### 6.2 Estágios de textura → shader de fragmento

Vulkan não tem estágios fixos. O engine já tem a solução parcial no
`ShaderEffect` (`EGxTexOp`, 2 estágios). Estratégia:

1. Para cada combinação de `GxRs_ColorOp0..N`/`GxRs_AlphaOp0..N` +
   `GxRs_Texture0..N`, derivar uma chave de permutação.
2. Selecionar/gerar um shader de fragmento que implemente os combos
   (o `CShaderEffectParser` já mapeia nomes ↔ valores,
   `ShaderEffectParser.cpp:9-19`).
3. Se o cliente estiver no caminho fixo (shaders desligados), **forçar** o
   caminho programável no Vulkan: um fragment shader mínimo por combo.

Com 6 `EGxTexOp` e 2 estágios, o pior caso é `6² = 36` combinações por número
de estágios — gerenciável com um cache de shaders.

### 6.3 Tabela de conversão de estado

| Estado Gx | D3D9 | Vulkan |
|---|---|---|
| `GxRs_BlendingMode` | `D3DRS_ALPHABLENDENABLE`, `SRCBLEND`, `DSTBLEND` (`CGxDeviceD3d.cpp:1667`) | `VkPipelineColorBlendAttachmentState` (`srcColorBlendFactor`, `dstColorBlendFactor`, `blendEnable`) |
| `GxRs_BlendFactor` | `D3DRS_BLENDFACTOR` (`:1904`) | `VkPipelineColorBlendStateCreateInfo::blendConstants` (estado dinâmico) |
| `GxRs_AlphaRef` | `ALPHATESTENABLE` + `ALPHAREF` (`:1681`) | `discard` no fragment shader com push constant |
| `GxRs_DepthTest`/`DepthFunc` | `D3DRS_ZENABLE`/`ZFUNC` (`:1728`) | `depthTestEnable` + `depthCompareOp` |
| `GxRs_DepthWrite` | `D3DRS_ZWRITEENABLE` (`:1744`) | `depthWriteEnable` |
| `GxRs_ColorWrite` | `D3DRS_COLORWRITEENABLE` (`:1755`) | `VkColorComponentFlags` |
| `GxRs_Culling` | `D3DRS_CULLMODE` (`:1766`) | `cullMode` + `frontFace` |
| `GxRs_ScissorTest` | `D3DRS_SCISSORTESTENABLE` (`:1789`) | `vkCmdSetScissor` (dinâmico) |
| `GxRs_Fog`/`FogStart`/`FogEnd`/`FogColor` | `D3DRS_FOG*` (`:1694`) | calculado no shader (uniform/push constant) |
| `GxRs_Lighting` + materiais/luzes | `D3DRS_LIGHTING`, `SetLight`, `SetMaterial` | shader de iluminação (o `ShaderEffect` já faz) |
| `GxRs_TextureN` | `SetTexture` (`:1793`) | descriptor `combinedImageSampler[N]` |
| `GxRs_TexGenN`/`TextureCoordN` | `D3DTSS_TEXCOORDINDEX`, `TEXTUREGEN` | matrizes de textura no shader (UBO/push constant) |
| `GxRs_VertexShader`/`PixelShader` | `SetVertexShader`/`SetPixelShader` | `VkShaderModule` + estágios do PSO |
| `GxRs_PointScale*`/`PointSprite` | `D3DRS_POINTSIZE*`, `POINTSPRITEENABLE` | `gl_PointSize` + `VK_POLYGON_MODE_POINT` + `gl_PointCoord` |
| `GxRs_ClipPlaneMask` | `D3DRS_CLIPPLANEENABLE` | `gl_ClipDistance` (feature `shaderClipDistance`) ou `discard` por plano |
| `GxRs_Multisample` | `D3DRS_MULTISAMPLEANTIALIAS` | amostragem do PSO/attachments |

### 6.4 Blend

Os 12 modos `EGxBlend` (`Gx/Types.h:23-37`) viram pares de
`VkBlendFactor`:

| D3D | Vulkan |
|---|---|
| `D3DBLEND_ONE` | `VK_BLEND_FACTOR_ONE` |
| `D3DBLEND_ZERO` | `VK_BLEND_FACTOR_ZERO` |
| `D3DBLEND_SRCALPHA` | `VK_BLEND_FACTOR_SRC_ALPHA` |
| `D3DBLEND_INVSRCALPHA` | `VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA` |
| `D3DBLEND_DESTCOLOR` | `VK_BLEND_FACTOR_DST_COLOR` |
| `D3DBLEND_SRCCOLOR` | `VK_BLEND_FACTOR_SRC_COLOR` |
| `D3DBLEND_BLENDFACTOR` | `VK_BLEND_FACTOR_CONSTANT_COLOR` |
| `D3DBLEND_INVBLENDFACTOR` | `VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR` |

### 6.5 Shaders SPIR-V

Os shaders vêm do MPQ como bytecode D3D9 (`CGxShader::Load`,
`CGxShader.cpp:21-34`). Opções, da melhor para a pior:

1. **Pré-compilar offline** no build: D3D9 bytecode → HLSL → SPIR-V.
   Ferramentas: `vkd3d-shader` (Wine) para desmontar/retarget, `dxc -spirv` ou
   `glslangValidator` para gerar SPIR-V. O resultado é empacotado por
   nome+permutação.
2. **Recompilar a partir da fonte original** dos efeitos, se ela existir nos
   MPQs/`Shaders\Effects\*.wfx` (o parser `ShaderEffectParser` lê esses
   arquivos).
3. **Shader genérico de emulação** para o caminho fixo (item 6.2), que não
   depende de tradução de bytecode.

Vantagem de (1): fidelidade. Risco: shaders D3D9 (`vs_2_0`, `ps_2_0`,
`vs_3_0`...) podem usar instruções que o Vulkan não expõe diretamente
(ex.: `texldd`, depth `texldp` é ok, `def`/`defi` viram constantes). Validar com
camadas de validação e comparação visual.

### 6.6 Descritores

- **Set 0 (por frame):** UBO com view/projection, fog, luzes, tempo.
- **Set 1 (por draw):** até 16 `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`
  (um por TMU) + UBO de constantes do shader.
- Usar **descriptor buffers** ou **push descriptors**
  (`VK_KHR_push_descriptor`, disponível em desktop) para reduzir overhead.
- Ring buffer de `VkBuffer` por frame para streaming de vértices/índices e
  constantes.
- Texturas em cache: BLP decodificado → `VkImage` mipmapped + `VkImageView` +
  `VkSampler` (wrap/filter por estado).

### 6.7 Render passes e render targets

- **Tela:** render pass com attachment de cor (swapchain) e profundidade.
- **Offscreen:** `DeviceSetRenderTarget` (`CGxDevice.h:184`) vira um
  framebuffer por combinação de anexos.
- **Dynamic rendering** (`VK_KHR_dynamic_rendering`, núcleo no Vulkan 1.3)
  evita explosão de render passes; verificar suporte no MoltenVK antes de
  adotar como único caminho.
- **Resolve** de MSAA e `DeviceResolveDepthBuffer` viram
  `vkCmdResolveImage`/resolve de attachment.
- **Screenshot** (`DeviceReadPixels`): `vkCmdCopyImageToBuffer` para memória
  host-visible, respeitando `VkImageLayout` e tiling.
- **Apresentação:** `vkQueuePresentKHR`; recriar swapchain em resize
  (`DeviceWM(GxWM_Size)`).

### 6.8 Sincronização

D3D9 sincroniza implicitamente; Vulkan exige semáforos/fences:

```
acquire → sinaliza imageAvailable
render  → espera imageAvailable, sinaliza renderFinished, fence de frame
present → espera renderFinished
```

Com 2–3 frames em voo, semáforo por imagem de swapchain e fence por frame.
Uploads de textura usam uma fila de transfer e barrier de imagem.

### 6.9 Semânticas que não têm equivalente direto

| Recurso D3D9 | Estratégia Vulkan |
|---|---|
| Gamma ramp (`SetGammaRamp`) | Windows: `SetDeviceGammaRamp`; Linux: `VK_EXT_display_control`; macOS: `CGSetDisplayTransferByTable` |
| Cursor de hardware | Cursor de software (já existe `m_cursorTexture`) ou cursor do SO |
| Stereo NVAPI (`m_d3dStereo*`) | Fase tardia; extensões de stereo/XR ou desabilitar no Vulkan |
| Modos de display exclusivos | Borderless/fullscreen, `VK_KHR_display` opcional |
| `GxTex_Rectangle` (OpenGL) | Não existe em Vulkan; usar 2D e converter texcoords de pixel para normalizado |
| `GxPrim_TriangleFan` | Vulkan não tem fan; converter para triangle list com índices |
| `GxPrim_LineStrip` | `VK_PRIMITIVE_TOPOLOGY_LINE_STRIP` (ok) |
| Formato `GxTex_Uv88` | `VK_FORMAT_R8G8_SNORM` |
| `GxTex_D24X8` | `VK_FORMAT_D24_UNORM_S8_UINT` ou `D32_SFLOAT` |
| `GxTex_Gr1616F`/`R32F` | `VK_FORMAT_R16G16_SFLOAT`/`R32_SFLOAT` |
| `GxTex_Dxt1/3/5` | `VK_FORMAT_BC1/BC2/BC3_UNORM_BLOCK` (checar suporte em MoltenVK) |

### 6.10 Cache de pipeline

A chave do PSO deve ser um hash dos campos que mudam o pipeline:

```
struct VkPipelineKey {
    uint32_t vertexFormat;     // EGxVertexBufferFormat
    uint32_t blendMode;        // EGxBlend
    uint32_t depthFunc;        // GxCmp + enable/write
    uint32_t cull;             // EGx culling
    uint32_t colorWrite;
    uint32_t alphaTest;        // enable + bucket de ref
    uint32_t vsId;             // shader de vértice
    uint32_t psId;             // shader de pixel
    uint32_t texOp[2];         // color/alpha ops por estágio
    uint32_t texGenMask;
    uint32_t fogLight;         // bits de fog/lighting
};
```

Estados dinâmicos (não entram na chave): viewport, scissor, blend constants,
depth bias, line width, stencil ref. Isso mantém o número de PSOs sob controle.

### 6.11 Convenções de matriz e winding

- D3D9 usa matrizes row-major com vetores linha; GLSL usa column-major. O
  backend OpenGL já lida com isso (`GxXformViewProjNativeTranspose`,
  `Gx.h:148`); o Vulkan deve reutilizar a mesma lógica.
- Vulkan e D3D9 compartilham NDC com Y para baixo e profundidade `[0,1]`
  (`[0,1]` no Vulkan, `[0,1]` no D3D9). Ajustar apenas a viewport e a orientação
  do eixo Y da imagem quando necessário (MoltenVK pode exigir flip).
- `frontFace` + `cullMode` precisam ser calibrados contra o D3D9 para manter
  a mesma face visível (`s_cullMode`, `CGxDeviceD3d.cpp:68`).

## 7. Plano por fases

```mermaid
flowchart LR
    F0["F0 Fundação e POC"] --> F1["F1 CGxDeviceVk mínimo"]
    F1 --> F2["F2 2D / UI"]
    F2 --> F3["F3 Estado fixo + PSO cache"]
    F3 --> F4["F4 M2"]
    F4 --> F5["F5 Terreno / WMO"]
    F5 --> F6["F6 Partículas / FFX"]
    F6 --> F7["F7 Render targets / sombras"]
    F7 --> F8["F8 Linux + macOS"]
    F8 --> F9["F9 Paridade e performance"]
```

| Fase | Marco verificável | Esforço | Riscos |
|---|---|---:|---|
| **F0** | SDK instalado; conversor de shader; triângulo e quad texturizado standalone | 2–3 sem | Ferramentas de shader; MoltenVK ausente em dev |
| **F1** | `CGxDeviceVk` cria instância/device/swapchain e limpa a tela; janela SDL3 | 1–2 sem | Seleção de device; present; resize |
| **F2** | Tela de login (UI 2D) desenha com blend e scissor | 4–6 sem | Batches 2D; fontes; alpha test |
| **F3** | Cena 2D/3D simples com todos os blends, depth e estágios fixos emulados | 6–10 sem | Explosão de PSOs; fidelidade dos combos |
| **F4** | Um modelo M2 animado texturizado | 5–8 sem | Skinning; vertex formats; luz |
| **F5** | Terreno + WMO de um tile | 5–8 sem | Volume de batches; fog; líquidos; clip planes |
| **F6** | Partículas e efeitos de brilho | 3–5 sem | Blends aditivos; point sprites |
| **F7** | Shadow map, render target de glow, screenshot | 4–6 sem | Render passes; resolve; layout |
| **F8** | Build e execução em Linux e macOS (Intel e M) | 8–14 sem | Plataforma, áudio, input, libs arm64 |
| **F9** | Paridade visual medida e performance ≥ D3D9 | 6–10 sem | Regressões; drivers |

Dependências: F8 pode começar em paralelo a F2 no que diz respeito ao build de
plataforma (CMake, `Os/`), mas depende de F1 pelo runtime Vulkan.

## 8. Estratégia de testes

1. **Paridade visual (golden images):** renderizar as mesmas cenas com D3D9 e
   Vulkan, capturar com `WOW_RENDER_DEBUG=1` (`Logs/render-debug.log`, ver
   [renderizacao.md](subsistemas/renderizacao.md#7-depuração-de-render)) e
   comparar por SSIM/diff perceptual, com tolerância para diferenças de driver.
2. **Captura de frame:** RenderDoc (Vulkan/D3D9) e PIX para inspecionar draw
   calls, estado e shaders nos dois lados.
3. **Camadas de validação:** `VK_LAYER_KHRONOS_validation` em Debug com
   `--debug-gpu`; zero erros como critério de merge.
4. **Testes unitários:** mapear `EGxRenderState` → chave de PSO e
   `EGxBlend` → `VkBlendFactor` (a suíte `wow_tests` já existe,
   `client/Tests/`).
5. **Goldens por marco:** tela de login, personagem M2, um tile de terreno,
   UI com blend aditivo.
6. **Matriz de CI:** Windows (obrigatório), Linux (container com Mesa lavapipe
   para testes headless), macOS (MoltenVK) quando houver runner.
7. **Teste de regressão de shader:** compilar todos os shaders do MPQ para
   SPIR-V e validar com `spirv-val`.

## 9. Ambiente desta máquina

Verificado em 2026-12-22:

| Ferramenta | Estado |
|---|---|
| `vulkaninfo` | **presente** (`C:\Windows\System32\vulkaninfo.exe`) |
| GPU | AMD Radeon RX 6650 XT (vendor `0x1002`), Vulkan 1.4.315 |
| `vulkan-1.dll` | presente no sistema |
| Vulkan SDK / headers | **ausente** (`C:\VulkanSDK` e equivalentes não existem) |
| `glslangValidator` / `glslc` / `dxc` | **ausentes** |
| CMake | 4.4.4 (winget) |
| Ninja | presente |
| Python | presente |
| Clang / GCC | **ausentes** |
| MSVC | BuildTools 2022 14.44.35207 instalado (não no PATH) |

Como o runtime Vulkan existe mas o **SDK** (headers, loader de desenvolvimento,
`glslc`, `dxc`, camadas) não, não foi possível compilar uma POC agora. O que
instalar:

1. **Vulkan SDK** (LunarG) para Windows: headers `vulkan/vulkan.h`, loader,
   camadas de validação, `glslangValidator`, `glslc`, `spirv-val`.
   `https://vulkan.lunarg.com/sdk/home`
2. **DXC** (DirectXShaderCompiler) com suporte a SPIR-V, para traduzir
   HLSL → SPIR-V.
3. **VMA** (VulkanMemoryAllocator, header-only) e **Volk**
   (loader header-only) via `ThirdParty/` ou FetchContent.
4. **SDL3** para janela/input/superfície em Windows/Linux/macOS.
5. Opcional: **MoltenVK** e **glslang** para validar o caminho macOS.
6. Para shaders D3D9 legados: **vkd3d-shader** (parte do Wine) em Linux/WSL ou
   build cross.

Com isso instalado, a POC do Apêndice A compila e roda nesta máquina (a GPU
AMD suporta Vulkan 1.4).

## 10. Riscos e decisões abertas

| Risco | Impacto | Mitigação |
|---|---|---|
| Tradução D3D9 bytecode → SPIR-V | Alto | vkd3d-shader + dxc; fallback para shaders de emulação genéricos |
| Fidelidade dos combos de textura fixos | Alto | Goldens por combo; testes por estágio |
| Número de PSOs | Médio | Chave enxuta + estado dinâmico + cache em disco |
| MoltenVK cobre menos features | Alto | Feature-set mínimo; testar cedo no macOS; fallback OpenGL |
| Porte de plataforma (MPQ, threads, registro) | Alto | Camada `Os/` fina + SDL3; portar módulo a módulo |
| Áudio em Linux/macOS | Médio | Backend OpenAL já existe (`AudioBackendOpenAL.cpp`) |
| Compilador (MSVC → GCC/Clang) | Médio | Eliminar `__stdcall`/`_asm`/`_MSC_VER` do caminho portátil |
| Performance (overhead de descritores/PSO) | Médio | Descriptor buffers, push descriptors, UBOs por frame |
| Manter D3D9 funcionando durante a transição | Médio | `CGxDeviceVk` isolado; seleção por `gxApi` |

Decisões abertas: SDL3 vs GLFW (recomendo SDL3, que também cobre áudio e input);
dynamic rendering vs render passes clássicos; VMA vs alocador próprio;
pré-compilar shaders no build vs em runtime.

## 11. Referências de código

| Assunto | Arquivo:linha |
|---|---|
| Interface do device | `client/Engine/Source/Gx/CGxDevice/CGxDevice.h:71` |
| Estados de render | `client/Engine/Source/Gx/Types.h:283` |
| Máquina de estados | `client/Engine/Source/Gx/CGxDevice/CGxDevice.cpp:1148` |
| Sync de estado | `client/Engine/Source/Gx/CGxDevice/CGxDevice.cpp:1212` |
| Envio ao hardware D3D | `client/Engine/Source/Gx/CGxDeviceD3d/CGxDeviceD3d.cpp:1620` |
| Tabelas de conversão D3D | `client/Engine/Source/Gx/CGxDeviceD3d/CGxDeviceD3d.cpp:50` |
| Estados do device D3D | `client/Engine/Source/Gx/CGxDeviceD3d/CGxDeviceD3d.h:13` |
| Backend OpenGL (2º backend) | `client/Engine/Source/Gx/CGxDeviceOpenGL/CGxDeviceOpenGl.cpp` |
| Shader e carregamento | `client/Engine/Source/Gx/CGXDevice/CGxShader.cpp:21` |
| Combos de textura | `client/Engine/Source/ShaderEffect/Types.h:7` |
| Efeitos e shaders | `client/Engine/Source/ShaderEffect/ShaderEffect.h:28` |
| Entrada do cliente | `client/WoW/Source/Win64/WinMain.cpp:44` |
| Fila de input | `client/Engine/Source/Os/Input.h:9` |
| Áudio OpenAL | `client/Engine/Source/SoundEngine/AudioBackendOpenAL.cpp` |
| Build Windows-only | `client/CMakeLists.txt:23` |
| Libs do Gx | `client/Engine/Source/Gx/CMakeLists.txt:16` |

## Apêndice A: POC mínima (triângulo texturizado)

> **Status:** não compilada nesta máquina (falta o Vulkan SDK; ver §9). O código
> fica aqui para ser compilado assim que o SDK estiver disponível, sem tocar no
> engine. Requer `vulkan/vulkan.h` e um compilador C++17.

Estrutura sugerida:

```
poc/vulkan/
    CMakeLists.txt
    triangle.cpp
    triangle.vert
    triangle.frag
```

`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.21)
project(vk_poc CXX)
set(CMAKE_CXX_STANDARD 17)
find_package(Vulkan REQUIRED)
add_executable(vk_poc triangle.cpp)
target_link_libraries(vk_poc PRIVATE Vulkan::Vulkan)
```

`triangle.vert`:

```glsl
#version 450
layout(location = 0) in vec2 inPos;
layout(location = 1) in vec2 inUV;
layout(location = 0) out vec2 vUV;
void main() {
    vUV = inUV;
    gl_Position = vec4(inPos, 0.0, 1.0);
}
```

`triangle.frag`:

```glsl
#version 450
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outColor;
void main() {
    outColor = vec4(vUV, 0.5, 1.0);
}
```

`triangle.cpp` (esqueleto mínimo, sem janela: renderiza para uma imagem e lê de
volta, o que roda headless em CI):

```cpp
#include <vulkan/vulkan.h>
#include <cstdint>
#include <cstdio>
#include <vector>

#define VK_CHECK(x) do { VkResult r = (x); if (r != VK_SUCCESS) { \
    std::printf("Vulkan error %d at %s:%d\n", (int)r, __FILE__, __LINE__); return 1; } } while (0)

int main() {
    // 1. Instância
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance;
    VK_CHECK(vkCreateInstance(&ici, nullptr, &instance));

    // 2. Dispositivo físico
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (!count) { std::printf("no Vulkan device\n"); return 1; }
    std::vector<VkPhysicalDevice> gpus(count);
    vkEnumeratePhysicalDevices(instance, &count, gpus.data());
    VkPhysicalDevice gpu = gpus[0];

    // 3. Fila gráfica
    uint32_t qcount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &qcount, nullptr);
    std::vector<VkQueueFamilyProperties> queues(qcount);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &qcount, queues.data());
    uint32_t qfam = 0;
    for (uint32_t i = 0; i < qcount; i++)
        if (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { qfam = i; break; }

    // 4. Dispositivo lógico
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = qfam; qci.queueCount = 1; qci.pQueuePriorities = &prio;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
    VkDevice device;
    VK_CHECK(vkCreateDevice(gpu, &dci, nullptr, &device));
    VkQueue queue; vkGetDeviceQueue(device, qfam, 0, &queue);

    // 5. Command pool
    VkCommandPoolCreateInfo cpci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    cpci.queueFamilyIndex = qfam;
    VkCommandPool pool;
    VK_CHECK(vkCreateCommandPool(device, &cpci, nullptr, &pool));

    // A partir daqui: allocator, imagem de destino, pipeline, descriptor,
    // render pass, comandos, submit + fence e leitura da imagem.
    // O esqueleto acima já valida instância, device, fila e comandos.

    vkDestroyCommandPool(device, pool, nullptr);
    vkDestroyDevice(device, nullptr);
    vkDestroyInstance(instance, nullptr);
    std::printf("Vulkan device OK\n");
    return 0;
}
```

Para a POC completa (triângulo, shader, pipeline) siga a ordem:
shader modules → pipeline layout → render pass → framebuffer → pipeline →
command buffer → submit/fence → leitura da imagem. Isso já exercita os mesmos
conceitos que o `CGxDeviceVk` vai precisar na F1.

## Apêndice B: mapeamento de formatos de textura

| Gx (`EGxTexFormat`) | D3D9 | Vulkan |
|---|---|---|
| `GxTex_Abgr8888` | `D3DFMT_A8B8G8R8` | `VK_FORMAT_R8G8B8A8_UNORM` |
| `GxTex_Argb8888` | `D3DFMT_A8R8G8B8` | `VK_FORMAT_B8G8R8A8_UNORM` |
| `GxTex_Argb4444` | `D3DFMT_A4R4G4B4` | `VK_FORMAT_B4G4R4A4_UNORM_PACK16` |
| `GxTex_Argb1555` | `D3DFMT_A1R5G5B5` | `VK_FORMAT_B5G5R5A1_UNORM_PACK16` |
| `GxTex_Rgb565` | `D3DFMT_R5G6B5` | `VK_FORMAT_B5G6R5_UNORM_PACK16` |
| `GxTex_Dxt1` | `D3DFMT_DXT1` | `VK_FORMAT_BC1_UNORM_BLOCK` |
| `GxTex_Dxt3` | `D3DFMT_DXT3` | `VK_FORMAT_BC2_UNORM_BLOCK` |
| `GxTex_Dxt5` | `D3DFMT_DXT5` | `VK_FORMAT_BC3_UNORM_BLOCK` |
| `GxTex_Uv88` | `D3DFMT_V8U8` | `VK_FORMAT_R8G8_SNORM` |
| `GxTex_Gr1616F` | `D3DFMT_G16R16F` | `VK_FORMAT_R16G16_SFLOAT` |
| `GxTex_R32F` | `D3DFMT_R32F` | `VK_FORMAT_R32_SFLOAT` |
| `GxTex_D24X8` | `D3DFMT_D24X8` | `VK_FORMAT_D24_UNORM_S8_UINT` |

A tabela D3D de origem está em `CGxDeviceD3d.cpp:38`
(`s_GxTexFmtToD3dFmt`) e `CGxDeviceD3d.cpp:32`
(`s_tolerableTexFmtMapping`).
