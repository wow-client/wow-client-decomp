# Conexão com servidor 3.3.5a

> **Objetivo:** configurar o cliente para falar com o servidor usado nos testes
> e validar a conexão sem expor credenciais.
>
> **Público:** quem vai testar em jogo, e DevOps que precisa confirmar portas.
>
> **Conceitos:** `realmlist`, auth server, world server, sessão.
>
> **Nunca versionado:** contas, senhas, tokens, chaves de sessão.

## 1. Endereço e portas

| Item | Valor usado nos testes |
|---|---|
| Endereço | `10.1.2.16` |
| Auth / logon | `3724/tcp` |
| World | `8085/tcp` |
| Servidor | AzerothCore (servidor privado 3.3.5a) |

O endereço é configurável; o seu servidor pode estar em outro IP ou domínio.
As portas são as padrão do cliente 3.3.5a (auth 3724, world 8085).

## 2. Configurar o cliente

Edite `Data/<locale>/realmlist.wtf` (ex.: `Data/enUS/realmlist.wtf`):

```
set realmlist 10.1.2.16
```

Opcionalmente, o mesmo valor em `WTF/Config.wtf`:

```
SET realmList "10.1.2.16"
```

Se o servidor usa portas não padrão, o 3.3.5a aceita `endereço:porta` no
realmlist. Confirme com o operador do servidor.

Outras configurações relevantes em `Config.wtf`: `gxApi` (renderer),
`locale`, resolução e opções gráficas.

## 3. Contas e credenciais

- A conta é criada **no servidor** (console ou banco de dados do worldserver).
  O cliente só a usa na tela de login.
- Este repositório **não** guarda contas, senhas nem chaves. O `.env` e os dados
  locais ficam fora do versionamento.
- Nunca cole senhas em issues, logs, screenshots ou documentação.
- O SRP6 garante que a senha não trafega em claro; ainda assim, não a
  compartilhe.

## 4. O que acontece ao conectar

```mermaid
sequenceDiagram
    participant C as Cliente (Waystone)
    participant A as Auth 3724
    participant W as World 8085

    C->>A: TCP + autenticação (SRP6)
    A-->>C: sessão + lista de reinos
    C->>W: TCP + AUTH_SESSION
    W-->>C: lista de personagens
    C->>W: login do personagem
    W-->>C: mundo carregado
```

Detalhes de código em
[../subsistemas/rede-e-protocolo.md](../subsistemas/rede-e-protocolo.md).

## 5. Como validar

### 5.1 Rede

```powershell
# portas do servidor
Test-NetConnection 10.1.2.16 -Port 3724
Test-NetConnection 10.1.2.16 -Port 8085

# conexões do cliente depois do login
Get-NetTCPConnection -RemotePort 3724,8085 -ErrorAction SilentlyContinue |
    Select-Object RemoteAddress, RemotePort, State, OwningProcess
```

Esperado após digitar as credenciais: duas conexões `Established`, uma em cada
porta.

### 5.2 Cliente

1. Rode `WowClient64.exe` com `Data/` completo.
2. A tela de login deve aparecer.
3. Autentique com uma conta válida.
4. Selecione o reino.
5. A lista de personagens deve carregar.

### 5.3 Estado conhecido

| Etapa | Status |
|---|---|
| Abrir o cliente e mostrar login | validado |
| TCP estabelecido em 3724 e 8085 | validado (registro em [../03-connecting.md](../03-connecting.md)) |
| Listar reinos/personagens | depende do servidor |
| Entrar no mundo com personagem carregado | **não validado** |

Uma tentativa de conexão externa em `12.129.222.52:80` (`SynSent`) também foi
observada; é uma checagem típica do cliente/patcher da Blizzard e não impede o
servidor privado.

## 6. Problemas comuns

| Sintoma | Causa provável | Solução |
|---|---|---|
| Cliente abre, mas login falha | Conta inexistente/senha errada | Crie/verifique a conta no servidor |
| Não conecta em 3724 | Servidor auth offline ou IP errado | Confira `realmlist.wtf` e o firewall |
| Conecta em 3724 e não em 8085 | Worldserver offline ou porta diferente | Confira o serviço e a porta |
| Loop em "Conectando" / "Autenticando" | Problema de sessão/rede | Veja `docs/_review/realm-connection-investigation.md` |
| Tela preta / crash após selecionar reino | Dados incompletos ou bug de render | Confira MPQs e `Logs/` |

## 7. Segurança

- Use uma conta de teste, nunca uma conta real da Blizzard.
- Não exponha o servidor na internet sem firewall.
- Não commite `Config.wtf`, `realmlist.wtf` com dados pessoais, logs de sessão ou
  capturas de pacotes com credenciais.
- Em capturas (`pcap`), trate a chave de sessão como segredo.
