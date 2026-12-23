# Glossário

> **Objetivo:** reunir os termos do mundo WoW e os termos internos do projeto em
> definições curtas, com onde encontrá-los.
>
> **Público:** iniciantes e especialistas que precisam alinhar vocabulário.
>
> **Como usar:** procure por termo; as colunas "onde" apontam para código ou
> documentos.

## 1. Versão e identidade

| Termo | Significado |
|---|---|
| **3.3.5a** | Versão do cliente (Wrath of the Lich King), também chamada de 335a |
| **Build 12340** | Número de build do executável (`GAME_BUILD` em `client/GameVersion.h`) |
| **Wow.exe** | Binário original de 32 bits (PE32 x86), base da decompilação |
| **Waystone** | Nome usado internamente para o nosso executável/launcher (aparece na UI e em `WaystoneVersion.h`) |
| **Decompilação** | Reconstrução do código C++ a partir do binário |
| **Upstream** | Projeto original `SatyPardus/wowdecomp`, hoje descontinuado |

## 2. Marcadores do código

| Termo | Significado |
|---|---|
| `// OFFSET:` | Endereço de origem de uma função/bloco no binário |
| `// STATIC:` | Endereço de uma variável estática/global original |
| `// VERIFY:` | Hash de verificação do corpo portado |
| `/* 0000 */` | Offset do campo dentro da struct |
| **`_C`** | Sufixo de classes client-side do jogo (`Player_C`) |
| **`m_` / `s_` / `g_`** | Membro / estático / global |

## 3. Arquivos e dados

| Termo | Significado |
|---|---|
| **MPQ** | Formato de arquivo da Blizzard; contêiner dos dados do jogo |
| **SFile** | Camada de arquivo virtual que resolve nomes entre MPQs |
| **Mopaq** | Biblioteca interna de MPQ (`BlizzardCore/.../Mopaq`) |
| **DBC/DB2** | Tabelas binárias de dados do jogo (`Map.dbc`, `Spell.dbc`...) |
| **WDB** | Cache de dados gravável do cliente (pastas `Cache/WDB`) |
| **BLP** | Formato de textura da Blizzard |
| **M2/MDX** | Formato de modelo animado (personagens, criaturas) |
| **WMO** | World Model Object: construções grandes (casas, masmorras) |
| **ADT** | Tile de terreno do mapa |
| **WDT** | Arquivo que descreve quais tiles um mapa usa |
| **MPQ de locale** | MPQ específico de idioma (`locale-enUS.MPQ`) |
| **`Data/`** | Pasta com os MPQs do cliente 3.3.5a |
| **`realmlist.wtf`** | Arquivo com o endereço do servidor |
| **`Config.wtf`** | Arquivo de CVars/configurações do cliente |

## 4. Gráficos

| Termo | Significado |
|---|---|
| **Gx** | Camada de abstração gráfica (`Engine/Source/Gx`) |
| **Gxu** | Camada 2D/fontes sobre o Gx |
| **Device** | Objeto que representa o backend gráfico (`CGxDevice`) |
| **D3D9 / D3D9Ex** | Direct3D 9 e variante Ex |
| **OpenGL** | Backend alternativo |
| **Batch / draw call** | Agrupamento de geometria e chamada à GPU |
| **Shader** | Programa que roda na GPU |
| **M2Scene** | Cena que desenha modelos M2 |
| **Terrain chunk** | Pedaço do terreno ADT |
| **Doodad** | Objeto decorativo/instância de modelo no mapa |
| **Frustum** | Volume de visão usado para descartar o que está fora da tela |

## 5. Interface

| Termo | Significado |
|---|---|
| **Frame** | Elemento de UI (`CSimpleFrame` e derivados) |
| **FrameXML** | Sistema de layout em XML |
| **FrameScript** | Integração entre C++ e Lua |
| **Binding** | Função C++ exposta ao Lua (`*_Scripts.cpp`) |
| **Template** | Definição reutilizável de frame em XML |
| **Taint** | Código que veio de addon e não é confiável para frames seguros |
| **Glue** | Telas fora do mundo: login, reinos, personagem |
| **Addon** | Modificação de UI em `Interface/AddOns` |
| **`.toc`** | Manifesto de um addon |
| **`.toc.sig`** | Assinatura do `.toc` verificada pelo cliente |

## 6. Rede

| Termo | Significado |
|---|---|
| **Auth server** | Servidor de autenticação (porta 3724) |
| **Realm** | Servidor de reino; aponta para o worldserver |
| **World server** | Servidor do mundo (porta 8085) |
| **SRP6** | Protocolo de autenticação que prova a senha sem enviá-la |
| **ARC4** | Cifra usada na conexão do mundo após o handshake |
| **Sessão / session key** | Chave derivada do login e usada no mundo |
| **Opcode** | Identificador de uma mensagem do protocolo |
| **CMSG / SMSG** | Mensagem do cliente para o servidor / do servidor para o cliente |
| **Handler** | Função que processa um opcode |
| **Warden** | Anti-cheat da Blizzard |
| **BNET / Battle.net** | Protocolo/plataforma Battle.net presente no cliente |
| **FourCC "Win"** | Identificador de plataforma enviado no auth |

## 7. Jogo e mundo

| Termo | Significado |
|---|---|
| **GUID / WOWGUID** | Identificador de 64 bits de uma entidade |
| **Update fields** | Campos que o servidor envia e o cliente sincroniza |
| **ClntObjMgr** | Gerenciador de objetos do cliente |
| **Unit / Player** | Entidades do mundo e o jogador |
| **Aura** | Efeito aplicado a uma unit |
| **Spell** | Feitiço/habilidade |
| **WMO** | Objeto de mundo estático (ver Gráficos) |
| **BSP** | Árvore de partição espacial usada na colisão/consulta |
| **Barrier** | Estrutura de colisão estática do mapa |
| **Chunk** | Pedaço de terreno |
| **Liquid** | Água/lava/lama |
| **Zone / Area** | Região do mapa e seu ID |
| **Taxi / taxi path** | Voo entre pontos |
| **Map.dbc** | Tabela que liga zoneID ao diretório do mapa |

## 8. Processo e ferramentas

| Termo | Significado |
|---|---|
| **REA** | Ferramentas de engenharia reversa usadas na análise do binário |
| **Ghidra / IDA** | Desassembladores/decompiladores usados como referência |
| **`symbols/wow.dbd`** | Banco de símbolos do projeto (JSON Lines) |
| **`dbd.py`** | Utilitário do banco (`lookup`, `record`, `stats`, `check`) |
| **`decomp/functions/`** | Cache de pseudocódigo, um arquivo por endereço |
| **`_rea/`** | Artefatos da análise do binário em `docs/` |
| **`_review/`** | Achados de revisão e auditorias |
| **CVar** | Variável de console do cliente |
| **SonarQube** | Plataforma de análise de qualidade usada no CI |
| **GoogleTest** | Framework de testes usado em `client/Tests` |
| **CTest** | Runner de testes do CMake |
| **Quality gate** | Critério que bloqueia o merge por qualidade |
