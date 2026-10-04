# Branch Fase 4 - Conclusao: Instrucoes R-Type (OP) + Extensao M (MUL/DIV/REM)

## Visao Geral

A Branch 4 foi concluida. Ela funde o trabalho de duas branches do plano
original (Instrucoes R-Type e Extensao M): as **10 instrucoes do formato R**
(opcode `0x33`) e as **8 instrucoes da extensao M** (opcode `0x33` com
`func7 = 0x01`) sao executadas, fazem writeback com protecao de `x[0]` e
emitem trace identico as referencias:

- R-type: `add`, `sub`, `sll`, `srl`, `sra` (shamt = `x[rs2] & 0x1F`),
  `slt`, `sltu` (comparacao signed/unsigned), `xor`, `or`, `and`
- Ext M: `mul`, `mulh`, `mulhsu`, `mulhu` (multiplicacao low/high,
  signed/unsigned); `div`, `divu` (divisao signed/unsigned);
  `rem`, `remu` (resto signed/unsigned)

**Implementado nesta fase:**
1. Substituicao do esqueleto vazio do `case 0x33` por um `switch(func3)`
   completo
2. Dispatche M dentro de **cada** `case func3`, com `if(func7 == 0x01)`
   (ou `else` quando func3 so existe no R-type) — participacao conjunta
   das antigas Branches 5 e 10
3. Helpers `r_type_kind()` e `r_type_op()` que derivam formato e operador a
   partir do mnemonico; `r_type_op` estendido com `*`, `/`, `%` para as M
4. Funcao `write_trace_R()` — padroniza o trace R-type/M reutilizando o
   molde `write_trace()` da Branch 2 (coluna 38), mesmo estilo da
   `write_trace_I`
5. Helper `get_4_0()` de mascara do shamt (`x[rs2] & 0x1F`)
6. Helpers `get_31_0()` (low 32 do produto de 64-bit) e `get_63_32()`
   (high 32) para mul/mulh/mulhsu/mulhu
7. Edge cases definidos pela ISA: divisao por zero e overflow de
   `INT_MIN / -1` (UB em C — tratado com branches dedicados)

**NAO implementado nesta fase:** loads (`0x03`), stores (`0x23`), branches
(`0x63`), saltos (`0x67`/`0x6F`), e o trace do `ebreak`. Seguem para as
Branches 5-6.

---

## 1. Arquivo de Origem

**Nome:** `c_programs/main.c` (continua arquivo unico)

**Compilacao (a partir da raiz do projeto):**
```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador
```
Compila com exit 0. Restam apenas avisos de variaveis declaradas e ainda nao
usadas (`imm_I` em 0x03/0x67, `imm_S`, `imm_B`, `imm_J`) — cada um sera
ocupado pelas Branches 5-6.

**Includes:** nenhum novo (`<stdint.h>` ja define `INT32_MIN`). Reutiliza
`write_trace_R()`/`write_trace()` como base de trace, os campos `func7`,
`func3`, `rd`, `rs1`, `rs2`, `x_label` ja no fetch e os helpers `get_4_0()`,
`get_31_0()`, `get_63_32()` definidos nesta fase.

---

## 2. Decodificacao no Case 0x33

OP-R **nao tem imediato**: o shift R-type usa `x[rs2][4:0]` como shamt
(nao o campo `uimm`, que e do formato I). A `rs2` ja e extraida no fetch
(`(instruction >> 20) & 0x1F`).

**Desvio do plano:** o plano separava a Ext M (`func7 == 0x01`) da Branch
R-type. A implementacao final embutiu o teste de `func7` em cada `case
func3` (ramo M com `func7 == 0x01` ou `else`). Resultado equivalente para
programas validos, com a vantagem de nao duplicar o writeback; desvantagem:
um `func7` invalido (ex.: `0x20` em func3 0x01) cai silenciosamente na M em
vez de erro — ver sec. 11, item 3.

Selecao por `func3`, com `func7` para add/sub, srl/sra e dispensando M:

| func3 | func7 | Operacao | Calculo |
|-------|-------|----------|---------|
| 0x0 | 0x00 | add | x[rs1] + x[rs2] |
| 0x0 | **0x01** | **mul** | `get_31_0((int64_t)(int32_t)rs1 * (int64_t)(int32_t)rs2)` |
| 0x0 | 0x20 | sub | x[rs1] - x[rs2] |
| 0x1 | 0x00 | sll | x[rs1] << (x[rs2] & 0x1F) |
| 0x1 | **0x01** | **mulh** | `get_63_32((int64_t)(int32_t)rs1 * (int64_t)(int32_t)rs2)` |
| 0x2 | 0x00 | slt | (int32_t)x[rs1] < (int32_t)x[rs2] |
| 0x2 | **0x01** | **mulhsu** | `get_63_32((int64_t)(int32_t)rs1 * (uint64_t)rs2)` |
| 0x3 | 0x00 | sltu | x[rs1] < x[rs2] (unsigned) |
| 0x3 | **0x01** | **mulhu** | `get_63_32((uint64_t)rs1 * (uint64_t)rs2)` |
| 0x4 | 0x00 | xor | x[rs1] ^ x[rs2] |
| 0x4 | **0x01** | **div** | signed; por zero = 0xFFFFFFFF; `INT_MIN/-1` = 0x80000000 |
| 0x5 | 0x00 | srl | x[rs1] >> (x[rs2] & 0x1F) (logico) |
| 0x5 | **0x01** | **divu** | unsigned; por zero = 0xFFFFFFFF |
| 0x5 | 0x20 | sra | (int32_t)x[rs1] >> (x[rs2] & 0x1F) (aritmetico) |
| 0x6 | 0x00 | or | x[rs1] \| x[rs2] |
| 0x6 | **0x01** | **rem** | signed; por zero = rs1; `INT_MIN%-1` = 0 |
| 0x7 | 0x00 | and | x[rs1] & x[rs2] |
| 0x7 | **0x01** | **remu** | unsigned; por zero = rs1 |

**Regras ISA aplicadas:**
- **shamt = x[rs2] & 0x1F** (5 bits inferiores) — o teste cobriu o caso
  `rs2 = 36 (0x24)` → shamt = 4
- **slt → signed**, **sltu → unsigned** (mesmo operando; so muda o tipo)
- **sra → aritmetico** (propaga sinal), **srl → logico** (zeros)
- `add`/`sub`, `srl`/`sra` e os pares R/M dependem de **func7**; os outros
  R-type ignoram func7
- **mul**: low 32 bits do produto signed de rs1*rs2 (64-bit) — cast
  `(int64_t)(int32_t)` antes do `*`
- **mulh/mulhsu/mulhu**: high 32 bits do produto (signed*signed,
  signed*unsigned, unsigned*unsigned); `mulhsu` usa `(uint64_t)` no rs2 para
  zero-extender
- **div/divu por zero**: `0xFFFFFFFF`; **rem/remu por zero**: dividendo
  (`x[rs1]`) — exatamente o comportamento dos 4 casos da referencia
- **overflow signed**: `INT_MIN / -1` -> `0x80000000` e `INT_MIN % -1` -> `0`
  (UB em C, desviado ANTES do `/` e do `%`)
- `pc` nao muda; avanca so no `pc += 4` do fim do loop

---

## 3. Estrutura Final do Case 0x33

```c
case 0x33:{                             // OP (Branch 4)
    uint32_t result = 0;
    switch(func3){
        case 0x00:{                     // add / mul / sub
            if(func7 == 0x00){
                result = x[rs1] + x[rs2];
                write_trace_R(output, pc, instruction, x_label, x, "add", result);
            }
            else if(func7 == 0x01){     // M
                result = get_31_0((int64_t)(int32_t)x[rs1] * (int64_t)(int32_t)x[rs2]);
                write_trace_R(output, pc, instruction, x_label, x, "mul", result);
            }
            else{                       // sub (func7 == 0x20)
                result = x[rs1] - x[rs2];
                write_trace_R(output, pc, instruction, x_label, x, "sub", result);
            }
            break;
        }
        case 0x01:{                     // sll / mulh
            if(func7 == 0x00){
                result = x[rs1] << get_4_0(x[rs2]);
                write_trace_R(output, pc, instruction, x_label, x, "sll", result);
            }
            else{                       // mulh (func7 == 0x01)
                result = get_63_32((int64_t)(int32_t)x[rs1] * (int64_t)((int32_t)x[rs2]));
                write_trace_R(output, pc, instruction, x_label, x, "mulh", result);
            }
            break;
        }
        case 0x02:{                     // slt / mulhsu
            if(func7 == 0x00){
                result = (int32_t)x[rs1] < (int32_t)x[rs2] ? 1 : 0;
                write_trace_R(output, pc, instruction, x_label, x, "slt", result);
            }
            else{                       // mulhsu (func7 == 0x01)
                result = get_63_32((int64_t)(int32_t)x[rs1] * (uint64_t)x[rs2]);
                write_trace_R(output, pc, instruction, x_label, x, "mulhsu", result);
            }
            break;
        }
        case 0x03:{                     // sltu / mulhu
            if(func7 == 0x00){
                result = x[rs1] < x[rs2] ? 1 : 0;
                write_trace_R(output, pc, instruction, x_label, x, "sltu", result);
            }
            else{                       // mulhu (func7 == 0x01)
                result = get_63_32((uint64_t)x[rs1] * (uint64_t)x[rs2]);
                write_trace_R(output, pc, instruction, x_label, x, "mulhu", result);
            }
            break;
        }
        case 0x04:{                     // xor / div
            if(func7 == 0x00){
                result = x[rs1] ^ x[rs2];
                write_trace_R(output, pc, instruction, x_label, x, "xor", result);
            }
            else{                       // div (func7 == 0x01)
                if(x[rs2] == 0){
                    result = 0xFFFFFFFF;             // div por zero
                }
                else if((int32_t)x[rs1] == INT32_MIN && (int32_t)x[rs2] == -1){
                    result = 0x80000000;             // overflow INT_MIN/-1
                }
                else{
                    result = (uint32_t)((int32_t)x[rs1] / (int32_t)x[rs2]);
                }
                write_trace_R(output, pc, instruction, x_label, x, "div", result);
            }
            break;
        }
        case 0x05:{                     // srl / divu / sra
            if(func7 == 0x00){
                result = x[rs1] >> get_4_0(x[rs2]);
                write_trace_R(output, pc, instruction, x_label, x, "srl", result);
            }
            else if(func7 == 0x01){     // divu
                if(x[rs2] == 0){
                    result = 0xFFFFFFFF;
                }
                else{
                    result = x[rs1] / x[rs2];
                }
                write_trace_R(output, pc, instruction, x_label, x, "divu", result);
            }
            else{                       // sra (func7 == 0x20)
                result = (int32_t)x[rs1] >> (int32_t)get_4_0(x[rs2]);
                write_trace_R(output, pc, instruction, x_label, x, "sra", result);
            }
            break;
        }
        case 0x06:{                     // or / rem
            if(func7 == 0x00){
                result = x[rs1] | x[rs2];
                write_trace_R(output, pc, instruction, x_label, x, "or", result);
            }
            else{                       // rem (func7 == 0x01)
                if(x[rs2] == 0){
                    result = x[rs1];
                }
                else if((int32_t)x[rs1] == INT32_MIN && (int32_t)x[rs2] == -1){
                    result = 0;
                }
                else{
                    result = (uint32_t)((int32_t)x[rs1] % (int32_t)x[rs2]);
                }
                write_trace_R(output, pc, instruction, x_label, x, "rem", result);
            }
            break;
        }
        case 0x07:{                     // and / remu
            if(func7 == 0x00){
                result = x[rs1] & x[rs2];
                write_trace_R(output, pc, instruction, x_label, x, "and", result);
            }
            else{                       // remu (func7 == 0x01)
                if(x[rs2] == 0){
                    result = x[rs1];
                }
                else{
                    result = x[rs1] % x[rs2];
                }
                write_trace_R(output, pc, instruction, x_label, x, "remu", result);
            }
            break;
        }
        default:                        // func3 desconhecido
            fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode);
            run = 0;
    }
    if(rd != 0){
        x[rd] = result;                 // writeback com protecao de x0
    }
    break;
}
```

**Decisoes de operacao:**
- **add/sub**: `if(func7 == 0x00)` para add, `else if(func7 == 0x01)` para
  mul e `else` para sub — comparacao especifica com 0x00/0x20 (NAO
  `if(func7)` generico, que pegaria tambem o func7 = 0x01 das M)
- **sra** usa `(int32_t)x[rs1] >> shamt` (propaga o bit de sinal); **srl**
  usa `x[rs1] >> shamt` (logico)
- **sll/srl/sra** mascaram o shamt com `get_4_0(x[rs2])` = `x[rs2] & 0x1F`
- `write_trace_R` e chamado **antes** do writeback — o valor exibido de
  `x[rs1]`/`x[rs2]` e o antigo (referencias reais: `add a1,zero,sp`;
  `mul t0; mulh t1,t0,a2` intercala rd == rs2)
- o `default` do `switch(func3)` imprime erro e encerra (func3 desconhecido)

---

## 4. Funcoes de Apoio

### 4.1 get_4_0 (mascara do shamt)

```c
uint32_t get_4_0(uint32_t value){
    return value & 0x1F;
}
```

**Por que `& 0x1F`:** registradores sao 32 bits, entao deslocar por >= 32
e inutil; a ISA define o shamt como `x[rs2][4:0]`; e em C deslocar inteiro
de 32 bits por >= 32 e comportamento indefinido — a mascara mantem o
comportamento bem definido e identico ao hardware.

### 4.2 r_type_kind / r_type_op

```c
int r_type_kind(const char* operation){
    if(!strcmp(operation, "slt") || !strcmp(operation, "sltu")) return 1;
    if(!strcmp(operation, "sll") || !strcmp(operation, "srl") || !strcmp(operation, "sra")) return 2;
    return 0;
}
const char* r_type_op(const char* operation){
    if(!strcmp(operation, "add")) return "+";
    if(!strcmp(operation, "sub")) return "-";
    if(!strcmp(operation, "xor")) return "^";
    if(!strcmp(operation, "or"))  return "|";
    if(!strcmp(operation, "and")) return "&";
    if(!strcmp(operation, "sll")) return "<<";
    if(!strcmp(operation, "srl")) return ">>";
    if(!strcmp(operation, "mul") || !strcmp(operation, "mulh")
    || !strcmp(operation, "mulhsu") || !strcmp(operation, "mulhu")) return "*";
    if(!strcmp(operation, "div") || !strcmp(operation, "divu")) return "/";
    if(!strcmp(operation, "rem") || !strcmp(operation, "remu")) return "%";
    return ">>>";                                              // sra
}
```

`kind` discrimina 0 aritmetica/logica, 1 comparacao, 2 shift; `op` devolve
o operador do resultado. As M caem em `r_type_kind() == 0` (aritmetica/
logica); o `%` retornado e seguro pois entra no `snprintf` via `%s` (nao e
interpretado como formato).

### 4.3 write_trace_R

```c
void write_trace_R(FILE *output, uint32_t pc, uint32_t instruction,
    const char* const* x_label, const uint32_t* x,
    const char* operation, uint32_t result)
    {
    const uint8_t  rd     = (instruction >> 7)  & 0x1F;
    const uint8_t  rs1    = (instruction >> 15) & 0x1F;
    const uint8_t  rs2    = (instruction >> 20) & 0x1F;
    const uint32_t x_rs1  = x[rs1];
    const uint32_t x_rs2  = x[rs2];
    const uint8_t  shamt  = x_rs2 & 0x1F;
    const int      kind   = r_type_kind(operation);
    char operands[16];
    char result_str[48];

    snprintf(operands, sizeof(operands), "%s,%s,%s",
            x_label[rd], x_label[rs1], x_label[rs2]);

    if(kind == 1){
        snprintf(result_str, sizeof(result_str), "%s=(0x%08x<0x%08x)=%u",
                x_label[rd], x_rs1, x_rs2, result);
    }
    else if(kind == 2){
        snprintf(result_str, sizeof(result_str), "%s=0x%08x%s%u=0x%08x",
                x_label[rd], x_rs1, r_type_op(operation), shamt, result);
    }
    else{
        snprintf(result_str, sizeof(result_str), "%s=0x%08x%s0x%08x=0x%08x",
                x_label[rd], x_rs1, r_type_op(operation), x_rs2, result);
    }

    write_trace(output, pc, operation, operands, result_str);
    }
```

- Deriva `rd`, `rs1`, `rs2` e `shamt` internamente a partir da instrucao —
  mesma arquitetura da `write_trace_I` da Branch 3
- Le `x_rs1`/`x_rs2` do **valor antigo** (importante quando `rd == rs1`
  ou `rd == rs2`)
- Monta os buffers `operands[16]`/`result_str[48]` e delega ao molde
  `write_trace()` (coluna 38)

### 4.4 get_31_0 / get_63_32

```c
uint32_t get_31_0(int64_t value){ return (uint32_t)(value & 0xFFFFFFFF); }
uint32_t get_63_32(int64_t value){ return (uint32_t)(value >> 32); }
```

- `get_31_0` extrai os low 32 do produto signed 64-bit (mul)
- `get_63_32` extrai os high 32; o shift `>> 32` e aritmetico (propaga
  sinal) mas o cast `(uint32_t)` trunca para o padrao de bits correto —
  vale para signed e unsigned (mulhu passa `uint64_t` que converte a
  `int64_t` no parametro com o mesmo bit pattern no GCC)

---

## 5. Formato Exato do Trace (validado na referencia)

Molde universal: `0x%08x:%-7s%-20s%s\n` — resultado na col 38.

| Instrucao | operands (%-20s) | result |
|-----------|------------------|--------|
| add/sub | rd,rs1,rs2 | `rd=0x%08x+/-0x%08x=0x%08x` (x_rs1, x_rs2, result) |
| sll/srl/sra | rd,rs1,rs2 | `rd=0x%08x<<u/>>u/>>>u=0x%08x` (x_rs1, shamt, result) |
| slt/sltu | rd,rs1,rs2 | `rd=(0x%08x<0x%08x)=%u` (x_rs1, x_rs2, bool) |
| xor/or/and | rd,rs1,rs2 | `rd=0x%08x^/\|/&0x%08x=0x%08x` |
| mul/mulh/mulhsu/mulhu | rd,rs1,rs2 | `rd=0x%08x*0x%08x=0x%08x` |
| div/divu | rd,rs1,rs2 | `rd=0x%08x/0x%08x=0x%08x` |
| rem/remu | rd,rs1,rs2 | `rd=0x%08x%%0x%08x=0x%08x` |

Referencia real (add, presente nos 3 .out oficiais):
```
0x80000078:add    a1,zero,sp          a1=0x00000000+0x80007ff0=0x80007ff0
```

Referencia real (todas as 16 linhas M do `1_mul_div_rem.out`):
```
0x800000b8:mul    t0,a0,a1            t0=0xffffffff*0x0012d687=0xffed2979
0x800000bc:mulh   t1,t0,a2            t1=0xffed2979*0x0096b43f=0xfffff4e9
0x800000c0:mulhsu t2,a1,t0            t2=0x0012d687*0xffed2979=0x0012d524
0x800000c4:mulhu  t3,a1,a2            t3=0x0012d687*0x0096b43f=0x00000b16
0x800000cc:div    t0,a1,a0            t0=0x0012d687/0xffffffff=0xffed2979
0x800000d0:div    t1,a0,a0            t1=0xffffffff/0xffffffff=0x00000001
0x800000d4:div    t2,a1,zero          t2=0x0012d687/0x00000000=0xffffffff
0x800000d8:divu   t3,a1,a2            t3=0x0012d687/0x0096b43f=0x00000000
0x800000dc:divu   t4,a2,a0            t4=0x0096b43f/0xffffffff=0x00000000
0x800000e0:divu   t5,a0,zero          t5=0xffffffff/0x00000000=0xffffffff
0x800000e8:rem    t0,a1,a0            t0=0x0012d687%0xffffffff=0x00000000
0x800000ec:rem    t1,a1,a2            t1=0x0012d687%0x0096b43f=0x0012d687
0x800000f0:rem    t2,a2,zero          t2=0x0096b43f%0x00000000=0x0096b43f
0x800000f4:remu   t3,a0,a1            t3=0xffffffff%0x0012d687=0x001171e5
0x800000f8:remu   t4,a2,a1            t4=0x0096b43f%0x0012d687=0x00000007
0x800000fc:remu   t5,a1,zero          t5=0x0012d687%0x00000000=0x0012d687
```

**Decisoes de formatacao:**
- operando usa **os labels de rs1 e rs2** (`zero,sp`) — sem `x[...]`
- resultado dos shifts usa o **shamt = x_rs2 & 0x1F decimal** (`<<4`, `>>>4`)
- primeiro `0x%08x` do resultado = valor antigo de `x[rs1]`
- slt/sltu usam parenteses e `%u` booleano, mesma forma da Branch 3
- **mulhsu** imprime o rs2 pelo **valor bruto** (`x_rs2`), nao como unsigned
  de 64-bit — o `write_trace_R` usa `x[rs2]` cru e bate com a referencia
- mnemonico multipla (`mulhsu`/`divu`/`remu`) na col `%-7s` — nao estoura o
  campo

---

## 6. Protecao de x[0] (zero)

```c
if(rd != 0){
    x[rd] = result;   // escrita ignorada em x0
}
// trace SEMPRE imprime (referencia: `and zero,a0,a1`, `mul t0,zero,a1`)
```

O teste R-type terminou com `and zero,a0,a1` → imprimiu
`zero=0x12345678&0x00000004=0x00000000` e `x[0]` continuou 0.

---

## 7. Bugs Encontrados e Corrigidos Durante a Implementacao

1. **`get_4_0` sem `return`** — o corpo `value & 0x1F;` era uma expressao
   sem efeito (aviso `-Wunused-value`) e a funcao terminava sem retorno
   (aviso `-Wreturn-type`); o shamt usado nos shifts era lixo
   (comportamento indefinido). Corrigido com `return value & 0x1F;`.
2. **add/sub invertidos** — o `case 0x00` fazia `if(func7) result = soma`
   (add quando func7 != 0) e `else` subtracao. Como func7 0x00 e ADD e
   0x20 e SUB, as duas estavam trocadas. Corrigido para
   `if(func7 == 0x00) add ... else sub`.
3. **Fall-through no switch(func3)** — faltavam `break` nos cases 0x01,
   0x03, 0x04, 0x05, 0x06, 0x07; o resultado era sobrescrito pelo case
   seguinte (aviso `-Wimplicit-fallthrough`). Adicionados os `break`.
4. **`defalut:` em vez de `default:`** — rotulo comum (nao do switch); o
   bloco de erro nunca executava para func3 desconhecido. Corrigida a
   escrita (bug classico ja visto na Branch 2).
5. **`mulh` com operando errado** — usava `x[rs1] * x[rs1]` (rs1 ao quadrado)
   em vez de `x[rs1] * x[rs2]`; `mulh t1,t0,a2` da referencia exige rs2=a2.
6. **Trace das M faltando** — as 8 operacoes calculavam `result` sem chamar
   `write_trace_R`, o diff nao tinha nenhuma linha M.
7. **Conflito `if...if...else` no add/mul/sub** — o `else` prendia no `if`
   mais proximo e, para `add`, sobrescrevia o resultado com `sub` (trace do
   add impresso, registrador com o valor do sub). Corrigido com
   `else if(func7 == 0x01)`.
8. **Ramo `INT_MIN/-1` vazio no div** — `result` ficava `0` (inicializado)
   em vez de `0x80000000`. O teste oficial nao cobre esse caso, entao o
   diff passava mesmo assim; corretude da ISA exigia o `0x80000000`.
9. **Ramo `INT_MIN%-1` vazio no rem** — ficava correto por acidente
   (`result` ja inicia 0); tornado explicito (`result = 0;`) para nao
   depender da inicializacao.
10. **Typo `f` no lugar de `if`** (div) — impedia a compilacao.

---

## 8. Testes Realizados

### 8.1 Por que os .hex oficiais NAO servem nesta fase

Mesma restricao das Branches 2/3: execucao linear (sem JAL) morre no padding
de zeros em 0x80000034 antes do codigo CRT. Ainda: o `1_mul_div_rem.hex`,
carregado por JTAG via CRT, usa `jal`/`jalr`, `sw`/`lw` e `blt` —
dependentes das Branches 5-6. Nao executa linearmente nesta fase.
Solucao: hex sintetico linear (sem CRT).

### 8.2 Teste sintetico R-type (aprovado — diff IDENTICO)

`tests/b5_rtype.hex` — programa linear com LUI/ADDI (setup) + **todas as
10 R-type** + ebreak:
```
lui a0,0x12345        ; a0 = 0x12345000
addi a0,a0,0x678      ; a0 = 0x12345678
addi a1,zero,0x004    ; a1 = 4
add  a2,a0,a1         ; 0x1234567c
sub  a3,a0,a1         ; 0x12345674
sll  a4,a0,a1         ; a0<<4 = 0x23456780
slt  a5,a0,a1         ; 0x12345678<4 (signed) = 0
sltu a6,a0,a1         ; 0x12345678<4 (unsigned) = 0
xor  a7,a0,a1         ; 0x1234567c
or   t3,a0,a1         ; 0x1234567c
and  t4,a0,a1         ; 0x00000000
srl  t5,a0,a1         ; 0x01234567 (logico)
sra  t6,a0,a1         ; 0x01234567 (positivo, igual ao srl)
addi t0,zero,-16      ; t0 = 0xfffffff0
sra  s0,t0,a1         ; 0xffffffff (aritmetico, propaga sinal)
srl  s1,t0,a1         ; 0x0fffffff (logico)
slt  s2,t0,a1         ; -16 < 4 signed = 1
sltu s3,t0,a1         ; 0xfffffff0 < 4 unsigned = 0
addi s4,zero,0x024    ; s4 = 36
sll  s5,a0,s4         ; shamt = 36 & 0x1F = 4 -> 0x23456780
and  zero,a0,a1       ; x0 protegido
ebreak
```
Cobriu: add/sub, signed vs unsigned (slt/sltu com `t0` negativo), srl
(logico com `t0`) vs sra (aritmetico com `t0`), shamt > 31 em `rs2`
(s4 = 36 → shamt 4), e writeback em `x0`.

```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador
./simulador tests/b5_rtype.hex /tmp/b5.out
diff tests/b5_rtype.out /tmp/b5.out   # IDENTICO (21 linhas)
```

### 8.3 Teste sintetico Ext M (aprovado — diff IDENTICO)

`tests/b10_m.s` -> `tests/b10_m.hex` -> `tests/b10_m.out` (21 linhas: 5 de
setup U/I + 16 M), com os MESMOS valores de registradores de
`1_mul_div_rem` (a0=0xffffffff, a1=0x0012d687, a2=0x0096b43f) e as MESMAS
16 operacoes M:
```asm
li   a0, -1
lui  a1, 0x12d ; addi a1,a1,0x687   ; 0x0012d687
lui  a2, 0x96b ; addi a2,a2,0x43f   ; 0x0096b43f
; mul / mulh / mulhsu / mulhu  (4)
; div x3, divu x3, rem x3, remu x3 (12)
ebreak
```

```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador
./simulador tests/b10_m.hex /tmp/b10.out
diff tests/b10_m.out /tmp/b10.out      # IDENTICO (21 linhas)
```

### 8.4 Validacao cruzada com a referencia oficial

As 16 linhas M de `/tmp/b10.out` foram comparadas com as linhas 22-25,
28-33 e 36-41 de `tests/1_mul_div_rem.out` — **16/16 identicas**
(incluindo os 4 casos por zero: div/divu, rem/remu).

### 8.5 Amostra validada (linhas notaveis)

```
0x8000000c:add    a2,a0,a1            a2=0x12345678+0x00000004=0x1234567c
0x80000010:sub    a3,a0,a1            a3=0x12345678-0x00000004=0x12345674
0x80000038:sra    s0,t0,a1            s0=0xfffffff0>>>4=0xffffffff
0x8000003c:srl    s1,t0,a1            s1=0xfffffff0>>4=0x0fffffff
0x80000040:slt    s2,t0,a1            s2=(0xfffffff0<0x00000004)=1
0x80000044:sltu   s3,t0,a1            s3=(0xfffffff0<0x00000004)=0
0x8000004c:sll    s5,a0,s4            s5=0x12345678<<4=0x23456780
0x80000050:and    zero,a0,a1          zero=0x12345678&0x00000004=0x00000000
```

### 8.6 Edge case INT_MIN/-1 (fora da referencia, conferido)

Teste avulso (fora do repo):
```
div t0,a0,a1 -> t0=0x80000000/0xffffffff=0x80000000   ; INT_MIN / -1 = INT_MIN
rem t1,a0,a1 -> t1=0x80000000%0xffffffff=0x00000000   ; INT_MIN % -1 = 0
```

### 8.7 Regressao (aprovado)

```bash
./simulador tests/1_empty.hex /dev/null   # exit 0, sem segfault
```

**Limpeza pos-fase:** os arquivos sinteticos (`b4_itype.*`, `b5_rtype.*`)
e os testes avulsos de debug (`logical_test.*`, `shift_test.*`) foram
removidos de `tests/`. O `b10_m.*` (ext M) foi mantido. Os testes de
referencia oficiais (`1_empty`, `1_factorial`, `1_mul_div_rem`) foram
mantidos para a validacao final. O programa de teste geral sera criado ao
fim de todas as branches.

---

## 9. Decisoes de Implementacao

| Decisao | Escolhido | Motivacao |
|---------|-----------|-----------|
| Selecao | `switch(func3)` + `if(func7)` nos pares R/M | herda padrao da Branch 3 |
| add vs sub | `if(func7 == 0x00)` add / `else if(0x01)` mul / `else` sub | comparacao especifica (0x00/0x20/0x01) |
| srl vs sra | `if(func7 == 0x00)` logico / `else if(0x01)` divu / `else` aritmetico | mesmo func3 0x5 |
| shamt | `get_4_0(x[rs2])` = `x[rs2] & 0x1F` | ISA; cobre shamt > 31 |
| slt vs sltu | cast `int32_t` / comparacao em `uint32_t` | signed / unsigned |
| sra | `(int32_t)x[rs1] >> shamt` | aritmetico com propagacao de sinal |
| Dispatche M | `if(func7 == 0x01)`/`else` dentro de cada `case func3` | integra-se ao R-type sem duplicar writeback |
| MUL | `get_31_0((int64_t)(int32_t)rs1 * (int64_t)(int32_t)rs2)` | low 32 (cast signed a 64-bit) |
| MULH/MULHSU/MULHU | `get_63_32(produto64)` | high 32; mulhsu zera-extende rs2 |
| DIV/DIVU por zero | `0xFFFFFFFF` | ISA + referencia (t2/t5) |
| REM/REMU por zero | `x[rs1]` (dividendo) | ISA + referencia (t2/t5) |
| Overflow signed | div `0x80000000`, rem `0` | ISA; desvia antes do `/` e `%` (UB em C) |
| Leitura | `x[rs1]`/`x[rs2]` lidos antes do writeback | `rd == rs1` (ref `add a1,zero,sp`) |
| Operando | `"%s,%s,%s"` (labels) | referencia `a1,zero,sp` |
| Resultado shift | shamt decimal `%u` | padrao slli (col 38) |
| Trace | `write_trace_R` com `write_trace` interno | mesmo estilo da `write_trace_I` (Branch 3) |
| Protecao x0 | trace antes; `if(rd != 0) x[rd] = result` | padrao Branch 2 |

---

## 10. Pontos de Atencao Herdados / Novos

1. O molde `write_trace` DEVE ser preservado — as Branches 5-6 o usam;
   `write_trace_R` so delega a ele.
2. `x[rs1]`/`x[rs2]` devem ser lidos ANTES do writeback (`rd == rs1/rs2`
   e comum); a funcao le o valor antigo internamente.
3. `srl` vs `sra` depende do `func7` no `case 0x05` — sem ele sra vira srl
   silencioso.
4. **`else` puro nos ramos M** (mulh/mulhsu/mulhu/div/rem/remu): um `func7`
   invalido (ex.: `0x20` com func3 0x01) executa como M silenciosamente em
   vez de cair no erro — aceitavel para hex validos, registrar para o
   programa final.
5. **Divisoes por zero e INT_MIN/-1 sao UB em C** — sempre desviar antes do
   `/` e `%`.
6. Coluna 38 e fragil: qualquer espaco extra em `%s` quebra o diff; conferir
   sempre com o `.out` de referencia.
7. Nao usar `uimm` como shamt em sll/srl/sra (uimm e do formato I); o shamt
   R-type vem sempre de `x[rs2] & 0x1F`.
8. **mulhsu nao pode converter rs2 para int32** antes do produto — ele e
   zero-estendido (`(uint64_t)x[rs2]`).

---

## 11. Pendente para as Proximas Branches

- **Branch 5 (Loads + Stores):** `case 0x03` (lb, lh, lw, lbu, lhu) e
  `case 0x23` (sb, sh, sw) — `imm_I` e `imm_S` ja declarados no fetch
- **Branch 6 (Branches + Saltos + ebreak):** `case 0x63` (beq, bne, blt,
  bge, bltu, bgeu), `case 0x67` (jalr) e `case 0x6F` (jal) — `imm_B` e
  `imm_J` ja montados no fetch; `case 0x73` + trace `0x%08x:ebreak`

---

## 12. Riscos Observados

1. **Overflow de 64 bits** — sem os casts `(int64_t)`/`(uint64_t)`, as MULH
   retornariam lixo ao truncar o produto em 32 bits (o teste sintetico
   valida).
2. **UB otimizado pelo compilador** — `INT_MIN/-1` e `INT_MIN%-1` se nao
   desviados antes; os branches dedicados eliminam o UB (sem precisar de
   `-fwrapv`).
3. **`mulhsu`** — produto `(int64_t)(int32_t)rs1 * (uint64_t)rs2` promove
   para `uint64_t`; o high 32 e o esperado pela ISA.
4. **`func7` esquecido nos ramos M** — sem `else if(func7 == 0x01)` (no add
   e no srl/sra), mul/divu virariam add/srl silenciosamente.
5. **func7 esquecido no case 0x05** — sem ele, sra vira srl silencioso
   (erro classico; o encoding do teste usa `0x40` de funcao7).
6. **sra em C** — `>>` de `int32_t` negativo e aritmetico no GCC
   (assumido; corretamente castado antes do deslocamento).
7. **Casts de promocao em shifts** — `x[rs1] << get_4_0(x[rs2])`: inteiros
   de 32 bits deslocados por 0-31 (pos-mascara) sao bem definidos.
8. **Writeback antes do trace** — quebraria o valor mostrado de x_rs1/x_rs2
   quando rd == rs1/rs2; mantida a ordem "trace antes do writeback".
9. **Fetch fora de bounds** — o check `pc - OFFSET > MEM_SIZE-4` ja existia
   antes desta fase e permanece (protecao contra segfault).