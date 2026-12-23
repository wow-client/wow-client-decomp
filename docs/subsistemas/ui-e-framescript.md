# UI e FrameScript (Lua)

> **Objetivo:** explicar como a interface do cliente é construída: widgets em
> C++, XML de layout e Lua 5.1 para a lógica.
>
> **Público:** desenvolvedores de jogo e de UI.
>
> **Conceitos:** frame, template, binding, evento, taint, addon, `.toc`.

## 1. As três camadas

```mermaid
flowchart TB
    XML["XML de interface<br/>FrameXML/*.xml"] --> PARSER["FrameXML/LoadXML + XMLTree"]
    PARSER --> WIDGETS["Widgets C++<br/>Engine/Source/Frame/CSimple*"]
    WIDGETS --> BIND["Bindings Lua<br/>*_Scripts.cpp"]
    BIND --> LUA["Lua 5.1.1<br/>Engine/Source/lua-5.1"]
    LUA --> GAMEUI["Frames do jogo<br/>WoW/Source/Ui/*"]
    GAMEUI --> WIDGETS
    EVENTS["ScriptEvents / eventos do jogo"] --> LUA
    LUA --> ADDONS["AddOns<br/>Interface/AddOns"]
```

- **Widgets (C++):** classes `CSimple*` em `client/Engine/Source/Frame/`
  (`CSimpleFrame`, `CSimpleButton`, `CSimpleEditBox`, `CSimpleScrollFrame`,
  `CSimpleStatusBar`, animações etc.).
- **Layout (XML):** `FrameXML` carrega definições e templates.
- **Lógica (Lua):** Lua 5.1.1 vendorizada, com funções C expostas pelos
  arquivos `*_Scripts.cpp`.

## 2. Arquivos-chave

| Caminho | Papel |
|---|---|
| `client/Engine/Source/FrameScript/FrameScript.cpp/.h` | Estado Lua, inicialização, execução, registro de eventos |
| `FrameScript/FrameScript_Object.cpp/.h` | Objeto base exposto ao Lua |
| `FrameScript/FrameScript_Scripts.cpp` | Funções globais do Lua |
| `client/Engine/Source/FrameXML/FrameXML.cpp/.h` | Registro de fábricas e templates |
| `FrameXML/LoadXML.cpp/.h`, `XMLTree.cpp/.h` | Parser e árvore XML |
| `client/Engine/Source/Frame/CSimpleFrame.cpp/.h` | Frame base |
| `Frame/CSimpleFrame_Scripts.cpp` | Bindings do frame |
| `Frame/CSimpleButton.cpp`, `CSimpleEditBox.cpp`, `CSimpleScrollFrame.cpp` | Widgets concretos |
| `client/Engine/Source/lua-5.1/src/lua.h` | API Lua usada pelo cliente |
| `client/WoW/Source/Ui/GameUI.cpp/.h` | UI principal do jogo |
| `Ui/UIBindings.cpp/.h`, `UIMacros`, `UIMacroOptions` | Bindings e macros |
| `Ui/ScriptEvents.cpp/.h` | Eventos expostos ao Lua |
| `Ui/AddOns.h` | Carregamento de addons |
| `Ui/*Frame.cpp` | Frames específicos (ActionBar, Chat, Minimap, Party…) |
| `client/WoW/Source/UIUtil/` | Câmera, input, addons banidos, smart rect |

## 3. Inicialização

No startup (ver [../arquitetura/inicializacao.md](../arquitetura/inicializacao.md)),
`InitializeClient()` (`client/WoW/Source/Client.cpp`) chama:

1. `FrameScript_Initialize(0)` — cria o `lua_State` (`s_context`) e registra as
   funções do engine.
2. `FrameXML_RegisterDefault()` — registra as fábricas de widgets.
3. `GlueScriptEventsInitialize()` e `ScriptEventsInitialize()` — criam os
   eventos que o Lua pode escutar.
4. `CGlueMgr::Initialize()` e `SetScreen("login")` — a primeira tela também é
   feita de frames.

## 4. Como um evento chega ao Lua

```mermaid
sequenceDiagram
    participant Game as Jogo (C++)
    participant SE as ScriptEvents
    participant FS as FrameScript
    participant Lua as Lua (frame)

    Game->>SE: dispara evento (ex.: PLAYER_ENTERING_WORLD)
    SE->>FS: signal do evento
    FS->>Lua: chama handlers registrados (OnEvent)
    Lua->>Lua: lógica do addon/frame
    Lua->>Game: chama binding (ex.: CastSpellByName)
```

O hash de eventos fica em `s_scriptEventsHash` (`FrameScript.h`), e cada
listener é um `FrameScript_Object`.

## 5. Frames do jogo

`client/WoW/Source/Ui/` contém tanto a implementação dos frames (C++) quanto os
bindings (`*_Scripts.cpp`) e CVars (`*_CVar.cpp`). Exemplos:

| Frame | Arquivos |
|---|---|
| Action bar | `ActionBarFrame.cpp/.h`, `_Scripts.cpp` |
| Chat | `ChatFrame.cpp/.h`, `_Scripts.cpp` |
| Party/raid | `PartyFrame.cpp/.h`, `_Scripts.cpp` |
| Minimap | `MinimapFrame.cpp/.h`, `_Scripts.cpp` |
| Spellbook | `SpellBookFrame.cpp/.h`, `_Scripts.cpp` |
| Merchant, loot, trade, quest, talentos, calendário | arquivos homônimos |

Esses arquivos costumam ter `// OFFSET:` porque vêm do binário original.

## 6. Addons e taint

- Addons ficam em `Interface/AddOns`, com arquivos `.toc`, `.xml` e `.lua`.
- O cliente verifica assinaturas `.toc.sig` como o original. Com
  `WOWDECOMP_DISABLE_SIGNATURE_CHECKS=ON` no build, addons modificados são
  aceitos.
- **Taint** é a marcação de código que veio de addon (não confiável). Frames
  "secure" restringem o que código tainted pode fazer em combate. O cliente
  mantém `lua_tainted` e registra no crash log (`WowLogHeader`).

## 7. Como testar/validar

- **Compilar:** `.\build.ps1 -Test` compila `wow_tests`, que inclui testes de
  UI e de objetos ligados a frames.
- **Rodar:** precisa de `Data/`; a tela de login já exercita FrameXML + Lua.
- **Depurar:** no console do jogo, comandos Lua (`/dump`, `/run`) e mensagens
  de erro do Lua aparecem na tela de erros.
- **Addons:** coloque um addon simples em `Interface/AddOns` e veja se ele
  carrega; com assinaturas ligadas, o `.toc.sig` precisa ser válido.
- **Crash:** `WowLogHeader` (`Client.cpp`) imprime o addon atual, a função Lua
  atual e a memória usada pelo Lua no log de crash.
