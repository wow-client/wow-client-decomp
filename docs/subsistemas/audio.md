# Áudio

> **Objetivo:** explicar como o som do jogo chega ao backend de áudio e onde
> cada parte está implementada.
>
> **Público:** desenvolvedores de engine.
>
> **Conceitos:** backend de áudio, FMOD Ex, OpenAL, DSP, 3D sound, reverb,
> voice chat.

## 1. Camadas

```mermaid
flowchart TB
    JOGO["Eventos do jogo<br/>SoundInterface2*"] --> SE["SoundEngine<br/>API de alto nível"]
    SE --> CACHE["SoundCache<br/>sons carregados"]
    SE --> AB["AudioBackend<br/>interface"]
    AB --> FMOD["AudioBackendFmod<br/>FMOD Ex"]
    AB --> OAL["AudioBackendOpenAL<br/>OpenAL"]
    AB --> NONE["backend none<br/>sem áudio"]
    FMOD --> SDK["fmodex vendorizado<br/>Engine/Source/SoundEngine/fmodex"]
    OAL --> OALSDK["OpenAL (SDK/OpenAL Soft)"]
    VOICE["ComSat<br/>voice chat"] --> SE
    MPQ["MPQ<br/>sound.MPQ / speech.MPQ"] --> CACHE
```

## 2. Backends

O `client/Engine/Source/SoundEngine/CMakeLists.txt` define:

```cmake
set(WOWDECOMP_AUDIO_BACKEND "fmod" CACHE STRING "Audio backend: fmod, openal or none")
```

| Valor | O que faz |
|---|---|
| `fmod` (padrão) | Compila e linka o **FMOD Ex** vendorizado em `SoundEngine/fmodex` |
| `openal` | Define `WOWDECOMP_AUDIO_OPENAL=1`, inclui o SDK OpenAL vendorizado e procura `OpenAL`/`openal32` |
| `none` | Define `WOWDECOMP_AUDIO_NONE=1`; útil para builds sem áudio |

O plano de trocar FMOD por alternativas abertas está em
[../12-substituicao-dlls-proprietarias.md](../12-substituicao-dlls-proprietarias.md).
O backend é selecionável, mas o padrão e o mais fiel ao original é o FMOD.

## 3. Arquivos-chave

| Caminho | Papel |
|---|---|
| `client/Engine/Source/SoundEngine/AudioBackend.h` | Interface comum dos backends |
| `SoundEngine/AudioBackendFmod.cpp` | Implementação FMOD Ex |
| `SoundEngine/AudioBackendOpenAL.cpp` | Implementação OpenAL |
| `SoundEngine/SoundEngine.cpp/.h` | Sistema de som, canais, DSP, 3D |
| `SoundEngine/SoundCache.cpp/.h` | Cache de sons decodificados |
| `SoundEngine/fmodex/` | SDK FMOD Ex vendorizado (código de terceiros) |
| `client/WoW/Source/SoundInterface/SoundInterface2.cpp/.h` | Fachada do som do jogo (`SI2`) |
| `SoundInterface/SoundInterface2DSP.cpp` | Cadeia de DSP |
| `SoundInterface/SoundInterface2Reverb.cpp` | Reverb/ambientes |
| `SoundInterface/SoundInterface2ZoneSounds.cpp` | Sons por área |
| `SoundInterface/SoundInterface2Footsteps.cpp` | Passos |
| `SoundInterface/SoundInterface2Combat.cpp` | Combate |
| `SoundInterface/SoundInterface2VoiceChat.cpp` | Voz |
| `SoundInterface/SoundInterface2_CVar.cpp` | CVars de som |
| `client/Engine/Source/ComSat/*` | Captura/reprodução de voz |
| `client/Engine/Source/BlizzardCore/OggDecompress.cpp` | Decodificação Ogg (usada em modo trial) |

## 4. Inicialização

No startup, `InitializeClient()` chama `SI2::Init(0)`
(`client/WoW/Source/Client.cpp`). Ao entrar no mundo,
`ClientInitializeGame()` chama `SI2::InitZoneSoundsHandler()` e
`SI2::InitZoneIntros()`. O encerramento passa por `SI2::ShutDown(0)` em
`WowClientDestroy()`.

## 5. Formatos e fontes de áudio

- MP3 e OGG (música, ambiência e falas), WAV (efeitos), além de formatos
  internos do FMOD.
- Os arquivos vêm de `sound.MPQ`, `speech.MPQ` e dos MPQs de locale
  (`speech-<locale>.MPQ`, `expansion-speech.MPQ`, `lichking-speech.MPQ`).
- Música e sons de zona são carregados do MPQ pelo SFile.

## 6. Como testar/validar

1. Compile e rode com `Data/` completo.
2. `Logs/SESound.log` é gerado na inicialização do som.
3. No jogo, teste música de login, efeitos de UI e som ambiente.
4. Para comparar backends:
   ```powershell
   cmake -S client -B build/x64-openal -G "Visual Studio 17 2022" -A x64 -DWOWDECOMP_AUDIO_BACKEND=openal
   cmake --build build/x64-openal --config Release --target WowClient --parallel
   ```
5. Para isolar problemas de áudio, rode com `-nosound` (argumento registrado
   em `s_wowArgList`) e veja se o crash some.
6. Testes automatizados: `client/Tests/WowSvcs_tests.cpp` e
   `WowServices_tests.cpp` cobrem partes de dados/estruturas; o backend de áudio
   em si é validado em execução.
