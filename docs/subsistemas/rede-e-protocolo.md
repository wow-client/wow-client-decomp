# Rede e protocolo

> **Objetivo:** mostrar como o cliente conecta, autentica e conversa com o
> servidor 3.3.5a, e onde cada camada está no código.
>
> **Público:** desenvolvedores de jogo e de rede.
>
> **Conceitos:** TCP, auth server, realm, world server, opcode, SRP6, ARC4,
> sessão, Warden, Battle.net.
>
> **Segurança:** este documento não contém contas, senhas nem chaves. A
> configuração e o teste de conexão estão em
> [../guias/conexao-com-servidor.md](../guias/conexao-com-servidor.md).

## 1. As camadas

```mermaid
flowchart TB
    UI["Glue / UI<br/>login, realm, personagem"] --> CS["ClientServices<br/>WoW/Source/WowSvcs"]
    CS --> RC["RealmConnection<br/>NetClient do mundo"]
    CS --> LOGIN["GruntLogin + Login<br/>WowServices"]
    LOGIN --> SRP["SRP6_Client<br/>BigInteger, HMAC, SHA1"]
    RC --> NC["NetClient<br/>dispatch de opcodes"]
    NC --> WC["WowConnection<br/>TCP + fila de envio"]
    WC --> WN["WowConnectionNet<br/>workers de socket"]
    WN --> OS["Os/OsTcp + Storm"]
    LOGIN --> WC
    BNET["Battlenet/*<br/>stack BNET"] --> WC
    WARDEN["WardenClient<br/>Game/GameClient"] --> NC
```

## 2. Portas e papéis

| Serviço | Porta padrão | O que faz |
|---|---:|---|
| Auth / logon | `3724` | Autenticação da conta, SRP6, lista de reinos |
| World | `8085` | Entrada no reino, lista de personagens, mundo, opcodes |

O endereço vem de `Data/<locale>/realmlist.wtf`
(`set realmlist <endereço>`) e/ou de `SET realmList "..."` no `Config.wtf`.
O servidor usado nos testes é descrito em
[../guias/conexao-com-servidor.md](../guias/conexao-com-servidor.md).

## 3. Fluxo de autenticação

```mermaid
sequenceDiagram
    participant C as Cliente
    participant A as Auth (3724)
    participant R as Realm
    participant W as World (8085)

    C->>A: conexão TCP
    C->>A: AUTH_LOGON_CHALLENGE (conta, versão, build 12340)
    A-->>C: salt, chave pública do servidor, gerador, primo
    C->>C: SRP6_Client::CalculateProof
    C->>A: AUTH_LOGON_PROOF
    A-->>C: prova do servidor + chave de sessão
    C->>A: pedido da lista de reinos
    A-->>C: lista de reinos (nome, endereço, tipo)
    C->>R: conexão ao reino escolhido
    R-->>C: endereço do worldserver
    C->>W: conexão world + AUTH_SESSION
    W-->>C: desafio de autenticação
    C->>W: prova (chave de sessão), ativa ARC4
    W-->>C: lista de personagens
    C->>W: CMSG_PLAYER_LOGIN
    W-->>C: SMSG_LOGIN_VERIFY_WORLD / SMSG_NEW_WORLD
```

O SRP6 (Secure Remote Password) faz com que a **senha nunca trafegue**: o
cliente prova que a conhece sem enviá-la. A chave de sessão resultante é usada
na conexão do mundo, que passa a cifrar o tráfego com **ARC4** (`SARC4Key`,
`WowConnection::SetEncryptionKey`).

## 4. Arquivos-chave

| Caminho | Papel |
|---|---|
| `client/WoW/Source/WowServices/WowConnection.cpp/.h` | Conexão TCP, buffer de leitura/escrita, fila de envio, criptografia |
| `WowServices/WowConnectionNet.cpp/.h` | Pool de workers de socket (até 32) |
| `WowServices/Login.cpp/.h` | Estado do login e callbacks do servidor de auth |
| `WowServices/Grunt.cpp/.h`, `GruntLogin.cpp/.h` | Protocolo de login (pacotes, estados, PIN/matriz/token) |
| `WowServices/SRP6_Client.cpp/.h` | SRP6 do cliente |
| `WowServices/BigInteger.cpp`, `HMAC.cpp`, `SRP6_Random.cpp` | Primitivas criptográficas |
| `WowServices/RealmConnection.cpp/.h` | Conexão ao reino, lista de personagens, `CHARACTER_INFO` |
| `WowServices/WDataStore.cpp`, `TSFixedArray.cpp`, `PatchFiles.cpp` | Estruturas auxiliares e patch |
| `client/WoW/Source/Net/NetClient/NetClient.cpp/.h` | Fila de eventos, tabela de handlers, envio/recebimento |
| `client/WoW/Source/WowSvcs/WowSvcsClient/ClientServices.cpp/.h` | Fachada de serviços do cliente (login, personagem, conexão) |
| `client/WoW/Source/Battlenet/*` | Protocolo Battle.net (`BattlenetProtocol*`, `BattlenetMap`) |
| `client/WoW/Source/Game/GameClient/Win64/WardenClient.cpp` | Anti-cheat Warden |
| `client/WoW/Source/Glue/RealmList.cpp`, `RealmConfig.cpp` | UI de reinos |

A tabela de handlers do mundo fica em `NetClient`:
`m_handlers[1311]` e `m_handlerParams[1311]` (`NetClient.h`). Cada opcode
registrado ocupa um índice.

## 5. Opcodes

- `ClientServices::SetMessageHandler(opcode, handler, param)` registra um
  handler. Em `client/WoW/Source/Client.cpp`, por exemplo:
  `SMSG_NOTIFICATION`, `SMSG_PLAYED_TIME`, `SMSG_NEW_WORLD`,
  `SMSG_TRANSFER_PENDING`, `SMSG_TRANSFER_ABORTED`,
  `SMSG_LOGIN_VERIFY_WORLD` e `SMSG_KICK_REASON`.
- `NetClient::ProcessMessage()` despacha a mensagem para o handler do opcode.
- O cliente também **envia** opcodes: `ClientServices::Send2(&msg)`, ou o
  caminho usado por `MSG_MOVE_WORLDPORT_ACK` em `LoadNewWorld`.

Artefatos de análise com os opcodes do binário:

| Arquivo | Conteúdo |
|---|---|
| `docs/_rea/opcode-map.tsv` | 567 linhas `opcode → id → função` |
| `docs/_rea/opcode-registrations.txt` | Registros de handlers vistos no binário |
| `docs/_rea/function-index.tsv` | Índice de funções por endereço |

Os opcodes `CMSG_*` são do cliente para o servidor; `SMSG_*` do servidor para o
cliente. Os nomes de opcode usados no código vêm dos headers gerados do
protocolo.

## 6. Identidade enviada ao servidor

O cliente se apresenta como 3.3.5a build 12340:

- `GAME_BUILD 12340` em `client/GameVersion.h`;
- versão 3.3.5 e data de build também em `GameVersion.h`;
- fourCC de plataforma `"Win"` no auth;
- addons e checksums são enviados no handshake.

O documento [../11-fidelidade-comportamental.md](../11-fidelidade-comportamental.md)
discute o que um servidor consegue distinguir entre este cliente e o
`Wow.exe` original.

## 7. Warden e Battle.net

- **Warden** é o anti-cheat da Blizzard. O cliente possui o código de
  processamento (`WardenClient`) e a estrutura de resposta. Ele é chamado no
  evento de poll (`PollNet`, em `Client.cpp`).
- **Battle.net (BNET):** o branch do binário original é de Battle.net
  (`wow-patch-3_3_5_A-BNet`), e o cliente tem uma pilha própria em
  `client/WoW/Source/Battlenet/`. Em um servidor privado clássico, o caminho
  usado costuma ser o de realm/world tradicional.

## 8. Como testar/validar

1. Configure `Data/<locale>/realmlist.wtf` com o endereço do servidor.
2. Rode o cliente e observe as conexões TCP:

```powershell
Get-NetTCPConnection -RemotePort 3724,8085 -ErrorAction SilentlyContinue |
    Select-Object RemoteAddress, RemotePort, State, OwningProcess
```

3. O esperado, após o login, é `Established` nas portas 3724 e 8085 (foi o
   resultado registrado em [../03-connecting.md](../03-connecting.md)).
4. **O que ainda não foi validado:** entrar no mundo com um personagem
   carregado. Não trate "conectou" como "jogou".
5. Para investigar problemas de reino/conexão, veja
   `docs/_review/realm-connection-investigation.md`.
6. Testes automatizados de rede: `client/Tests/Net_tests.cpp` e
   `WowServices_tests.cpp` (rodam sem servidor real, via `wow_tests`).
