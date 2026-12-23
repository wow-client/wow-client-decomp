# Inicialização do cliente, passo a passo

> **Objetivo:** seguir o caminho real do processo, de `WinMain` até a primeira
> tela e daí até entrar no mundo, citando as funções e os arquivos que fazem
> cada etapa.
>
> **Público:** engenheiros de engine e de jogo, e quem for depurar o startup.
>
> **Pré-requisito:** [visao-geral.md](visao-geral.md).

## 1. Visão em uma imagem

```mermaid
flowchart TD
    A["start()<br/>WoW/Source/Win64/WinMain.cpp"] --> B["WinMainCRTStartup"]
    B --> C["WinMain → fibra → main()"]
    C --> D["CommonMain()<br/>Client.cpp"]
    D --> E["StormInitialize + SetPaths"]
    E --> F["InitializeGlobal()<br/>Client.cpp"]
    F --> G["CVar::Initialize(Config.wtf)<br/>locale + MPQs"]
    G --> H["EventCreateContextEx(InitializeEngineCallback)"]
    H --> I["EventDoMessageLoop()"]
    I --> J["InitializeEngineCallback()<br/>Client.cpp"]
    J --> K["InitializeClient()<br/>Client.cpp"]
    K --> L["CGlueMgr::SetScreen(login)"]
    L --> M["Login → realm → personagem"]
    M --> N["SMSG_LOGIN_VERIFY_WORLD / SMSG_NEW_WORLD"]
    N --> O["ClientInitializeGame / LoadNewWorld"]
    O --> P["mundo carregado"]
```

## 2. Do `start` ao `CommonMain`

| Ordem | Símbolo | Arquivo | O que faz |
|---:|---|---|---|
| 1 | `start()` | `client/WoW/Source/Win64/WinMain.cpp` | Chama `StormRtlInitialize()` e depois `WinMainCRTStartup()` |
| 2 | `WinMain()` | idem | Converte a thread em fibra e cria a fibra principal (`CreateFiberEx`) |
| 3 | `MainFiberProc()` | idem | Executa `main()` e devolve o controle à fibra original |
| 4 | `main()` | idem | Ajusta FPU (`_clearfp`, `_control87`), instala handler de parâmetro inválido e chama `CommonMain()` |
| 5 | `CommonMain()` | `client/WoW/Source/Client.cpp` | Inicialização de baixo nível e início do loop de eventos |

O uso de fibra é herança do binário original. O `start()` também é o entry
point do link: `client/Tools/WowClient/CMakeLists.txt` usa
`/ENTRY:start`.

## 3. `CommonMain()` — o chão da casa

Em `client/WoW/Source/Client.cpp`, `CommonMain()` faz, nesta ordem:

1. `StormInitialize()` — inicializa a camada Storm (memória, erros, logs,
   strings, redes).
2. `SErrCatchUnhandledExceptions()` e criação do evento nomeado do cliente.
3. `StormSetOption(...)` duas vezes (opções de comportamento do Storm).
4. `OsSystemEnableCpuLog()` e `SetPaths()`.
5. Configura o título do log de erro (`SErrSetLogTitleString`) e o callback que
   imprime informações do cliente no crash (`WowLogHeader`).
6. `InitializeGlobal()`; se ele retornar `true`, roda o loop
   `EventDoMessageLoop()` e, ao sair, `BeginCloseGame()`.
7. `StormDestroy()` e finalizações de telemetria/streaming (só em modo trial).

`SetPaths()` (`Client.cpp`):

- desabilita checagem de disco do SFile e acesso direto;
- usa `CMD_DATA_DIR` se passado na linha de comando; senão, o diretório do
  executável;
- `OsSetCurrentDirectory()` + `SFile::SetBasePath()` +
  `SFile::SetDataPath("Data\\")`.

## 4. `InitializeGlobal()` — configuração e arquivos

Ainda em `Client.cpp`, `InitializeGlobal()`:

1. Registra os argumentos de linha de comando (`s_wowArgList`: `800x600`,
   `windowed`, `console`, `gxoverride`, `nosound`, etc.) e processa com
   `CmdLineProcess()`.
2. `LoadMFIL("WoW.mfil")` — manifesto de streaming (quando existe).
3. `SetInstallPath()` grava o caminho de instalação no registro do Windows.
4. `ClientServices::LoadCDKey()`.
5. `CVar::Initialize("Config.wtf")` e `CVar::ArchiveCodeRegisteredOnly()`.
6. Carrega os CVars salvos (`ForEveryRunOnceWTF` + `CVar::Load`) e registra
   `locale`, `dbCompress`, `useEnglishAudio`, entre outros.
7. `CheckAvailableLocales()` escolhe um locale que tenha MPQs disponíveis.
8. Aponta o SFile para `Data/<locale>` (`SetDataPathAlternate`),
   `SFile::RebuildHash()` e `OpenArchives()`.
9. `BaseInitializeGlobal()`, `EventInitialize(1, 0)`, configuração de tempo
   (`OsTimeStartup`), banco de strings de startup, console, IME, seed aleatório.
10. Cria o contexto de eventos principal:

```cpp
g_clientEventContext = EventCreateContextEx(1, InitializeEngineCallback,
                                            DestroyEngineCallback, 0, 0);
```

`EventDoMessageLoop()` despacha esse contexto, que chama
`InitializeEngineCallback()`.

## 5. `InitializeEngineCallback()` e `InitializeClient()`

`InitializeEngineCallback()` (`Client.cpp`):

- `BaseInitializeContext()`, `HeapUsageInitialize()`, registro de CVars de
  arquivo assíncrono, `TextureInitialize()`;
- `ModelBlobLoad("world\\model.blob")` e, em modo streaming,
  `TextureLoadBlob("world\\liquid.tex")`;
- `ScrnInitialize()`, `ConsoleScreenInitialize()`;
- registra CVars gráficos (`textureFilteringMode`, `UIFaster`,
  `textureCacheSize`) e define o cache de textura;
- `M2Initialize(...)`;
- por fim, `InitializeClient()`.

`InitializeClient()` (`Client.cpp`) é o ponto em que o jogo "ganha vida":

| Ordem | Chamada | Efeito |
|---:|---|---|
| 1 | `EventRegister(EVENT_ID_UPDATE, EnableCallback)` | Atualiza `FrameTime` a cada frame |
| 2 | `SysMsgInitialize`, `WowSysMessageOutput::Initialize` | Mensagens do sistema |
| 3 | `ClientDBInitialize` | Banco de dados do cliente |
| 4 | `LoadingScreenInitialize` | Tela de carregamento |
| 5 | `FrameScript_Initialize(0)` | Cria o estado Lua 5.1 e os bindings |
| 6 | `SI2::Init(0)` | Inicializa o som do jogo |
| 7 | `ObjectEffectSystem_Initialize` | Efeitos de objetos |
| 8 | `FrameXML_RegisterDefault` | Registra as fábricas de widgets |
| 9 | `GlueScriptEventsInitialize`, `ScriptEventsInitialize` | Eventos expostos ao Lua |
| 10 | `ClientServices::Initialize` | Serviços de conexão/login |
| 11 | `DBCache_RegisterHandlers`, `DBCache_Initialize` | Tabelas DBC |
| 12 | `CWorld::Initialize`, `ShadowInit`, `GxuLightInitialize` | Mundo e luzes |
| 13 | `InputControlInitialize` | Teclado/mouse |
| 14 | `CGlueMgr::Initialize` | Telas de login/seleção |
| 15 | `CGlueMgr::SetScreen("login")` (ou `"movie"`) | Primeira tela visível |
| 16 | `EventRegister(EVENT_ID_POLL, PollNet)` | `RealmConnection::PollNet` + `WardenClient_Process` por poll |

A partir daqui o controle está no loop de eventos e na UI em Lua.

## 6. Do login ao mundo

```mermaid
sequenceDiagram
    participant Glue as CGlueMgr
    participant WS as ClientServices / WowConnection
    participant Server as Servidor
    participant Cli as Client.cpp

    Glue->>WS: conecta e autentica no auth server
    WS->>Server: AUTH_LOGON_CHALLENGE / PROOF (SRP6)
    Server-->>WS: reino e endereço do worldserver
    Glue->>WS: entra no reino escolhido
    WS->>Server: conexão world + AUTH_SESSION
    Server-->>Cli: SMSG_LOGIN_VERIFY_WORLD
    Cli->>Cli: Packet_SMSG_LOGIN_VERIFY_WORLD
    Cli->>Cli: LoadNewWorld → CWorld::LoadMap
    Server-->>Cli: SMSG_NEW_WORLD (teleportes)
    Cli->>Cli: Packet_SMSG_NEW_WORLD → LoadNewWorld
    Cli->>Server: MSG_MOVE_WORLDPORT_ACK
```

Handlers relevantes em `client/WoW/Source/Client.cpp`:

- `Packet_SMSG_LOGIN_VERIFY_WORLD` → `LoadNewWorld(nullptr, nullptr)`;
- `Packet_SMSG_NEW_WORLD` → agenda `LoadNewWorld` por timer;
- `Packet_SMSG_TRANSFER_PENDING` / `Packet_SMSG_TRANSFER_ABORTED` → tela de
  carregamento e mensagens de erro;
- `ClientInitializeGame(mapId, position)` → inicializa subsistemas de jogo,
  registra handlers e chama `CWorld::LoadMap`.

`LoadNewWorld()` descarrega o mundo antigo (objetos, feitiços, movement,
missiles), reinicializa o gerenciador de objetos, recarrega o mapa e envia o
`MSG_MOVE_WORLDPORT_ACK` quando o carregamento foi pedido pelo servidor.

## 7. Configuração que influencia o startup

| Configuração | Onde | Efeito |
|---|---|---|
| `Config.wtf` | raiz do cliente | CVars salvos (`gxApi`, `locale`, `realmlist`, gráficos) |
| `Data/<locale>/realmlist.wtf` | dados | Endereço do servidor de login/realm |
| `WoW.ini` | raiz do cliente | Região e idioma lidos por `OpenArchives()` |
| `WoW.mfil` | raiz do cliente | Manifesto de streaming, se presente |
| `signaturefile` | MPQ | Assinatura dos arquivos (pode ser desabilitada no build) |
| Linha de comando | executável | `-windowed`, `-console`, `-gxoverride`, `-nosound`, `-d3d9`, etc. |

`WOWDECOMP_DISABLE_SIGNATURE_CHECKS=ON` no CMake evita a checagem de assinatura
dos MPQs e dos `.toc.sig`; útil para dados modificados, mas menos fiel ao
original. Ver [../subsistemas/arquivos-mpq.md](../subsistemas/arquivos-mpq.md).

## 8. Encerramento

`BeginCloseGame()` (`Client.cpp`) desfaz a inicialização: IME, tempo, eventos,
console, CVars, comandos, arquivos MPQ abertos, streaming, e exibe uma mensagem
de erro se `s_closeErrorStringId` estiver definido.

## 9. Como testar/validar

1. Compile x64 Release:
   `.\build.ps1` (ver [../guias/build-e-execucao.md](../guias/build-e-execucao.md)).
2. Copie `Data/` para o lado do executável e rode `WowClient64.exe`.
3. Logs esperados em `Logs/`: `cpu.log`, `gx.log` e `SESound.log`.
4. Não deve existir pasta `Errors/` após um encerramento normal.
5. Para forçar o crash logger, use o alvo `WowClient` (ele abre console e
   escreve `WowClient_crash.log`).
6. Para depurar startup sem dados completos, use `-console` e observe as
   mensagens do console.
