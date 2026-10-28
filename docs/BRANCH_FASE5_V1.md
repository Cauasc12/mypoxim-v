# Branch Fase 5 - Conclusao: Instrucoes de Load (OP=0x03) e Store (OP=0x23)

## Visao Geral

A Branch 5 foi concluida. O simulador passa a acessar a RAM **byte-a-byte
em formato little-endian**, com extensao de sinal (loads) e mascara de
largura (stores), protegendo `x[0]` no writeback dos loads. As **8
instrucoes** de acesso a memoria do RV32IM sao executadas e emitem trace
identico as referencias:

- **Loads (opcode `0x03`):** `lb`, `lh`, `lw`, `lbu`, `lhu`
- **Stores (opcode `0x23`):** `sb`, `sh`, `sw`

**Implementado nesta fase:**
1. `case 0x03` completo: 5 load types selecionados por `func3`, com
   extensao de sinal (`lb`/`lh`) e zero (`lbu`/`lhu`) sobre leituras de 1/2
   bytes; `lw` montado por 4 leituras LE sem shifts em tipo >32 bits
2. `case 0x23` completo: 3 store types selecionados por `func3`, escrita
   LE byte-a-byte com mascara por largura (`sb`->0xFF, `sh`->0xFFFF,
   `sw`-> 4 bytes); **sem writeback** (stores nao tocam em `x`)
3. Helpers `write_trace_L()` e `write_trace_S()` que padronizam o trace
   reutilizando o molde `write_trace()` da Branch 2 (coluna 38), mesmo
   estilo de `write_trace_I`/`write_trace_R`
4. Reconstrucao do imediato S-type p/ exibicao (`(imm & 0xFE0) | rd`),
   mesma expressao da decodificacao
5. Endereco efetivo `x[rs1] + sign_extend(imm)` para loads (imm I-type) e
   stores (imm S-type)

**NAO implementado nesta fase:** branches (`0x63`), saltos (`0x67`/`0x6F`)
e o trace do `ebreak` (`0x73`) — todos pertencem a Branch 6. Os warnings
restantes na compilacao (`imm_I` em 0x67, `imm_B`, `imm_J`) sao das variaveis
desses cases ainda vazios.

---

## 1. Arquivo de Origem

**Nome:** `c_programs/main.c` (continua arquivo unico)

**Compilacao (a partir da raiz do projeto):**
```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador
```
Compila com exit 0. Restam apenas avisos de variaveis declaradas e ainda nao
usadas (`imm_I` em 0x67, `imm_B`, `imm_J`) — ocupados na Branch 6. O warning
de `imm_S` **deixou de existir** (variavel agora usada).

**Estrutura:** `write_trace_L`/`write_trace_S` foram movidas para o fim do
arquivo (apos `main`) com **prototipos declarados no topo** (linhas ~45-54),
mantendo o padrao de `write_trace_I`/`write_trace_R`.

**Include/decodificacao reutilizado do fetch:** `rd`, `rs1`, `rs2`, `imm`,
`func3`, `mem`, `x`, `x_label`, `pc` — nenhum include novo.

---

## 2. Decodificacao nos Cases 0x03 e 0x23

Selecao por `func3` (imediato I-type no load: `sign_extension(imm, 12)`;
S-type no store: `sign_extension((imm & 0xFE0) | rd, 12)`):

| Mnemonico | Opcode | func3 | Largura | Extensao da leitura / Mascara da escrita |
|-----------|--------|-------|---------|------------------------------------------|
| lb  | 0x03 | 000 | 1 byte  | sinal (8->32)  -> `(uint32_t)(int32_t)(int8_t)value` |
| lh  | 0x03 | 001 | 2 bytes | sinal (16->32) -> `(uint32_t)(int32_t)(int16_t)value` |
| lw  | 0x03 | 010 | 4 bytes | `value = b0 | b1<<8 | b2<<16 | b3<<24` (casts `uint32_t`) |
| lbu | 0x03 | 100 | 1 byte  | zero (8->32)   -> `result = value` |
| lhu | 0x03 | 101 | 2 bytes | zero (16->32)  -> `result = value` (montado 2 bytes LE) |
| sb  | 0x23 | 000 | 1 byte  | `mem[addr] = x[rs2] & 0xFF` |
| sh  | 0x23 | 001 | 2 bytes | 2 bytes LE com `(value>>8) & 0xFF` |
| sw  | 0x23 | 010 | 4 bytes | 4 bytes LE com `(value>>8/16/24) & 0xFF` |

**Regras ISA aplicadas:**
- **Endereco efetivo** em ambos: `x[rs1] + sign_extend(imm, 12)` —
  aritmetica 32-bit com wrap (como o hardware)
- **Largura mascarada so na escrita** (stores) e estendida so na leitura
  (loads); o trace dos stores exibe o valor **ja mascarado**
- **Stores nao fazem writeback** — nenhum `x` e alterado no `0x23`
- **`lw` sem UB**: todos os `<<` sao precedidos de cast `(uint32_t)` no
  byte (evita shift de tipo >32 bits ao montar o word)
- `sb`/`sh`/`sw` nao-alinhados funcionam (memoria `uint8_t*`, sem UB em C)
- Trace emitido **antes do writeback** dos loads (padrao das fases 2-4)

---

## 3. Estrutura Final do Case 0x03 (LOAD)

```c
case 0x03:{                                    // LOAD
    const uint32_t imm_I = sign_extension(imm, 12);
    uint32_t result = 0;
    uint32_t value;
    const uint32_t adress = x[rs1] + imm_I;
    switch(func3){
        //lb
        case 0x00:{
            value = mem[adress - OFFSET];
            result = (uint32_t)(int32_t)(int8_t)value;
            write_trace_L(output, pc, instruction, x_label, adress, "lb", result);
            break;
        }
        //lh
        case 0x01:{
            value = ((uint16_t)mem[adress - OFFSET]) | ((uint16_t)mem[adress+1 - OFFSET]<<8);
            result = (uint32_t)(int32_t)(int16_t)value;
            write_trace_L(output, pc, instruction, x_label, adress, "lh", result);
            break;
        }
        //lw
        case 0x02:{
            value = ((uint32_t)mem[adress - OFFSET]) | ((uint32_t)mem[adress+1 - OFFSET]<<8)
                    | ((uint32_t)mem[adress+2 - OFFSET]<<16) | ((uint32_t)mem[adress+3 - OFFSET]<<24);
            result = (uint32_t)(int32_t)value;
            write_trace_L(output, pc, instruction, x_label, adress, "lw", result);
            break;
        }
        //lbu
        case 0x04:{
            value = mem[adress - OFFSET];
            result = value;
            write_trace_L(output, pc, instruction, x_label, adress, "lbu", result);
            break;
        }
        //lhu
        case 0x05:{
            value = ((uint16_t)mem[adress - OFFSET]) | ((uint16_t)mem[adress+1 - OFFSET]<<8);
            result = value;
            write_trace_L(output, pc, instruction, x_label, adress, "lhu", result);
            break;
        }
        default:{
            fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode);
            run = 0;
        }
    }
    if(rd != 0){
        x[rd] = result;                        // writeback com protecao de x0
    }
    break;
}
```

**Decisoes de operacao:**
- `lw` montado byte-a-byte com `(uint32_t)` em cada `<<` — **sem UB** de
  shift (diferente do `lh`, que usa `uint16_t` e cast `int16_t` final)
- `lb` usa cast encadeado `(uint32_t)(int32_t)(int8_t)` — sign-ext segue o
  byte mesmo com valor >= 0x80
- `result = 0` inicializado (fonte de bugs classicos das fases anteriores)

---

## 4. Estrutura Final do Case 0x23 (STORE)

```c
//S-type
case 0x23:{                                    // STORE
    const uint32_t imm_S = sign_extension((imm & 0xFE0) | rd, 12);
    const uint32_t adress = x[rs1] + imm_S;
    const uint32_t value = x[rs2];
    switch(func3){
        //sb
        case 0x00:{
            mem[adress - OFFSET] = value & 0xFF;
            write_trace_S(output, pc, instruction, x_label, adress, "sb", value & 0xFF, 1);
            break;
        }
        //sh
        case 0x01:{
            mem[adress - OFFSET] = value & 0xFF;
            mem[adress+1 - OFFSET] = value>>8 & 0xFF;
            write_trace_S(output, pc, instruction, x_label, adress, "sh", value & 0xFFFF, 2);
            break;
        }
        //sw
        case 0x02:{
            mem[adress - OFFSET] = value & 0xFF;
            mem[adress+1 - OFFSET] = value>>8 & 0xFF;
            mem[adress+2 - OFFSET] = value>>16 & 0xFF;
            mem[adress+3 - OFFSET] = value>>24 & 0xFF;
            write_trace_S(output, pc, instruction, x_label, adress, "sw", value, 4);
            break;
        }
        default:{
            fprintf(stderr, "Error: Instrucao desconhecida. Opcode = 0x%02x\n", opcode);
            run = 0;
        }
    }
    break;
}
```

**Decisoes de operacao:**
- Nenhum `x[rd]` — stores **nao** fazem writeback
- `value = x[rs2]` lido uma unica vez (usado em todos os bytes/mascaras)
- `break` ao fim do case (evita fall-through classico das fases 1-3)

---

## 5. Funcoes de Apoio

### 5.1 write_trace_L (loads)

```c
void write_trace_L(FILE *output, uint32_t pc, uint32_t instruction,
    const char* const* x_label,
    uint32_t addr, const char* operation, uint32_t result)
    {
    const uint8_t  rd      = (instruction >> 7)  & 0x1F;
    const uint8_t  rs1     = (instruction >> 15) & 0x1F;
    const uint16_t imm_raw = instruction >> 20;
    char operands[16];
    char result_str[48];

    snprintf(operands, sizeof(operands), "%s,0x%03x(%s)",
            x_label[rd], imm_raw, x_label[rs1]);
    snprintf(result_str, sizeof(result_str), "%s=mem[0x%08x]=0x%08x",
            x_label[rd], addr, result);

    write_trace(output, pc, operation, operands, result_str);
    }
```

**Assinatura** `(x_label, addr, operation, result)`: a ordem difere da
proposta original do plano (`x_label, operation, addr, result`) — durante a
implementacao as chamadas foram feitas com `adress` antes do mnemônico e a
**assinatura da funcao foi alinhada as chamadas** (analogia: o padrão
`write_trace_I`/`R` coloca `result` por ultimo; aqui manteve-se `addr,
operation, result` como no codigo atual).

### 5.2 write_trace_S (stores)

```c
void write_trace_S(FILE *output, uint32_t pc, uint32_t instruction,
    const char* const* x_label,
    uint32_t addr, const char* operation, uint32_t value, int width)
    {
    const uint8_t  rs2     = (instruction >> 20) & 0x1F;
    const uint8_t  rs1     = (instruction >> 15) & 0x1F;
    const uint16_t imm_raw = ((instruction >> 20) & 0xFE0)
                            | ((instruction >> 7)  & 0x01F);
    char operands[16];
    char result_str[48];

    snprintf(operands, sizeof(operands), "%s,0x%03x(%s)",
            x_label[rs2], imm_raw, x_label[rs1]);

    if(width == 1){
        snprintf(result_str, sizeof(result_str), "mem[0x%08x]=0x%02x", addr, value);
    }
    else if(width == 2){
        snprintf(result_str, sizeof(result_str), "mem[0x%08x]=0x%04x", addr, value);
    }
    else{
        snprintf(result_str, sizeof(result_str), "mem[0x%08x]=0x%08x", addr, value);
    }

    write_trace(output, pc, operation, operands, result_str);
    }
```

- `imm_raw` S-type reconstruido com a **mesma expressao** usada na
  aritmetica (`(imm & 0xFE0) | rd`), garantindo que o imediato exibido nao
  diverge do usado no endereco
- `width` (1/2/4) seleciona a largura do resultado: `sb` -> `0x%02x`,
  `sh` -> `0x%04x`, `sw` -> `0x%08x`

---

## 6. Formato Exato do Trace (validado na referencia)

Molde universal: `0x%08x:%-7s%-20s%s\n` — resultado na col 38
(`write_trace` da Branch 2).

| Instrucao | operands (%-20s) | result |
|-----------|------------------|--------|
| lb/lh/lw/lbu/lhu | `rd,0x%03x(rs1)` | `rd=mem[0x%08x]=0x%08x` |
| sb | `rs2,0x%03x(rs1)` | `mem[0x%08x]=0x%02x` |
| sh | `rs2,0x%03x(rs1)` | `mem[0x%08x]=0x%04x` |
| sw | `rs2,0x%03x(rs1)` | `mem[0x%08x]=0x%08x` |

Referencia real do CRT (`tests/1_factorial.out`) — formato **identico** ao
produzido pelo simulador:
```
0x80000050:sw     zero,0x000(a0)      mem[0x80000110]=0x00000000
0x800000f4:sw     ra,0x000(sp)        mem[0x80007ff0]=0x800000b0
0x800000e0:lw     ra,0x000(sp)        ra=mem[0x80007f90]=0x800000d8
```

**Decisoes de formatacao:**
- Imediato exibido **cru** (`imm_raw`, 12 bits) — mesmo criterio de
  `write_trace_I` (`0x%03x`); offset -8 -> `0xff8`
- Loads mostram o valor **ja estendido** para 32 bits (`lb` de 0xcd ->
  `0xffffffcd`); stores mostram o valor **mascarado na largura gravada**
- `sb`/`sh` com largura menor NUNCA exibem 8 hex (erro classico evitado)

---

## 7. Protecao de x[0] (zero)

```c
if(rd != 0){
    x[rd] = result;   // escrita ignorada em x0
}
// trace dos loads SEMPRE imprime (mesmo com rd=0)
```

Validado com teste avulso: `lw zero,0(t0)` imprimiu
`zero=mem[0x80001000]=0x3412abcd` e o `addi a0,zero,5` seguinte resultou em
`a0=0x00000005` (x0 nao foi corrompido pela leitura).

---

## 8. Bugs Encontrados e Corrigidos Durante a Implementacao

1. **Chamada de funcao inexistente no trace dos loads** — os 5 sub-cases
   chamavam `write_trace_J(...)` (funcao que nao existia); falha de
   compilacao (`implicit declaration`). Corrigido trocando a chamada para
   `write_trace_L`.
2. **Ordem dos argumentos de `write_trace_L`** — as chamadas passavam
   `(x_label, adress, "lb", result)`, mas o prototipo (definido como no
   plano) esperava `(x_label, operation, addr, result)`; o GCC acusava
   `makes pointer from integer` em todos os loads. **Decisao:** alinhar a
   assinatura da funcao aos argumentos das chamadas (`addr` antes de
   `operation`), mantendo valido o encadeamento com o `write_trace` interno.
3. **Stores inicialmente sem trace** — primeira versao do `case 0x23`
   escrevia na memoria sem chamada de trace; a saida oficial exige as
   linhas `sb/sh/sw`. Adicionado `write_trace_S` em cada sub-case apos a
   escrita.
4. **Plano com `.out` esperado inconsistente (nao-bug do codigo)** — duas
   linhas do plano para o `b5_ls` estavam erradas:
   - setup do `li a1, 0xabcd`: o plano previu `lui a1,0x000ab; addi
     a1,a1,0x0cd` dando `0x0000abcd`, mas `0x000ab000+0x0cd = 0x000ab0cd`
     (conta errada). A toolchain real monta `lui 0xb + addi 0xbcd` (com
     sign-ext) = `0x0000abcd` — correto.
   - `lw t5,4(a0)`: o plano previu `0x0000abcd`, mas o correto e
     `0xabcdabcd` (o `sb@7` + `sh@6` posteriores sobrescrevem os bytes
     altos de `0x8000100c..0f`). A referencia final `tests/b5_ls.out`
     reflete o valor real correto.
5. **Endereco de dados errado em teste manual** (fora do repo) — durante a
   verificacao ad hoc, dados foram carregados em `@80000100` enquanto o
   `addi t0,t0,0x100` baseava-se em `0x80001100`; os loads retornavam 0
   (memoria nao zerada). Corrigido alinhando endereco base e dados no teste
   final.

---

## 9. Testes Realizados

### 9.1 Por que os .hex oficiais NAO servem nesta fase

Mesma restricao das Branches 2-4: execucao linear (sem JAL) morre no
padding de zeros antes do codigo CRT, e o CRT usa `jal`/`jalr`/`blt`
(Branch 6). Solucao: hex sintetico linear (sem CRT).

### 9.2 Teste sintetico b5_ls (APROVADO — diff IDENTICO)

`tests/b5_ls.s` -> `tests/b5_ls.hex` (toolchain) -> `tests/b5_ls.out`
(referencia gerada e conferida a mao):

```
0x80000000:lui    a1,0x0000b          a1=0x0000b000
0x80000004:addi   a1,a1,0xbcd         a1=0x0000b000+0xfffffbcd=0x0000abcd
0x80000008:lui    a0,0x80001          a0=0x80001000
0x8000000c:addi   a0,a0,0x008         a0=0x80001000+0x00000008=0x80001008
0x80000010:sw     a1,0xff8(a0)        mem[0x80001000]=0x0000abcd
0x80000014:sw     a1,0x000(a0)        mem[0x80001008]=0x0000abcd
0x80000018:sw     a1,0x004(a0)        mem[0x8000100c]=0x0000abcd
0x8000001c:sw     a1,0x008(a0)        mem[0x80001010]=0x0000abcd
0x80000020:sb     a1,0x007(a0)        mem[0x8000100f]=0xcd
0x80000024:sh     a1,0x006(a0)        mem[0x8000100e]=0xabcd
0x80000028:lbu    t0,0x000(a0)        t0=mem[0x80001008]=0x000000cd
0x8000002c:lb     t1,0x000(a0)        t1=mem[0x80001008]=0xffffffcd
0x80000030:lhu    t2,0x000(a0)        t2=mem[0x80001008]=0x0000abcd
0x80000034:lh     t3,0x000(a0)        t3=mem[0x80001008]=0xffffabcd
0x80000038:lw     t4,0x000(a0)        t4=mem[0x80001008]=0x0000abcd
0x8000003c:lw     t5,0x004(a0)        t5=mem[0x8000100c]=0xabcdabcd
0x80000040:lb     t6,0x001(a0)        t6=mem[0x80001009]=0xffffffab
```

Cobre: offset positivo/negativo/cru (`0xff8/0x004/0x000`), larguras 1/2/4,
sign-ext vs zero-ext (`lbu`x`lb`, `lhu`x`lh`), store de largura menor sobre
regiao ja gravada (`sb`+`sh` sobre `0x8000100c..ff` — overlay valida a
mascara por largura), imediato S-type cru na exibicao.

```bash
gcc -Wall -Wextra -O3 c_programs/main.c -o simulador
./simulador tests/b5_ls.hex /tmp/b5_ls.out
diff tests/b5_ls.out /tmp/b5_ls.out   # IDENTICO (17 linhas) + vs code
```

### 9.3 Validacao cruzada com as referencias oficiais

Formato de SW/LW do simulador confrontado com as linhas reais de
`1_factorial.out`, `1_empty.out` e `1_mul_div_rem.out` —
**identicas** (`sw rd,0x000(rs1)` + `mem[0x????????]=0x????????` / `lw` com
`rd=mem[0x????????]=0x????????`), incluindo os offsets dos registers
`ra`/`sp`/`a0` do CRT.

### 9.4 Protecao de x[0] no load (avulso)

`lw zero,0(t0)` + `addi a0,zero,5` -> `a0=0x00000005` (x0 preservado).

### 9.5 Regressao (aprovado)

```bash
./simulador tests/1_empty.hex /dev/null   # exit 0, sem segfault
./simulador tests/b10_m.hex /tmp/m.out && diff tests/b10_m.out /tmp/m.out   # IDENTICO
```

---

## 10. Decisoes de Implementacao

| Decisao | Escolhido | Motivacao |
|---------|-----------|-----------|
| Selecao loads/stores | `switch(func3)` | herda padrao das fases 3-4 |
| Endereco efetivo | `x[rs1] + sign_extension(imm, 12)` | ISA; wrap 32-bit |
| Extensao lb/lh | `(uint32_t)(int32_t)(int8_t/int16_t)` | sign-ext correto a 32 bits |
| lw LE | 4 bytes com `(uint32_t)<<8/16/24` | sem UB; sem truncation |
| lbu/lhu | `result = value` (zero-ext) | ISA; exibe 32 bits |
| Mascara stores | `& 0xFF` / `& 0xFFFF` / 4 bytes | ISA; trace mostra a largura gravada |
| Trace loads | `write_trace_L` com `rd=mem[0x%08x]=0x%08x` | formato oficial col 38 |
| Trace stores | `write_trace_S` com `mem[0x%08x]=0x%02x/04x/08x` | formato oficial col 38 |
| Assinatura L/S | `(x_label, addr, operation, result/value, width)` | alinhada as chamadas (bug #2) |
| Prototipos | declarados no topo; definicoes ao fim | padrao I/R |
| Writeback loads | trace antes; `if(rd != 0) x[rd] = result` | padrao branches 2-4 |
| Writeback stores | inexistente | ISA (store nao escreve em x) |

---

## 11. Pontos de Atencao Herdados / Novos

1. O molde `write_trace()` DEVE ser preservado — as Branches 6 usam;
   `write_trace_L/S` so delegam a ele.
2. **Assinatura de `write_trace_L`/`S` difere do plano** (`addr` antes de
   `operation`); conferir/ereditar se uma futura refatoracao unificar as
   familias.
3. `imm_raw` do S-type deve ser reconstruido (nao `imm_I`) — os dois
   cases coexistem e `imm_I` nao existe no escopo do 0x23.
4. **Memoria nao e zerada** (`malloc(MEM_SIZE)`): o `b5_ls` so le regioes
   que ele proprio gravou, entao passa sem erro; **fica registrado** como
   risco para as proximas fases (loads de `.data`/`.bss` nao gravados)
   — recomendacao do plano (`calloc`) fica pendente de decisao na linha de
   base da Branch 6.
5. **Bounds check nao implementado** — o plano (5.4) era defensivo/opcional;
   enderecos validos nao estouram `mem`; acesso fora de [OFFSET,
   OFFSET+MEM_SIZE) e comportamento indefinido e fica **registrado** como
   risco aceito nesta fase.
6. Coluna 38 e fragil (espacos extras quebram o diff) — validado sempre
   contra `.out`.
7. Trace dos loads sempre imprime, mesmo com `rd=0` (referencia:
   `and zero,a0,a1` da Branch 4).

---

## 12. Pendente para as Proximas Branches

- **Branch 6 (Branches + Saltos + ebreak):** `case 0x63` (beq, bne, blt,
  bge, bltu, bgeu), `case 0x67` (jalr) e `case 0x6F` (jal) — `imm_B` e
  `imm_J` ja montados no fetch; `case 0x73` + trace `0x%08x:ebreak`
- Os warnings restantes (`imm_I` em 0x67, `imm_B`, `imm_J`) serao ocupados.

---

## 13. Riscos Observados

1. **Acesso fora dos limites da RAM** — sem bounds check, um endereco
   errado pode ler/escrever fora de `mem` (UB); mitigado pelo checking da
   ISA para o programa final.
2. **Memoria nao zerada** — regioes nao gravadas retornam lixo de `malloc`;
   pode mascarar falsos 0 em testes (criterio `1_empty` nao alcanca).
3. **Sobrescrita parcial dos stores (overlay)** — `sb`/`sh` sobre bytes de
   um word ja gravado alteram so a largura (comportamento correto da ISA,
   validado no `b5_ls` com `lw t5,4(a0)=0xabcdabcd`).
4. **Sign-ext de `lh`/`lb`** — sem o cast encadeado `(int32_t)`, bytes
   >= 0x80 virariam zero-ext (erro classico; coberto pelo `b5_ls`). O
   `addi` da toolchain com imm negativo (0xbcd -> 0xfffffbcd) reforca a
   validacao do write_trace_I.

---

## 14. Referencias Cruzadas

- `BRANCH_FASE5_PLANO.md` — plano transformado neste documento (diffs:
  assinatura L/S, `.out` esperado corrigido, bounds/calloc registrados como
  riscos aceitos).
- `PLANO_PROJETO_V1.md` — Secao 6, Branch 5: **concluida** nesta fase.
- `BRANCH_FASE2_V1.md` — molde `write_trace`, decodificacao e imediatos.
- `BRANCH_FASE4_V1.md` — padrao de helpers (`write_trace_R`) e de teste
  sintetico (`b10_m`).
- `OUTPUT` — template oficial dos traces de load/store (coluna 38).
- `tests/b5_ls.*` — teste sintetico gerado nesta fase.
- `tests/1_empty/1_factorial/1_mul_div_rem.out` — referencias reais de
  SW/LW do CRT (validacao cruzada de formato).