# Test Connection sempre falha — investigação

## Sintoma

Em "Realm Settings" → "Test Connection" a UI sempre mostra
`Connection failed. Check the address and port.`, mesmo com o login normal
funcionando contra `10.1.2.16:3724`.

## Causa raiz

Cadeia completa (confirmada em execução instrumentada do cliente):

1. `client/WoW/Source/Client.cpp:1806` chama
   `StormSetOption(10, &option, ...)` com `option = 1`.
   `10` é `STORM_OPTION_ORDERED_PRINTF_ENABLED`, então o cliente usa o
   `vsnoprintf` do Storm para **todo** `SStrPrintf`.
2. Em `client/Engine/Source/Storm/Source/soprintf.cpp` (parser de formato do
   `vsnoprintf`), o caso `'l'` exigia um segundo `l`:
   `if (*curr != 'l') return -1;`. Com `"%lu"` o parser retornava `-1`,
   `vsnoprintf` escrevia uma string vazia e retornava 0.
3. `client/WoW/Source/Glue/RealmConfig.cpp` (`ProbeRealmServer`) fazia
   `SStrPrintf(service, sizeof(service), "%lu", port)`; `service` ficava
   vazio.
4. `getaddrinfo(host, "", ...)` aceita serviço vazio e devolve o endereço
   com **porta 0**.
5. `connect()` para `10.1.2.16:0` falha imediatamente com
   `WSAEADDRNOTAVAIL` (10049), o laço não tem outro candidato e
   `ProbeRealmServer` retorna `-1`.
6. A UI Lua (`InstallOptionsUI`) recebe `ping < 0` e mostra a mensagem de
   falha.

O endereço em si estava correto: o `realmList` é carregado sem aspas
(`CVar::Load` → `SetCommandHandler` tokeniza com `"` como delimitador). O
problema era apenas a formatação da porta.

## Evidências

Log de diagnóstico temporário dentro de `ProbeRealmServer` (cliente Debug
executando, depois removido do código):

Antes da correção:

```
PingRealmServer: address=[10.1.2.16:3724]
ProbeRealmServer: host=[10.1.2.16] port=3724
ProbeRealmServer: service=[] (port=3724)
ProbeRealmServer: WSAStartup=0
ProbeRealmServer: getaddrinfo=0
ProbeRealmServer: candidate family=2 socktype=1 protocol=6 addr=[10.1.2.16]:[0] handle=12216
ProbeRealmServer: connect=-1 error=10049
ProbeRealmServer: result=-1
PingRealmServer: s_realmPing=-1
```

Depois da correção:

```
ProbeRealmServer: service=[3724] (port=3724)
ProbeRealmServer: candidate family=2 socktype=1 protocol=6 addr=[10.1.2.16]:[3724]
ProbeRealmServer: connect=-1 error=10035
ProbeRealmServer: select=1
ProbeRealmServer: getsockopt=0 so_error=0
ProbeRealmServer: result=1
PingRealmServer: s_realmPing=1
```

Teste isolado do `SStrPrintf` com ordered printf ativo (após a correção):

```
%lu  -> [3724]
mixed -> [10.1.2.16:3724:-5]
%lld -> [1234567890123]
%u   -> [8085]
```

Descartado: o valor do CVar estava correto (`10.1.2.16:3724`, sem aspas),
`WSAStartup`/`getaddrinfo` funcionavam, o `select` com timeout e o tratamento
de `WSAEWOULDBLOCK` estavam corretos, e o servidor aceita uma segunda conexão
enquanto a primeira está aberta.

## Correção aplicada

```diff
--- a/client/Engine/Source/Storm/Source/soprintf.cpp
+++ b/client/Engine/Source/Storm/Source/soprintf.cpp
@@ case 'l':
-            if (*curr != 'l') {
-                return -1;
+            // "l" isolado = long 32-bit (tamanho de int no Windows); "ll" = 64-bit.
+            if (*curr == 'l') {
+                curr++;
+                *size = e_longLongSized;
             }
 
-            curr++;
-            *size = e_longLongSized;
             continue;

--- a/client/WoW/Source/Glue/RealmConfig.cpp
+++ b/client/WoW/Source/Glue/RealmConfig.cpp
@@ ProbeRealmServer
     char service[8];
-    SStrPrintf(service, sizeof(service), "%lu", port);
+    // %u, nao %lu: com ordered printf ativo (Client.cpp) o vsnoprintf do Storm
+    // rejeita o modificador 'l' isolado e devolveria uma string vazia aqui,
+    // fazendo getaddrinfo resolver a porta 0 e o connect falhar (WSAEADDRNOTAVAIL).
+    SStrPrintf(service, sizeof(service), "%u", static_cast<uint32_t>(port));
```

- `soprintf.cpp`: `l` isolado passa a ser tratado como inteiro de 32 bits
  (comportamento correto no Windows, onde `long` tem 32 bits) e `ll`
  continua 64 bits com o ajuste para `I64`.
- `RealmConfig.cpp`: passa a usar `%u` com cast para `uint32_t`, que é
  suportado em ambos os caminhos do `SStrPrintf` (`_vsnprintf` e
  `vsnoprintf`), blindando o ponto de chamada.

## Como validar

1. Build: `cmake --build build/clion-msvc-x64 --config Debug --target WowClient --parallel 12`
2. Rodar `client/bin/Win/WowClient64.exe` com diretório de trabalho
   `client/bin/Win`.
3. Abrir Options → "Realm Settings" e clicar "Test Connection" com
   `10.1.2.16:3724`: deve mostrar `Connection successful: N ms`.
4. Regressão do login: autenticar normalmente em `10.1.2.16:3724`.
5. Opcional: `printf_test` (fora do repositório) confirma `%lu`, `%ld`,
   `%lld` e `%u` no caminho ordered printf.
