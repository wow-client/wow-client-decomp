# Arquitetura geral do cliente

> **Objetivo:** explicar, em alto nível, quais são as peças do cliente, o que
> cada uma faz e como elas se conversam.
>
> **Público:** todos. Não exige conhecer o binário original.
>
> **Leitura relacionada:** [inicializacao.md](inicializacao.md),
> [mapa-de-diretorios.md](mapa-de-diretorios.md),
> [../subsistemas/renderizacao.md](../subsistemas/renderizacao.md).

## 1. O que estamos construindo

O repositório contém uma árvore C++ decompilada do `Wow.exe` 3.3.5a (build
12340). O alvo x64 gera um executável próprio (`WowClient64.exe`, também
chamado de **Waystone** em partes da UI) que:

- abre os MPQs originais do cliente 3.3.5a;
- monta o mundo (terreno, WMO, M2, líquidos, colisão);
- roda a interface em Lua 5.1;
- autentica em um servidor 3.3.5a (auth na porta 3724, world na 8085);
- conversa com o mundo usando os opcodes do protocolo 3.3.5a.

O Win32 continua compilando porque os layouts de struct de 32 bits podem ser
comparados com o binário original, que é PE32 x86. Ele **não** é o alvo de uso:
o executável Win32 inicia mas não abre janela.

## 2. Visão em camadas

```mermaid
flowchart TB
    subgraph EXE["Executável (client/Tools/WowClient)"]
        MAIN["WoW/Source/Client.cpp<br/>CommonMain / InitializeGlobal"]
    end

    subgraph WOW["WoW (regras do jogo e front-end)"]
        GLUE["Glue<br/>login, seleção de reino/personagem"]
        UI["Ui + UIUtil<br/>frames, bindings, eventos"]
        OBJ["Object + ObjectMgrClient<br/>jogador, units, itens, mundo"]
        WORLD["WorldClient<br/>terreno, WMO, colisão, câmera"]
        NET["WowServices + WowSvcs + Net + Battlenet<br/>auth, realm, world, opcodes"]
        DB["DB<br/>DBC/DB2 e tabelas do cliente"]
        GAME["Game + Magic<br/>tempo, nomes, feitiços"]
        SOUNDI["SoundInterface<br/>som do jogo"]
    end

    subgraph ENGINE["Engine (motor reutilizável)"]
        STORM["Storm + BlizzardCore<br/>MPQ, memória, strings, locks, rede"]
        GX["Gx + Gxu + Scrn<br/>device e desenho 2D/3D"]
        M2["Model2<br/>modelos M2"]
        FRAME["Frame + FrameScript + FrameXML + lua-5.1<br/>widgets e scripting"]
        SND["SoundEngine<br/>FMOD Ex / OpenAL / none"]
        OS["Os + Tempest + Services<br/>plataforma, matemática, texturas"]
    end

    subgraph COMMON["WoW/Common"]
        WC["WowTime, AaBsp, TextureCache, ComponentCore"]
    end

    MAIN --> GLUE
    MAIN --> UI
    MAIN --> OBJ
    MAIN --> WORLD
    MAIN --> NET
    MAIN --> DB
    MAIN --> GAME
    MAIN --> SOUNDI
    GLUE --> FRAME
    UI --> FRAME
    OBJ --> WORLD
    WORLD --> GX
    FRAME --> GX
    M2 --> GX
    SND --> SOUNDI
    STORM --> OS
    GX --> OS
    NET --> STORM
    WORLD --> DB
    OBJ --> DB
    OBJ --> COMMON
    WORLD --> COMMON
```

A dependência mais importante: **`WoW/` depende de `Engine/`**, e não o
contrário. `Engine/` é o motor genérico (arquivos, render, UI, som, plataforma);
`WoW/` é o jogo em si (mundo, objetos, rede, regras).

## 3. Responsabilidade de cada grupo

| Grupo | Caminho | Responsabilidade |
|---|---|---|
| Executável | `client/WoW/Source/Client.cpp`, `client/Tools/WowClient/` | Orquestra a inicialização, mantém os handlers de rede e o loop de eventos |
| Glue | `client/WoW/Source/Glue/` | Telas de login, lista de reinos, seleção/criação de personagem |
| World | `client/WoW/Source/WorldClient/` | Terreno ADT, WMO, doodads, líquidos, clima, sombras, colisão BSP, câmera |
| Objetos | `client/WoW/Source/Object/` | Entidades do mundo (`CGObject_C`, unit, player, item…), movimento, combate |
| Rede | `client/WoW/Source/Net/`, `WowServices/`, `WowSvcs/`, `Battlenet/` | Sockets, login SRP6, realm list, world, dispatch de opcodes, Battle.net |
| Interface | `client/WoW/Source/Ui/`, `UIUtil/`, `Engine/Source/Frame*` | Widgets, eventos, Lua, bindings, frames específicos do jogo |
| Dados | `client/WoW/Source/DB/` | DBC/DB2, cache de tabelas, estruturas `Rec/` |
| Som do jogo | `client/WoW/Source/SoundInterface/` | Mapeia eventos de jogo para o motor de som |
| Motor de som | `client/Engine/Source/SoundEngine/` | Backend de áudio e cache de sons |
| Motor gráfico | `client/Engine/Source/Gx/`, `Gxu/`, `Scrn/`, `Model2/` | Device, buffers, texturas, shaders, modelos M2, fontes, tela |
| Arquivos | `client/Engine/Source/Storm/`, `BlizzardCore/` | MPQ, I/O, memória, strings, CRC/MD5/SHA1/RSA/ARC4 |
| Plataforma | `client/Engine/Source/Os/`, `BlizzardCore/Source/System/` | Janela, input, threads, locks, tempo, registro, rede TCP |
| Matemática | `client/Engine/Source/Tempest/` | Vetores, matrizes, planos, frustum, splines |
| Compartilhado | `client/WoW/Common/` | Tempo do jogo, BSP de área, cache de textura, componentes de personagem |
| Ferramentas | `client/Tools/` | Alvo `WowClient` e decodificador de vídeo x64 (`XvidDecoder`) |

## 4. Fluxo de dados em uma sessão

```mermaid
sequenceDiagram
    participant U as Usuário
    participant C as Cliente
    participant A as Auth (3724)
    participant R as Realm
    participant W as World (8085)

    U->>C: abre o executável
    C->>C: WinMain → CommonMain → InitializeGlobal
    C->>C: abre MPQs, Config.wtf, locale
    C->>C: Glue: tela de login
    U->>C: digita conta/senha
    C->>A: SRP6 (AUTH_LOGON_CHALLENGE/PROOF)
    A-->>C: prova do servidor + lista de reinos
    C->>R: seleciona reino
    R-->>C: endereço do worldserver
    C->>W: conexão + AUTH_SESSION + criptografia ARC4
    W-->>C: SMSG_AUTH_CHALLENGE / resposta
    W-->>C: lista de personagens
    U->>C: escolhe personagem
    C->>W: CMSG_PLAYER_LOGIN
    W-->>C: SMSG_LOGIN_VERIFY_WORLD / SMSG_NEW_WORLD
    C->>C: carrega mapa, objetos, UI
```

Detalhes de porta, configuração e o que já foi validado estão em
[../guias/conexao-com-servidor.md](../guias/conexao-com-servidor.md). O fluxo de
inicialização por dentro do código está em [inicializacao.md](inicializacao.md).

## 5. O que sai do build

Definido em `client/Tools/WowClient/CMakeLists.txt` e nos subdiretórios:

| Alvo CMake | x64 | Win32 | Observação |
|---|---|---|---|
| `WowClient` | `WowClient64.exe` | `WowClient32.exe` | Cliente com crash logger (console + `WowClient_crash.log`) |
| `Wow` | `Wow64.exe` | `Wow32.exe` | Mesmo cliente sem o crash logger |
| `XvidDecoder` | `XvidDecoder.dll` | — | Decodificador de vídeo x64 que substitui o `DivxDecoder.dll` 32 bits |
| `wow_tests` | `wow_tests.exe` | — | Suíte GoogleTest, quando `ENABLE_TESTS=ON` |

A saída fica em `client/bin/Win/` no build local. `WOWCLIENT_OUTPUT_OVERRIDE`
permite renomear o executável (usado para gerar `Waystone.exe`).

## 6. Decisões de arquitetura que você vai encontrar

1. **Fidelidade antes de beleza.** O código preserva o comportamento e os
   offsets do original. Refatorações só entram quando não mudam o comportamento
   observável, e são verificadas contra o binário (`// OFFSET:`).
2. **x64 é o alvo; Win32 é instrumento de verificação.** O binário original é
   x86, mas o cliente roda em x64. O Win32 existe para comparar layouts.
3. **Nada proprietário é versionado.** MPQs, DLLs da Blizzard, dados de jogo e
   credenciais ficam fora do repositório (ver `.gitignore`).
4. **O motor é separado do jogo.** Isso permite entender e testar `Engine/`
   sem carregar toda a lógica de `WoW/`.
5. **A documentação é ancorada no código.** Quando um documento antigo
   diverge, ele é marcado como histórico em
   [../referencia/acervo-legado.md](../referencia/acervo-legado.md), não apagado.

## 7. Números de referência

| Métrica | Valor | Fonte |
|---|---:|---|
| Funções portadas (tags `OFFSET` únicas) | 24.515 de 27.157 (90,3%) | `client/README.md` (medição de 2026-10-15) |
| Bytes de código cobertos | 93,2% | `client/README.md` |
| Registros no banco de símbolos | 24.927 | `symbols/wow.dbd` (consulta `py symbols/dbd.py stats`) |
| Opcodes com handler mapeado | 567 linhas | `docs/_rea/opcode-map.tsv` |
| Arquivos de teste | 11 (`wow_tests`) | `client/Tests/` |

As porcentagens medem **quanto do binário tem contraparte no fonte**, não
quanto do jogo funciona. Um número mais conservador de fidelidade, com
denominador diferente, está em
[acervo legado](../referencia/acervo-legado.md)
e em [../11-fidelidade-comportamental.md](../11-fidelidade-comportamental.md).

## 8. Como validar este documento

- Abra `client/CMakeLists.txt` e confira a lista de subdiretórios do build.
- Abra `client/Tools/WowClient/CMakeLists.txt` e confira os alvos e as
  bibliotecas linkadas.
- Rode `Get-ChildItem client/Engine/Source -Directory` e compare com a tabela.
- Para o banco de símbolos: `py symbols/dbd.py stats`.
