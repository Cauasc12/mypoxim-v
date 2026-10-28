# Branch Fase 3 - Conclusao: Instrucoes I-Type (OP-IMM)

## Visao Geral

A Branch 3 foi concluida. As **9 instrucoes do formato I sem memoria**
(opcode `0x13`, OP-IMM) sao executadas, fazem writeback com protecao de
`x[0]` e emitem trace identico as referencias:

- `addi`, `slti`, `sltiu`, `xori`, `ori`, `andi` (imediato I sign-extendido)
- `slli`, `srli`, `srai` (shamt de 5 bits, [24:20])

**Implementado nesta fase:**
1. Substituicao do bloco de "rascunho" do `case 0x13` (func3 errados, `rs1`
   usado como valor, sem trace) por um `switch(func3)` completo, com
   `func7` diferenciando SRAI de SRLI
2. Execucao + writeback de todas as 9 instrucoes, sempre sobre o **valor**
   `x[rs1]` (nunca o indice `rs1`)
3. Padronizacao do trace I-type pela funcao `write_trace_I()`, que reutiliza
   o molde `write_trace()` da Branch 2 (coluna 38)
4. Helpers `i_type_kind()` e `i_type_op()` que derivam formato e operador
   (`+`, `^`, `|`, `&`, `<<`, `>>`, `>>>`) a partir do mnemonico

**NAO implementado nesta fase:** R-type + Ext M (`0x33`), loads/stores
(`0x03`/`0x23`), branches (`0x63`), saltos (`0x67`/`0x6F`), e o trace do
`ebreak`. Seguem para as Branches 4-6.

---

## 1. Arquivo de Origem

**Nome:** `c_programs/main.c` (continua arquivo unico)

**Compilacao (a partir da raiz do projeto):**
```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador
```
Compila com exit 0. Restam apenas avisos de variaveis declaradas e ainda nao
usadas (`imm_I` em 0x03/0x67, `imm_S`, `imm_B`, `imm_J`, `rs2`) — cada um
sera ocupado pelas Branches 4-6.

**Includes:** `<string.h>` passa a ser usado de fato (**strcmp** nos helpers
`i_type_kind`/`i_type_op`). Nenhum include novo.

---

## 2. Execucao e Writeback (case 0x13)

### 2.1 Estrutura final

```c
case 0x13:{
    const uint32_t imm_I = sign_extension(imm, 12);
    uint32_t result = 0;
    switch(func3){
        case 0x0: result = x[rs1] + imm_I;             write_trace_I(output, pc, instruction, x_label, x, "addi",  result); break;
        case 0x01: result = x[rs1] << uimm;            write_trace_I(output, pc, instruction, x_label, x, "slli",  result); break;
        case 0x02: result = (int32_t)x[rs1] < (int32_t)imm_I ? 1 : 0;
                                                       write_trace_I(output, pc, instruction, x_label, x, "slti",  result); break;
        case 0x03: result = x[rs1] < imm_I ? 1 : 0;
                                                       write_trace_I(output, pc, instruction, x_label, x, "sltiu", result); break;
        case 0x04: result = x[rs1] ^ imm_I;            write_trace_I(output, pc, instruction, x_label, x, "xori",  result); break;
        case 0x05:
            if(func7 == 0x20){                          // srai (aritmetico)
                result = (uint32_t)((int32_t)x[rs1] >> uimm);
                write_trace_I(output, pc, instruction, x_label, x, "srai", result);
            } else {                                    // srli (logico)
                result = x[rs1] >> uimm;
                write_trace_I(output, pc, instruction, x_label, x, "srli", result);
            }
            break;
        case 0x06: result = x[rs1] | imm_I;            write_trace_I(output, pc, instruction, x_label, x, "ori",   result); break;
        case 0x07: result = x[rs1] & imm_I;            write_trace_I(output, pc, instruction, x_label, x, "andi",  result); break;
        default:
            fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode);
            run = 0;
    }
    if(rd != 0){
        x[rd] = result;
    }
    break;
}
```

### 2.2 Decisoes de operacao

- **slti** compara **signed** (`int32_t`); **sltiu** compara **unsigned**
  (`uint32_t`) — ambos usam o MESMO `imm_I` sign-extendido; so muda o tipo
- **srai** usa `(int32_t)x[rs1] >> uimm` (propaga o bit de sinal) e o
  resultado volta para `uint32_t`; **srli** usa `x[rs1] >> uimm` (logico)
- `uimm` (bits [24:20]) e reaproveitado do fetch — nao e recalculado
- nenhuma instrucao altera o `pc`; o avanco continua so no `pc += 4` do loop
- shifts em RV32 usam os 5 bits de `uimm` (max 31)

---

## 3. Funcoes de Apoio

Para nao repetir o par `snprintf(operands) + snprintf(result_str) +
write_trace(...)` em todos os 8 casos, criou-se uma funcao unica de trace
dos I-type. Ela recebe **7 argumentos** (opcao "nivel 2": sem struct) e
**extrai os campos da instrucao internamente**:

```c
void write_trace_I(FILE *output, uint32_t pc, uint32_t instruction,
                   const char* const* x_label, const uint32_t* x,
                   const char* operation, uint32_t result)
```

- Deriva `rd`, `rs1`, `imm_raw` (12 bits crus), `shamt`, `imm_I`
  (sign-extendido) e `x_rs1 = x[rs1]` (o valor ANTIGO — importante quando
  `rd == rs1`, ex. `addi a0,a0,...`)
- Monta os buffers `operands[16]`/`result_str[48]` locais com `snprintf` e
  chama `write_trace(output, pc, operation, operands, result_str)`

Os dois helpers evitam cadeias `if` repetidas de formatacao:

```c
int i_type_kind(const char* operation){
    if(!strcmp(operation, "slti") || !strcmp(operation, "sltiu")) return 1; // comparacao
    if(!strcmp(operation, "slli") || !strcmp(operation, "srli") || !strcmp(operation, "srai")) return 2; // shift
    return 0;                                                               // aritmetica/logica
}

const char* i_type_op(const char* operation){
    if(!strcmp(operation, "addi")) return "+";
    if(!strcmp(operation, "xori")) return "^";
    if(!strcmp(operation, "ori"))  return "|";
    if(!strcmp(operation, "andi")) return "&";
    if(!strcmp(operation, "slli")) return "<<";
    if(!strcmp(operation, "srli")) return ">>";
    return ">>>";                                                          // srai
}
```

### 3.1 Formatacao dentro do write_trace_I

| kind | operands | result_str |
|------|----------|------------|
| 0 (arit/log) | `rd,rs1,0x%03x` (imm cruto) | `rd=0x%08x OP 0x%08x=0x%08x` |
| 1 (slti/sltiu) | `rd,rs1,0x%03x` | `rd=(0x%08x<0x%08x)=%u` |
| 2 (shifts) | `rd,rs1,%u` (shamt decimal) | `rd=0x%08x OP %u=0x%08x` |

---

## 4. Protecao de x[0] (zero)

Padrao herdado da Branch 2, aplicado ao fim do case:

```c
if(rd != 0){
    x[rd] = result;
}
```

A ordem importa: `write_trace_I` e chamado ANTES do writeback, e as strings
ja guardam `x[rs1]` com o valor antigo — o trace imprime o valor calculado
mesmo quando `rd == 0` (`slli zero,zero,...` das referencias).

---

## 5. Formato Exato do Trace (validado na referencia)

Molde universal (Branch 2): `0x%08x:%-7s%-20s%s\n` — resultado na coluna 38.

Exemplos reais do `tests/b4_itype.out`:

```
0x80000000:addi   a0,zero,0x123       a0=0x00000000+0x00000123=0x00000123
0x80000008:slti   a2,a1,0xfff         a2=(0x00000122<0xffffffff)=0
0x8000000c:sltiu  a3,a1,0xfff         a3=(0x00000122<0xffffffff)=1
0x8000001c:slli   a7,a1,4             a7=0x00000122<<4=0x00001220
0x80000028:srli   t6,t5,4             t6=0xfffffff0>>4=0x0fffffff
0x8000002c:srai   t4,t5,4             t4=0xfffffff0>>>4=0xffffffff
```

Decisoes de formatacao confirmadas pela referencia:
- operando usa o **imediato cru** `imm_raw` como `0x%03x` (`0xfff`, `0x0ff`,
  `0x00f`) e o **shamt decimal** `%u` (referencia mostra `4`, nao `0x04`)
- resultado usa `imm_I` sign-extendido 32 bits (`0xffffffff`, `0xfffffff0`)
- o primeiro `0x%08x` do resultado e o **valor antigo** de `x[rs1]`
- comparacoes usam parenteses e `%u` booleano; shifts diferenciam `>>`
  (logico) de `>>>` (aritmetico)

---

## 6. Testes Realizados

### 6.1 Teste sintetico (aprovado - diff IDENTICO)

Os `.hex` oficiais (`1_empty`, `1_factorial`, `1_mul_div_rem`) comecam no
vetor de interrupcao com 13 `jal` + padding de zeros e param em
`0x80000034` (JAL ainda nao existe) — por isso a validacao e o
`tests/b4_itype.hex` **linear sintetico** (12 I-type + ebreak).

```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador
./simulador tests/b4_itype.hex /tmp/b4.out
diff tests/b4_itype.out /tmp/b4.out     # IDENTICO
```

- 12 linhas I-type identicas a referencia
- cobre: imediato positivo (`0x123`), negativo (`-1` → `0xfff`), comparacao
  signed vs unsigned (`a2=0` vs `a3=1`), e srli logico (`0x0fffffff`) vs
  srai aritmetico (`0xffffffff`) sobre o mesmo `t5` = `0xfffffff0`
- o `ebreak` nao emite trace ainda (Branch 6) — esperado

**Ajuste da referencia:** o `tests/b4_itype.out` original nao tinha quebra
de linha final; foi adicionada a newline para ficar no padrao dos `.out`
oficiais (todos terminam com newline).

**Nota:** os arquivos sinteticos `tests/b4_itype.*` foram removidos de
`tests/` na limpeza pos-Branch 4/Ext M (ver `BRANCH_FASE4_V1.md` 8.8). Este
documento e o registro fiel do que foi validado, mas os testes desse
arquivo nao estao mais em `tests/`.

### 6.2 Regressao (aprovado)

```bash
./simulador tests/1_empty.hex /dev/null   # exit 0, sem segfault
```
O programa continua parando no padding de zeros (saltos ainda nao
existem) com a mensagem do `default` no stderr.

---

## 7. Bugs Encontrados e Corrigidos Durante a Implementacao

1. **`rs1` usado como valor** — o esqueleto original fazia
   `result = rs1 & imm_I` (indice do registrador, 0-31) em vez de
   `x[rs1]` (valor). Corrigido nos 5 cases afetados.
2. **`func3` decimais que nunca casavam** — `if(func3 == 111/110/100)`
   (sem prefixo `0b`) eram decimais 111/110/100; func3 tem 3 bits (0-7),
   entao andi/ori/xori nunca decodificavam. Substituidos pelo
   `switch(func3)` com 0x0-0x7.
3. **`slli/srli/slti/sltiu/addi` em codigo morto** — estavam apos um
   `break` no meio do bloco (inalcancaveis). Removidos com a reescrita.
4. **`sltiu` sem writeback** — o rascunho calculava `result` e nao gravava
   em `x[rd]`. Corrigido pelo writeback unico ao fim do case.
5. **`case 0x5` sem montar `operands`** — no rascunho o `snprintf` de
   operandos nao existia no ramo de shifts; `write_trace` recebia lixo.
   Corrigido: os operandos passaram a ser montados dentro de `write_trace_I`.
6. **Fall-through `case 0x13` → `case 0x67`** — faltava `break` no fim do
   case; numa versao intermediaria o GCC acusou `-Wimplicit-fallthrough`.
   Corrigido com `break;` apos o writeback (evitaria executar JALR em toda
   instrucao I-type quando a Branch 6 existir).
7. **Chave de fechamento apagada no paste** — ao colar as funcoes, o `}`
   que fechava `sign_extension` sumiu, deixando `main` aninhado dentro dela;
   o GCC reportava `'main' is normally a non-static function` e
   `expected declaration or statement at end of input`. Restaurada a chave.
8. **`write_trace_I` inicial com tipos errados** — primeira versao
   declarava `char x_label`, `const char *rd/*rs1/*imm/*imm_I/*result`
   (tipos trocados) e passava buffers com `sizeof(pointer)`; alem de `,,`
   e de referenciar `x` sem parametro. Substituida pela assinatura final de
   7 argumentos com campos derivados internamente.

---

## 8. Decisoes de Implementacao

| Decisao | Escolhido | Motivacao |
|---------|-----------|-----------|
| Selecao | `switch(func3)` + `if(func7 == 0x20)` no 0x5 | casos simples; func7 so diferencia SRAI/SRLI |
| Acesso a registrador | `x[rs1]` (valor), nunca `rs1` (indice) | corrige bug do rascunho |
| slti vs sltiu | mesmo `imm_I`; cast `int32_t` vs `uint32_t` | comparacao signed/unsigned da ISA |
| srai | `(uint32_t)((int32_t)x[rs1] >> uimm)` | deslocamento aritmetico com propagacao de sinal |
| Funcao de trace | `write_trace_I(output, pc, instruction, x_label, x, mne, res)` (7 args) | deriva campos internamente; reusa molde `write_trace`; sem struct |
| Formato operando | `imm` cru `0x%03x`; shamt decimal `%u` | referencia `sp,sp,0xf60` e `zero,zero,31` |
| Formato resultado | `imm_I` 32 bits `0x%08x` + `x[rs1]` antigo | referencia `+0xffffff60` |
| Operador string | `i_type_op(mnemonico)`: `+ ^ \| & << >> >>>` | um `%s` unico no molde do resultado |
| Identificacao de formato | `i_type_kind(mnemonico)`: 0 arit, 1 cmp, 2 shift | evita ifs repetidos |
| Protecao x0 | trace antes; `if(rd != 0) x[rd] = result` | padrao Branch 2 |
| Buffers | declarados dentro de `write_trace_I` (16/48) | `sizeof` correto no `snprintf` |
| Outros opcodes | intactos (vazios do switch) | escopo minimo; Branches 4-6 |

---

## 9. Pontos de Atencao Herdados / Novos

1. O molde `write_trace` DEVE ser preservado — LUI/AUIPC (Branch 2) e as
   Branches 4-6 o usam. `write_trace_I` so delega a ele.
2. `x[rs1]` deve ser lido ANTES do writeback (`rd == rs1` e comum:
   `addi a0,a0,...`); o write_trace_I le o valor antigo internamente.
3. `uimm` (bits [24:20]) ja existe no fetch; reutilizar.
4. `i_type_op` retorna `">>>"` como padrao cego — se um mnemonico invalido
   chegar, o operador sera o de SRAI (nunca ocorre com os 9 atuais).
5. Coluna 38 e frágil: qualquer espaco extra em `%s` quebra o diff; conferir
   com `diff tests/b4_itype.out`.
6. **Fetch sem bounds check seguro** — `pc - OFFSET >= MEM_SIZE+4` ainda
   permite leitura fora do array (`main.c`). Recomendado
   `if(pc - OFFSET > MEM_SIZE - 4)` — sugestao registrada para as proximas
    branches (ver BRANCH_FASE2_V1 sec. 14.6).

---

## 10. Pendente para as Proximas Branches

- **Branch 4 (R-type + Ext M):** `case 0x33` — R-type ari/log (ADD, SUB,
  SLL, SLT, SLTU, XOR, SRL, SRA, OR, AND; func7 0x00/0x20) e Ext M
  (MUL, MULH, MULHSU, MULHU, DIV, DIVU, REM, REMU; func7 0x01)
- **Branch 5 (Loads + Stores):** `case 0x03` (lb, lh, lw, lbu, lhu) e
  `case 0x23` (sb, sh, sw)
- **Branch 6 (Branches + Saltos + ebreak):** `case 0x63` (beq, bne, blt,
  bge, bltu, bgeu), `case 0x67` (jalr) e `case 0x6F` (jal), `case 0x73`
  + trace do ebreak (`0x…:ebreak`, a linha final dos `.out` oficiais) — ate
  la, programas seguem parando no padding de zeros

**Nota de nomenclatura (pos-renumeracao):** "Branch 4" aqui corresponde a
antiga Branch 5 (+ antiga Branch 10 = Ext M, ja realizada), "Branch 5" a
antigas 6+7 e "Branch 6" a antigas 8+9+11. O plano novo e o
`PLANO_PROJETO_V1.md` (secao 6).

---

## 11. Riscos Observados

1. **Fall-through no switch de opcode** — o bug do fim do case 0x13 ja foi
   corrigido; nas proximas branches, conferir sempre o `break` ao adicionar
   novos cases.
2. **Threading de `x`** — `write_trace_I` recebe `const uint32_t* x`; se uma
   branch futura chamar o trace APOS writeback, o `x[rs1]` exibido sera o
   valor novo. Manter a ordem "trace antes do writeback".
3. **`strcmp` por chamada** — custo irrelevante para um simulador funcional.
4. **Buffers de tamanho fixo (16/48)** — suficientes para os formatos
   atuais (`s11,s11,0xfff` = 13 caracteres; `s11=0xffffffff+0xffffffff=0xffffffff`
   = 30); limites conferidos contra os placeholders reais.
5. **`b4_itype.out` tem apenas 12 linhas** — ao implementar a Branch 6 o
   `ebreak` passara a emitir a decima terceira linha; a referencia de
   validacao para o diff final deve ser atualizada.