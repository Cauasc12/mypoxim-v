# Branch Fase 6 - Conclusao: Branches + Saltos + EBREAK (OP=0x63/0x67/0x6F/0x73)

## Visao Geral

A Branch 6 foi concluida — a **ultima do RV32IM**. Com as 9 instrucoes de
desvio e parada implementadas, o simulador executa o CRT oficial de ponta a
ponta e os **3 testes oficiais passam pela primeira vez com diff identico**
(`1_empty`, `1_factorial`, `1_mul_div_rem`). Total: **46 instrucoes** do
RV32IM completas.

**Implementado nesta fase:**

- **Branches (opcode `0x63`):** `beq`, `bne`, `blt`, `bge`, `bltu`, `bgeu` —
  calculo de `taken` por `func3`, `new_pc` = destino ou `pc+4`, e
  `pc = new_pc - 4` (compensa o `pc += 4` do fim do loop); sem writeback
- **Saltos (opcode `0x6F`/`0x67`):** `jal` (`x[rd]=pc+4`, `pc = pc+sext(imm_J)`)
  e `jalr` (`x[rd]=pc+4`, `pc = (x[rs1]+sext(imm_I)) & ~1`) — leitura de
  `x[rs1]` **antes** do writeback (alias `rd==rs1`) e validacao de `func3`
- **Controle (opcode `0x73`):** `ebreak` (`funct12 == 0x001`) imprime
  `0x%08x:ebreak` (fprintf dedicado, **sem** o molde `write_trace`) e `run = 0`
- **Helpers de trace:** `write_trace_B`, `write_trace_JAL`, `write_trace_JALR`
  + `b_type_op`, todos delegando ao molde `write_trace()` da Branch 2
  (coluna 38)

**NAO implementado nesta fase:** nenhuma instrucao — e a fase final das
instrucoes. Ficam pendentes apenas questoes de infraestrutura/scanner
(secao 12).

---

## 1. Arquivo de Origem

**Nome:** `c_programs/main.c` (continua arquivo unico)

**Compilacao (a partir da raiz do projeto):**
```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador
```
Compila com **exit 0 e zero warnings**. Os avisos pendentes das fases
anteriores (`imm_I` em 0x67, `imm_B`, `imm_J`, fall-through do 0x06)
**deixaram de existir**.

**Estrutura:** funcoes `write_trace_B`/`write_trace_JAL`/`write_trace_JALR`
no fim do arquivo (apos `main`, apos `write_trace_S`) com **prototipos no
topo** (linhas ~54-67), mantendo o padrao I/R/L/S.

**Include/fetch reutilizado:** `rd`, `rs1`, `rs2`, `imm` (I/B), `imm20` (J),
`func3`, `x`, `x_label`, `pc`, `mem` — nenhum include novo.

---

## 2. Decodificacao nos Cases 0x63 / 0x67 / 0x6F / 0x73

### 2.1 Branches (0x63) — `main.c:505`

| Mnemonico | func3 | Condicao | Operador trace |
|-----------|-------|----------|----------------|
| beq  | 000 | `x[rs1] == x[rs2]`            | `==` |
| bne  | 001 | `x[rs1] != x[rs2]`            | `!=` |
| blt  | 100 | `(int32_t)x[rs1] < (int32_t)x[rs2]`  | `<`  |
| bge  | 101 | `(int32_t)x[rs1] >= (int32_t)x[rs2]` | `>=` |
| bltu | 110 | `x[rs1] < x[rs2]` (unsigned)  | `<`  |
| bgeu | 111 | `x[rs1] >= x[rs2]` (unsigned) | `>=` |

Imediato: `imm_B = sign_extension(((imm>>11 & 1)<<12) | ((rd & 1)<<11) |
(imm & 0x7E0) | (rd&0x1E), 13)` — mesmo campo bruto usado pelo trace
(`disp = imm_B >> 1`, exibido `0x%03x`).

### 2.2 Saltos (0x6F/0x67) — `main.c:630` / `main.c:446`

| Mnemonico | Opcode | func3 | Operacao | Validacao |
|-----------|--------|-------|----------|-----------|
| jal  | 0x6F | — | `x[rd]=pc+4`; `pc = pc + sext(imm_J)` | — |
| jalr | 0x67 | 000   | `x[rd]=pc+4`; `pc = (x[rs1] + sext(imm_I)) & ~1` | `func3 != 0` -> erro + `run=0` |

- `jal`: `new_pc = pc + imm_J`; trace com `pc` **original**; `pc = new_pc - 4`
- `jalr`: `sum_pc = x[rs1] + imm_I`; trace exibe **`sum_pc` nao mascarado**
  (referencia: `pc=0x800000ac+0x00000000`); execucao usa `(sum_pc & ~1) - 4`
- `x[rs1]` lido antes de qualquer writeback (alias `rd == rs1`)

### 2.3 EBREAK (0x73) — `main.c:647`

```c
case 0x73:{
    if(instruction>>20 == 0x001){          // funct12 == 0x001
        fprintf(output, "0x%08x:ebreak\n", pc);   // NAO usa write_trace
        run = 0;
    }
    break;
}
```

---

## 3. Estrutura Final dos Cases

### 3.1 Case 0x63 (BRANCH) — `main.c:505`

```c
case 0x63:{                                    // BRANCH
    const uint32_t imm_B = sign_extension(((imm>>11 & 1)<<12) | ((rd & 1)<<11) | (imm & 0x7E0) | (rd&0x1E), 13);
    uint32_t taken;
    uint32_t new_pc;
    switch(func3){
        case 0x00: taken = x[rs1] == x[rs2];             break; // beq
        case 0x01: taken = x[rs1] != x[rs2];             break; // bne
        case 0x04: taken = (int32_t)x[rs1] <  (int32_t)x[rs2]; break; // blt
        case 0x05: taken = (int32_t)x[rs1] >= (int32_t)x[rs2]; break; // bge
        case 0x06: taken = x[rs1] < x[rs2];              break; // bltu
        case 0x07: taken = x[rs1] >= x[rs2];             break; // bgeu
        default:{ fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode); run = 0; }
    }
    new_pc = taken ? pc + imm_B : pc + 4;
    write_trace_B(output, pc, instruction, x_label, x, mnemonico, taken, new_pc);
    pc = new_pc - 4;             // compensa o pc+=4 do fim do loop
    break;
}
```

> No codigo real cada sub-case tem seu proprio `write_trace_B` com o
> mnemonico literal (`"beq"`...`"bgeu"`); sem writeback nos branches.

### 3.2 Case 0x6F (JAL) — `main.c:630`

```c
case 0x6F:{                                    // JAL
    const uint32_t imm_J = sign_extension(imm20, 20) << 1;
    uint32_t result  = pc + 4;                 // link (pc original)
    uint32_t new_pc  = pc + imm_J;             // destino (pc original)
    write_trace_JAL(output, pc, instruction, x_label, new_pc, result);
    pc = new_pc - 4;                           // compensa pc+=4
    if(rd != 0){
        x[rd] = result;                        // protecao de x0
    }
    break;
}
```

### 3.3 Case 0x67 (JALR) — `main.c:446`

```c
case 0x67:{                                    // JALR
    const uint32_t imm_I = sign_extension(imm, 12);
    uint32_t result = 0;
    uint32_t sum_pc;
    if(func3 == 0x00){
        result = pc + 4;
        sum_pc = x[rs1] + imm_I;               // lido ANTES do writeback
        write_trace_JALR(output, pc, instruction, x_label, sum_pc, result);
        if(rd != 0){
            x[rd] = result;
        }
        pc = (sum_pc & ~1) - 4;                // mascara + compensa pc+=4
    }
    else{
        fprintf(stderr, "Error: Instrucao desconhecida (jalr func3 != 0). Opcode = 0x%02x\n", opcode);
        run = 0;
    }
    break;
}
```

---

## 4. Funcoes de Apoio

### 4.1 write_trace_B + b_type_op — `main.c:843`

```c
static const char* b_type_op(const char* operation){
    if(!strcmp(operation, "beq")) return "==";
    if(!strcmp(operation, "bne")) return "!=";
    if(!strcmp(operation, "blt") || !strcmp(operation, "bltu")) return "<";
    return ">=";                  // bge, bgeu
}
static void write_trace_B(FILE *output, uint32_t pc, uint32_t instruction,
    const char* const* x_label, const uint32_t* x,
    const char* operation, uint32_t taken, uint32_t new_pc){
    const uint8_t  rs1 = (instruction >> 15) & 0x1F;
    const uint8_t  rs2 = (instruction >> 20) & 0x1F;
    const uint16_t disp = ((instruction >> 31) & 1) << 11
                        | ((instruction >> 7)  & 1) << 10
                        | ((instruction >> 25) & 0x3F) << 4
                        | ((instruction >> 8)  & 0xF);            // imm_B >> 1
    char operands[16];
    char result_str[48];
    snprintf(operands, sizeof(operands), "%s,%s,0x%03x",
            x_label[rs1], x_label[rs2], disp);
    snprintf(result_str, sizeof(result_str), "(0x%08x%s0x%08x)=%u->pc=0x%08x",
            x[rs1], b_type_op(operation), x[rs2], taken, new_pc);
    write_trace(output, pc, operation, operands, result_str);
}
```

### 4.2 write_trace_JAL — `main.c:869`

Operandos `"%s,0x%05x"` (`rd` + imediato J **dividido por 2**, campo bruto
de 20 bits — mesmo `imm20` do fetch): target `+0xa0` -> `0x00050`,
offset `-0x68` -> `0xfffcc`. Resultado `"pc=0x%08x,%s=0x%08x"`.

```c
static void write_trace_JAL(FILE *output, uint32_t pc, uint32_t instruction,
    const char* const* x_label, uint32_t new_pc, uint32_t rd_val){
    const uint8_t  rd   = (instruction >> 7) & 0x1F;
    const uint32_t disp = ((instruction >> 31) & 1) << 19
                        | ((instruction >> 12) & 0xFF) << 11
                        | ((instruction >> 20) & 1) << 10
                        | ((instruction >> 21) & 0x3FF);          // imm_J >> 1
    ...
    snprintf(operands, sizeof(operands), "%s,0x%05x", x_label[rd], disp);
    snprintf(result_str, sizeof(result_str), "pc=0x%08x,%s=0x%08x", new_pc, x_label[rd], rd_val);
    write_trace(output, pc, "jal", operands, result_str);
}
```

### 4.3 write_trace_JALR — `main.c:888`

Operandos `"%s,%s,0x%03x"` (`rd,rs1` + imediato I **cru**, 12 bits).
Resultado `"pc=0x%08x+0x%08x,%s=0x%08x"` — soma **nao mascarada**
(`sum_pc`) + `rd = pc+4`. O imediato do result e o `imm_I`
sign-extendido 32 bits (via `sign_extension` interno).

### 4.4 EBREAK

Sem helper — `<fprintf>` dedicado inline no case (decisao de implementacao,
secao 10): o molde `write_trace()` adicionaria padding `%-20s`/`%s` e
quebraria a linha de referencia `0x80000094:ebreak`.

---

## 5. Formato Exato do Trace (validado na referencia)

| Instrucao | operands (%-20s) | result |
|-----------|------------------|--------|
| beq/bne | `rs1,rs2,0x%03x` | `(0x%08x==/!=0x%08x)=%u->pc=0x%08x` |
| blt/bltu | `rs1,rs2,0x%03x` | `(0x%08x<0x%08x)=%u->pc=0x%08x` |
| bge/bgeu | `rs1,rs2,0x%03x` | `(0x%08x>=0x%08x)=%u->pc=0x%08x` |
| jal  | `rd,0x%05x` | `pc=0x%08x,rd=0x%08x` |
| jalr | `rd,rs1,0x%03x` | `pc=0x%08x+0x%08x,rd=0x%08x` |
| ebreak | — | linha limpa `0x%08x:ebreak` (sem col 38) |

Referencias reais do CRT (identicas as produzidas pelo simulador):
```
0x80000058:blt    a0,a1,0xffc         (0x800000e4<0x800000e0)=0->pc=0x8000005c
0x800000c0:bne    a0,zero,0x006       (0x00000005!=0x00000000)=1->pc=0x800000cc
0x80000000:jal    zero,0x00050        pc=0x800000a0,zero=0x80000004
0x800000a8:jal    ra,0xfffcc          pc=0x80000040,ra=0x800000ac
0x8000005c:jalr   zero,ra,0x000       pc=0x800000ac+0x00000000,zero=0x80000060
0x80000094:ebreak
```

**Decisoes de formatacao:**
- Imediatos B/J exibidos **divididos por 2** (`imm_B >> 1`, `imm_J >> 1`) —
  campo bruto da ISA sem o bit 0; JALR exibe o imediato I **cru** (padrao
  `write_trace_I`)
- O `->pc` dos branches mostra `new_pc` (destino se tomado, `pc+4` se nao)
- O `pc=0x%08x` do jalr e a soma **nao mascarada** (referencia confirma)
- `ebreak` nao passa por `write_trace` (hexdump da referencia: sem padding)

---

## 6. Protecao de x[0] (zero)

Branches nao escrevem; `jal`/`jalr` fazem writeback so se `rd != 0`, mas o
trace **sempre imprime** o valor do link (referencia: `zero=0x80000004`,
`zero=0x80000060`):

```c
if(rd != 0){
    x[rd] = result;   // escrita ignorada em x0
}
```

---

## 7. Bugs Encontrados e Corrigidos Durante a Implementacao

1. **Rascunho comparava `rs1`/`rs2` (indices) em vez de `x[rs1]`/`x[rs2]`**
   (valores) — todas as 6 condicoes erradas.
2. **`bltu` (func3 0x06) sem `break`** — fall-through para `bgeu`; gcc
   reportava `-Wimplicit-fallthrough`.
3. **`bge`/`bgeu` usavam `>` em vez de `>=`.**
4. **`pc += imm_B` off-by-4** — o loop soma `pc += 4`; correcao
   `pc = new_pc - 4` em todas as instrucoes que pulam.
5. **Trace com prefixo errado** — escrever com `pc` ja somado; passou a
   calcular `new_pc` **sem mutar `pc`** e chamar o trace com o `pc` original.
6. **`bne` tomado em loop infinito** — `new_pc` nunca era reatribuido no
   ramo tomado.
7. **JAL: `pc += imm_J` esquecia o `- 4`.**
8. **JALR: faltava `& ~1` e `- 4`; `func3` nao validado; `result` nao
   inicializado (warning `-Wmaybe-uninitialized`).**
9. **`& -1` (identidade) no lugar de `& ~1`** — nao limpava o bit 0.
10. **`printf(stderr, ...)` em vez de `fprintf`** — erro de compilacao.
11. **EBREAK sem `break`** — fall-through no `default` imprimia erro no
    stderr apos todo teste oficial; e `;` solto apos o bloco.
12. **JALR passava o alvo mascarado ao trace** em vez da soma nao mascarada
    (`sum_pc = x[rs1] + imm_I; new_pc = sum_pc & ~1`).
13. **Referencias de regressao desatualizadas** — `b10_m`/`b5_ls` foram
    geradas antes do `ebreak` imprimir trace; `.out` regerados com a linha
    final `:ebreak` (o `.s` ja terminava em `ebreak`).

---

## 8. Testes Realizados

### 8.1 Testes oficiais (APROVADOS — diff IDENTICO) ✅

**Primeira vez no projeto que os testes oficiais passam de ponta a ponta:**

```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador
for t in 1_empty 1_factorial 1_mul_div_rem; do
    ./simulador tests/$t.hex /tmp/$t.out
    diff tests/$t.out /tmp/$t.out && echo "$t IDENTICO"
done
```

| Teste | Linhas | Resultado |
|-------|--------|-----------|
| `1_empty` | 26 | IDENTICO |
| `1_factorial` | 101 | IDENTICO |
| `1_mul_div_rem` | 57 | IDENTICO |

Cobertura real do CRT: 13x `jal` (vetor de traps), `jalr` com `<-0x000>`,
`blt`, `bne` (fatorial/CRC), `ebreak` final — coluna 38 e linha `ebreak`
sem espacos corretas.

### 8.2 Regressao (APROVADO — diff IDENTICO)

`b10_m` (R-type + M ext) e `b5_ls` (loads/stores) com referencias `.out`
**regeradas** para incluir a linha final `:ebreak` (eram da epoca em que
`ebreak` nao emitia trace). Agora:

```bash
./simulador tests/b10_m.hex /tmp/m.out  && diff tests/b10_m.out /tmp/m.out   # IDENTICO
./simulador tests/b5_ls.hex  /tmp/ls.out && diff tests/b5_ls.out  /tmp/ls.out # IDENTICO
```

### 8.3 Compilacao

```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador   # exit 0, ZERO warnings
```

Warnings das fases anteriores (imm_I no 0x67, imm_B, imm_J, fall-through
0x06) todos eliminados.

---

## 9. Decisoes de Implementacao

| Decisao | Escolhido | Motivacao |
|---------|-----------|-----------|
| Selecao branches/saltos | `switch(opcode)` + `if(func3)` | herda padrao das fases 3-5 |
| Controle de PC | `new_pc = taken ? pc+imm : pc+4`; `pc = new_pc - 4` | compensa o `pc += 4` do loop, uniforme em 0x63/0x6F/0x67 |
| Comparacoes blt/bge | cast `(int32_t)` | signed vs unsigned (ISA) |
| `jalr` alvo | `(sum_pc & ~1) - 4` | mascara bit 0 + compensacao |
| `jalr` trace | exibe `sum_pc` (soma **nao** mascarada) | referencia explicita (`pc=0x800000ac+0x00000000`) |
| Ordem alias | `x[rs1]` lido antes do writeback | `jalr rd, rs1` nao pode vazar o novo valor |
| `func3` do jalr | validado (`!= 0` -> erro + `run=0`) | ISA nao define outro uso do 0x67 |
| Helper B | `b_type_op` + `write_trace_B` | padrao `i_type_op`/`r_type_op` |
| Helpers saltos | `write_trace_JAL`/`write_trace_JALR` | padrao L/S, dados extraidos de `instruction` |
| Trace JAL | `"%s,0x%05x"` + `pc=0x%08x,%s=0x%08x` | imediato exibido `/2` (campo bruto) |
| Trace JALR | `"%s,%s,0x%03x"` + `pc=0x%08x+0x%08x` | imm I cru + imm_I sext no result |
| `ebreak` | `fprintf` dedicado inline | molde `write_trace` adicionaria padding (quebraria a linha) |
| Protecao `x[0]` | `if(rd != 0)`; trace sempre imprime | padrao fases 2-5; referencia (`zero=...`) |

---

## 10. Pontos de Atencao Herdados / Novos

1. O molde `write_trace()` (coluna 38) e a base de todos os helpers — o
   `ebreak` e a **unica** excecao e **nao** deve passar por ele (padding
   quebraria a referencia).
2. `new_pc` sempre e calculado **sem mutar `pc`** antes do trace — o
   prefixo `0x%08x:` usa o endereco da propria instrucao.
3. **Memoria nao zerada** (`malloc`): o CRT grava `.data` via `sw` antes de
   ler, portanto os testes oficiais passam — segue pendente a decisao do
   `calloc`/bounds (secao 12).
4. **Bounds check nao implementado** — enderecos validos nao estouram
   `mem`; acesso fora de [OFFSET, OFFSET+MEM_SIZE) e UB (risco aceito).
5. Coluna 38 fragil — validado sempre contra `.out`.
6. O `& ~1` do jalr nao e exercitado pelos testes oficiais (alvos sempre
   pares); cobertura sintetica opcional (`jalr` a endereco impar).
7. Regressao `b10_m`/`b5_ls` teve `.out` **atualizado** com a linha final de
   `ebreak` — conferir no git que so a linha final foi adicionada.

---

## 11. Pendente para as Proximas Etapas

Com a Branch 6, o **RV32IM completo esta implementado (46 instrucoes)**.
Restam itens de infraestrutura/validacao, fora do escopo de instrucoes:

- **Scanner de validacao do projeto** (45 instrucoes + ebreak no trace) —
  rodar o scanner do professor sobre os `.out` oficiais
- **Memoria zerada/bounds:** decidir `calloc` + bounds check (risco
  herdado da fase 5) antes da entrega final
- **Cobertura sintetica opcional** (`tests/b6`): `beq`/`bge`/`bltu`/`bgeu`
  (o CRT oficial nao os usa), `jal` em ambos sentidos com sinal e `jalr`
  com imediato nao-zero e alvo impar (`& ~1`)

---

## 12. Referencias Cruzadas

- `BRANCH_FASE6_PLANO.md` — plano transformado neste documento (diffs:
  `ebreak` inline, `b_type_op`, JALR trace com `sum_pc`, regressao `.out`
  atualizada).
- `PLANO_PROJETO_V1.md` — Secao 6, Branch 6: **concluida** nesta fase; status
  da tabela 6.1 atualizado (todas as branches ✅).
- `OUTPUT` — linhas 46-54: template oficial dos 9 traces da Branch 6.
- `tests/1_empty|1_factorial|1_mul_div_rem.{out,hex}` — **agora com diff
  identico** (marco do projeto).
- `tests/b5_ls|b10_m.{out}` — regressao com `.out` regenerados (linha de
  `ebreak` inclusa).
- `BRANCH_FASE2_V1.md` — molde `write_trace`, imediatos B/J/I.
- `BRANCH_FASE5_V1.md` — Secao 12 registrava 0x63/0x67/0x6F/0x73 como pendente
  desta fase.