# Auditoria de artefatos de renderização

- **Data:** 2026-12-22
- **Branch:** `fix/rendering-artifacts` (empilhada sobre a correção de login)
- **Build:** `build/clion-msvc-x64`, MSVC x64, Debug
- **Alvo:** `WowClient`
- **Sintoma relatado:** "artefatos não renderizados na tela" (sem screenshot no momento da auditoria)

## 1. Resumo executivo

A evidência mais forte encontrada não veio de inspeção visual, mas do crash dump mais recente do
cliente (`client/bin/Win/Errors/2026-12-22 15.02.25 Crash.txt` e
`client/bin/Win/WowClient_crash.log`):

```
CRTREPORT error: HEAP CORRUPTION DETECTED: after Normal block ...
  #06 SMemFree
  #07 operator delete[]
  #08 SIMD::FreeA16
  #09 CM2Shared::~CM2Shared+0x2B7  (M2Shared.cpp:1940)
  #10 CM2Shared::scalar deleting destructor
  #11 CM2Cache::GarbageCollect      (M2Cache.cpp:194)
  #12 CM2Scene::AdvanceTime         (M2Scene.cpp:54)
  #13 CWorldScene::Render          (CWorldSceneRender.cpp:189)
  #14 CWorld::Render               (World.cpp:768)
  #15 CGWorldFrame::OnWorldRender   (WorldFrame.cpp:1735)
  #17 CSimpleRender::DrawBatch      (CSimpleRender.cpp:810)
```

Ou seja: durante o render do mundo, o bloco de dados de um modelo M2 (`CM2Shared::m_data`) já estava
corrompido e o CRT detectou no `free`. Isso derruba o cliente no meio do render e é compatível com
"coisas somem/não renderizam" antes do crash.

A causa encontrada foi um estouro de heap no empacotamento dos arrays de combos de textura no fim
do bloco `m_data` (caminho exclusivo de x64). Corrigido (ver seção 4).

## 2. Mapa dos caminhos de renderização

| Camada | Arquivos principais | Observações |
|---|---|---|
| Seleção do backend | `client/Engine/Source/Gx/Gx.cpp:117` (`GxDefaultApi`), `:179` (`CreateGxDevice`) | Padrão = `GxApi_D3d9`. OpenGL/D3D9Ex só por CVar `gxApi` ou linha de comando. Crash atual foi em D3D9. |
| Device base | `Gx/CGxDevice/CGxDevice.cpp` | Estados, matrizes, pools, shaders, texto de debug. |
| Backend D3D9 | `Gx/CGxDeviceD3d/CGxDeviceD3d.cpp` | `Draw` em `:3288`, `DeviceCreate` em `:2900`/`:2931`. |
| Backend D3D9Ex | `Gx/CGxDeviceD3d9Ex/CGxDeviceD3d9Ex.cpp` | Implementação paralela; `Draw` em `:3087`. |
| Backend OpenGL | `Gx/CGxDeviceOpenGL/CGxDeviceOpenGl.cpp` | `Draw` em `:3979`; usado só quando selecionado. |
| Modelos M2 | `Engine/Source/Model2/M2Shared.cpp`, `M2Model.cpp`, `M2Scene.cpp`, `CM2SceneRender.cpp`, `M2Cache.cpp`, `M2Light.cpp` | Carga assíncrona, skin profiles, buffers de vértice/índice, animação, materiais. |
| Terreno/WMO | `WoW/Source/WorldClient/MapRenderChunk.cpp`, `CWorldSceneRender.cpp`, `World.cpp`, `DetailDoodad.cpp` | Culling e montagem de batches. |
| Texturas BLP | `Engine/Source/BLPFile/blp.cpp`, `Engine/Source/Services/Texture.cpp` | Decodificação BLP1/BLP2, cache, fallback de textura ausente. |
| UI/2D | `Engine/Source/Frame/CSimpleRender.cpp`, `CSimpleTop.cpp`, `WoW/Source/Ui/WorldFrame.cpp` | O render do mundo é um callback de batch da UI (`DrawBatch:810`). |
| Efeitos/partículas | `Engine/Source/FFX/FFX.cpp`, `Engine/Source/ShaderEffect/*`, `WoW/Source/WorldClient/{Rain,Snow,Sand,WaterRipple}.cpp` | Vários pontos com comportamento específico por API. |
| Líquidos | `WoW/Source/LiquidSystem/*` | Material por tipo de líquido, com ramo OpenGL. |

## 3. Inventário priorizado

Legenda: **P0** = derruba/some com o jogo todo; **P1** = corrupção de memória ou geometria invisível;
**P2** = funcionalidade específica quebrada; **P3** = risco/robustez.

| # | Prio | Sintoma provável | Arquivo:linha | Causa | Correção sugerida | Status |
|---|---|---|---|---|---|---|
| 1 | P0 | Crash durante o mundo, modelos com textura errada/ausente, "artefatos" | `Model2/M2Shared.cpp:893-907` (`ConvertTextureValuesToCombos`) | No x64, `m_textureTransformCombos` apontava para o **mesmo** início de `m_textureCombos`. Quando `transformBytes > comboBytes`, o `memcpy` dos transforms passava do fim do bloco `m_data` → corrupção de heap; além disso os transforms sobrescreviam os combos. | Recuar do fim para o início: primeiro transforms, depois combos. | **CORRIGIDO** |
| 2 | P1 | Vértices corrompidos/ausentes, possível estouro de heap | `Model2/M2Shared.cpp:1200-1210`, `:408-420`, `:439-451` | Loops usam `section->m_vertexStart + section->m_vertexCount` sem limitar a `m_skinData->m_vertices.m_count`; um skin profile inconsistente escreve além de `vertices[]`/buffer de vértices. | Clampar `end` a `m_vertices.m_count` e validar `m_vertices[j] < m_data->m_vertices.m_count`. | Pendente (hardening) |
| 3 | P1 | Crash em modelo corrompido | `Model2/M2Shared.cpp:142`, `:157`, `:239` | Validação `array.m_offset + sizeof(T) * array.m_count > size` em 32 bits pode dar overflow e aceitar offsets inválidos. | Checar `m_offset > size` e `m_count > (size - m_offset) / sizeof(T)`. | Pendente (hardening) |
| 4 | P1 | Crash sob pressão de memória | `Model2/M2Shared.cpp:1233-1236` | `OsAllocNear` pode retornar `nullptr` e o `memcpy` seguinte não checa. | `if (!buffer) { ... fallback/erro ... }`. | Pendente |
| 5 | P2 | Estouro do array de buffers de sequência | `Model2/M2Shared.cpp:2061-2062` | `m_lowPrioritySequenceCount` é incrementado sem checar `m_lowPrioritySequenceCapacity`. | Guardar `count >= capacity` e abortar/logar. | Pendente |
| 6 | P2 | Recursos que dependem de leitura de profundidade não funcionam no D3D9 | `Gx/CGxDeviceD3d/CGxDeviceD3d.cpp:3937`; `CGxDeviceD3d9Ex.cpp:3736` | `DeviceReadDepths` é stub: preenche zeros em vez de ler o depth buffer (OpenGL implementa de verdade em `:1373`). | Implementar via `IDirect3DSurface9::LockRect` do depth-stencil, como no caminho de `DeviceReadPixels`. | Pendente |
| 7 | P3 | Textura paletizada com alpha suspeito/leitura fora do buffer | `BLPFile/blp.cpp:128` | `pixels->m_pad = indices[count]` lê um byte após o fim dos índices dentro do loop. | Revisar o fast path; usar `indices[i]`/alpha correto ou remover a escrita de `m_pad`. | Pendente |
| 8 | P3 | Overflow de tamanho em alocações | `Base/SIMD.cpp:8`; `Model2/M2Shared.cpp:884` | `size + 16` e `size + comboBytes + transformBytes` em `uint32_t` sem checagem de overflow. | Validar antes de alocar (tamanhos de arquivo/modelo são limitados). | Pendente |

## 4. Correção aplicada

Arquivo: `client/Engine/Source/Model2/M2Shared.cpp` (`CM2Shared::ConvertTextureValuesToCombos`).

```diff
-    // HARDENING (#60): sempre apontar para dentro do bloco corrente
-    if (comboBytes) {
-        tail -= comboBytes;
-        this->m_data->m_textureCombos.Set(reinterpret_cast<uint16_t*>(tail));
-    }
-
-    if (transformBytes) {
-        this->m_data->m_textureTransformCombos.Set(reinterpret_cast<uint16_t*>(tail));
-    }
+    // Layout no fim do bloco: [textureCombos][textureTransformCombos].
+    // Recuar do fim para o inicio garante que cada array caiba na sua fatia e
+    // que os transforms nao sobrescrevam os combos (corrupcao de heap quando
+    // transformBytes > comboBytes).
+    if (transformBytes) {
+        tail -= transformBytes;
+        this->m_data->m_textureTransformCombos.Set(reinterpret_cast<uint16_t*>(tail));
+    }
+
+    if (comboBytes) {
+        tail -= comboBytes;
+        this->m_data->m_textureCombos.Set(reinterpret_cast<uint16_t*>(tail));
+    }
```

Por que corrige:

- A alocação é `size + comboBytes + transformBytes`, portanto o layout reservado é
  `[dados do arquivo][combos][transforms]`.
- Antes, `tail` era recuado por `comboBytes` e os **dois** arrays apontavam para esse ponto.
  Se `transformBytes > comboBytes`, o `memcpy` dos transforms ultrapassava o fim da alocação.
- Agora os transforms ficam na última fatia e os combos na anterior, cada um com espaço exato.

Não foi possível reproduzir o crash de forma interativa (o cliente exige login/realm e interação de UI),
mas o caminho do crash (free de `m_data` dentro de `~CM2Shared`) é exatamente o bloco que este código
expande e corrompe.

## 5. Validação

### Build

```
cmake --build build/clion-msvc-x64 --config Debug --target WowClient --parallel 12
```

Resultado: **sucesso** (`WowClient64.exe` gerado). Apenas warnings pré-existentes
(C4100/C4244/C4309/C4369 etc.), nenhum erro.

### Testes

`ctest --test-dir build/clion-msvc-x64 -C Debug` → **122/123 passam**.

Falha: `WowServicesTest.TEMP_WorkerHoldsConnectionRef` (SEH 0xC0000005). Observação: esse teste
**não existe no código-fonte atual** (`client/Tests/*`), portanto o binário de testes está
desatualizado; não é regressão desta alteração. Recomenda-se rebuild do alvo de testes antes de
tratar como falha real.

## 6. Checklist de validação do jogo

Áreas a testar depois de aplicar a correção:

- [ ] Login e seleção de realm (regressão da branch de login).
- [ ] Criação de personagem e tela de seleção.
- [ ] Entrada no mundo, carregamento de terreno.
- [ ] Personagem e NPCs (M2 com múltiplas texturas/combos).
- [ ] Criaturas com efeitos (dragão, elementais) e partículas.
- [ ] Montarias, armas e itens com envmap/transparência.
- [ ] WMO e doodads (casas, detalhes de terreno).
- [ ] Líquidos (água, magma, lama) com e sem OpenGL.
- [ ] Dungeons/instâncias e interiores.
- [ ] UI: action bars, tooltips, frames, fontes, ícones.
- [ ] Minimapa e mapa do mundo.
- [ ] Sons + efeitos visuais sincronizados.
- [ ] Alternar `gxApi` entre D3D9 e OpenGL.
- [ ] Desligar/ligar multisample (o crash foi com `gxMultisample 8`).
- [ ] Sair do mundo e trocar de zona várias vezes (garbage collect de M2).

## 7. Próximos passos recomendados

1. Rebuild dos testes e reexecução do `ctest`.
2. Rodar o cliente com o fix e verificar se o crash de heap em `CM2Cache::GarbageCollect` desaparece.
3. Se ainda houver "coisas não renderizadas", capturar screenshot + `Logs/gx.log` + CVars
   (`gxApi`, `gxMultisample`, `farclip`) e comparar com o inventário acima.
4. Aplicar os hardenings P1 (bounds de skin/vertex e validação de offsets) em uma alteração separada.

---

## 8. Rodada 2 - evidência visual (screenshots descritos pelo usuário)

### 8.1 Contexto da execução

O exe em execução foi compilado às **15:58** e o usuário rodou o jogo às **16:02-16:12**
(`WowClient64.exe` e `Logs/gx.log`), portanto a correção P0 **estava presente**. O crash de heap não
se repetiu nesta execução, mas o problema visual continua. `gx.log` confirma D3D9, 1366x768,
multisample 8, `ps_3_0`/`vs_3_0`.

Sintomas observados:

| Imagem | Renderiza correto | Renderiza errado |
|---|---|---|
| Seleção de personagem | corpo, rosto, cabelo, pele, cenário, UI | arma = silhueta preta sólida; vestido/saia = forma rosa achatada sem detalhe |
| Mundo (floresta) | terreno, árvores, UI, sprite 2D "?" | quadrado preto gigante no chão; asas e arma pretas; corpo colorido |

A característica comum dos itens errados é serem **superfícies de itens/efeitos** sobre o personagem
(attachments, material layers, decal de sombra), não a pele base nem o terreno/UI.

### 8.2 O que o cache local do cliente revela

`Cache/WDB/enUS/itemcache.wdb` guarda os itens já vistos pela conta. O personagem em questão tem,
entre eles, o conjunto inicial de sacerdote:

- `Acolyte's Robe` (item 20892, display 33257)
- `Apprentice's Staff` (item 20978, display 33299, modelo `Stave_2H_Blood_A_01.mdx`, textura `Stave_2H_Blood_A_01Blue.blp`)
- `Acolyte's Shirt` (6097), `Acolyte's Pants` (1396), `Acolyte's Shoes` (59)

Verificamos os assets reais nos MPQs:

- `Item\ObjectComponents\Weapon\Stave_2H_Blood_A_01Blue.blp` **existe** (BLP2, DXT1, 128x128, alpha 0).
- `Item\ObjectComponents\Weapon\ARMORREFLECT4.BLP` **existe** (DXT1, 64x64, brilho médio ~135).
- Camadas do robe: `Robe_Blood_A_01Red_Chest_TU_F.blp` **existe** (PAL, alpha 8, 128x64) e
  `ROBE_BLOOD_A_01RED_CHEST_TL_F.BLP` **existe** (PAL, alpha 0, 128x32).
- `Textures\ShadowBlob.blp` **existe** (PAL, alpha 1, 32x32) e a paleta tem RGB 160-255, ou seja,
  a textura de sombra em si **não é preta**.

Conclusão: para os itens do personagem, "textura BLP ausente" é uma explicação fraca. O problema está
mais provavelmente em estado de blend/textura, camadas de material ou no compositor de textura do
personagem.

### 8.3 Novos achados e correções

| # | Prio | Sintoma provável | Arquivo:linha | Causa | Correção | Status |
|---|---|---|---|---|---|---|
| 9 | P0/P1 | Itens/capas com opacidade errada; efeitos projetados errados | `Gx/CGxDeviceD3d/CGxDeviceD3d.cpp:59`; `Gx/CGxDeviceD3d9Ex/CGxDeviceD3d9Ex.cpp:55` | A tabela `s_texOp[GxTexOp_Decal]` usava `D3DTOP_BLENDCURRENTALPHA`, mas o binário original em `0x00A2F9CC`/`0x00A2FBD0` tem `D3DTOP_MODULATEINVCOLOR_ADDALPHA` (valor 16). Confirmado lendo os bytes de `refs/original/Wow.exe`. | Corrigido para `D3DTOP_MODULATEINVCOLOR_ADDALPHA` nos dois backends D3D. | **CORRIGIDO** |
| 10 | P1 | Robe/capa com transparência errada ou "chapado"; leitura fora do mip | `WoW/Common/ComponentCore/CharacterComponent.cpp:1073-1098` | `PasteTransparent8Bit` calculava o plano de alpha como `src + srcWidth * srcSize.y`; quando o mip é maior que a área colada, o alpha é lido do lugar errado. A versão de referência em `refs/wowdecomp` usa `src + srcWidth * mipHeight` e clampa linhas/colunas. | Implementado o cálculo por `mipHeight`, com clamp e null-check do mip. | **CORRIGIDO** |
| 11 | P1 | Quadrado preto no chão | `WoW/Source/WorldClient/shadow.cpp:312-343` | Decal de "blob shadow": `GxRs_BlendingMode = 4` (Mod) + `GxRs_ColorOp0 = Fade` + `Textures\ShadowBlob.blp`. Se a textura não estiver efetivamente vinculada (ou o alpha herdado da matriz/difusa estiver 0), o stage Fade devolve preto e o quad inteiro fica preto. A BLP existe e não é preta, então a suspeita é estado/binding, não o arquivo. | Instrumentar/forçar `GxRs_MatDiffuse` branco com o alpha calculado antes de `ProjectTex::Render2d` e logar se `TextureGetGxTex(s_shadowBlobTexture)` é nulo. | Pendente (precisa reprodução) |
| 12 | P1 | Arma/asas pretas | `Model2/M2Model.cpp:2902-2923`; `CM2SceneRender.cpp:93-128` | Batches com segunda camada de material (ex.: staff tem layer 1 `M2BLEND_MOD2X` com `ARMORREFLECT4`) dependem de texture combo, texcoord 1 e transform combos. `m_textureCombos[...]` / `m_textureTransformCombos[...]` são indexados sem checar o fim do array (`CM2SceneRender.cpp:97` e `:112`), podendo pegar uma textura errada/nula. | Adicionar bounds check e, quando a textura da camada não resolver, desabilitar o stage em vez de deixá-lo amostrar lixo. | Pendente |
| 13 | P2 | Robe rosa achatado | `CharacterComponent.cpp:3553-3577` (`PrepSections`), `:4231-4281` (`UpdateBaseTexture`) | A textura composta do personagem só é reenviada para a GPU nas seções marcadas em `m_dirtySections`. Se a seção do robe não for marcada ao equipar, a região do robe continua com a pele base (rosa/roxa), o que produz exatamente a aparência "chapada". | Logar seções sujas ao equipar e comparar; garantir `SetDirtySections` para as seções do item antes do `GxTexUpdate`. | Pendente (precisa reprodução) |

### 8.4 Build e testes após as correções

- `cmake --build build/clion-msvc-x64 --config Debug --target WowClient --parallel 12`: **sucesso**.
- Nenhum erro novo; apenas warnings pré-existentes.

### 8.5 Próximo passo para fechar o caso

Como não há acesso à sessão interativa nem às screenshots originais, o próximo passo precisa ser uma
execução de diagnóstico:

1. Rodar com `extShadowQuality 0` e `shadowLOD 0` para ver se o quadrado preto do chão some
   (isola o decal de sombra).
2. Trocar a arma para um modelo sem camada de envmap e ver se o preto some (isola material layer).
3. Trocar apenas o robe e observar se a cor muda (isola o compositor do personagem).
4. Capturar `Logs/gx.log` + console de erros (mensagens `BLP Texture failure`, `Failed to fix up texture combo`).

---

## 9. Rodada 3 - evidência de runtime e tabelas de estado

### 9.1 Execução após as correções

O usuário rodou o exe de **16:34** e os sintomas continuam idênticos: arma/asas pretas, saia rosa
achatada, quad preto gigante no chão; corpo, cenário e UI corretos. Portanto as duas correções da
rodada 2 (tabela `s_texOp[4]` e `PasteTransparent8Bit`) são corretas, mas **não são a causa visível**.

### 9.2 Comparação das tabelas fixas com `Wow.exe`

Usei o binário original `refs/original/Wow.exe` (image base 0x400000) e li os dados nos endereços
`STATIC` indicados no código. Tabelas verificadas:

| Tabela | Endereço original | Resultado |
|---|---|---|
| `s_texOp` (D3D9/D3D9Ex) | `0x00A2F9CC` / `0x00A2FBD0` | **Divergia no índice 4 (Decal)**: original `D3DTOP_MODULATEINVCOLOR_ADDALPHA` (16), código tinha `D3DTOP_BLENDCURRENTALPHA` (14). Corrigido. |
| `s_texArgs` | `0x00A2F9E4` / `0x00A2FBE8` | Idêntica. |
| `s_srcBlend` | `0x00A2F964` | Idêntica. |
| `s_dstBlend` | `0x00A2F994` | Idêntica. |
| `s_cmpFunc` | `0x00A2FA14` | Idêntica. |
| `s_cullMode` | `0x00A2FA24` | Idêntica. |
| `s_wrapModes` | `0x00A2F9C4` | Idêntica (CLAMP, WRAP). |
| `s_texelSize` | `0x00A2D57C` | Idêntica. |
| `s_vertexSize` | `0x00AD8AC0` | Idêntica. |
| `s_blitFormats` | `0x00AD8AF8` | Identidade 0..12, como no original. |
| `s_texFormatBitDepth/BlockSize/BytesPerBlock` | `0x00A2DAF8` / `0x00A2DB2C` / `0x00A2DB60` | Idênticas. |
| `s_primVertsPerPrim` / `s_primVertsExtra` | `0x00AD8B4C` / `0x00AD8B64` | Idênticas. |
| `s_alphaRef` | `0x00AD8B7C` | Idêntica. |
| `s_streamVertexPoolSize` / `s_streamIndexPoolSize` | `0x00AD8BAC` / `0x00AD8BB0` | Idênticas (0x2C0000 / 0x40000). |
| `s_GxFormatToD3dFormat` | `0x00A2E4A8` | Idêntica. |
| `s_gxAttribToD3dAttribSize` | `0x00A2E4C8` | Idêntica. |
| `s_tolerableTexFmtMapping` | `0x00A2F7E8` | Idêntica. |
| `s_GxTexFmtToD3dFmt` | `0x00A2F81C` | Idêntica. |
| `s_primitiveConversion` | `0x00A2F8D4` | Idêntica. |
| `s_gxAttribToD3dAttribUsage` / `Index` | `0x00A2F8EC` / `0x00A2F924` | Idênticas. |
| `s_GxTexFormatToUse` | `0x00AD8EF0` | Idêntica. |
| `s_gxAttribToD3dAttribType` | `0x00AD8F24` | Idêntica. |

Conclusão: fora do `s_texOp[4]`, as tabelas de estado fixas conferem com o binário original. Não há
evidência de tabela errada para blend/alpha/wrap/formatos.

### 9.3 Vazamento de estado

Caminho verificado:

- O decal de sombra faz `RsPush()` em `shadow.cpp:312` e `RsPop()` em `:343`.
- `CGxDevice::RsPop` restaura todos os estados alterados desde o push (`CGxDevice.cpp:1336-1354`).
- `ProjectTexRender2d` empilha/desempilha de novo (`shadow.cpp:622` / `:714`).
- Para batches M2, `CShaderEffect::SetCurrent` reaplica `ColorOp/AlphaOp` por passe
  (`ShaderEffect.cpp:250-261`), `SetupTextures` vincula/limpa os dois estágios
  (`CM2SceneRender.cpp:67-138`) e `ISetTexture` desabilita o stage quando a textura é nula e não
  há pixel shader (`CGxDeviceD3d.cpp:1564-1566`).

Conclusão: **não há vazamento comprovado** do decal para os batches seguintes. A hipótese de que
`MODULATEINVCOLOR_ADDALPHA` vaze e pinte arma/asas de preto não se sustenta pelo código atual. Pode
haver um caso específico de efeito com menos passes que o anterior, mas os estágios não usados são
desabilitados quando não há pixel shader.

### 9.4 Seções sujas do compositor do robe

Caminho para personagem jogador:

- `AddItem` percorre as seções e chama `m_itemFunc[section]` (`CharacterComponent.cpp:5618-5621`),
  salvo se `m_data.m_flags & 1` (`:5614`).
- `UpdateItemTU`/`UpdateItemTL` marcam `SetDirtySections` quando `layer != -1`
  (`:4489-4490` e `:4507-4508`).
- `PrepSections` só reenvia à GPU as seções marcadas (`:3547-3577`).

O único caminho que ignora as seções é o modo NPC: `SkinNpc` seta `m_data.m_flags |= 1` e
`SetDirtySections(0)` (`:5396-5398`), usando uma textura de pele NPC única. Para um personagem
jogador esse bit é 0, então a hipótese "seção do robe não marcada suja" **não se confirma** no
caminho normal. O log de diagnóstico abaixo registra `CharPrep dirty=...` e `CharItem TU/TL ...` para
confirmar em runtime.

### 9.5 Instrumentação de diagnóstico

Adicionada instrumentação opt-in, sem efeito no jogo normal:

- `GxRenderDebugEnabled()` lê `WOW_RENDER_DEBUG` e `GxRenderDebugLog()` escreve em
  `Logs\render-debug.log` (`Gx.cpp`, `Gx.h`). Limite de 500.000 linhas.
- Estado fixo: `CGxDevice::RsSet` registra mudanças de `BlendingMode`, `AlphaRef`, `DepthTest/Func/Write`,
  `ColorWrite`, `Culling`, `MatDiffuse`, `ColorOp/AlphaOp` e `Texture0..15` (com ponteiro,
  dimensões, formato e data format).
- Batches M2: `CM2SceneRender::DrawBatch` registra modelo, batch, seção, blend, flags do material,
  textureCount, combo, coord, transform combo, alpha, ops dos estágios e texturas resolvidas.
- Decal de sombra: `RenderStreamingRequestDecal` registra caixa, escala, alpha, blend, color/alpha op,
  depth func e textura de sombra (ponteiro/dimensões/formato).
- Compositor do personagem: `PrepSections`, `UpdateItemTU`, `UpdateItemTL` e `AddLink` registram
  seções sujas, camadas e textura resolvida (útil para detectar fallback `SolidTexture`).

### 9.6 Como rodar o log

No diretório `client/bin/Win` (mesmo diretório do exe), no PowerShell:

```powershell
$env:WOW_RENDER_DEBUG = "1"
.\WowClient64.exe
```

Depois de reproduzir (tela de seleção + entrar no mundo), sair do jogo e enviar
`client/bin/Win/Logs/render-debug.log`. Para desativar: `Remove-Item Env:WOW_RENDER_DEBUG`.

### 9.7 Build

`cmake --build build/clion-msvc-x64 --config Debug --target WowClient --parallel 12`:
**sucesso**, exe atualizado com a instrumentação.

---

## 10. Rodada 4 - análise do `render-debug.log` (77 MB)

### 10.1 Mapa dos valores observados

| Campo do log | Enum | Significado |
|---|---|---|
| `fmt=2` / `data=2` | `GxTex_Argb8888` | Textura/dado em ARGB8888. |
| `fmt=6` | `GxTex_Dxt1` | Bloco DXT1. |
| `blend=4` | `GxBlend_Mod` | `s_srcBlend[4] = D3DBLEND_DESTCOLOR`, `s_dstBlend[4] = D3DBLEND_ZERO` → resultado = `src * dst`. |
| `cop=5` | `GxTexOp_Fade` | `s_texOp[5] = D3DTOP_BLENDDIFFUSEALPHA` (12), args `TEXTURE`/`CURRENT`. **Não** é `MODULATEINVCOLOR_ADDALPHA` (esse é o índice 4, `GxTexOp_Decal`). |
| `aop=3` | `GxTexOp_PassThru` | `D3DTOP_SELECTARG2`, args `TEXTURE`/`CURRENT` → alpha = alpha de `CURRENT`. |
| `dfunc=0` | `GxCmp_LEqual` | `D3DCMP_LESSEQUAL`. |
| textura `8x8 fmt=2` | — | Textura sólida criada por `FillInSolidTexture` (`Texture.cpp:1191`): `GxTex_2d`, 8x8, ARGB8888. É usada tanto para texturas M2 sem filename (branco `0xFFFFFFFF`, `M2Shared.cpp:1728`) quanto para o fallback de textura ausente (`Texture.cpp:2622`, preto transparente). |

### 10.2 Os "t0 ausente" são falsos positivos

A instrumentação da rodada 3 registrava o batch **antes** de `SetupTextures()`. Portanto o `t0` de uma linha de batch era a textura do draw anterior, não a que aquele batch acabaria de vincular. Um parser que segue o log em ordem (mantendo o estado de `tex0`/`tex1` e casando cada batch com os `RsSet` seguintes) mostra:

- `ui_mainmenu_northrend.m2`: 1 batch com `tex0` realmente nulo em 184.553 (o caso `b=39 tc=2`, que desenha sem textura).
- `manawurm.m2`, `ui_bloodelf.m2`, `bloodelffemale.m2`, `druidcat_legacy.m2`, `be_demoncrystal_01.m2`, `stave_2h_blood_a_01.m2` etc.: **zero** batches com `tex0` efetivamente nulo.

Ou seja, a lista "modelos com t0 ausente" (druidcat=219, manawurm=171, be_banner01=90, ...) não representa falha de binding. Ela reflete estado herdado do draw anterior. A instrumentação foi corrigida para logar **depois** de `SetupTextures()`.

### 10.3 ShadowDecal

Linhas reais:

```
ShadowDecal model=bloodelffemale.m2 ... scale=0.400 alpha=0.200 blend=4 cop=5 aop=3 dfunc=0
           tex=000001E234898190 8x8 fmt=2
RsSet tex1 ptr=000001E234896E10 64x8 fmt=2
```

- `tex1` 64x8 é `s_shadowModTexture`, criada por `ShadowModCallback` (`shadow.cpp:231`).
- `tex0` 8x8 é uma textura sólida, não o `ShadowBlob.blp` real (32x32, PAL, alpha 1). O mesmo ponteiro aparece em milhares de outros draws como textura sólida genérica. Conclusão: `TextureCreate("Textures\\ShadowBlob.blp", ...)` caiu no fallback sólido.
- Com `blend=4` (Mod) e `cop=5` (BlendDiffuseAlpha), uma textura **branca** tende a não escurecer o chão; uma textura **preta** produz o retângulo preto. A cor do sólido não estava no log antigo. Por isso a instrumentação agora registra `m_userArg` (cor empacotada das texturas sólidas) e `FillInSolidTexture` registra `color=`.

Correção aplicada: se `ShadowBlob.blp` falhar (filename vira `SolidTexture`), `ShadowInit` passa a criar uma textura procedural 32x32 de blob (borda branca, centro escuro) em vez de usar o sólido. Caminho: `shadow.cpp` (`ShadowBlobCallback` e `ShadowInit`).

### 10.4 Arma `stave_2h_blood_a_01.m2`

O log mostra dois tipos de batch:

- um batch com `tc=1` (uma textura), `combo=0`;
- um batch com `tc=2` (duas texturas), `combo=0`, `coord=0`.

O M2 real (`Item\ObjectComponents\Weapon\Stave_2H_Blood_A_01.m2`) tem 2 texturas: type 2 (object skin, substituída pela textura do item) e type 0 (`ARMORREFLECT4.BLP`), 3 materiais (`opaque`, `MOD2X`, `opaque`). O segundo estágio é um envmap `MOD2X`. Se o segundo estágio resolver para um sólido preto, `MOD2X` (src*fator = DESTCOLOR/SRCCOLOR) escurece a arma; se resolver para branco, clareia. O log antigo mostra `t1=8x8`, mas não a cor. A nova instrumentação inclui `ua1=` para identificar.

### 10.5 Correções desta rodada

| # | Prio | Achado | Arquivo | Correção | Status |
|---|---|---|---|---|---|
| 14 | P1 | Cache de texturas sólidas comparava só filename+flags; a cor não fazia parte da chave. Colisões de hash podiam devolver uma textura sólida de outra cor (ex.: branco no lugar de preto). | `Services/Texture.h`, `Services/Texture.cpp` (`HASHKEY_TEXTUREFILE`, `TextureCacheGetTexture(CImVector)`, `TextureCacheNewTexture(CTexture*, CImVector)`) | Adicionado `m_color` à chave e comparação de cor quando o filename é vazio. | **CORRIGIDO** |
| 15 | P1 | `ShadowBlob.blp` cai no fallback sólido; o decal de sombra usa 8x8 em vez do blob. | `WoW/Source/WorldClient/shadow.cpp` | Fallback procedural 32x32 quando a BLP não carrega. | **CORRIGIDO** |
| 16 | P2 | Log de batch M2 mostrava texturas do draw anterior. | `Model2/CM2SceneRender.cpp` | Log movido para depois de `SetupTextures()`; inclui tipo do elemento, `userArg` e `userFunc` das texturas. | **CORRIGIDO** |

### 10.6 Como gerar o novo log

O exe já foi recompilado. Em `client/bin/Win`:

```powershell
$env:WOW_RENDER_DEBUG = "1"
.\WowClient64.exe
```

Reproduzir a tela de seleção e a batalha, sair e enviar `Logs/render-debug.log`. O novo log responde diretamente:

1. qual é a cor do sólido usado pelo ShadowDecal (`ua=`) e pela arma (`ua1=`);
2. se `SolidTexture color=` mostra o `ShadowBlob` como branco ou preto;
3. quais batches projetados (tipo 1) têm caixas grandes e que textura/op usam;
4. se a arma tem o estágio 2 (`MOD2X`) apontando para branco, preto ou para `ARMORREFLECT4` real.

### 10.7 Build

`cmake --build build/clion-msvc-x64 --config Debug --target WowClient --parallel 12`: **sucesso**.

---

## 11. Rodada 5 - causa raiz sistêmica: common.MPQ era descartado

### 11.1 Causa

`common.MPQ` (3.3.5a) tem **131072 entradas de hash table**. O port tinha um limite de
"hardening" de 65536 em `SFileArchives.cpp`:

```cpp
static const uint32_t MAX_HASH_TABLE_SIZE = 65536;
...
if (!this->m_header.m_hashTableSize || this->m_header.m_hashTableSize > MAX_HASH_TABLE_SIZE) {
    goto hashError;
}
```

Ao abrir `common.MPQ`, `InitializeTables` caía em `hashError`, imprimia
`Unable to read archive hash table` e chamava `InitEmptyTables`. O arquivo era registrado como
"aberto", mas **nenhum arquivo dentro dele era encontrado**. Isso explica de uma vez:

- NPCs/criaturas pretos: texturas de `Creature\...` que só existem em `common.MPQ`.
- Armas/cajado pretos: a textura principal do item em `common.MPQ`.
- Robe rosa achatado: camadas `Item\TextureComponents\...` em `common.MPQ` não carregam;
  `ItemsLoaded` limpa `m_layerMask` e o geoset do robe fica com a pele base.
- Quadrado preto da sombra: `Textures\ShadowBlob.blp` só existe em `common.MPQ`.
- `BakedNpcTextures`: só em `common.MPQ`.

Correção: limite elevado para `0x100000` (16 MB de hash table). O restante da validação de
posições/tamanhos continua ativo.

### 11.2 Prova

Foi criado um probe temporário (depois removido) que abria `common.MPQ` via `SFile::OpenArchive` e
lia quatro arquivos:

| Arquivo | Antes | Depois |
|---|---|---|
| `Textures\ShadowBlob.blp` | falha | OK, 2709 bytes |
| `Creature\BloodElfGuard\Leather_Blood_C_01Guard.blp` | falha | OK, 44876 bytes |
| `ITEM\OBJECTCOMPONENTS\WEAPON\Stave_2H_Blood_A_01Blue.blp` | falha | OK, 12108 bytes |
| `Character\NightElf\Female\NightElfFemaleSkin00_00.blp` | falha | OK, 88553 bytes |

### 11.3 Matriz dos caminhos de skinning/aparência revisados

| Caminho | Consumidor | Mecanismo | Status |
|---|---|---|---|
| Jogador no mundo/seleção | `CharacterComponent` + `CM2Model` | skin base + camadas + `Paste*` + `GxTexUpdate` | Corpo OK; robe dependia de camadas em common.MPQ -> **corrigido pelo loader** |
| NPC com `CreatureDisplayInfoExtra` | `Unit_C::InitializeExtendedDisplay` / `SkinNpc` | textura "baked" em `Textures\BakedNpcTextures` | Preto -> **corrigido pelo loader**; guarda em `SkinNpc` evita marcar NPC pronto quando a BLP falha |
| NPC/criatura sem extra | `Unit_C` + `ReplaceMonsterSkin` | texturas do M2/CDI | Preto -> **corrigido pelo loader** |
| Mounts, pets, totens, formas (druid cat etc.) | mesmos caminhos de `Unit_C` | M2 compartilhado | Devem ser beneficiados pelo mesmo loader |
| Itens equipados (arma, ombro, capacete) | `CharacterComponent::AddLink/AddHandItem`, `Unit_C` | modelo M2 + `ReplaceTexture(M2TEX_OBJECT_SKIN)` | Preto quando textura em common.MPQ -> **corrigido pelo loader** |
| Retratos / DressUpModel | `DressUpModelFrame` + `CharacterComponent` | mesmo compositor | Mesmo fix |
| GameObjects com variação de textura | `GameObject_C.cpp:354-358` | `TextureCreate` + `ReplaceTexture` | Mesmo fix |
| Partículas / ribbons | `CParticleEmitter2`, `CRibbonEmitter` | `TextureCreate`/`TextureCache` | Mesmo fix para BLPs em common.MPQ |
| Sombra blob | `shadow.cpp` | `Textures\ShadowBlob.blp` | **Corrigido**; fallback procedural 32x32 permanece como segurança |
| Cache de sólidos | `TextureCreateSolid` | `HASHKEY_TEXTUREFILE` | Corrigido: cor agora faz parte da chave |
| Decal de sombra | `RenderStreamingRequestDecal` | blend Mod + `GxTexOp_Fade` | Sem vazamento comprovado; textura agora é o ShadowBlob real |

### 11.4 Estado das correções desta rodada

| Correção | Arquivo | Status |
|---|---|---|
| Limite da hash table do MPQ | `BlizzardCore/Source/Packages/Mopaq/SFileArchives.cpp` | **CORRIGIDO** (causa raiz) |
| Cor na chave do cache sólido | `Services/Texture.{h,cpp}` | **CORRIGIDO** |
| Guarda do `SkinNpc` | `WoW/Common/ComponentCore/CharacterComponent.cpp` | **CORRIGIDO** |
| Fallback procedural do ShadowBlob | `WoW/Source/WorldClient/shadow.cpp` | **CORRIGIDO** |
| Log de diagnóstico opt-in | `Gx/*`, `CM2SceneRender.cpp`, `shadow.cpp`, `CharacterComponent.cpp`, `Client.cpp`, `TextureCache.cpp` | Instrumentado |

### 11.5 O que falta validar visualmente

O usuário precisa rodar o build novo. Espera-se que, com `common.MPQ` legível:
- NPCs e criaturas voltem a ser texturizados;
- cajado/armas deixem de ser pretos;
- robe volte a mostrar as camadas vermelhas/douradas;
- a sombra deixe de ser um retângulo preto.

Se algo ainda falhar, o `render-debug.log` agora registra abertura de arquivos MPQ, falhas de
`TextureCreate`, cores das texturas sólidas e texturas efetivamente vinculadas por batch.

