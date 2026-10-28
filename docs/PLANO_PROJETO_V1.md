# Plano do Projeto - Simulador Poxim-V (RV32IM)

> Registro do desenvolvimento. Para a estrutura atual, os comandos de
> reproducao e os resultados finais, consulte o [README](../README.md).
> As secoes sobre branches descrevem etapas historicas do codigo.

## Sumario

1. [Visao Geral do Projeto](#1-visao-geral-do-projeto)
2. [Requisitos e Restricoes](#2-requisitos-e-restricoes)
3. [Estrutura de Arquivos](#3-estrutura-de-arquivos)
4. [Arquivo de Saida (Trace) - Formato Exato](#4-arquivo-de-saida-trace---formato-exato)
5. [Scanner de Validacao (poxim-v.py)](#5-scanner-de-validacao-poxim-vpy)
6. [Plano do Simulador - Branches de Implementacao](#6-plano-do-simulador---branches-de-implementacao)
7. [Plano do Programa de Teste Assembly](#7-plano-do-programa-de-teste-assembly)
8. [Fluxo de Trabalho e Validacao](#8-fluxo-de-trabalho-e-validacao)

---

## 1. Visao Geral do Projeto

Objetivo: Desenvolver um **simulador funcional** do processador RISC-V 32 bits
(RV32IM) em C, que:

1. Le um arquivo `.hex` com instrucoes/dados em hexadecimal
2. Executa ciclo a ciclo (fetch-decode-execute-writeback)
3. Gera um **trace de saida** (`.out`) com cada instrucao executada
4. O trace deve ser **validado** pelo scanner `poxim-v.py` e ser **identico**
   ao gerado pelo QEMU/GDB de referencia

**ISA suportada:** RV32I (base) + extensao M (mul/div/rem)

**Compilacao do simulador:**
```bash
gcc -Wall -Wextra -O3 Projeto/cauacorumba_202500020539_poximv1.c -o simulador
```

*(O arquivo foi desenvolvido originalmente como `c_programs/main.c` e
renomeado para `Projeto/cauacorumba_202500020539_poximv1.c` na entrega final.)*

**Execucao:**
```bash
./simulador tests/1_empty.hex output.out
```

**Validacao:**
```bash
# Comparar com saida de referencia
diff output.out tests/1_empty.out

# Verificar cobertura com o scanner
python3 poxim-v.py --poximv1 output.out
```

---

## 2. Requisitos e Restricoes

### 2.1 Requisitos do Simulador

| Requisito | Descricao |
|-----------|-----------|
| ISA | RV32I completo + extensao M |
| Memoria | 32 KiB, offset 0x80000000, little-endian |
| Registradores | 32 x 32 bits (x0=zero sempre 0) |
| PC | Inicializado em 0x80000000 |
| Parada | Qualquer instrucao `ebreak` |
| Erro opcode | Mensagem de erro + parada |
| Memoria invalida | Comportamento indefinido (nao tratar) |
| Trace | Escrito somente no arquivo (argv[2]) |
| Terminal I/O | Nao implementar |

### 2.2 Requisitos do Scanner (poxim-v.py)

O scanner valida o trace de saida com as seguintes restricoes:

| Metrica | Minimo | Simbolo |
|---------|--------|---------|
| Enderecos por instrucao | 5 enderecos distintos | N_INSTRUCTION |
| Operandos por instrucao | 8 operandos distintos | N_OPERAND |
| Uso por registrador | 13 vezes como operando | N_REGISTER |

**Importante:** O scanner conta operandos como strings literais. Para uma
instrucao `sw a0,0x004(sp)`, os operandos sao: `a0`, `0x004(sp)`. Para
`blt a0,a1,0xffc`, os operandos sao: `a0`, `a1`, `0xffc`. O resultado
(ex: `mem[0x80007ff0]=0x00000000`) tambem e contado como operandos.

### 2.3 Requisitos do Programa de Teste (.s)

| Requisito | Valor |
|-----------|-------|
| Instrucoes por operacao | Minimo 5 (enderecos distintos) |
| Operandos por operacao | Minimo 8 (valores distintos) |
| Registradores | Todos os 32 usados, cada um >= 13 vezes |
| Total de instrucoes | Estimativa: ~400-500 instrucoes |

### 2.4 Formato do Arquivo .hex (Entrada)

```
@80000000           ← directiva: define endereco de escrita
6F 00 00 0A         ← bytes hex separados por espaco
6F 00 40 08
@800000C0           ← nova directiva: reposiciona ponteiro
00 00 00 00
```

- Cada byte e escrito em sequencia na memoria
- Little-endian natural (byte 0 = LSB)
- Directiva `@` pode aparecer varias vezes

---

## 3. Estrutura de Arquivos

```
mypoxim-v/
├── Projeto/        ← entrega final
│   ├── cauacorumba_202500020539_poximv1.c   ← simulador final (entrega)
│   └── cauacorumba_202500020539_poximv1.s   ← programa de teste assembly
├── poxim-v.py                   ← scanner validador
├── Makefile                     ← build do projeto
├── poxim-v.ld                   ← linker script (ja existe)
├── poxim-v.s                    ← CRT startup (ja existe)
├── docs/                        ← plano e registros historicos das fases
│   ├── PLANO_PROJETO_V1.md
│   └── BRANCH_FASE1_V1.md ... BRANCH_FASE6_V1.md
├── out/                         ← artefatos gerados localmente (ignorados pelo Git)
│   ├── novo_v1.elf / .hex
│   └── novo_v1.out               ← trace atual (601 linhas)
├── referencias_professor/       ← exemplos e PDFs oficiais adicionais
├── poxim-v/                     ← toolchain (ja existe)
│   └── bin/
│       ├── riscv32-elf-gcc
│       ├── riscv32-elf-objcopy
│       └── riscv32-elf-run
└── tests/                       ← testes de referencia
    ├── 1_empty.hex / .out
    ├── 1_factorial.hex / .out
    └── 1_mul_div_rem.hex / .out
```

### Comandos de Build e Teste

```bash
# Compilar simulador
gcc -Wall -Wextra -O3 Projeto/cauacorumba_202500020539_poximv1.c -o simulador

# Gerar .hex do teste assembly
./poxim-v/bin/riscv32-elf-gcc -T poxim-v.ld -march=rv32im -mabi=ilp32 \
    -nostartfiles -nostdlib -Wall -O0 poxim-v.s \
    Projeto/cauacorumba_202500020539_poximv1.s \
    -o out/novo_v1.elf
./poxim-v/bin/riscv32-elf-objcopy -j .text* -j .rodata* -j .data* \
    -j .bss* -O verilog out/novo_v1.elf out/novo_v1.hex

# Executar simulador e validar
./simulador tests/1_empty.hex saida.tmp
diff saida.tmp tests/1_empty.out

# Validar cobertura com scanner
python3 poxim-v.py --poximv1 saida.tmp
```

---

## 4. Arquivo de Saida (Trace) - Formato Exato

Cada linha do trace segue o formato:
```
0x%08x:%-7s<operands>  <result>
|12chars|7chars|variavel|variavel
```

**Posicao 38 (0-indexed):** onde comeca o resultado (medido nas referencias).
O campo de operandos e preenchido para largura 20: `0x%08x:%-7s%-20s<resultado>`.

### 4.1 Formato por Instrucao (definido no OUTPUT)

#### Loads
```
0x????????:lb     rd,0x???(rs1)      rd=mem[0x????????]=0x??
0x????????:lh     rd,0x???(rs1)      rd=mem[0x????????]=0x????
0x????????:lw     rd,0x???(rs1)      rd=mem[0x????????]=0x????????
0x????????:lbu    rd,0x???(rs1)      rd=mem[0x????????]=0x??
0x????????:lhu    rd,0x???(rs1)      rd=mem[0x????????]=0x????
```

#### Stores
```
0x????????:sb     rs2,0x???(rs1)     mem[0x????????]=0x??
0x????????:sh     rs2,0x???(rs1)     mem[0x????????]=0x????
0x????????:sw     rs2,0x???(rs1)     mem[0x????????]=0x????????
```

#### Shifts I-type (shamt = valor imediato)
```
0x????????:slli   rd,rs1,u5          rd=0x????????<<u5=0x????????
0x????????:srli   rd,rs1,u5          rd=0x????????>>u5=0x????????
0x????????:srai   rd,rs1,u5          rd=0x????????>>>u5=0x????????
```

#### Shifts R-type (rs2 = registrador)
```
0x????????:sll    rd,rs1,rs2         rd=0x????????<<u5=0x????????
0x????????:srl    rd,rs1,rs2         rd=0x????????>>u5=0x????????
0x????????:sra    rd,rs1,rs2         rd=0x????????>>>u5=0x????????
```

#### Comparacao
```
0x????????:slt    rd,rs1,rs2         rd=(0x????????<0x????????)=u1
0x????????:sltu   rd,rs1,rs2         rd=(0x????????<0x????????)=u1
```

#### Aritmetica/Logica R-type
```
0x????????:add    rd,rs1,rs2         rd=0x????????+0x????????=0x????????
0x????????:sub    rd,rs1,rs2         rd=0x????????-0x????????=0x????????
0x????????:and    rd,rs1,rs2         rd=0x????????&0x????????=0x????????
0x????????:or     rd,rs1,rs2         rd=0x????????|0x????????=0x????????
0x????????:xor    rd,rs1,rs2         rd=0x????????^0x????????=0x????????
```

#### Multiplicacao/Divisao (extensao M)
```
0x????????:mul    rd,rs1,rs2         rd=0x????????*0x????????=0x????????
0x????????:mulh   rd,rs1,rs2         rd=0x????????*0x????????=0x????????
0x????????:mulhsu rd,rs1,rs2         rd=0x????????*0x????????=0x????????
0x????????:mulhu  rd,rs1,rs2         rd=0x????????*0x????????=0x????????
0x????????:div    rd,rs1,rs2         rd=0x????????/0x????????=0x????????
0x????????:divu   rd,rs1,rs2         rd=0x????????/0x????????=0x????????
0x????????:rem    rd,rs1,rs2         rd=0x????????%0x????????=0x????????
0x????????:remu   rd,rs1,rs2         rd=0x????????%0x????????=0x????????
```

#### Upper Immediate
```
0x????????:auipc  rd,0x?????         rd=0x????????+0x?????000=0x????????
0x????????:lui    rd,0x?????         rd=0x?????000
```

#### Aritmetica/Logica I-type
```
0x????????:addi   rd,rs1,0x???       rd=0x????????+0x????????=0x????????
0x????????:andi   rd,rs1,0x???       rd=0x????????&0x????????=0x????????
0x????????:slti   rd,rs1,0x???       rd=(0x????????<0x????????)=u1
0x????????:sltiu  rd,rs1,0x???       rd=(0x????????<0x????????)=u1
0x????????:ori    rd,rs1,0x???       rd=0x????????|0x????????=0x????????
0x????????:xori   rd,rs1,0x???       rd=0x????????^0x????????=0x????????
```

#### Branches
```
0x????????:beq    rs1,rs2,0x???      (0x????????==0x????????)=u1->pc=0x????????
0x????????:bne    rs1,rs2,0x???      (0x????????!=0x????????)=u1->pc=0x????????
0x????????:blt    rs1,rs2,0x???      (0x????????<0x????????)=u1->pc=0x????????
0x????????:bge    rs1,rs2,0x???      (0x????????>=0x????????)=u1->pc=0x????????
0x????????:bltu   rs1,rs2,0x???      (0x????????<0x????????)=u1->pc=0x????????
0x????????:bgeu   rs1,rs2,0x???      (0x????????>=0x????????)=u1->pc=0x????????
```

#### Saltos
```
0x????????:jalr   rd,rs1,0x???       pc=0x????????+0x????????,rd=0x????????
0x????????:jal    rd,0x?????         pc=0x????????,rd=0x????????
```

#### Controle
```
0x????????:ebreak
0x????????:ecall
0x????????:mret                      pc=0x????????
```

### 4.2 Notacao de Imediatos no Trace

| Tipo | Imediato exibido | Exemplo |
|------|------------------|---------|
| I-type (load/arith) | Valor cruo 12 bits com 0x | `0xf60`, `0x004` |
| I-type (shift) | shamt unsigned sem 0x | `31`, `7` |
| S-type | Valor combinado 12 bits com 0x | `0x000`, `0x004` |
| B-type | Byte offset / 2 com 0x | `0x006`, `0xffc` |
| U-type | 20 bits superiores com 0x | `0x00020`, `0x00008` |
| J-type | Byte offset / 2 com 0x | `0x00050`, `0xffcc` |

### 4.3 Operadores nos Resultados

| Instrucao | Operador | Simbolo |
|-----------|----------|---------|
| add/addi | Soma | `+` |
| sub | Subtracao | `-` |
| and/andi | AND bit a bit | `&` |
| or/ori | OR bit a bit | `\|` |
| xor/xori | XOR bit a bit | `^` |
| sll/slli | Shift logico esquerda | `<<` |
| srl/srli | Shift logico direita | `>>` |
| sra/srai | Shift aritmetico direita | `>>>` |
| mul | Multiplicacao (lower) | `*` |
| div | Divisao signed | `/` |
| rem | Resto signed | `%` |
| slt/sltu/slti/sltiu | Menor que | `<` |
| beq | Igual | `==` |
| bne | Diferente | `!=` |
| blt | Menor que (signed) | `<` |
| bge | Maior ou igual (signed) | `>=` |
| bltu | Menor que (unsigned) | `<` |
| bgeu | Maior ou igual (unsigned) | `>=` |

### 4.4 Detalhes de Formatacao

- Valores de 32 bits: `0x%08x` (8 digitos hex com zeros a esquerda)
- Valores de 1 byte: `0x%02x` (2 digitos hex) - para SB, LB, LBU
- Valores de 2 bytes: `0x%04x` (4 digitos hex) - para SH, LH, LHU
- Shamt: exibido como decimal unsigned (ex: `31`, `7`)
- Resultado u1: `0` ou `1`
- Registrador zero: qualquer escrita em x[0] e ignorada (valor permanece 0)

---

## 5. Scanner de Validacao (poxim-v.py)

### 5.1 Como Funciona

O scanner `poxim-v.py` le o trace de saida e para cada instrucao:

1. **Split por espaco** na linha de trace
2. **Separa** `endereco:mnemonico` dos operandos
3. **Conta** enderecos distintos por mnemonico
4. **Conta** operandos distintos por mnemonico
5. **Conta** vezes que cada registrador aparece como operando

### 5.2 Codigos de Validacao

```bash
# Executar o scanner (retorna 0=OK, 1=ERRO)
python3 poxim-v.py --poximv1 output.out
```

Na versao oficial atual, sucesso nao imprime linhas; o processo retorna 0.

Saida quando ha erro:
```
error: lb     [counter=3,#operand=4]
...
```

### 5.3 Instrucoes que o Scanner Valida (45 instrucoes)

Contagem confirmada diretamente em `poxim-v.py` (dict `POXIMV1`,
chaves com sub-dict `address/operand`).

**RV32I (37 instrucoes):**
- Loads: lb, lh, lw, lbu, lhu (5)
- Stores: sb, sh, sw (3)
- Shifts: slli, srli, srai, sll, srl, sra (6)
- Comparacao: slt, sltu, slti, sltiu (4)
- Aritmetica/Logica: add, sub, and, or, xor, addi, andi, ori, xori (9)
- Upper: auipc, lui (2)
- Branches: beq, bne, blt, bge, bltu, bgeu (6)
- Saltos: jal, jalr (2)

**RV32M (8 instrucoes):**
- mul, mulh, mulhsu, mulhu, div, divu, rem, remu (8)

**Nao validado pelo scanner, mas obrigatorio no trace:**
- `ebreak` (terminacao — presente no ultimo .out de todos os testes de
  referencia; o scanner ignora linhas sem operandos: `len(all) > 1`)

**Nao validado pelo scanner, presente no modelo OUTPUT do professor
(extensao futura, apos a data de entrega):**
- ecall, mret (opcode 0x73 / SYSTEM)
- csrrw, csrrs, csrrc, csrrwi, csrrsi, csrrci (opcode 0x73 / CSR)
- Nomes CSR: mstatus, mie, mtvec, mepc, mcause, mtval, mip
- Trace de eventos: `>exception:e_event`, `>interrupt:i_event`
- Trace de cache: `#cache_mem:h_event`, `#cache_mem:m_event`, stats

### 5.4 Registradores que o Scanner Valida (32 total)

zero, ra, sp, gp, tp, t0, t1, t2, s0, s1, a0, a1, a2, a3, a4, a5,
a6, a7, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11, t3, t4, t5, t6

---

## 6. Plano do Simulador - Branches de Implementacao

Cada branch cobre um conjunto de instrucoes do mesmo tipo, incluindo
todas as operacoes desse tipo, decodificacao, execucao e formatacao
do trace. O simulador e um arquivo unico (`c_programs/main.c`,
renomeado para `Projeto/cauacorumba_202500020539_poximv1.c` na
entrega); cada branch adiciona/altera o switch(opcode) e o trace.

### Branch 1: Infraestrutura Basica ✅ CONCLUIDA

**Objetivo:** Estrutura de dados, parser hex, loop de execucao vazio.

**Status:** Conforme documentado em `BRANCH_FASE1_V1.md`.

**Conteudo:**
- Alocacao de 32 KiB de memoria (`uint8_t*`)
- 32 registradores (`uint32_t x[32]`) e labels
- Parser do arquivo `.hex` (directivas `@` + bytes hex)
- Fetch de instrucao (4 bytes little-endian)
- Loop com deteccao de ebreak
- Gerenciamento de arquivos (stdin/stdout)

---

### Branch 2: Decodificador de Instrucoes + Instrucoes U-Type ✅ CONCLUIDA

**Objetivo:** Extrair todos os campos de qualquer instrucao RV32IM,
montar imediatos dos 5 formatos e executar LUI e AUIPC como primeira
execucao real.

**Status:** Conforme documentado em `BRANCH_FASE2_V1.md` (mescla das antigas
Branches 2 e 3).

**Dependencia:** Branch 1

**Conteudo:**
1. Extrair campos comuns (opcode, rd, funct3, rs1, rs2, funct7)
2. Montar imediatos:
   - **I-type:** `imm = inst >> 20` (12 bits) + sign-extend 12→32
   - **S-type:** `imm = ((inst>>20)&0xFE0) | ((inst>>7)&0x1F)` + sign-extend
   - **B-type:** bits embaralhados imm[12|11|10:5|4:1] + sign-extend 13→32
   - **U-type:** `imm = inst & 0xFFFFF000` (20 bits ja posicionados)
   - **J-type:** bits embaralhados imm[20|10:1|11|19:12] + sign-extend 21→32
3. Funcao `sign_extension(value, bits)` generica
4. `switch(opcode)` com os 11 opcodes RV32 + `default` erro e `run = 0`
5. Execucao de LUI/AUIPC nos cases 0x37/0x17 (writeback com protecao de x0)

**Instrucoes (2):**

| Mnemonico | Opcode | Formato | Operacao |
|-----------|--------|---------|----------|
| lui | 0x37 | U-type | rd = imm_U |
| auipc | 0x17 | U-type | rd = pc + imm_U |

**Formatacao do trace (molde universal `write_trace()`):**
   - LUI: `0x%08x:lui    %s,0x%05x          %s=0x%08x`
   - AUIPC: `0x%08x:auipc  %s,0x%05x          %s=0x%08x+0x%08x=0x%08x`

**Imediato exibido:** 20 bits superiores (imm_U >> 12), ex: `0x00020`

**Teste:** decoder validado com bytes do `1_empty.hex`; U-type com hex
sintetico (5 U-type) — diff identico.

---

### Branch 3: Instrucoes I-Type Aritmetica/Logica ✅ CONCLUIDA

**Objetivo:** Operacoes imediatas: soma, AND, OR, XOR, comparacao, shifts.

**Status:** Conforme documentado em `BRANCH_FASE3_V1.md` (antiga Branch 4).

**Dependencia:** Branch 2

**Instrucoes (9):**

| Mnemonico | Opcode | funct3 | funct7 | Operacao |
|-----------|--------|--------|--------|----------|
| addi | 0x13 | 000 | - | rd = rs1 + sext(imm) |
| slti | 0x13 | 010 | - | rd = (rs1 < sext(imm)) ? 1 : 0 |
| sltiu | 0x13 | 011 | - | rd = (rs1 <u sext(imm)) ? 1 : 0 |
| xori | 0x13 | 100 | - | rd = rs1 ^ sext(imm) |
| ori | 0x13 | 110 | - | rd = rs1 \| sext(imm) |
| andi | 0x13 | 111 | - | rd = rs1 & sext(imm) |
| slli | 0x13 | 001 | 0x00 | rd = rs1 << shamt |
| srli | 0x13 | 101 | 0x00 | rd = rs1 >> shamt (logico) |
| srai | 0x13 | 101 | 0x20 | rd = rs1 >> shamt (aritmetico) |

**Tarefas:**
1. Case 0x13 no switch(opcode) — sub-decodificar por funct3
2. Para SLLI/SRLI/SRAI: shamt = bits[24:20] (5 bits)
3. Para SRAI: shift aritmetico (preservar bit de sinal com cast `int32_t`)
4. Para SLTIU: comparacao unsigned (`rs1 < sext(imm)` como unsigned)
5. Protecao: x[rd] = 0 se rd == 0
6. Formatacao do trace conforme OUTPUT (Secao 4.1)

**Imediato exibido:** 12 bits com 0x, ex: `0xf60`, `0x004`

**Teste:** hex sintetico (`b4_itype.hex`, 12 I-type) — diff identico.
Evitar a referencia direta ao CRT (`1_empty.hex` so executa I-type apos as
Branches 5-6 de salto existirem).

---

### Branch 4: Instrucoes R-Type Aritmetica/Logica + Extensao M ✅ CONCLUIDA

**Objetivo:** Operacoes registrador-a-registrador (RV32I) mais as 8
instrucoes da extensao M (RV32M), mescladas na mesma decodificacao do
`case 0x33` (func7 = 0x01 diferencia as M dos R-type).

**Status:** Conforme documentado em `BRANCH_FASE4_V1.md` (mescla das antigas
Branches 5 e 10).

**Dependencia:** Branch 2

**Instrucoes (18):** 10 R-type + 8 M

**R-type (10):**

| Mnemonico | Opcode | funct3 | funct7 | Operacao |
|-----------|--------|--------|--------|----------|
| add | 0x33 | 000 | 0x00 | rd = rs1 + rs2 |
| sub | 0x33 | 000 | 0x20 | rd = rs1 - rs2 |
| sll | 0x33 | 001 | 0x00 | rd = rs1 << (rs2[4:0]) |
| slt | 0x33 | 010 | 0x00 | rd = (rs1 < rs2) ? 1 : 0 |
| sltu | 0x33 | 011 | 0x00 | rd = (rs1 <u rs2) ? 1 : 0 |
| xor | 0x33 | 100 | 0x00 | rd = rs1 ^ rs2 |
| srl | 0x33 | 101 | 0x00 | rd = rs1 >> rs2[4:0] (logico) |
| sra | 0x33 | 101 | 0x20 | rd = rs1 >> rs2[4:0] (aritmetico) |
| or | 0x33 | 110 | 0x00 | rd = rs1 \| rs2 |
| and | 0x33 | 111 | 0x00 | rd = rs1 & rs2 |

**Extensao M (8):**

| Mnemonico | Opcode | funct3 | funct7 | Operacao |
|-----------|--------|--------|--------|----------|
| mul | 0x33 | 000 | 0x01 | rd = (rs1 * rs2)[31:0] |
| mulh | 0x33 | 001 | 0x01 | rd = (sext(rs1) * sext(rs2))[63:32] |
| mulhsu | 0x33 | 010 | 0x01 | rd = (sext(rs1) * zext(rs2))[63:32] |
| mulhu | 0x33 | 011 | 0x01 | rd = (zext(rs1) * zext(rs2))[63:32] |
| div | 0x33 | 100 | 0x01 | rd = sext(rs1) / sext(rs2) |
| divu | 0x33 | 101 | 0x01 | rd = zext(rs1) / zext(rs2) |
| rem | 0x33 | 110 | 0x01 | rd = sext(rs1) % sext(rs2) |
| remu | 0x33 | 111 | 0x01 | rd = zext(rs1) % zext(rs2) |

**Tarefas:**
1. Case 0x33 no switch(opcode) — sub-decodificar por funct3 + funct7
2. SLL/SRL/SRA: shamt = rs2 & 0x1F (apenas 5 bits inferiores)
3. SUB: `rd = rs1 - rs2` (nao usa imediato)
4. M: dispatch por func7 == 0x01 dentro de cada `case func3`
5. MUL: low 32 do produto 64-bit; MULH/MULHSU/MULHU: high 32
6. DIV/DIVU por zero → 0xFFFFFFFF; REM/REMU por zero → rs1
7. Overflow signed `INT_MIN/-1` → div 0x80000000, rem 0 (desviar do UB em C)
8. Protecao: x[rd] = 0 se rd == 0

**Teste:** `b5_rtype.hex` (10 R-type) e `b10_m.hex` (16 operacoes M, 21
linhas) — diffs identicos.

---

### Branch 5: Instrucoes de Load + Instrucoes de Store ✅ CONCLUIDA

**Objetivo:** Leitura e escrita da memoria em 1, 2 ou 4 bytes (mesclas das
antigas Branches 6 e 7).

**Status:** Conforme documentado em `BRANCH_FASE5_V1.md`.

**Dependencia:** Branch 2 (decodificador) + Branch 1 (memoria)

**Instrucoes (8):** 5 loads + 3 stores

**Loads (5):**

| Mnemonico | Opcode | funct3 | Tamanho | Extensao |
|-----------|--------|--------|---------|----------|
| lb | 0x03 | 000 | 1 byte | sinal |
| lh | 0x03 | 001 | 2 bytes | sinal |
| lw | 0x03 | 010 | 4 bytes | - |
| lbu | 0x03 | 100 | 1 byte | zero |
| lhu | 0x03 | 101 | 2 bytes | zero |

**Stores (3):**

| Mnemonico | Opcode | funct3 | Tamanho |
|-----------|--------|--------|---------|
| sb | 0x23 | 000 | 1 byte |
| sh | 0x23 | 001 | 2 bytes |
| sw | 0x23 | 010 | 4 bytes |

**Imediato S-type:** Montagem: `((inst>>20)&0xFE0) | ((inst>>7)&0x1F)` + sign-extend 12→32

**Tarefas:**
1. Case 0x03 (loads) e 0x23 (stores) no switch(opcode), sub-decodificar por funct3
2. Calcular endereco: `addr = x[rs1] + sext(imm_I)` (loads) /
   `addr = x[rs1] + sext(imm_S)` (stores)
3. Loads: montar valor little-endian (LW 4 bytes, LH/LHU 2, LB/LBU 1) +
   sign-extend (LB/LH) ou zero-extend (LBU/LHU)
4. Stores: escrever bytes na memoria (SW 4, SH 2, SB 1, truncando o valor)
5. Formatacao do trace conforme OUTPUT:
   - LB: `rd=mem[0x%08x]=0x%02x`; LH/LHU: `0x%04x`; LW/LBU: `0x%08x`/`0x%02x`
   - SB: `mem[0x%08x]=0x%02x`; SH: `0x%04x`; SW: `0x%08x`

**Teste:** `b5_ls.hex` sintetico (17 linhas, diff identico) — cobre larguras
1/2/4, sign-ext vs zero-ext (`lbu`x`lb`, `lhu`x`lh`) e overlay de stores;
formato SW/LW validado cruzado com os `.out` oficiais do CRT.

---

### Branch 6: Instrucoes de Branch + Salto + Controle (EBREAK) ✅ CONCLUIDA

**Objetivo:** Desvios condicionais (6), saltos incondicionais com link (2)
e parada por ebreak (mescla das antigas Branches 8, 9 e 11).

**Status:** Conforme documentado em `BRANCH_FASE6_V1.md` — ultima branch do
RV32IM.

**Dependencia:** Branch 2 (imediatos B/J/I)

**Instrucoes (9):** 6 branches + 2 saltos + ebreak

**Branches (6):**

| Mnemonico | Opcode | funct3 | Condicao |
|-----------|--------|--------|----------|
| beq | 0x63 | 000 | rs1 == rs2 |
| bne | 0x63 | 001 | rs1 != rs2 |
| blt | 0x63 | 100 | rs1 < rs2 (signed) |
| bge | 0x63 | 101 | rs1 >= rs2 (signed) |
| bltu | 0x63 | 110 | rs1 <u rs2 (unsigned) |
| bgeu | 0x63 | 111 | rs1 >=u rs2 (unsigned) |

**Saltos (2):**

| Mnemonico | Opcode | Formato | Operacao |
|-----------|--------|---------|----------|
| jal | 0x6F | J-type | rd = pc+4, pc = pc + sext(imm_J) |
| jalr | 0x67 | I-type | rd = pc+4, pc = (rs1 + sext(imm_I)) & ~1 |

**Controle (1):**

| Mnemonico | Opcode | Condicao | Acao |
|-----------|--------|----------|------|
| ebreak | 0x73 | funct12 == 0x001 | run = 0 + trace `0x%08x:ebreak` |

**Imediato B-type / J-type:** byte offset (sign-extend 13 / 21 bits).
Exibido: `imm_B >> 1`, `imm_J >> 1` (dividir por 2).

**Tarefas:**
1. Cases 0x63 (branch), 0x67 (jalr), 0x6F (jal) e 0x73 (ebreak)
2. Branch: avaliar condicao; se verdadeira `pc = pc + sext(imm_B) - 4`
   (compensar pc+=4 no final); sem writeback
3. JAL: `x[rd] = pc + 4`; `pc = pc + sext(imm_J) - 4`
4. JALR: `x[rd] = pc + 4`; `pc = (x[rs1] + sext(imm_I)) & ~1 - 4`
5. Protecao: se rd == 0 nao escrever
6. ebreak: imprimir trace `0x%08x:ebreak` e `run = 0`
7. Formatacao do trace conforme OUTPUT (Secao 4.1)

**Teste:** os 3 testes oficiais passam de ponta a ponta com diff IDENTICO
(primeira vez no projeto): `1_empty` (26 linhas), `1_factorial` (101),
`1_mul_div_rem` (57). Cobertura do CRT: `jal` (vetor de traps), `jalr`,
`blt`, `bne`, `ebreak` final.

## 6.1 Ordem de Dependencia das Branches

```
Branch 1 (Infraestrutura)
    │
    └──▶ Branch 2 (Decodificador + U-Type: LUI, AUIPC, todos os imediatos)
              │
              ├──▶ Branch 3 (I-Type Arit/Log: ADDI, ANDI, ORI, XORI, SLTI, SLTIU, SLLI, SRLI, SRAI)
              │
              ├──▶ Branch 4 (R-Type Arit/Log + Ext M: ADD, SUB, SLL, SLT, SLTU, XOR, SRL, SRA, OR, AND, MUL, MULH, MULHSU, MULHU, DIV, DIVU, REM, REMU)
              │
              ├──▶ Branch 5 (Loads + Stores: LB, LH, LW, LBU, LHU, SB, SH, SW)
              │
              └──▶ Branch 6 (Branches + Saltos + EBREAK: BEQ, BNE, BLT, BGE, BLTU, BGEU, JAL, JALR, EBREAK)
```

**Resumo de instrucoes por branch:**

| Branch | Tipo | Instrucoes | Qtd | Status |
|--------|------|------------|-----|--------|
| 2 | Decodificador + U-type | (imediados + switch) lui, auipc | 2 | ✅ |
| 3 | I-type arit/log | addi, slti, sltiu, xori, ori, andi, slli, srli, srai | 9 | ✅ |
| 4 | R-type arit/log + Ext M | add, sub, sll, slt, sltu, xor, srl, sra, or, and + mul, mulh, mulhsu, mulhu, div, divu, rem, remu | 18 | ✅ |
| 5 | Load + Store | lb, lh, lw, lbu, lhu + sb, sh, sw | 8 | ✅ |
| 6 | Branch + Salto + Controle | beq, bne, blt, bge, bltu, bgeu + jal, jalr + ebreak | 9 | ✅ |
| | **Total** | | **46** | |

**Nota:** dos 46, o scanner valida 45 (todos exceto `ebreak`, que e
obrigatorio no trace mas ignorado pelo scanner por nao ter operandos).

---

## 7. Plano do Programa de Teste Assembly

### 7.1 Restricoes do Programa

O programa `Projeto/cauacorumba_202500020539_poximv1.s` deve:

1. Conter **todas as 45 instrucoes** RV32IM do scanner
2. Cada instrucao deve aparecer em **>= 5 enderecos distintos**
3. Cada instrucao deve ter **>= 8 operandos distintos**
4. Cada um dos **32 registradores** deve aparecer **>= 13 vezes** como operando
5. Terminar com `ebreak`

**Estimativa minima de instrucoes:**
- 45 mnemonicos x 5 enderecos = ~225 instrucoes (minimo absoluto)
- Para operandos: cada instrucao precisa de ~8 operandos distintos
- Total real estimado: ~500-600 instrucoes

### 7.2 Estrutura do Programa

```asm
.section .text
.global main

main:
    # ============================================
    # Bloco 1: Loads e Stores (lb, lh, lw, lbu, lhu, sb, sh, sw)
    # ============================================
    # Usar sp para ponteiro base, carregar valores variados
    # Cada load/store deve ter offset diferente e registrador diferente

    # ============================================
    # Bloco 2: Shifts (slli, srli, srai, sll, srl, sra)
    # ============================================
    # Shifts I-type com shamt variados (0, 1, 5, 7, 15, 31)
    # Shifts R-type com registradores variados

    # ============================================
    # Bloco 3: Aritmetica/Logica I-type
    # #   (addi, andi, ori, xori, slti, sltiu)
    # ============================================
    # Imediatos variados: positivos, negativos, zero, max

    # ============================================
    # Bloco 4: Aritmetica/Logica R-type
    #   (add, sub, and, or, xor, slt, sltu)
    # ============================================
    # Valores variados nos registradores

    # ============================================
    # Bloco 5: Upper Immediate
    #   (lui, auipc)
    # ============================================
    # Valores de 20 bits variados

    # ============================================
    # Bloco 6: Multiplicacao/Divisao (extensao M)
    #   (mul, mulh, mulhsu, mulhu, div, divu, rem, remu)
    # ============================================
    # Valores positivos, negativos, zero, INT_MIN

    # ============================================
    # Bloco 7: Branches
    #   (beq, bne, blt, bge, bltu, bgeu)
    # ============================================
    # Cada branch com 5 enderecos (loops simples)

    # ============================================
    # Bloco 8: Saltos
    #   (jal, jalr)
    # ============================================
    # JAL para labels variados, JALR com registradores

    # ============================================
    # Retorno e parada
    # ============================================
    li a0, 0
    ret
```

### 7.3 Estrategia para Atender as Restricoes do Scanner

#### Para operandos distintos (>= 8 por instrucao):

**Loads (1 operando cada):**
```asm
lb  t0, 0(sp)      # operandos: t0, 0(sp)
lb  t1, 1(sp)      # operandos: t1, 1(sp)  (novo operando)
lb  t2, 2(sp)      # operandos: t2, 2(sp)
# ... 8 loads com offsets e registradores diferentes = 16 operandos
```

**Stores (2 operandos cada):**
```asm
sw  t0, 0(sp)      # operandos: t0, 0(sp)
sw  t1, 4(sp)      # operandos: t1, 4(sp)
sw  t2, 8(sp)      # operandos: t2, 8(sp)
# ... 4 stores = 8 operandos
```

**Branches (3 operandos cada):**
```asm
beq t0, t1, label1   # operandos: t0, t1, label1_offset
bne t0, t2, label2   # operandos: t0, t2, label2_offset
blt t3, t4, label3   # operandos: t3, t4, label3_offset
# ... 3 branches = 9 operandos
```

**Arithmetic R-type (2 operandos cada):**
```asm
add t0, t1, t2    # operandos: t0, t1, t2
add t3, t4, t5    # operandos: t3, t4, t5
# ... 4 adds = 12 operandos (3 por instrucao)
```

#### Para registradores (>= 13 vezes cada):

Estrategia: rotacionar registradores em cada bloco de instrucoes.
- Usar todos os 32 registradores em cada tipo de operacao
- Garantir que cada registrador aparece como rd, rs1 e rs2

```asm
# Exemplo: usar todos os registradores no bloco ADD
add zero, t0, t1   # zero aparece (mas x0 nao conta pois e protegido)
add ra, t2, t3     # ra aparece
add sp, t4, t5     # sp aparece
add gp, t6, a0     # gp aparece
# ... continuar ate todos os 32
```

### 7.4 Layout de Memoria do Programa

```
0x80000000: CRT vector table (ja fornecido pelo poxim-v.s)
0x800000xx: CRT init (_init_bss, _exit, _semihost, _start)
0x800000xx: main (nosso programa de teste)
0x8000xxxx: .data (valores para loads/stores)
0x8000xxxx: .bss (area para stores)
0x80200000: stack (topo da memoria)
```

### 7.5 Comando para Compilar o Programa de Teste

```bash
./poxim-v/bin/riscv32-elf-gcc \
    -T poxim-v.ld \
    -march=rv32im \
    -mabi=ilp32 \
    -nostartfiles \
    -nostdlib \
    -Wall \
    -O0 \
    poxim-v.s \
    Projeto/cauacorumba_202500020539_poximv1.s \
    -o out/novo_v1.elf

./poxim-v/bin/riscv32-elf-objcopy \
    -j .text* -j .rodata* -j .data* -j .bss* \
    -O verilog \
    out/novo_v1.elf \
    out/novo_v1.hex
```

### 7.6 Validacao do Programa de Teste

**Status: concluido.** O assembly em `Projeto/cauacorumba_202500020539_poximv1.s`
gera `out/novo_v1.out` (601 linhas). O ultimo `ebreak` esta no codigo de
inicializacao `poxim-v.s`, apos o retorno de `main`, em `0x80000094`.

```bash
# 1. Rodar simulador
./simulador out/novo_v1.hex out/novo_v1.out

# 2. Validar com scanner
python3 poxim-v.py --poximv1 out/novo_v1.out

# 3. A versao atual do scanner nao imprime sucessos; exit code 0 = OK.
```

Resultado real em `out/novo_v1.out`: as **45 instrucoes** RV32IM passam com
ao menos 8 enderecos e 12 operandos distintos; os **32 registradores** passam
com ao menos 14 usos. O trace termina em `0x80000094:ebreak`.

---

## 8. Fluxo de Trabalho e Validacao

### 8.1 Ciclo de Desenvolvimento

```
┌─────────────┐     ┌──────────────┐     ┌─────────────┐
│  Implementar │────>│  Compilar e  │────>│  Comparar   │
│  branch N    │     │  gerar .hex  │     │  com .out   │
└─────────────┘     └──────────────┘     └──────┬──────┘
                                                │
                                          ┌─────▼─────┐
                                          │  diff OK?  │
                                          └─────┬──────┘
                                           Sim  │  Nao
                                          ┌─────▼──┐  ┌──────────┐
                                          │ Rodar   │  │ Corrigir │
                                          │ scanner │  │ simulador│
                                          └────┬───┘  └──────────┘
                                               │
                                         ┌─────▼─────┐
                                         │ Scanner   │
                                         │ passou?   │
                                         └─────┬──────┘
                                          Sim  │  Nao
                                     ┌────────▼──┐  ┌────────────┐
                                      │  Proxima   │  │ Ajustar    │
                                      │  branch    │  │ .s ou sim. │
                                     └────────────┘  └────────────┘
```

### 8.2 Ordem de Teste Recomendada

| Ordem | Teste | O que valida |
|-------|-------|--------------|
| 1 | `1_empty.out` | ✅ diff identico — Infraestrutura, CRT, jal, auipc, addi, sw, blt, ebreak |
| 2 | `1_factorial.out` | ✅ diff identico — jalr, lw, bne, mul, chamada de funcao, pilha |
| 3 | `1_mul_div_rem.out` | ✅ diff identico — mul, mulh, mulhsu, mulhu, div, divu, rem, remu |
| 4 | `out/novo_v1.out` | scanner OK — todas as 45 instrucoes e os 32 registradores, termina no ebreak do CRT |

### 8.3 Comandos de Validacao Completos

```bash
# Build do simulador
gcc -Wall -Wextra -O3 Projeto/cauacorumba_202500020539_poximv1.c -o simulador

# Teste 1: empty
./simulador tests/1_empty.hex saida1.out
diff saida1.out tests/1_empty.out
python3 poxim-v.py --poximv1 saida1.out

# Teste 2: factorial
./simulador tests/1_factorial.hex saida2.out
diff saida2.out tests/1_factorial.out
python3 poxim-v.py --poximv1 saida2.out

# Teste 3: mul_div_rem
./simulador tests/1_mul_div_rem.hex saida3.out
diff saida3.out tests/1_mul_div_rem.out
python3 poxim-v.py --poximv1 saida3.out

# Teste 4: nosso programa
./simulador out/novo_v1.hex out/novo_v1.out
python3 poxim-v.py --poximv1 out/novo_v1.out
# Exit code 0 significa OK; o scanner atual fica silencioso no sucesso.
```

### 8.4 Pontos de Atencao

1. **Little-endian:** Ao ler 4 bytes da memoria, o byte menor endereco e o LSB
2. **PC update:** O PC e incrementado em 4 no final do loop. Saltos ajustam
   `pc = target - 4` para compensar
3. **x[0] sempre zero:** Qualquer escrita em x[0] deve ser ignorada
4. **Imediatos embaralhados:** B-type e J-type tem bits do imediato em posicoes
   nao consecutivas (ver Branch 2)
5. **Sign-extend:** Imediatos negativos devem ser expandidos corretamente
6. **Divisao por zero:** Divisa por zero retorna -1 (signed) ou 0xFFFFFFFF (unsigned)
7. **Overflow div:** INT_MIN / -1 retorna INT_MIN
8. **Trace identico:** O formato exato do trace e crítico - usar o OUTPUT como referencia
9. **Scanner operandos:** O scanner conta operandos como strings - formatos diferentes
   geram operandos diferentes (ex: `0x004(sp)` vs `mem[0x80007ff0]`)

---

## Nota

Este plano fornece a visao geral do projeto. Cada branch foi detalhada
em um documento de conclusao separado (`BRANCH_FASE1_V1.md` … `BRANCH_FASE6_V1.md`)
quando foi executada. As **6 branches de implementacao do simulador foram
concluidas** (46 instrucoes RV32IM); os 3 testes oficiais passam com diff
identico. O **programa de teste assembly** (Secao 7) foi montado em
`Projeto/cauacorumba_202500020539_poximv1.s`, compilado localmente em
`out/novo_v1.elf`/`.hex` e validado: `out/novo_v1.out` cobre as **45 instrucoes**
e os **32 registradores** do scanner `poxim-v.py` (601 linhas).
