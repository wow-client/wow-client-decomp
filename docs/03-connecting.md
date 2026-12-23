# Conexão a servidor privado (chave: 10.1.2.16)

> Testado em 2026-12-17 com o cliente x64 compilado de
> `refs/wow-3.3.5-decomp` (`WowClient64.exe`) em `build/smoke-official`.

## Configuração do cliente

Editar `Data/<locale>/realmlist.wtf` (aqui `Data/enUS/realmlist.wtf`):

```
set realmlist 10.1.2.16
```

Opcionalmente, o mesmo endereço em `WTF/Config.wtf`:

```
SET realmList "10.1.2.16"
```

## Servidor

| Item | Valor |
|---|---|
| Endereço | `10.1.2.16` |
| Porta de autenticação | `3724` (TCP, aberta) |
| Porta do worldserver | `8085` (TCP, aberta) |
| Ping | responde |

## Credenciais

- Use uma conta de teste criada no servidor. Conta, senha e token **não** são
  documentados nem versionados.
- A troca de senha é feita no console do worldserver pelo operador do servidor.
- Guia atualizado, sem credenciais:
  [`guias/conexao-com-servidor.md`](guias/conexao-com-servidor.md).

## Evidência do teste

Após digitar as credenciais na tela de login, o processo do cliente
(`WowClient64.exe`, x64) abriu e manteve:

```
10.1.2.16:3724   Established   (autenticação)
10.1.2.16:8085   Established   (worldserver)
```

Também foi observada uma tentativa de conexão a `12.129.222.52:80`
(`SynSent`) — provável checagem externa da Blizzard/patcher, comum mesmo em
servidor privado.

Conclusão: o cliente reconstruído autentica e chega ao worldserver do servidor
privado. Entrada no mundo (personagem carregado) ainda não foi validada.
