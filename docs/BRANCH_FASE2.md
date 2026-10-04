# Branch Fase 2 - Conclusao: Decodificador de Instrucoes + Instrucoes U-Type

## Visao Geral

A Branch 2 foi concluida. Ela funde o trabalho de duas branches do plano
original (Decodificador de Instrucoes e Instrucoes U-Type): o loop de
execucao (que na Branch 1 so lia instrucoes e detectava `ebreak`) agora e
um **decodificador completo de RV32IM** — extrai as 2 bases de imediato do
professor, monta o imediato certo para cada um dos 5 formatos e separa os
11 opcodes em `case` proprios no `switch(opcode)` — e, como primeira
execucao real, implementa LUI e AUIPC (opcodes 0x37 e 0x17), que escrevem
no arquivo de trace via o molde universal `write_trace()`.

**Implementado nesta fase:**
1. As 2 bases do professor: `imm` (12 bits) e `imm20` (20 bits =
   `IMM_J >> 1`), calculadas 1 vez no fetch
2. Montagem dos imediatos **por formato, dentro de cada `case`** (I, S, B,
   U, J) — sem variaveis globais ociosas
3. `switch(opcode)` com os 11 opcodes RV32 + `default` com erro e `run = 0`
4. Migracao do `ebreak` para o `case 0x73`
5. Sub-checks vazios de `func3`/`func7` pre-posicionados nos cases que
   terao sub-decode nas Branches 3-6
6. Execucao + writeback de LUI e AUIPC nos `case 0x37` e `case 0x17`
7. Protecao de `x[0]` (zero) — padrao RISC-V: escrita ignorada, trace sempre imprime
8. Funcao generica `write_trace()` — unico `fprintf` de trace no programa
9. Formatacao do trace identica as referencias (coluna 38, operando em 20)

**NAO implementado nesta fase:** demais instrucoes (jal, addi, sw, etc.).
Elas permanecem nos seus `case` vazios do switch e seguem sem trace,
aguardando as Branches 3-6.

---

## 1. Arquivo de Origem

**Nome:** `c_programs/main.c` (continua arquivo unico)

**Compilacao (a partir da raiz do projeto):**
```bash
gcc -Wall -O3 c_programs/main.c -o simulador
```

**Nenhuma alteracao** em includes, constantes, parser ou fetch: tudo veio
da Branch 1. A funcao `sign_extension(value, bits)` da Branch 1 e
reutilizada por todos os formatos.

A compilacao termina com **zero erros**. Restam apenas avisos de variaveis
declaradas e ainda nao usadas (`imm_I` x3, `imm_S`, `imm_B`, `imm_J`,
`uimm`, `rs1`, `rs2`) — esperado; cada Branch 3-6 ocupa um deles.

---

## 2. As 2 Bases do Professor (no fetch, antes do switch)

O professor so disponibiliza **2 bases** de imediato. Elas sao
calculadas uma vez por instrucao lida:

```c
const uint8_t  uimm  = (instruction & (0b11111 << 20)) >> 20;
                                                  // shamt   [24:20]
const uint16_t imm   = instruction >> 20;         // base curta [31:20]
                                                  // (12 bits; I/S/B)
const uint32_t imm20 = ((instruction >> 31)                << 19)
                     | (((instruction & (0b11111111 << 12)) >> 12) << 11)
                     | (((instruction & (0b1 << 20))        >> 20) << 10)
                     | ((instruction & (0b1111111111 << 21)) >> 21);
// imm20 = IMM_J >> 1  (o J-imediato deslocado de 1 bit)
// IMM_J = sign_extension(imm20, 20) << 1
```

- `uimm` (5 bits) sera usado como shamt nas shifts I-type (Branch 3)
- `imm` = `inst[31:20]` — o `>> 20` ja coloca `inst[31:25]` nos bits
  [11:5], eliminando rs2/uimm; por isso S e B so precisam de mascaras
- `imm20` remonta o layout do J-type sem o bit 0

Cada `case` monta **apenas o formato que usa**; nenhum `imm_I/imm_S/...`
vira variavel global.

---

## 3. Montagem dos Imediatos por Formato

| Formato | Montado no case | Deriva de | sign-extend |
|---------|-----------------|-----------|-------------|
| I | `sign_extension(imm, 12)` | imm | 12 |
| S | `sign_extension((imm & 0xFE0) \| rd, 12)` | imm + rd | 12 |
| B | shuffle (bit a bit) | imm + rd | 13 |
| U | `instruction & 0xFFFFF000` | instruction | nao |
| J | `sign_extension(imm20, 20) << 1` | imm20 | 20 |

### 3.1 I-type (denominador nao usa mascara)

`imm[11:0] = inst[31:20]`, campo contiguo — o `>> 20` ja alinha tudo.

```c
uint32_t IMM_I = sign_extension(imm, 12);
```

### 3.2 S-type (2 pedacos, ambos ja em posicao)

```c
uint32_t IMM_S = sign_extension((imm & 0xFE0) | rd, 12);
```
- `imm & 0xFE0` isola `inst[31:25]` (ja em [11:5])
- `rd` (= `inst[11:7]`) e a parte baixa [4:0]

### 3.3 B-type (4 pedacos embaralhados)

| bit alvo | fonte |
|---|---|
| imm[12] | inst[31] = imm bit 11 (`<< 12`) |
| imm[11] | inst[7]  = rd bit 0 (`<< 11`) |
| imm[10:5] | inst[30:25] = imm bits [10:5] (em posicao) |
| imm[4:1] | inst[11:8] = rd bits [4:1] (em posicao) |
| imm[0] | 0 (sempre; desvios alinhados a 2) |

```c
uint32_t IMM_B = sign_extension(
      ((imm >> 11) & 1) << 12   // inst[31]    -> imm[12]
    | ((rd & 1) << 11)          // inst[7]     -> imm[11]
    | (imm & 0x7E0)             // inst[30:25] -> imm[10:5]
    | (rd & 0x1E),              // inst[11:8]  -> imm[4:1]
    13);
```

### 3.4 U-type (sem mascara de bits, sem sign-extend)

```c
uint32_t IMM_U = instruction & 0xFFFFF000;
```
`inst[31:12]` e o proprio imediato, ja posicionado (12 bits baixos = 0).
NAO aplicar sign_extension: o bit 31 da palavra ja e o bit de sinal.

### 3.5 J-type (reconstruido a partir da base longa)

```c
uint32_t IMM_J = sign_extension(imm20, 20) << 1;   // bit 0 fica 0
```

---

## 4. Estrutura do Switch(opcode)

### 4.1 Os 11 opcodes

| Opcode | Familia | Formato imm | Branch dona (nova) |
|--------|---------|-------------|-------------|
| 0x03 | LOAD | I | 5 (Loads+Stores) |
| 0x13 | OP-IMM | I | 3 (I-type) |
| 0x17 | AUIPC | U | **2** (U-type, esta fase) |
| 0x23 | STORE | S | 5 (Loads+Stores) |
| 0x33 | OP | R (sem imm) | 4 (R-type + Ext M) |
| 0x37 | LUI | U | **2** (U-type, esta fase) |
| 0x63 | BRANCH | B | 6 (Branches+Saltos+ebreak) |
| 0x67 | JALR | I | 6 (Branches+Saltos+ebreak) |
| 0x6F | JAL | J | 6 (Branches+Saltos+ebreak) |
| 0x73 | SYSTEM | I (funct12) | 6 (ebreak) |
| default | - | - | erro + run = 0 |

### 4.2 Forma final implementada

```c
switch(opcode){
    case 0x33:{                 // OP (R) — sem imediato (Branch 4)
        if(func7 == 0){
            if(func3 == 0){
                // Branch 4 (R-type; e Ext M com func7 = 0x01)
            }
        }
    } break;

    case 0x03:{                 // LOAD          (Branch 5)
        const uint32_t imm_I = sign_extension(imm, 12);
        if(func3 == 0){}
    } break;
    case 0x13:{                 // OP-IMM        (Branch 3)
        const uint32_t imm_I = sign_extension(imm, 12);
        if(func3 == 0){}
    } break;
    case 0x67:{                 // JALR          (Branch 6)
        const uint32_t imm_I = sign_extension(imm, 12);
        if(func3 == 0){}
    } break;

    case 0x23:{                 // STORE         (Branch 5)
        const uint32_t imm_S = sign_extension((imm & 0xFE0) | rd, 12);
        if(func3 == 0){}
    } break;

    case 0x63:{                 // BRANCH        (Branch 6)
        const uint32_t imm_B = sign_extension(
              ((imm >> 11) & 1) << 12
            | ((rd & 1) << 11) | (imm & 0x7E0) | (rd & 0x1E), 13);
        if(func3 == 0){}
    } break;

    case 0x17:{                 // AUIPC         (U-type, esta fase)
        const uint32_t imm_U = instruction & 0xFFFFF000;
    } break;
    case 0x37:{                 // LUI           (U-type, esta fase)
        const uint32_t imm_U = instruction & 0xFFFFF000;
    } break;

    case 0x6F:{                 // JAL           (Branch 6)
        const uint32_t imm_J = sign_extension(imm20, 20) << 1;
    } break;

    case 0x73:{                 // SYSTEM — ebreak
        if((instruction >> 20) == 0x001) run = 0;
    } break;

    default:
        fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n",
                opcode);
        run = 0;
}
```

### 4.3 Decisoes de codigo que ficaram registradas

- **`{}` em cada case** — `switch` nao cria escopo; sem as chaves, a
  declaracao do imediato seria pulada pelas labels e o compilador
  reclamaria
- **`imm_I` duplicado em 0x03/0x13/0x67 e `imm_U` em 0x17/0x37**
  (opcao escolhida; o agrupamento por labels caiadas seria equivalente)
- **`default`** como ultima parte do switch, com erro em stderr + `run = 0`
- **ebreak migrado** para o `case 0x73` (antes era um `if` solto no loop)
- **`if(func3 == 0){}` / `if(func7 == 0){...}` vazios** — pre-estrutura
  dos sub-decodes das Branches 3-6; hoje qualquer combinacao passa em
  silencio, serao preenchidos depois

---

## 5. Execucao e Writeback (final) — U-Type

### 5.1 LUI (case 0x37)

```c
case 0x37:{
    const uint32_t imm_U = instruction & 0xFFFFF000;
    uint32_t result = imm_U;            // rd = imm
    if(rd != 0){
        x[rd] = result;
    }
    char operands[16];
    char result_str[48];
    snprintf(operands,   sizeof(operands),   "%s,0x%05x", x_label[rd], imm_U >> 12);
    snprintf(result_str, sizeof(result_str), "%s=0x%08x", x_label[rd], result);
    write_trace(output, pc, "lui", operands, result_str);
    break;
}
```

### 5.2 AUIPC (case 0x17)

```c
case 0x17:{
    const uint32_t imm_U = instruction & 0xFFFFF000;
    uint32_t result = pc + imm_U;       // rd = pc + imm
    if(rd != 0){
        x[rd] = result;
    }
    char operands[16];
    char result_str[48];
    snprintf(operands,   sizeof(operands),   "%s,0x%05x", x_label[rd], imm_U >> 12);
    snprintf(result_str, sizeof(result_str), "%s=0x%08x+0x%08x=0x%08x", x_label[rd], pc, imm_U, result);
    write_trace(output, pc, "auipc", operands, result_str);
    break;
}
```

Decisoes de operacao:
- **LUI:** `result = imm_U` (valor cheio com 12 bits baixos zero). NUNCA
  `imm_U >> 12` — o shift so aparece na exibicao do operando, nao na conta.
- **AUIPC:** `result = pc + imm_U` usando o `pc` da propria instrucao
  (valor ANTES do `pc += 4` do fim do loop). O wrap-around 32 bits da soma
  e comportamento RISC-V correto, nao e bug.
- **AUIPC nao altera o `pc`.** O controle do contador continua so no
  `pc += 4` do fim do loop.

---

## 6. Protecao de x[0] (zero)

Padrao definido nesta fase e herdado pelas Branches 3-6:

```c
if(rd != 0){
    x[rd] = result;   // writeback condicional
}
// trace SEMPRE imprime o valor calculado, mesmo quando rd == 0
```

A ISA define o registrador x0 hardwired a zero: **escritas em x0 sao
ignoradas**, mas o trace continua exibindo `zero=0x...` (o `slli
zero,zero,31` das referencias e o exemplo canonico).

---

## 7. Funcao write_trace (molde universal)

```c
void write_trace(FILE *output, uint32_t pc, const char* operation, const char* operands, const char* result){
    fprintf(output, "0x%08x:%-7s%-20s%s\n", pc, operation, operands, result);
}
```

- Geometria da linha: `0x%08x` (10) + `:` + `%-7s` (mnemonico) + `%-20s`
  (operandos preenchidos a 20) + resultado. **Resultado comeca na coluna
  38** (0-index) — medido nas referencias.
- A funcao recebe as strings prontas; cada instrucao monta `operands` e
  `result` com `snprintf` no seu case.
- E o **unico `fprintf(output, ...)` do programa** — as Branches 3-6
  apenas montam as strings e chamam, sem repetir o molde.

---

## 8. Formato Exato do Trace (validado nas referencias)

### 8.1 Construcao da linha

```c
LUI:   operands = "%s,0x%05x"          -> "a1,0x00020"
       result   = "%s=0x%08x"          -> "a1=0x00020000"

AUIPC: operands = "%s,0x%05x"          -> "sp,0x00008"
       result   = "%s=0x%08x+0x%08x=0x%08x"  -> "sp=0x800000a0+0x00008000=0x800080a0"
```

Com:
- operando: `imm_U >> 12` com `0x%05x` (exibe os 20 bits significativos)
- resultado: LUI = `result` (cheio, `0x%08x`); AUIPC = `pc`, `imm_U` cheio
  e `result` (cada `0x%08x`)

### 8.2 Exemplos reais (3 arquivos de referencia)

```
0x800000a0:auipc  sp,0x00008          sp=0x800000a0+0x00008000=0x800080a0
0x80000040:auipc  a0,0x00000          a0=0x80000040+0x00000000=0x80000040
0x8000006c:lui    a1,0x00020          a1=0x00020000
0x80000110:lui    a1,0x0012d          a1=0x0012d000
```

### 8.3 Postura de formatacao (snprintf + %%-20s)

Em vez de um `printf` gigante por instrucao, monta-se as duas strings com
`snprintf(buffer, sizeof(buffer), ...)` e chama o molde. `snprintf` garante
terminador nulo e trunca com seguranca (nunca `sprintf`). Contagem:
**numero de placeholders (%) == numero de argumentos**, na ordem. O GCC
avisa `-Wformat-extra-args` quando sobra argumento.

---

## 9. Testes Realizados

### 9.1 Decoder por formato (debug + bytes reais do 1_empty.hex)

Usada uma **copia temporaria** de `main.c` fora do projeto (`/tmp`) com
`printf` de debug por formato (delimitado por `// DEBUG`), compilada com
`gcc -Wall -O3`. O arquivo do projeto nao foi alterado durante a
verificacao.

| Instrucao (bytes) | Formato | Resultado obtido | Esperado | Status |
|---|---|---|---|---|
| `6F 00 00 0A` (1. jal) | J | `IMM_J=0x000000A0` | 0xA0 (pc=0x800000a0) | OK |
| `6F F0 1F FB` (jal -0x50) | J | `IMM_J=0xFFFFFFB0` | -0x50 | OK |
| `E3 4C B5 FE` (blt a0,a1,-8) | B | `IMM_B=0xFFFFFFF8` | -8 (objdump: `blt a0,a1,80000050`) | OK |
| `B7 05 02 00` (lui) | U | `IMM_U=0x00020000` | 0x00020000 | OK |
| `97 05 00 00` (auipc 0) | U | `IMM_U=0x00000000` | 0x00000000 | OK |
| opcode 0x13 (imm +) | I | `IMM_I=0x000007FF` | +2047 | OK |
| opcode 0x13 (imm -) | I | `IMM_I=0xFFFFF808` | negativo | OK |
| opcode 0x23 (imm -1) | S | `IMM_S=0xFFFFFFFF` | -1 | OK |

### 9.2 Teste C — opcode desconhecido (aprovado)

`zeros.hex` (bytes `00 00 00 00`) imprime:
```
Error: Instrucao desconhecida. Opcode = 0x00
```
e encerra com exit 0 — **sem segfault, sem loop infinito**.

### 9.3 Teste minimo / regressao (aprovado)

```bash
gcc -Wall -O3 c_programs/main.c -o simulador
./simulador tests/1_empty.hex /dev/null    # exit 0, sem segfault
```

O programa para no padding de zeros com a mensagem de erro do `default`
(no stderr) e encerra com exit 0 — comportamento esperado enquanto os
saltos nao existem.

### 9.4 Teste sintetico da U-type (aprovado - diff IDENTICO)

Hex de 6 instrucoes (5 U-type + ebreak):

```
@80000000
B7 05 02 00 17 05 00 00 B7 A1 62 3C 97 F5 1F 00 97 05 00 00 73 00 10 00
```

Saida gerada — identica a referencia manual:

```
0x80000000:lui    a1,0x00020          a1=0x00020000
0x80000004:auipc  a0,0x00000          a0=0x80000004+0x00000000=0x80000004
0x80000008:lui    gp,0x3c62a          gp=0x3c62a000
0x8000000c:auipc  a1,0x001ff          a1=0x8000000c+0x001ff000=0x801ff00c
0x80000010:auipc  a1,0x00000          a1=0x80000010+0x00000000=0x80000010
```

Cobriu: imediatos de 0, positivo e grande; rd diferentes; coluna 38 e
alinhamento conferidos programaticamente.

**Pegadinha da ordem de bytes (corrigida no teste):** o plano original
sugeria `97 05 00 00 ; auipc a0`. Em little-endian, `97 05 00 00` =
0x00000597 (rd = 11 = **a1**, nao a0). Para `auipc a0` os bytes sao
`17 05 00 00`. Sempre conferir com o objdump.

---

## 10. Bugs Encontrados e Corrigidos Durante a Implementacao

1. **`defalut:` em vez de `default:`** (decoder) — o compilador tratava
   como rotulo comum; opcode invalido causava **segfault** no Teste C (exit
   139) em vez de erro limpo.
2. **`case` sem `break`** (decoder) — fall-through entre todos os cases;
   cada instrucao passava pelo corpo do proximo formato (`lui` executaria
   o corpo do `ebreak`).
3. **`&&` no lugar de `&`** no `imm_U` (decoder) — `instruction && 0xFFFFF000`
   e logico (resultava sempre 0/1); LUI/AUIPC dariam valores errados.
4. **Declaracoes de imediato entre labels do switch** (decoder) — o desvio
   direto para a label pulava a inicializacao; variaveis ficavam com valor
   indeterminado.
5. **Precedencia sem parenteses no `imm_S`** (decoder) — `imm & 0xFE0 | rd`
   compila (o `&` liga mais que o `|`), mas o GCC alertava `-Wparentheses`.
6. **`%s/n` em vez de `%s\n` no molde** (U-type) — o trace saia sem quebra
   de linha e com o texto literal `/n` no fim.
7. **LUI nao chamava `write_trace`** (U-type) — a instrucao executava
   (escrevia `x[rd]`) porem nao emitia trace nenhum.
8. **LUI usava formato de AUIPC** (U-type) — produzia `a1=0x00020000+0x00020000`.
   Correto: `"%s=0x%08x", label, result`.
9. **AUIPC incompleto** (U-type) — 3 placeholders para 4 argumentos; o
   `result` era descartado em silencio e faltava o `=0x%08x` final.
10. **`int32_t result` no AUIPC** (U-type) — trocado por `uint32_t` (o `%x`
    do printf espera `unsigned int`; evita conversao implementation-defined
    na soma `pc + imm_U`).

---

## 11. Decisoes de Implementacao

| Decisao | Escolhido | Motivacao |
|---------|-----------|-----------|
| Imediatos | 2 bases (`imm`, `imm20`); imediato montado no case | usando as mascaras do professor; cada instrucao usa 1 formato |
| Escopo no case | bloco `{ }` por case | `switch` nao cria escopo; sem chaves a declaracao e pulada |
| Imediate duplicado | `imm_I` em 3 cases, `imm_U` em 2 | evitou grupo de labels; funcional |
| `imm_U` | `instruction & 0xFFFFF000`, sem sign-extend | 20 bits superiores ja sao o valor |
| `imm_B`/`imm_J` | bit 0 zerado; sign-extend 13 / 20+shift | ISA; trace exibira `>> 1` |
| ebreak | migrado para `case 0x73` | concentra o decode no switch |
| Switch default | `fprintf(stderr, ...)` + `run = 0` | protege contra loop/segfault |
| Sub-checks de func3/func7 | `{}` vazios pre-posicionados | marcador de onde cada branch preenche |
| Computar antes de escrever | `result` local, depois `x[rd]` | permite proteger x0 e imprimir sempre |
| Protecao de x0 | `if(rd != 0) x[rd] = result;` + trace sempre | padrao RISC-V + referencia `zero=` |
| Imediato no operando | `imm_U >> 12` com `0x%05x` | refs mostram `0x00020`, `0x0012d` |
| Imediato no resultado | valor cheio `0x%08x` | refs mostram `0x00020000`, `+0x00008000` |
| AUIPC usa pc atual | soma o `pc` da propria instrucao | `0x800000a0 + 0x00008000 = 0x800080a0` |
| AUIPC nao mexe no pc | sem `pc = result` | pc so avanca no `pc += 4` do loop |
| Montagem das strings | `snprintf` em cada case | formato difere por instrucao |
| Molde da linha | `write_trace()` com `%-20s` (col 38) | unico fprintf; padrao das Branches 3-6 |
| Outros opcodes | intactos (vazios do switch) | escopo minimo; Branches 3-6 |

---

## 12. Pontos de Atencao Herdados / Novos

1. **B-type `imm_B[0]`** sempre 0 (desvios alinhados a 2); trace exibira
   `(IMM_B >> 1) & 0xFFF` (ex.: -8 aparece como `0xffc`)
2. **J-type `imm_J[0]`** sempre 0; `imm20` ja e `IMM_J >> 1`
3. **SRAI vs SRLI** — mesmo func3 (101); a distincao e pelo func7
   (0x20 vs 0x00) na Branch 3
4. **`imm_U >> 12`** — LUI/AUIPC exibirao os 20 bits deslocados
   (`0x%05x`); o valor bruto ja esta em [31:12]
5. **NAO esquecer de remover** os `printf` de debug (`// DEBUG`) antes de
   gerar o trace final das branches de execucao
6. O molde `write_trace` com `%-20s` DEVE ser usado pelas Branches 3-6
   para manter a coluna 38 fixa.
7. **NUNCA usar `imm_U >> 12` no calculo** do `result`: o `>>12` so aparece
   no operando do trace; a operacao (LUI/AUIPC) usa o valor cheio `imm_U`.
8. JAL (0x6F) ainda nao salta — o trace completo so e comparavel com as
   referencias ao final da Branch 6.
9. `snprintf` sempre com `sizeof(buffer)`; contar placeholders x
   argumentos (o GCC ajuda com `-Wformat-extra-args`).
10. Hex de teste em little-endian: conferir cada `@` palavra com objdump.

---

## 13. Pendente para as Proximas Branches

- **Branch 3 (I-type arit/log):** preencher `case 0x13`
- **Branch 4 (R-type arit/log + Ext M):** preencher `case 0x33`
  (R-type func7 = 0x00/0x20 e Ext M func7 = 0x01)
- **Branch 5 (Loads + Stores):** `case 0x03` (loads) e `case 0x23` (stores)
- **Branch 6 (Branches + Saltos + ebreak):** `case 0x63` (branches),
  `case 0x67` (jalr), `case 0x6F` (jal) e trace final do `case 0x73`
  (`0x%08x:ebreak`)

---

## 14. Riscos Observados

1. **Opcode desconhecido sem `default`** — loop infinito ou segfault
   (visto no Teste C antes da correcao do `defalut`). Mitigado.
2. **Fall-through no switch** — sem `break`, uma instrucao executava o
   corpo de outro formato (bug real durante a implementacao). Mitigado.
3. **Shuffle B/J errado** — desvios errados so apareceriam na Branch 6;
   por isso os imediatos foram validados ja nesta fase (sec. 9.1).
4. **Trocar SRAI por SRLI** — depende do func7; comentario deixado no
   esqueleto para a Branch 3.
5. **Debug largado no codigo** — `// DEBUG` polui o trace final; delimitar
   e remover.
6. **Fetch sem bounds check** — `mem[pc - OFFSET]` pode causar segfault se
   o pc passar da memoria carregada; resolver na proxima branch (sugestao:
   funcao `fetch32` com check `idx > MEM_SIZE - 4`).
7. **Orden de bytes em testes manuais** — escrever hex sem conferir com o
   objdump gera falsos "bugs" de rd/imediato (visto na sec. 9.4).
8. **Esquecer o `snprintf` no LUI ao generalizar** — copiar o case do
   AUIPC para o LUI sem ajustar formato deixaria `a1=...+...` no resultado.