# Processo de port e engenharia reversa

> **Objetivo:** descrever o ciclo usado para pegar uma função do `Wow.exe`,
> entender, portar para C++, validar e registrar.
>
> **Público:** contribuidores que vão portar ou revisar funções.
>
> **Ferramentas:** `symbols/dbd.py`, `decomp/functions/`, `docs/_rea/`,
> `tools/fidelity/fidelity_report.py`, build Win32 para conferência de layout.

## 1. O ciclo

```mermaid
flowchart LR
    A["Escolher endereço<br/>function-index / decomp-index"] --> B["Consultar wow.dbd<br/>já foi analisado?"]
    B -->|sim| C["Ler registro e fonte"]
    B -->|não| D["Ler pseudocódigo<br/>decomp/functions/0xADDR.c"]
    D --> E["Comparar com binário original<br/>REA / desassembler"]
    E --> F["Portar para client/...<br/>mantendo OFFSET"]
    F --> G["Anotar STATIC / VERIFY / offsets de struct"]
    G --> H["Build x64"]
    H --> I["Build Win32 e comparar layouts"]
    I --> J["Testes wow_tests"]
    J --> K["Registrar no wow.dbd<br/>dbd.py record"]
    K --> L["Atualizar docs"]
```

## 2. Antes de analisar: consulte o banco

O `symbols/wow.dbd` guarda o veredito de cada endereço. O próprio `dbd.py` diz:
*"Consulte ANTES de analisar; registre TODA função examinada."*

```powershell
py symbols/dbd.py lookup 0x792300
py symbols/dbd.py stats
py symbols/dbd.py check
```

Isso evita retrabalho e mantém o histórico. O formato completo está em
[../referencia/simbolos-e-wow-dbd.md](../referencia/simbolos-e-wow-dbd.md).

## 3. Fontes de verdade

| Fonte | O que oferece | Cuidado |
|---|---|---|
| `refs/original/Wow.exe` | O binário original | Nunca versionar nem distribuir |
| `decomp/functions/*.c` | Pseudocódigo por endereço | Pode ter fronteiras de função erradas (`unaff_EBP`, jumptable) |
| `docs/_rea/function-index.tsv`, `opcode-map.tsv`, `rtti-clean.txt` | Índices derivados | Gerados por ferramenta; não são prova sozinhos |
| Tags `// OFFSET:` no fonte | O que já foi portado | Podem existir duplicatas de inline/header |
| `docs/_strings_all.txt` | Strings do binário | Ajuda a achar mensagens e classes |
| Build Win32 do nosso código | Layout de struct em 32 bits | Comparável ao original x86 |

## 4. Regras ao portar

1. Mantenha o endereço de origem: `// OFFSET: 0x...`.
2. Variáveis estáticas do original recebem `// STATIC: 0x...`.
3. Documente o layout com comentários `/* 0000 */`, `/* 0004 */`…
4. Se validou o corpo com hash, use `// VERIFY: <hash> auto|manual`.
5. Não "melhore" a lógica sem comparar com o binário. Em caso de dúvida, seja
   fiel.
6. Código específico de plataforma vai para `Win32/`/`Win64/`.
7. Fragmented/duplicado: registre como `duplicate` com a evidência do endereço
   original, em vez de portar duas vezes.
8. Bloqueado (`blocked`): explique por quê (ex.: `unaff_EBP`, jumptable não
   recuperada) em vez de adivinhar.

## 5. Validação

### 5.1 Build e testes

```powershell
.\build.ps1                 # x64 Release
.\build.ps1 -Arch Win32     # conferência de layout (precisa NASM + DivxDecoder)
.\build.ps1 -Test           # wow_tests
```

### 5.2 Fidelidade

`tools/fidelity/fidelity_report.py` mede:

- tags `// OFFSET:` únicas / total de funções do `Wow.exe`
  (`decomp/decompile-index.json`, fallback 28.202);
- total de tags (incluindo duplicatas de inline/header);
- marcadores de lacuna (stub/TODO).

```powershell
python tools/fidelity/fidelity_report.py
python tools/fidelity/fidelity_report.py --json
```

O relatório por diretório ajuda a escolher o próximo módulo. Lembre que
porcentagem de funções portadas **não** é porcentagem de comportamento
validado: uma função portada pode estar errada.

### 5.3 Comparação com o binário

- No Win32, o layout das structs pode ser comparado campo a campo com o PE32
  original.
- Para comportamento, o critério é a evidência no binário (REA/desassembler)
  mais o teste em jogo, quando houver dados.

## 6. Registro no banco

```powershell
py symbols/dbd.py record '{"addr":"0x792300","name":"CBarrier::~CBarrier()",
  "class":"CBarrier","file":"client/WoW/Source/WorldClient/Barrier.cpp",
  "status":"ported","kind":"destructor","struct":"CBarrier (0x50 bytes)",
  "fields":{"0x0C":"m_verts.m_data"},
  "evidence":"libera os TSGrowableArray; offsets batem com Barrier.h",
  "session":"2026-12-22"}'
```

Status válidos: `ported`, `duplicate`, `crt_stl`, `crt_static_init`, `thunk`,
`blocked`, `needs_review`.

## 7. Quando a função é biblioteca do compilador

Muito do "gap" é CRT/STL gerado pelo compilador (`std::string`, `std::vector`,
`_ftol2`, inicializadores estáticos). Não porte isso:

- use `status: "crt_stl"` ou `"crt_static_init"`;
- explique na `evidence` por que é código de runtime;
- se for um template nosso instanciado (ex.: `TSList<T>::Clear`), registre como
  `ported` e referencie o header/tag correspondente (`template-mapping-status.md`).

## 8. Checklist final de um port

- [ ] Endereço `OFFSET` no fonte correto
- [ ] `STATIC` onde havia global
- [ ] Layout de struct comentado e conferido no Win32
- [ ] Nenhum aviso novo crítico no build x64
- [ ] `wow_tests` passa
- [ ] Registro no `wow.dbd` com evidência e sessão
- [ ] `dbd.py check` sem divergência nova
- [ ] Documentação do subsistema atualizada, se o comportamento mudou
