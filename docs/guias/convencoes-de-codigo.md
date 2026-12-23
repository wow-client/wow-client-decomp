# Convenções de código

> **Objetivo:** descrever o estilo que a árvore já usa, para que uma mudança nova pareça parte do projeto e continue rastreável ao binário original.
>
> **Público:** contribuidores.
>
> **Leitura relacionada:** [build-e-execucao.md](build-e-execucao.md),
> [../referencia/simbolos-e-wow-dbd.md](../referencia/simbolos-e-wow-dbd.md).

## 1. Princípios

1. **Fidelidade ao original.** O código é uma reconstrução do `Wow.exe`. Uma
   mudança que altera comportamento precisa ser justificada e verificada
   contra o binário.
2. **Rastreabilidade.** Cada função portada mantém o endereço de origem.
3. **Não reformatar o que veio da decompilação.** Mudanças de estilo em massa
   dificultam comparar com o original.
4. **Isolamento de plataforma.** Código específico fica em `Win32/` ou
   `Win64/`; o resto é comum.
5. **Terceiros não se misturam.** `ThirdParty/` e `fmodex/` são bibliotecas
   linkadas da fonte, não código nosso.

## 2. Nomenclatura observada

| Elemento | Padrão | Exemplo |
|---|---|---|
| Classes do jogo/cliente | `CG*` | `CGObject_C`, `CGUnit_C`, `CGWorldFrame` |
| Widgets do engine | `CSimple*` | `CSimpleFrame`, `CSimpleEditBox` |
| Classes "client-side" | sufixo `_C` | `Player_C`, `Item_C`, `Spell_C` |
| Membro de instância | `m_` | `m_sessionKey`, `m_connState` |
| Estático/global de módulo | `s_` | `s_context`, `s_archives` |
| Global exposto | `g_` | `g_theGxDevicePtr`, `g_mapDB` |
| Métodos e funções | PascalCase | `LoadMap`, `ProcessMessage` |
| Structs de record | sufixo `Rec` | `MapRec`, `Cfg_ConfigsRec` |
| Handlers de pacote | `Packet_SMSG_*` | `Packet_SMSG_NEW_WORLD` |
| Bindings Lua | arquivo `*_Scripts.cpp` | `ChatFrame_Scripts.cpp` |
| CVars | arquivo `*_CVar.cpp` | `WorldParam_CVar.cpp` |
| Implementação por arquitetura | pasta `Win32/`/`Win64/` | `Storm/Source/Win64/SLog.cpp` |

## 3. Comentários de rastreabilidade

### `// OFFSET: 0x...`

Marca que a função/bloco veio de um endereço do binário original.

```cpp
// OFFSET: 0x00403D10
static int32_t Packet_SMSG_NEW_WORLD(...)
```

### `// STATIC: 0x...`

Marca uma variável estática/global do binário original.

```cpp
// STATIC: 0x00AB6168
static ARCHIVEINFO s_archives[28] = { ... };
```

### `// VERIFY: <hash> <modo>`

Hash de verificação do corpo portado (`auto` ou `manual`). Serve para checar se
o código continua igual ao validado.

### Comentários de layout

Structs portadas documentam o offset de cada campo em hexadecimal:

```cpp
/* 0004 */ LoginData m_loginData;
/* 0534 */ NETSTATE m_netState;
```

Isso permite comparar o layout com o binário 32 bits.

## 4. Formato dos arquivos

- Codificação UTF-8 (o Sonar está configurado com `sonar.sourceEncoding=UTF-8`).
- Fim de linha e atributos controlados por `.gitattributes`/`.editorconfig`.
- Indentação: siga o arquivo em que está mexendo (a árvore mistura estilos
  herdados). O `.editorconfig` da raiz define o padrão do repositório.
- Cabeçalhos com guarda no padrão do caminho:
  `#ifndef WOW_SOURCE_NET_NETCLIENT_NETCLIENT_H`.
- Includes relativos à raiz do projeto (`"Engine/Source/..."`,
  `"WoW/Source/..."`), porque o `target_include_directories` aponta para
  `client/`.

## 5. C++ e plataforma

- **C++17** (`CMAKE_CXX_STANDARD 17`, obrigatório).
- **Somente Windows** no código atual. `WIN32`, `_WINDOWS`,
  `WIN32_LEAN_AND_MEAN`, `NOMINMAX` e `_CRT_SECURE_NO_WARNINGS` são definidos
  globalmente.
- x64 é o alvo (`WOWDECOMP_ARCH_64`); Win32 define `WOWDECOMP_ARCH_32`,
  `_USE_32BIT_TIME_T` e `/arch:IA32`.
- Warnings em `/W4`, **sem** `/WX`: a base decompilada tem avisos conhecidos.
- Não introduza dependência nova sem registrar no CMake e justificar.

## 6. Testes

- GoogleTest, arquivos `*_tests.cpp` em `client/Tests/`.
- Registre o novo arquivo em `client/Tests/CMakeLists.txt`.
- Nome do teste: `TEST(Modulo, Caso)`.
- Evite teste tautológico (que só verifica um stub); teste comportamento real.
- Para código novo, o objetivo é cobertura; para código decompilado, prefira
  testes que capturem o comportamento observável.

## 7. Commits, branches e PRs

O projeto segue `develop` → `main`:

- `develop`: trabalho em andamento e CI.
- `main`: protegida, recebe o release; o `CHANGELOG.md` é a fonte da versão.
- Branches de trabalho: `feature/...`, `fix/...`; apague após o merge.

Mensagens de commit seguem o padrão do versionamento:

| Prefixo | Efeito no versionamento |
|---|---|
| `feat: ...` | minor |
| `feat!: ...` ou `BREAKING CHANGE:` | major |
| `fix:`, `chore:`, `docs:`, ... | patch |

Antes de abrir PR:

1. o build x64 compila;
2. os testes passam (`.\build.ps1 -Test`);
3. se tocou código decompilado, comparou com o binário e anotou a evidência;
4. a documentação em `docs/` foi atualizada quando aplicável;
5. nenhum segredo, dado de jogo ou artefato de build entrou no diff.

## 8. Coisas que nunca entram no repositório

- `Data/`, MPQs, WDBs, cache do jogo;
- DLLs proprietárias da Blizzard ou de terceiros licenciados;
- `.env`, credenciais, tokens, chaves;
- `build/`, `client/bin/`, `cmake-build-*`;
- arquivos de IDE locais (`.idea/`, `.vscode/`) que não sejam configuração
  compartilhada.

O `.gitignore` da raiz e o `client/.gitignore` já cobrem a maior parte disso.
