# Mapa de diretórios

> **Objetivo:** dizer o que existe em cada pasta, quantos arquivos ela tem e
> onde procurar quando você precisa de algo.
>
> **Público:** novos contribuidores.
>
> **Como ler as contagens:** são arquivos (headers + fontes) medidos no
> working tree em 2026-12-22. Elas envelhecem; o comando para reconferir está
> no fim.

## 1. Raiz do repositório

| Caminho | O que é | Observação |
|---|---|---|
| `client/` | A árvore C++ do cliente (código, testes, ferramentas) | Onde está 99% do trabalho |
| `docs/` | Documentação, artefatos `_rea/` e `_review/` | Comece por [../README.md](../README.md) |
| `symbols/` | `wow.dbd` (banco de símbolos) e `dbd.py` | Ver [../referencia/simbolos-e-wow-dbd.md](../referencia/simbolos-e-wow-dbd.md) |
| `decomp/` | Cache de pseudocódigo decompilado do binário, uma função por arquivo | ~27.732 arquivos `.c` nomeados por endereço + `decompile-index.json` |
| `refs/` | Clones de referência e a instalação original | **Não versionar**: contém MPQs, DLLs e binários da Blizzard |
| `agents/` | Personas/prompts de agentes (CEO, CTO, QA, Security…) | Texto de processo |
| `scripts/` | Scripts auxiliares de CI/proteção de branch | Configuração de repositório |
| `tools/` | `fidelity_report.py` e `next-version.sh` | Métricas e versionamento |
| `.github/` | Workflows e template de issue | CI/CD |
| `build/`, `client/bin/`, `client/cmake-build-debug/` | Saídas de build | Ignorados pelo git |

`README.md`, `CHANGELOG.md`, `MANIFEST.md`, `sonar-project.properties`,
`build.ps1` e `logo-extended.webp` ficam na raiz.

## 2. `client/`

| Caminho | Conteúdo |
|---|---|
| `CMakeLists.txt` | Projeto raiz do build, opções e lista de subdiretórios |
| `CMakePresets.json` | Preset `clion-msvc-x64` (VS 2022, x64, testes ligados) |
| `GameVersion.h` | Versão e build: 3.3.5, build 12340 |
| `README.md` | README herdado da base de decompilação (em inglês) |
| `cmake/` | `GenerateWaystoneVersion.cmake` (gera `WaystoneVersion.h`) |
| `Engine/` | Motor: 25 módulos em `Engine/Source/` |
| `WoW/` | Jogo: 21 módulos em `WoW/Source/` + `WoW/Common/` |
| `Tools/` | `WowClient` (executável) e `XvidDecoder` (DLL de vídeo) |
| `Tests/` | Suíte GoogleTest (`wow_tests`) |
| `ThirdParty/` | Bibliotecas linkadas da fonte: `zlib`, `bzip2`, `lzma`, `pcre`, `expat`, `freetype`, `xvidcore`, `lgLcd`, `nvapi`, `DivxDecoder` |
| `bin/` | Saída dos executáveis (`bin/Win/`) |

### 2.1 `client/Engine/Source/` por módulo

Contagem = arquivos (headers + fontes).

| Módulo | Arquivos | Para que serve |
|---|---:|---|
| `Storm` | 65 | Camada Storm: memória, strings, erros/logs, locks, threads, arquivos, CRC/MD5/SHA1/RSA/ARC4 |
| `BlizzardCore` | 139 | SFile/Mopaq (MPQ), I/O units, streaming, sistema (threads, lock, tempo, URL, unicode) |
| `BLPFile` | 4 | Decodificação de texturas BLP |
| `Base` | 41 | Containers proprietários (`CDataStore`, `TSHashTable`…), `RCString`, `FileCache`, `CmdLine` |
| `Gx` | 51 | Abstração gráfica e backends D3D9, D3D9Ex e OpenGL |
| `Gxu` | 23 | Camada 2D/fontes sobre o Gx |
| `Frame` | 113 | Widgets de UI (`CSimpleFrame`, botão, edit box, animações…) |
| `FrameScript` | 7 | Integração Lua e objetos de script |
| `FrameXML` | 7 | Parser de XML e carregamento de templates |
| `lua-5.1` | 57 | Lua 5.1.1 vendorizada |
| `Model2` | 18 | Renderização de modelos M2 (personagem, criaturas) |
| `SoundEngine` | 470 | Motor de som + SDK FMOD Ex vendorizado |
| `Os`, `Services`, `Tempest` | 68 + 32 + 58 | Plataforma Windows, texturas/perfil/partículas, matemática |
| `ComSat`, `ConsoleBase`, `Event`, `FFX`, `Images`, `jpeg`, `pcre`, `Scrn`, `ShaderEffect`, `SteelseriesMouse` | vários | Voz (ComSat), console/CVars, loop de eventos, efeitos, imagens, JPEG, regex, tela, shaders, mouse |

### 2.2 `client/WoW/Source/` por módulo

| Módulo | Arquivos | Para que serve |
|---|---:|---|
| `Object` | 183 | Entidades do mundo, movimento, combate, itens, auras |
| `Ui` | 307 | Frames específicos do jogo + bindings Lua |
| `WorldClient` | 115 | Terreno, WMO, líquidos, clima, sombras, colisão, câmera |
| `Game` | 66 | Tempo de jogo, nomes, violência, geração de nomes |
| `Glue` | 37 | Login, seleção de reino/personagem, criação de personagem |
| `WowServices` | 36 | Conexão TCP, login, SRP6, HMAC, realm, patch files |
| `UIUtil` | 37 | Câmera, input, smart screen rect, addons banidos |
| `Battlenet` | 33 | Protocolo Battle.net (BNET) e UI associada |
| `SoundInterface` | 28 | Mapeia eventos do jogo para o som |
| `WowSvcs` | 21 | `ClientServices`, listas de amigos, dados de conta |
| `Magic` | 18 | Feitiços e lançamento de feitiços |
| `LiquidSystem` | 14 | Líquidos (água, lava, lama) |
| `ObjectMgrClient` | 8 | Gerenciador de objetos no cliente |
| `ObjectAlloc` | 8 | Alocadores/heaps do cliente |
| `Net` | 7 | `NetClient` e fila de eventos de rede |
| `Console`, `ConsoleDevice` | 4 + 7 | Console do jogo e dispositivos de saída |
| `Minigame` | 3 | Minijogos |
| `Win32`, `Win64` | 2 + 2 | `WinMain` e stubs por arquitetura |
| Arquivos na raiz | 8 | `Client.cpp`, `Client_Console.cpp`, `Client_CVar.cpp`, `Hardware`, `LoadingScreen`… |

`client/WoW/Common/`: `WowTime`, `AaBsp`, `TextureCache` e `ComponentCore`
(componentes de personagem) compartilhados.

### 2.3 `client/Tools/`

| Caminho | Conteúdo |
|---|---|
| `WowClient/CMakeLists.txt` | Define o executável `WowClient` e o que ele linka |
| `WowClient/crash_log.cpp` | Crash logger opcional (`WOWCLIENT_CRASH_LOG`) |
| `XvidDecoder/XvidDecoder.cpp` | DLL de decodificação de vídeo para x64 |
| `XvidDecoder/XvidDecoder.def` | Exportações da DLL |

## 3. `docs/`

| Caminho | Conteúdo |
|---|---|
| `README.md` | Índice e trilhas de leitura |
| `arquitetura/` | Visão geral, inicialização, este mapa |
| `subsistemas/` | Um documento por subsistema |
| `guias/` | Build, conexão, CI/qualidade, convenções |
| `referencia/` | Glossário, banco de símbolos, acervo legado |
| `_rea/` | Saída da análise: `function-index.tsv`, `opcode-map.tsv`, `opcode-registrations.txt`, `rtti-clean.txt`, `source-paths.txt`, `pe-*.json`, `decompile-manifest.json` |
| `_review/` | Achados de revisão e auditorias (`rendering-artifacts-audit.md`, `realm-connection-investigation.md`) |
| `_strings_all.txt` | 25.773 strings ASCII do binário original |
| arquivos `NN-*.md` e `*_STATUS.md` | Documentação legada (ver [../referencia/acervo-legado.md](../referencia/acervo-legado.md)) |

## 4. `symbols/` e `decomp/`

- `symbols/wow.dbd`: um objeto JSON por linha, indexado pelo endereço
  original. Hoje tem 24.927 entradas (24.823 `ported`, 76 `crt_stl`, 13
  `blocked`, 8 `needs_review`, 6 `duplicate`, 1 `crt_static_init`).
- `symbols/dbd.py`: `lookup`, `record`, `stats`, `check`.
- `decomp/functions/*.c`: pseudocódigo por endereço (ex.: `0x401000.c`). Serve
  para portar funções sem abrir o Ghidra.
- `decomp/decompile-index.json`: índice grande (mais de 100 MB) com metadados
  do processo.

## 5. Convenções de nome que ajudam a navegar

| Padrão | Significado | Exemplo |
|---|---|---|
| `Foo.cpp` / `Foo.h` | Implementação e declaração do mesmo componente | `Map.cpp` / `Map.h` |
| `Foo_Scripts.cpp` | Bindings Lua expostos para `Foo` | `ChatFrame_Scripts.cpp` |
| `Foo_CVar.cpp` | CVars/console de `Foo` | `WorldParam_CVar.cpp` |
| `Win32/`, `Win64/` | Implementação específica de arquitetura | `Storm/Source/Win64/SLog.cpp` |
| `CG*` | Classe do cliente/jogo (herdada do original) | `CGObject_C`, `CGUnit_C` |
| `CSimple*` | Widget de UI do engine | `CSimpleFrame`, `CSimpleEditBox` |
| `_C` no fim | Classe "client-side" do jogo | `Player_C`, `Item_C` |
| `m_` | Membro de instância | `m_sessionKey` |
| `s_`, `g_` | Global estático / global do módulo | `s_context`, `g_theGxDevicePtr` |

## 6. Como reconferir as contagens

```powershell
# arquivos por módulo do Engine
Get-ChildItem client/Engine/Source -Directory | ForEach-Object {
    "$($_.Name): $((Get-ChildItem $_.FullName -Recurse -File).Count)"
}

# entradas do banco de símbolos
py symbols/dbd.py stats

# todas as pastas de primeiro nível do repositório
Get-ChildItem -Directory -Force | Select-Object Name
```

## 7. Regras de ouro

- **Nunca** commite `refs/`, MPQs, DLLs proprietárias, `Data/`, builds, `.env`
  ou credenciais.
- `client/bin/` e `build/` são saída; não edite à mão.
- Se for adicionar um módulo novo ao build, registre-o em
  `client/CMakeLists.txt` e documente aqui.
