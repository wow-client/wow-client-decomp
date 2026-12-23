# Banco de símbolos (`symbols/wow.dbd`) e artefatos de análise

> **Objetivo:** explicar o banco de símbolos do projeto, o formato de cada
> registro e como consultá-lo antes de analisar uma função.
>
> **Público:** desenvolvedores de engine e pesquisadores de engenharia reversa.
>
> **Pré-requisito:** Python 3 para o `dbd.py`.

## 1. O que é

`symbols/wow.dbd` é um arquivo de **JSON Lines**: cada linha é um objeto JSON
independente, indexado pelo endereço original no `Wow.exe`. Hoje tem
**24.927 entradas** e cerca de 7,2 MB.

O `symbols/dbd.py` é o utilitário oficial para consultar e registrar:

```powershell
py symbols/dbd.py lookup 0x792300
py symbols/dbd.py stats
py symbols/dbd.py check
py symbols/dbd.py record '{"addr":"0x792300","name":"...","status":"ported","evidence":"...","session":"2026-12-21"}'
```

## 2. Formato de um registro

O `dbd.py` exige (`REQUIRED`) os campos:

| Campo | Tipo | Obrigatório | Significado |
|---|---|---|---|
| `addr` | string `0xHEX` | sim | Endereço original |
| `name` | string | sim | Nome (real ou inferido) da função |
| `status` | string | sim | Veredito da análise (ver abaixo) |
| `evidence` | string | sim | Por que esse veredito foi dado |
| `session` | string | sim | Data/sessão da análise |

Opcionais:

| Campo | Significado |
|---|---|
| `class` | Classe C++ à qual a função pertence |
| `file` | Caminho do fonte onde ela foi portada |
| `kind` | Tipo (ex.: `destructor`, `fragment`, `inline_copy`, `helper`, `backfill`) |
| `struct` | Struct usada para conferir layout |
| `fields` | Mapa `offset → nome do campo` |
| `calls` | Lista de endereços chamados |

Exemplo real (resumido):

```json
{"addr":"0x792300","name":"CBarrier::~CBarrier()","class":"CBarrier",
 "file":"client/WoW/Source/WorldClient/Barrier.cpp","status":"ported",
 "kind":"destructor","struct":"CBarrier (0x50 bytes)",
 "fields":{"0x0C":"m_verts.m_data","0x1C":"m_contacts.m_data",
           "0x2C":"m_chunks.m_data","0x3C":"m_groups.m_data"},
 "calls":["0x76E5A0"],"evidence":"libera os quatro TSGrowableArray...",
 "session":"2026-12-21"}
```

## 3. Status

Definidos em `dbd.py`:

| Status | Significado |
|---|---|
| `ported` | A função foi portada para o fonte |
| `duplicate` | O endereço é fragmento/duplicata de algo já portado |
| `crt_stl` | Código gerado pela CRT/STL do compilador; não portar |
| `crt_static_init` | Inicialização estática gerada pelo compilador |
| `thunk` | Thunk de import/chamada indireta |
| `blocked` | Não foi possível reconstruir com segurança (ex.: `unaff_EBP`, jumptable perdida) |
| `needs_review` | Portado ou analisado, mas precisa de revisão humana |

Distribuição atual (`py symbols/dbd.py stats`):

| Status | Entradas |
|---|---:|
| `ported` | 24.823 |
| `crt_stl` | 76 |
| `blocked` | 13 |
| `needs_review` | 8 |
| `duplicate` | 6 |
| `crt_static_init` | 1 |
| **Total** | **24.927** |

## 4. `check`: o banco contra o fonte

`py symbols/dbd.py check` compara os registros com as tags `// OFFSET:` do
fonte. Ele é a forma rápida de detectar:

- endereço no banco sem tag no fonte;
- tag no fonte sem registro no banco;
- divergência de nome/arquivo.

Rode antes e depois de um lote de portes.

## 5. Artefatos de análise em `docs/_rea/`

| Arquivo | Conteúdo |
|---|---|
| `function-index.tsv` | Índice de funções do binário |
| `opcode-map.tsv` | `opcode → id → endereço/função` (567 linhas) |
| `opcode-registrations.txt` | Registros de handlers de opcode |
| `rtti-clean.txt`, `rtti-names.txt` | Nomes de classe RTTI |
| `source-paths.txt` | Caminhos de `.cpp` embutidos no binário |
| `imports-by-dll.txt` | Imports agrupados por DLL |
| `pe-imports.json`, `pe-resources.json`, `pe-load-config.json`, `pe-certificates.json` | Metadados do PE |
| `decompile-manifest.json` | Manifesto do processo de decompilação |
| `search-index.tsv`, `search-all.json` | Índice de busca no binário |
| `inspect.json` | Inspeção do alvo |
| `analyze.json`, `analyze.timing.txt` | Saída/tempo de análise |
| `*.err.txt` | Erros das sessões de análise |

Esses arquivos são dados brutos de ferramenta, não documentação escrita à mão.
Trate-os como evidência e cite o caminho quando usar um número.

## 6. `decomp/`

- `decomp/functions/0xADDR.c`: pseudocódigo de cada função (27.732 arquivos).
- `decomp/decompile-index.json`: índice com metadados (mais de 100 MB).
- `decomp/decompile-journal.jsonl`: diário do processo.

É o cache que permite portar sem abrir o Ghidra ao vivo. Quando uma função é
portada, registre no `wow.dbd` com `record`.

## 7. Consultas úteis sem o `dbd.py`

```powershell
# todas as entradas de um arquivo fonte
Select-String -Path symbols/wow.dbd -Pattern 'WorldClient/Map.cpp' |
    ForEach-Object { $_.Line | ConvertFrom-Json } |
    Select-Object addr, name, status

# contar status
Get-Content symbols/wow.dbd |
    ForEach-Object { ($_ | ConvertFrom-Json).status } |
    Group-Object | Sort-Object Count -Descending
```

## 8. Privacidade e integridade

- O banco contém caminhos locais do workspace e nomes de arquivos, mas **não**
  deve conter credenciais.
- Nunca edite o `wow.dbd` à mão: use `dbd.py record`, que valida endereço e
  campos obrigatórios.
- O arquivo é grande; prefira `lookup`/`check` a abri-lo inteiro no editor.
