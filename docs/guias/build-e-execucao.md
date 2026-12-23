# Build e execução

> **Objetivo:** compilar o cliente do zero, entender cada opção e rodá-lo com os dados do jogo.
>
> **Público:** todos que vão compilar; essencial para novos contribuidores.
>
> **Pré-requisitos:** Windows 10/11, Visual Studio 2022 com workload C++,
> CMake, e uma instalação 3.3.5a completa.

## 1. Pré-requisitos

| Item | Necessário para | Observação |
|---|---|---|
| Windows 10/11 | tudo | O `CMakeLists.txt` aborta se o sistema não for Windows |
| Visual Studio 2022 + workload "Desktop development with C++" | compilar | MSVC v143 + Windows SDK |
| CMake 3.21+ | configurar | O projeto declara `cmake_minimum_required(VERSION 3.21)` |
| NASM | só Win32 | O FMOD Ex e o libFLAC têm fontes `.asm`/`.nasm` |
| `DivxDecoder.dll` do cliente 3.3.5a | só Win32 | Copie para `client/ThirdParty/DivxDecoder/` |
| Cliente 3.3.5a (dados `Data/`) | rodar | Não é versionado |
| PowerShell | `build.ps1` | Windows já tem |

> **Nota de consistência:** o `README.md` da raiz e documentos antigos citam
> "CMake 3.10+". O valor real exigido pelo código é **3.21**; use 3.21 ou mais
> novo. O CMake 4.x costuma funcionar para esta árvore, mas third-party antigo
> pode reclamar (é o caso do fork Esteria citado em
> [../02-client-bases.md](../02-client-bases.md)).

## 2. Caminho rápido: `build.ps1`

O script único da raiz é a forma recomendada:

```powershell
# x64 Release, alvo WowClient (padrão)
.\build.ps1

# limpar e reconfigurar
.\build.ps1 -Clean -ConfigureOnly

# Win32 (conferência de layouts)
.\build.ps1 -Arch Win32 -Target Wow

# compilar e rodar os testes
.\build.ps1 -Test
```

Parâmetros (`build.ps1`):

| Parâmetro | Valores | Padrão |
|---|---|---|
| `-Arch` | `x64`, `Win32` | `x64` |
| `-Config` | `Debug`, `Release`, `RelWithDebInfo`, `MinSizeRel` | `Release` |
| `-Target` | qualquer alvo CMake | `WowClient` |
| `-Clean` | remove `build/<Arch>` antes | desligado |
| `-ConfigureOnly` | só configura, não compila | desligado |
| `-Test` | configura com `ENABLE_TESTS=ON`, compila tudo e roda `ctest` | desligado |
| `-CMakePath` | caminho explícito do `cmake.exe` | procura no PATH |

O script procura o CMake no PATH e em locais comuns (winget, `Program Files`,
Visual Studio). Ele usa o gerador `Visual Studio 17 2022`.

## 3. Caminho manual (CMake)

```powershell
# x64 (alvo principal)
cmake -S client -B build/x64 -G "Visual Studio 17 2022" -A x64
cmake --build build/x64 --config Release --target WowClient --parallel

# Win32 (opcional; exige NASM e DivxDecoder.dll)
cmake -S client -B build/win32 -G "Visual Studio 17 2022" -A Win32 -DNASM_EXECUTABLE=<nasm.exe>
cmake --build build/win32 --config Release --target WowClient --parallel

# Testes (x64)
cmake -S client -B build/tests -G "Visual Studio 17 2022" -A x64 -DENABLE_TESTS=ON
cmake --build build/tests --config Debug --target wow_tests --parallel
.\build\tests\Debug\wow_tests.exe
```

Build "in-source" é recusado de propósito; use um diretório separado.

### Presets do CMake

`client/CMakePresets.json` define o preset `clion-msvc-x64` (VS 2022, x64,
`ENABLE_TESTS=ON`, build em `build/clion-msvc-x64`) e presets de build/teste
`wowclient-debug`, `wowclient-release`, `tests-debug`, `tests-release`:

```powershell
cd client
cmake --preset clion-msvc-x64
cmake --build --preset wowclient-release
ctest --preset tests-debug
```

## 4. Opções do CMake

| Opção | Padrão | Efeito |
|---|---|---|
| `ENABLE_TESTS` | `OFF` | Compila `wow_tests` (GoogleTest via FetchContent) |
| `ENABLE_ASAN` | `OFF` | AddressSanitizer no MSVC x64 (Debug/RelWithDebInfo) |
| `WOWDECOMP_DISABLE_SIGNATURE_CHECKS` | `OFF` | Pula MD5/assinatura dos MPQs e `.toc.sig` |
| `WOWCLIENT_CRASH_LOG` | `ON` | Crash logger no alvo `WowClient` |
| `WOWCLIENT_OUTPUT_OVERRIDE` | vazio | Renomeia o executável (ex.: `Waystone`) |
| `WOWDECOMP_AUDIO_BACKEND` | `fmod` | `fmod`, `openal` ou `none` |
| `CMAKE_BUILD_TYPE` | — | No gerador VS, use `--config`; `Coverage` ativa instrumentação |

Exemplo com ASan:

```powershell
cmake -S client -B build/asan -G "Visual Studio 17 2022" -A x64 -DENABLE_ASAN=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/asan --config RelWithDebInfo --target WowClient --parallel
```

## 5. Saída do build

`client/bin/Win/`:

| Arquivo | Quando |
|---|---|
| `WowClient64.exe` | x64, alvo `WowClient` |
| `Wow64.exe` | x64, alvo `Wow` (sem crash logger) |
| `WowClient32.exe` / `Wow32.exe` | Win32 |
| `XvidDecoder.dll` | x64 |
| `wow_tests.exe` | `ENABLE_TESTS=ON` |

## 6. Como rodar

1. Copie a pasta `Data/` de um cliente 3.3.5a para `client/bin/Win/` (ou use a
   pasta de saída onde o executável foi gerado), ficando
   `bin/Win/Data/`.
2. Ajuste `Data/<locale>/realmlist.wtf`:
   ```
   set realmlist <endereço do servidor>
   ```
3. (Opcional) `WTF/Config.wtf` para resolução, `gxApi`, som etc.
4. Execute `WowClient64.exe` (ou `Wow64.exe`).

O cliente procura `Data/` ao lado do executável, no diretório pai e na
instalação registrada (`s_dataDirectories` em `client/WoW/Source/Client.cpp`).

## 7. Windows x64 vs Win32

| | x64 | Win32 |
|---|---|---|
| Papel | Rodar o jogo | Conferir layouts contra o `Wow.exe` |
| Compila | sim | sim (com NASM + DivxDecoder) |
| Abre janela | sim | **não** (inicia e para) |
| Stubs | não precisa | `client/WoW/Source/Win32/Win32Stubs.cpp` |

## 8. Linux

O suporte a Linux **não existe hoje**. O `CMakeLists.txt` faz
`FATAL_ERROR "wowdecomp targets Windows only."` em sistemas não-Windows, e o
código usa APIs Win32 em toda parte (janela, rede, arquivos, threads, áudio).
O documento [../12-substituicao-dlls-proprietarias.md](../12-substituicao-dlls-proprietarias.md)
é um **plano** de substituição de DLLs para permitir builds fora do Windows;
nada dele está implementado. Não prometa build Linux sem antes executar esse
plano.

## 9. Problemas comuns

| Sintoma | Causa provável | Solução |
|---|---|---|
| "In-source builds not allowed" | Configurou no diretório `client/` | Use `-B build/...` |
| "wowdecomp targets Windows only" | Rodou no Linux/WSL | Use Windows |
| Falha de link Win32 com símbolos `LNK1120` | Faltam stubs/implementações Win64-only | Use o fluxo Win32 com os stubs locais; ver [../02-client-bases.md](../02-client-bases.md) |
| "NASM not found" | Win32 sem NASM | Instale ou passe `-DNASM_EXECUTABLE=` |
| "Failed to open archive" | `Data/` ausente/misturado | Use um conjunto completo de uma instalação |
| Crash em `CShaderEffect::SetDefaultShaders` | MPQs base de uma instalação + locale de outra | Não misture conjuntos |
| Login não conecta | `realmlist.wtf` ou servidor offline | Ver [conexao-com-servidor.md](conexao-com-servidor.md) |

## 10. Como validar o build

```powershell
# deve existir e ser PE32+ x64
$exe = 'client/bin/Win/WowClient64.exe'
Test-Path $exe
[IO.File]::ReadAllBytes($exe)[0..1]  # 'MZ'

# testes
.\build.ps1 -Test
```

O workflow de CI faz uma checagem equivalente da assinatura PE e do campo
`machine` (`0x8664`) antes de publicar o artefato; ver
[testes-ci-qualidade.md](testes-ci-qualidade.md).
