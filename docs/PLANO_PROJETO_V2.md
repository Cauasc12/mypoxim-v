# Plano do Projeto - Simulador Poxim-V (RV32IMZicsr) - Versao 2

> Plano da segunda etapa. Continua diretamente a V1 (RV32IM), cujo registro
> historico esta em [PLANO_PROJETO_V1](PLANO_PROJETO_V1.md) e em
> `BRANCH_FASE1_V1.md` … `BRANCH_FASE6_V1.md`. Para a estrutura atual, os
> comandos oficiais, consulte `TUTORIAL`, `Makefile`, `OUTPUT`, `poxim-v.s` e
> `poxim-v.py` na raiz. O `README` descreve o uso atual do simulador.

**Estado atual:** as seis branches foram concluidas. O simulador em C
compila sem avisos e reproduz os cinco traces V2 e os tres V1. O assembly
proprio da V2 passa no scanner `--poximv2` e terminou no QEMU/GDB. A
submissao de 05/11/2026 foi aprovada pelo avaliador do site, sem erros. O
[indice de implementacao](PLANO_IMPLEMENTACAO_V2.md) acompanha o estado das
branches e aponta para o relatorio individual de cada uma. Os simuladores
agora estao em arquivos separados: `poximv1.c` preserva a V1 original e
`poximv2.c` contem a implementacao da V2.

As regras de cobertura abaixo foram conferidas no `poxim-v.py` publicado pelo
professor em 14/10/2026. Os detalhes de execucao foram conferidos nos cinco
trios `tests2/*.s`, `*.hex` e `*.out` e nos arquivos oficiais da raiz.
Quando o comportamento do QEMU e uma inferencia a partir dos exemplos, ele e
identificado como tal; o trace de referencia prevalece na comparacao.

## Sumario

1. [Visao Geral do Projeto](#1-visao-geral-do-projeto)
2. [Requisitos e Restricoes](#2-requisitos-e-restricoes)
3. [Estrutura de Arquivos](#3-estrutura-de-arquivos)
4. [Arquivo de Saida (Trace) - Novos Formatos](#4-arquivo-de-saida-trace---novos-formatos)
5. [Scanner de Validacao (poxim-v.py) - V2](#5-scanner-de-validacao-poxim-vpy---v2)
6. [Plano do Simulador - Branches de Implementacao](#6-plano-do-simulador---branches-de-implementacao)
7. [Plano do Programa de Teste Assembly](#7-plano-do-programa-de-teste-assembly)
8. [Fluxo de Trabalho e Validacao](#8-fluxo-de-trabalho-e-validacao)

---

## 1. Visao Geral do Projeto

Objetivo: **estender** o simulador funcional da V1 (RV32IM, 46 instrucoes,
3 testes oficiais com diff identico) para a ISA **RV32IMZicsr**, cobrindo:

1. **Instrucoes CSR/system** (`ecall`, `mret`, `csrrw`, `csrrs`, `csrrc`,
   `csrrwi`, `csrrsi`, `csrrci`)
2. **Banco de CSRs** (`mstatus`, `mie`, `mtvec`, `mepc`, `mcause`, `mtval`, `mip`)
3. **Exceções** (`instruction_fault`, `illegal_instruction`, `load_fault`,
   `store_fault`, `environment_call`) e **interrupções** (`software`, `timer`,
   `external`) com troca de contexto via trap
4. **Perifericos mapeados em memoria (MMIO)** para I/O: UART 16550, CLINT
   (temporizador e interrupcao de software) e PLIC (interrupcao externa)

Cada versao possui seu proprio arquivo C. A V2 partiu da base da V1 (fetch,
decodificador, imediatos, 46 instrucoes, molde `write_trace`) e acrescentou
as novas funcionalidades.

**Compilacao do simulador:**
```bash
mkdir -p out
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c -o out/simulador_v2
```

*(O programa de teste da V2 e
`projeto/cauacorumba_202500020539_poximv2.s`.)*

**Execucao:**
```bash
: > out/uart_vazia.in
./out/simulador_v2 tests2/2_exception.hex out/2_exception.out \
    out/uart_vazia.in out/2_exception.tx
```

O simulador recebe quatro caminhos: `.hex`, trace `.out`, entrada UART e
saida UART. A entrada UART pode ser vazia nos exemplos que nao leem RBR.

**Validacao:**
```bash
# Comparar com a saida de referencia (uma linha por instrucao/evento)
diff out/2_exception.out tests2/2_exception.out

# A cobertura V2 e aplicada ao trace do assembly proprio, nao a cada exemplo
python3 poxim-v.py --poximv2 out/teste_v2.out
```

---

## 2. Requisitos e Restricoes

### 2.1 Requisitos do Simulador

| Requisito | Descricao |
|-----------|-----------|
| ISA | RV32IM (V1) + extensao Zicsr + tratamento de traps |
| Memoria | 32 KiB de RAM em `0x80000000` (V1) + regioes MMIO |
| Registradores | 32 x 32 bits (x0=zero sempre 0) — herdado da V1 |
| CSRs | 7 registradores de 32 bits (tabela 2.2) |
| PC | Inicializado em `0x80000000`; redirecionado por trap |
| Parada | O CRT `poxim-v.s` chama `_semihost` e executa `ebreak`; o trace de referencia termina nessa linha |
| Trace | Escrito somente no arquivo (argv[2]) — herdado da V1 |
| Determinismo | Contagem de ciclos deterministica (`-icount shift=0` do QEMU) |
| Terminal I/O | Via UART MMIO; a chamada de semihosting do CRT e usada para encerrar |

### 2.2 Banco de CSRs

| CSR | Endereco | Campos relevantes | Reset observado |
|-----|----------|-------------------|-----------------|
| `mstatus` | 0x300 | MIE=bit 3, MPIE=bit 7, MPP=bits 12:11 | `0x00000000` |
| `mie` | 0x304 | MSIE=bit 3, MTIE=bit 7, MEIE=bit 11 | `0x00000000` |
| `mtvec` | 0x305 | BASE + MODE (bits 1:0) | `0x00000000` |
| `mepc` | 0x341 | endereco de retorno do trap | `0x00000000` |
| `mcause` | 0x342 | codigo da ultima causa | `0x00000000` |
| `mtval` | 0x343 | valor associado a causa | `0x00000000` |
| `mip` | 0x344 | MSIP=bit 3, MTIP=bit 7, MEIP=bit 11 | `0x00000080` (MTIP pendente: `mtime(0) >= mtimecmp(0)`) |

`mtvec.MODE`: `00` = direto. No modo `01`, **interrupcoes** usam
`pc = (mtvec & ~3) + 4*codigo_da_causa`; **excecoes** continuam indo para
`mtvec & ~3`. A tabela `_trap_entry` de `poxim-v.s` contem os vetores de
software (3), timer (7) e externa (11).

### 2.3 Causas de Trap

**Exceções (cause sem MSB):**

| Evento | cause | mtval observado |
|--------|-------|-----------------|
| `instruction_fault` | 0x00000001 | `0x00000000` no trace atual do simulador; o QEMU registra o PC invalido |
| `illegal_instruction` | 0x00000002 | encoding da instrucao ilegal |
| `load_fault` | 0x00000005 | endereco acessado |
| `store_fault` | 0x00000007 | endereco acessado |
| `environment_call` | 0x0000000b | `0x00000000` |

**Interrupções (cause com MSB = `0x80000000`):**

| Evento | cause | gatilho |
|--------|-------|---------|
| `software` | 0x80000003 | `mip.MSIP` (escrita em MSIP do CLINT) |
| `timer` | 0x80000007 | `mip.MTIP` (`mtime >= mtimecmp`) |
| `external` | 0x8000000b | `mip.MEIP` (UART via PLIC) |

### 2.4 Mapa de Memoria / MMIO

| Regiao | Endereco | Uso |
|--------|----------|-----|
| RAM | `0x80000000` – `0x80007fff` | codigo, dados, pilha (32 KiB) |
| CLINT | `0x02000000` | `MSIP`, `mtime` (`0x0200bff8`), `mtimecmp` (`0x02004000`) |
| PLIC | `0x0c000000` | prioridade, `pending` (`0x0c001000`), `enable` (`0x0c002000`), `threshold/claim/complete` (`0x0c200000`) |
| UART 16550 | `0x10000000` | `RBR/THR` (0), `IER` (1), `IIR` (2), `LSR` (5) |

Comportamento observado da UART: leitura de `LSR` retorna `0x61`
(DR + THRE + TEMT) enquanto ha dado e `0x60` quando vazio; leitura de `RBR`
consome o proximo byte de entrada (arquivo `qemu.terminal.in`); escrita em
`THR` produz a saida.

### 2.5 Requisitos do Scanner (poxim-v.py --poximv2)

| Metrica | Minimo | Simbolo |
|---------|--------|---------|
| Enderecos distintos por instrucao, inclusive `ecall`/`mret` | 8 | N_INSTRUCTION |
| Operandos distintos por instrucao com operandos | 13 | N_OPERAND |
| Usos por registrador geral (limite declarado) | 21 | N_REGISTER |
| Enderecos distintos taken / not_taken por branch | 4 / 4 | N_TAKEN |
| Uso por CSR | 5 | N_CSR |
| cause / epc / tval distintos por evento de trap | 1 / 3 / 1 | N_CAUSE / N_EPC / N_TVAL |

O scanner valida `POXIMV1 | POXIMV2`, ou seja, **todas as 45 instrucoes da V1
continuam obrigatorias** com os limites maiores (8 enderecos / 13 operandos /
21 usos declarados / 4 taken), mais as 8 instrucoes CSR/system, os 7 CSRs e
os 8 eventos de trap. `ecall` e `mret` sao do tipo `no_operand`: exigem 8
enderecos, **sem** a meta de 13 operandos. A V3 adiciona cache
(`drh/drm/dwh/dwm/irh/irm`), fora do escopo desta versao.

**Ressalva do codigo publicado:** embora `POXIMV2_N_REGISTER = 21`, a rotina
`coverage_checker` une GPRs e CSRs e consulta `N_CSR` para todos os nomes.
Assim, na versao atual do script, a checagem efetiva dos GPRs na V2 e 5;
na V1, a mesma rotina nao percorre os GPRs. O assembly deve mirar **21 usos
por GPR**, conforme a constante declarada, para continuar valido caso o
professor corrija o scanner.

### 2.6 Formato do Arquivo .hex (Entrada)

Inalterado em relacao a V1:

```
@80000000           ← directiva: define endereco de escrita
6F 00 00 0A         ← bytes hex separados por espaco
6F 00 40 08
@800000C0           ← nova directiva: reposiciona ponteiro
00 00 00 00
```

---

## 3. Estrutura de Arquivos

```
mypoxim-v/
├── projeto/        ← entregas
│   ├── cauacorumba_202500020539_poximv1.c   ← simulador original da V1
│   ├── cauacorumba_202500020539_poximv2.c   ← simulador da V2
│   ├── cauacorumba_202500020539_poximv1.s   ← programa de teste V1
│   └── cauacorumba_202500020539_poximv2.s   ← programa de teste V2
├── poxim-v.py                   ← scanner validador (V1/V2/V3)
├── Makefile                     ← build oficial (QEMU/GDB)
├── poxim-v.ld                   ← linker script (inalterado)
├── poxim-v.s                    ← CRT + tabela de traps (inalterado)
├── docs/                        ← planos e registros historicos
│   ├── PLANO_PROJETO_V1.md
│   ├── BRANCH_FASE1_V1.md ... BRANCH_FASE6_V1.md
│   ├── PLANO_PROJETO_V2.md      ← este documento
│   ├── PLANO_IMPLEMENTACAO_V2.md ← indice e estado das branches
│   ├── BRANCH_FASE1_V2.md       ← relatorio de conclusao
│   ├── BRANCH_FASE2_V2.md       ← relatorio de conclusao
│   ├── BRANCH_FASE3_V2.md       ← relatorio de conclusao
│   ├── BRANCH_FASE4_V2.md       ← relatorio de conclusao
│   ├── BRANCH_FASE5_V2.md       ← relatorio de conclusao
│   └── BRANCH_FASE6_V2.md       ← relatorio de conclusao
├── tests1/                      ← exemplos oficiais da V1 (1_*.s/.hex/.out)
├── tests2/                      ← exemplos oficiais da V2 (2_*.s/.hex/.out)
├── out/                         ← artefatos gerados localmente (ignorados pelo Git)
│   └── simulador_v2 / teste_v2.elf / .hex / .out
├── poxim-v/                     ← toolchain (fora do repositorio)
└── scripts/verify.sh            ← opcional, a criar para automatizar validacao
```

### Comandos de Build e Teste

```bash
# Compilar simulador V2
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c -o out/simulador_v2

# Gerar .hex de um teste oficial da V2
./poxim-v/bin/riscv32-elf-gcc -T poxim-v.ld -march=rv32imzicsr -mabi=ilp32 \
    -nostartfiles -nostdlib -Wall -O3 -g poxim-v.s tests2/2_exception.s \
    -o out/2_exception.elf
./poxim-v/bin/riscv32-elf-objcopy -j '.text*' -j '.rodata*' -j '.data*' -j '.bss*' \
    -O verilog out/2_exception.elf out/2_exception.hex

# Executar e comparar
: > out/uart_vazia.in
./out/simulador_v2 tests2/2_exception.hex out/2_exception.out \
    out/uart_vazia.in out/2_exception.tx
diff out/2_exception.out tests2/2_exception.out

# Validar cobertura apenas depois de gerar o trace do assembly proprio
python3 poxim-v.py --poximv2 out/teste_v2.out
```

---

## 4. Arquivo de Saida (Trace) - Novos Formatos

O formato base da V1 e mantido: `0x%08x:%-7s%-20s<resultado>`, com o resultado
comecando na **coluna 38**. Os formatos abaixo foram extraidos de `OUTPUT` e
confirmados nos `.out` de `tests2/`.

### 4.1 Instrucoes Zicsr e de Sistema

```
0x????????:csrrw  rd,csr,rs1     rd=csr=0x????????,csr=rs1=0x????????
0x????????:csrrs  rd,csr,rs1     rd=csr=0x????????,csr|=rs1=0x????????|0x????????=0x????????
0x????????:csrrc  rd,csr,rs1     rd=csr=0x????????,csr&~=rs1=0x???????&~0x????????=0x????????
0x????????:csrrwi rd,csr,u5      rd=csr=0x????????,csr=u5=0x???????
0x????????:csrrsi rd,csr,u5      rd=csr=0x????????,csr|=u5=0x????????|0x????????=0x????????
0x????????:csrrci rd,csr,u5      rd=csr=0x????????,csr&~=u5=0x????????&~0x????????=0x????????
0x????????:ecall
0x????????:mret                  pc=0x????????
```

Detalhes:
- O operando `csr` e o **nome** do CSR (`mtvec`, `mepc`, `mcause`, `mstatus`,
  `mie`, `mtval`, `mip`).
- `csrrs`/`csrrc` com `rs1 == zero` **nao escrevem** o CSR, mas o resultado
  ainda exibe a expressao completa (`|0x00000000` / `&~0x00000000`).
- `ecall` imprime a linha limpa `0x%08x:ecall` (sem operandos nem resultado),
  como o `ebreak`.
- `mret` usa o molde com operandos vazios e resultado `pc=0x%08x`.

### 4.2 Eventos de Trap

```
>exception:instruction_fault          cause=0x????????,epc=0x????????,tval=0x????????
>exception:illegal_instruction        cause=0x????????,epc=0x????????,tval=0x????????
>exception:load_fault                  cause=0x????????,epc=0x????????,tval=0x????????
>exception:store_fault                 cause=0x????????,epc=0x????????,tval=0x????????
>exception:environment_call            cause=0x????????,epc=0x????????,tval=0x????????
>interrupt:software                    cause=0x????????,epc=0x????????,tval=0x????????
>interrupt:timer                       cause=0x????????,epc=0x????????,tval=0x????????
>interrupt:external                    cause=0x????????,epc=0x????????,tval=0x????????
```

- O prefixo e `>exception:` ou `>interrupt:` (11 caracteres) e o nome do
  evento e alinhado para que `cause=` caia na **coluna 38** (mesmo alinhamento
  do trace de instrucao). Ex.: `>exception:instruction_fault          cause=...`.
- `cause` inclui o MSB (`0x80000000`) para interrupcoes.
- `epc` e o PC da instrucao interrompida/faltosa; `tval` e o valor associado
  (encoding da instrucao ilegal, endereco do acesso faltoso, ou `0`).
- A linha do evento e emitida **imediatamente antes** da primeira instrucao do
  handler executar.
- Para `ecall`, primeiro sai a linha `0x%08x:ecall` e em seguida
  `>exception:environment_call`.

### 4.3 Detalhes de Formatacao (herdados e novos)

- Valores de 32 bits: `0x%08x`; de 16 bits: `0x%04x`; de 8 bits: `0x%02x`.
- `u5` (imediato dos CSR imediatos): exibido como `0x%02x` em `csr=u5=0x..`.
- Coluna 38 e critica; comparar sempre com `tests2/*.out`.
- `ebreak` e `ecall` sao as unicas linhas sem o padding `%-20s`.

---

## 5. Scanner de Validacao (poxim-v.py) - V2

### 5.1 Como Funciona (inalterado em relacao a V1)

O scanner divide cada linha em `endereco:mnemonico`, operandos e resultado,
conta enderecos e operandos distintos por mnemonico, e usos por registrador.
Na V2 acrescenta: eventos de trap (`>exception:...`/`>interrupt:...`) contando
valores **distintos** de `cause`, `epc` e `tval`; e os 7 CSRs como contadores
de uso. `ecall` e `mret` sao `no_operand`: so contam enderecos distintos.
Nos branches, taken e not_taken tambem contam enderecos distintos, nao o
numero bruto de vezes em que a condicao ocorreu.

### 5.2 Codigos de Validacao

```bash
python3 poxim-v.py --poximv2 output.out   # retorna 0 = OK
```

Sucesso nao imprime linhas. Saida de erro no formato:
```
error: csrrw                [counter=3,operand=9]
error: timer                [cause=1,epc=2,tval=1]
```

### 5.3 Itens Validados na V2

- **45 instrucoes da V1** (limites maiores: 8 enderecos / 13 operandos)
- **6 instrucoes CSR** com 8 enderecos e 13 operandos distintos:
  `csrrw`, `csrrs`, `csrrc`, `csrrwi`, `csrrsi`, `csrrci`
- **2 instrucoes sem operandos** com 8 enderecos distintos: `ecall`, `mret`
- **8 eventos de trap:** `instruction_fault`, `illegal_instruction`,
  `load_fault`, `store_fault`, `environment_call`, `software`, `timer`,
  `external` (1 cause, 3 epc e 1 tval distintos por evento)
- **7 CSRs:** `mstatus`, `mie`, `mtvec`, `mepc`, `mcause`, `mtval`, `mip`
- **32 registradores** — planejar no minimo 21 usos cada, conforme a
  constante declarada; ver a ressalva sobre a checagem efetiva na secao 2.5

Os cinco `.out` oficiais sao **testes funcionais**, nao traces de cobertura:
e normal que `--poximv2` apresente erros quando aplicado a cada um deles
separadamente. A cobertura e conferida no trace do programa de teste proprio.

---

## 6. Plano do Simulador - Branches de Implementacao

Cada branch cobre um conjunto coeso de funcionalidades, incluindo
decodificacao, execucao, atualizacao de estado e formatacao do trace. O
desenvolvimento de cada branch ocorreu no mesmo arquivo C, posteriormente
separado como `projeto/cauacorumba_202500020539_poximv2.c`. Cada branch
acrescenta ou altera cases do `switch(opcode)`, o banco de CSRs, o
barramento de memoria e/ou o tratamento de traps.

### Branch 1: Banco de CSRs + Instrucoes Zicsr (CONCLUIDA)

O registro de implementacao e verificacao esta em
[BRANCH_FASE1_V2.md](BRANCH_FASE1_V2.md).

**Objetivo:** criar o banco de 7 CSRs e implementar as 6 instrucoes de
leitura/modificacao/escrita de CSR, com o trace correspondente.

**Dependencia:** V1 (Branch 2 — decodificador, `sign_extension`, `write_trace`).

**Instrucoes (6):**

| Mnemonico | func3 | Operacao |
|-----------|-------|----------|
| csrrw  | 001 | `rd = csr`; `csr = rs1` |
| csrrs  | 010 | `rd = csr`; `csr \|= rs1` (nao escreve se `rs1 == x0`) |
| csrrc  | 011 | `rd = csr`; `csr &= ~rs1` (nao escreve se `rs1 == x0`) |
| csrrwi | 101 | `rd = csr`; `csr = uimm` (escreve mesmo com `uimm == 0`) |
| csrrsi | 110 | `rd = csr`; `csr \|= uimm` (nao escreve se `uimm == 0`) |
| csrrci | 111 | `rd = csr`; `csr &= ~uimm` (nao escreve se `uimm == 0`) |

**Tarefas:**
1. Vetor `uint32_t csr[7]` + nomes (`csr_label[7]`) + funcao de traducao
   endereco → indice (0x300, 0x304, 0x305, 0x341, 0x342, 0x343, 0x344)
2. `case 0x73` no `switch(opcode)`: usar `funct3` para separar as 6 instrucoes
3. Para os imediatos (`csrrwi/si/ci`), `rs1` e substituido por `zimm[4:0]`
   (bits [19:15]), exibido como `u5`
4. Ler o valor antigo **antes** do writeback (`rd` pode coincidir com `rs1`)
5. Protecao de `x0` para `rd`; regra "sem escrita" quando `rs1==x0` nos `s/c`
6. Trace via novo helper `write_trace_CSR()` (delegando ao molde `write_trace`)
   nos formatos da secao 4.1

**Teste:** os `.out` de `2_exception`/`2_software_interruption`/`2_timer`
exercitam `csrrw` e `csrrs`; conferir o trecho de CSR por diff. `csrrc`/`wi`/
`si`/`ci` carecem de cobertura sintetica (opcional).

---

### Branch 2: Fluxo de Trap + Excecoes Sincronas (CONCLUIDA)

[Relatorio de conclusao da Branch 2](BRANCH_FASE2_V2.md).

**Objetivo:** implementar a entrada/saida de trap e as exceções sincronas
`illegal_instruction` e `environment_call` (e a infraestrutura para as
demais), com despacho direto/vetorizado por `mtvec`.

**Dependencia:** Branch 1 (CSRs, para `mtvec`/`mepc`/`mcause`/`mstatus`).

**Instrucoes/componentes (2):** `ecall`, `mret` + funcao `raise_trap()`.

**Tarefas:**
1. Funcao `raise_trap(cause, tval, epc)` que:
   - salva `mepc = epc`, `mcause = cause`, `mtval = tval`
   - atualiza `mstatus`: `MPIE <= MIE`, `MIE <= 0`, `MPP <= 11b`
   - calcula o destino: base de `mtvec` para excecoes e modo direto;
     `base + 4*codigo_da_causa` apenas para interrupcoes em modo vetorizado
   - emite a linha `>exception:`/`>interrupt:` na coluna 38
   - ajusta `pc` conforme o `pc += 4` do fim do loop
2. `case 0x73`: `ecall` (funct3=000, funct12=0x000) imprime `0x%08x:ecall` e
   chama `raise_trap(0xb, 0, pc_original)`
3. `mret` (funct12=0x302): `pc = mepc`; `MIE <= MPIE`; `MPIE <= 1`; `MPP <= 0`;
   trace `pc=0x%08x`
4. **Substituir o `default` da V1** (que imprimia erro e parava) por
   `raise_trap(0x2, instruction, pc)` — `illegal_instruction` com `mtval` igual
   ao encoding da instrucao
5. `ebreak` permanece como parada (nao e trap)

**Teste realizado:** as 21 linhas alcancaveis de `2_exception` coincidiram
com a referencia; programas sinteticos cobriram `illegal_instruction` e
`environment_call`. O primeiro `instruction_fault` e os faults de memoria
(`load_fault`/`store_fault`) ficam para a Branch 3.

---

### Branch 3: Barramento de Memoria + Faults de Acesso (CONCLUIDA)

[Relatorio de conclusao da Branch 3](BRANCH_FASE3_V2.md).

**Objetivo:** separar RAM e MMIO no acesso a memoria e converter acessos
invalidos em `instruction_fault`/`load_fault`/`store_fault` (na V1 eram
comportamento indefinido).

**Dependencia:** Branch 2 (raise_trap).

**Componentes:** funcoes de acesso `mem_read(addr, size, &fault)` /
`mem_write(addr, size, value, &fault)` + mapa de regioes.

**Tarefas:**
1. Centralizar o acesso em funcoes de barramento que decidem RAM x MMIO x
   invalido
2. **Fetch:** endereco fora de `[0x80000000, 0x80008000)` → `instruction_fault`
   com `mtval = pc` (ex.: salto para `0`)
3. **Loads:** endereco fora de RAM/periferico → `load_fault` com `mtval = addr`
4. **Stores:** idem → `store_fault`
5. Ajustar o molde de load/store da V1 para ler/escrever via barramento
   (sem mudar o formato do trace)
6. Base para a UART/CLINT/PLIC (branches seguintes) plugarem no barramento

**Teste:** completa `2_exception` (`load_fault` em `lw zero,1(zero)`,
`store_fault` em `sw zero,3(zero)`), alem de `instruction_fault`.

**Resultado:** `2_exception` teve diff integral identico (141 linhas);
os tres exemplos V1 tambem tiveram diff exato. Testes temporarios
cobriram larguras e limites da RAM. O roteamento MMIO foi preparado;
os dispositivos serao implementados nas Branches 4 e 5.

---

### Branch 4: Interrupcoes + CLINT (software e timer) (CONCLUIDA)

[Relatorio de conclusao da Branch 4](BRANCH_FASE4_V2.md).

**Objetivo:** implementar o pedido de interrupção, o contador `mtime`, o
comparador `mtimecmp` e as interrupcoes de `software` e `timer`, com
comportamento deterministico.

**Dependencia:** Branches 1-3 (CSRs, raise_trap, barramento).

**Componentes:** CLINT (`0x02000000` MSIP, `0x0200bff8` mtime,
`0x02004000` mtimecmp), logica de `mip`, contagem de ciclos.

**Implementacao:** `msip`, `mtime` e `mtimecmp` foram ligados ao barramento
MMIO, com metades de 32 bits para os dois registradores de 64 bits.
`update_mip()` deriva MSIP e MTIP do estado do CLINT. O loop incrementa
`mtime` ao final das iteracoes que chegam ao fim da execucao normal e,
antes do fetch, entrega um pedido somente se `mstatus.MIE`, `mie` e
`mip` o habilitam. Software precede timer quando ambos estao prontos.

**Resultado:** `2_software_interruption` e `2_timer` tiveram diff integral
identico aos `.out` oficiais. Testes temporarios confirmaram bloqueio e
reabilitacao por `mstatus.MIE` e `mie`, limpeza de MSIP/MTIP, retorno por
`mret` e prioridade MSI antes de MTI. `2_exception` e os tres exemplos
V1 permaneceram identicos. O incremento de `mtime` e o modelo validado
por esses exemplos; `-icount` isoladamente nao define essa regra.

---

### Branch 5: Perifericos UART 16550 + PLIC + Interrupcao Externa (CONCLUIDA)

[Relatorio de conclusao da Branch 5](BRANCH_FASE5_V2.md).

**Objetivo:** implementar I/O via MMIO (UART) e a interrupção externa
encaminhada pelo PLIC.

**Dependencia:** Branches 3-4 (barramento, interrupção).

**Componentes:** UART (`0x10000000`), PLIC (`0x0c000000`) e a linha externa
de `mip.MEIP`.

**Tarefas:**
1. **UART 16550:**
   - `THR` (escrita em 0): saida de byte
   - `RBR` (leitura de 0): consumo do proximo byte de entrada
     (`qemu.terminal.in`)
   - `LSR` (leitura de 5): `0x61` com dado disponivel, `0x60` vazio
   - `IER`/`IIR`: habilitacao/identificacao (valor suficiente para os testes)
   - Sinal de interrupção por transmissor vazio (base da interrupcao externa)
2. **PLIC:**
   - prioridade por fonte (`0x0c000000 + 4*source`), pendente
     (`0x0c001000`), enable (`0x0c002000`), threshold/claim/complete
     (`0x0c200000`)
   - `claim` (`+4`) devolve a fonte de maior prioridade pendente e habilitada
     (nos testes: fonte `10` = UART), `complete` limpa
   - agrega o pedido externo em `mip.MEIP`
3. Habilitacao global em `mie.MEIE` (bit 11) e despacho via `raise_trap`
4. Entrada da UART: documentar o arquivo de entrada esperado (o valor de
   `qemu.terminal.in` deve reproduzir os bytes do teste). O site nao fornece
   esse arquivo: `2_hello_world.out` mostra a leitura de
   `Poxim-V serially says: ` pela UART

**Teste:** `2_hello_world` (I/O via UART, `scanf`/`printf`) e
`2_uart_interruption` (`>interrupt:external`, claim/complete na fonte 10).

**Resultado:** UART, PLIC e MEIP estao implementados no arquivo C principal.
`2_hello_world` reproduziu o trace com a entrada ASCII de 23 bytes
`Poxim-V serially says: ` e transmitiu essa frase seguida de
`Hello world!\n`. `2_uart_interruption` produziu quatro traps externos,
quatro claims da fonte 10 e a saida `123\n`. Os dois diffs foram integrais
e identicos; os outros tres exemplos V2 e os tres V1 tambem permaneceram
identicos. A compilacao com `-Wall -Wextra -O3` terminou sem avisos.

---

### Branch 6: Programa de Teste V2 + Validacao com o Scanner (CONCLUIDA)

[Relatorio de conclusao da Branch 6](BRANCH_FASE6_V2.md).

**Objetivo:** produzir o programa de teste proprio da V2, cobrindo as 8 novas
instrucoes, os 7 CSRs e os 8 eventos de trap, e validar tudo com
`poxim-v.py --poximv2`, alem de manter a regressao da V1.

**Dependencia:** todas as anteriores.

**Tarefas:**
1. Escrever `projeto/cauacorumba_202500020539_poximv2.s` atendendo aos
   limites da secao 7
2. Compilar para `out/teste_v2.elf`/`.hex` (toolchain `-march=rv32imzicsr`)
3. Rodar no simulador e validar `python3 poxim-v.py --poximv2 out/teste_v2.out`
   (os 5 exemplos oficiais `tests2/*` tambem devem passar com diff identico)
4. Confirmar a **regressao da V1**: os 3 testes `tests1/*` continuam com diff
   identico no simulador V2
5. Criar, se util, `scripts/verify.sh` para automatizar os diffs e a
   verificacao de cobertura do trace proprio

**Resultado:** o assembly V2 gera um trace de 2063 linhas e o scanner
`--poximv2` termina sem erros. As instrucoes com operandos alcancam pelo
menos 8 enderecos e 13 operandos distintos; os 32 GPRs aparecem ao menos
21 vezes cada. Os oito eventos de trap satisfazem causa, tres EPCs e TVAL.
QEMU/GDB e simulador produziram os mesmos 29 eventos em causa, EPC e TVAL.
Os cinco diffs V2 e os tres V1 permaneceram identicos.

---

## 6.1 Ordem de Dependencia das Branches

```
V1 (RV32IM, 46 instrucoes, testes oficiais)
    │
    └──▶ Branch 1 (Banco de CSRs + Zicsr: csrrw/s/c/wi/si/ci)
              │
              └──▶ Branch 2 (Trap + ecall/mret + illegal/environment_call)
                        │
                        └──▶ Branch 3 (Barramento + instruction/load/store_fault)
                                  │
                                  └──▶ Branch 4 (Interrupcoes + CLINT: software/timer)
                                            │
                                            └──▶ Branch 5 (UART + PLIC + externa)
                                                      │
                                                      └──▶ Branch 6 (Teste V2 + scanner + regressao)
```

**Resumo por branch:**

| Branch | Tipo | Itens | Qtd | Status |
|--------|------|-------|-----|--------|
| 1 | CSRs + Zicsr | csrrw, csrrs, csrrc, csrrwi, csrrsi, csrrci (+7 CSRs) | 6 | Concluida |
| 2 | Trap + sistema | ecall, mret, raise_trap (illegal/environment_call), mtvec | 2+ | Concluida |
| 3 | Barramento + faults | instruction_fault, load_fault, store_fault, mapa RAM/MMIO | 3 | Concluida |
| 4 | Interrupcoes + CLINT | mtime/mtimecmp/MSIP, software, timer, mip/mie/mstatus | — | Concluida |
| 5 | Perifericos | UART 16550, PLIC, external | — | Concluida |
| 6 | Teste + validacao | `.s` V2, scanner `--poximv2`, regressao V1 | — | Concluida |
| | **Total de instrucoes novas** | | **8** | |

---

## 7. Plano do Programa de Teste Assembly

### 7.1 Restricoes do Programa

O programa `projeto/cauacorumba_202500020539_poximv2.s` deve atender ao
scanner `--poximv2` (`POXIMV1 | POXIMV2`):

1. As **45 instrucoes da V1**, cada uma em **>= 8 enderecos** e **>= 13
   operandos** distintos
2. Cada um dos **32 registradores** com **>= 21 usos** como operando
3. Cada branch condicional com **>= 4 tomados e >= 4 nao tomados**
4. As **6 instrucoes CSR** `csrrw/s/c/wi/si/ci` com **>= 8 enderecos** e
   **>= 13 operandos distintos** cada; `ecall` e `mret` com **>= 8
   enderecos** cada, sem meta de operandos
5. Os **7 CSRs** com **>= 5 usos** cada
6. Cada evento de trap com `cause >= 1`, `epc >= 3`, `tval >= 1`, contando
   valores distintos:
   - exceções: `instruction_fault`, `illegal_instruction`, `load_fault`,
     `store_fault`, `environment_call`
   - interrupções: `software`, `timer`, `external`
7. Retornar de `main` ao CRT; a rotina `_semihost` de `poxim-v.s` executa
   o `ebreak` final, presente no trace de referencia

### 7.2 Estrutura Sugerida

```asm
.section .text
.global main

main:
    # Bloco 1: configuracao de trap (mtvec direto e vetorizado)
    # Bloco 2: exercitar os 7 CSRs (csrrw/csrrs/csrrc/csrrwi/csrrsi/csrrci)
    # Bloco 3: exceções (instruction_fault, illegal_instruction,
    #          load_fault, store_fault, environment_call)
    # Bloco 4: interrupção de software (CLINT MSIP)
    # Bloco 5: timer (mtime/mtimecmp)
    # Bloco 6: UART + PLIC (interrupção externa)
    # Bloco 7: cobertura das 45 instrucoes da V1 e dos 32 registradores
    #          (reuso/adaptacao do teste V1)
    li a0, 0
    ret
```

Observacao: os handlers de trap ficam conforme o modelo de `tests2/` e o
`poxim-v.s` (tabela de vetores + handlers `weak`). O CRT executa `main` e
encerra por `ebreak` na rotina `_semihost` do codigo de inicializacao.

### 7.3 Layout de Memoria

```
0x80000000: salto inicial e tabela de vetores de trap (_trap_entry)
0x800000xx: CRT (_init_bss, _exit, _semihost, _start)
0x800000xx: main (programa de teste)
0x8000xxxx: .data / .bss
0x80008000: topo da pilha (_stack_pointer, conforme poxim-v.ld)
0x02000000: CLINT      0x0c000000: PLIC      0x10000000: UART
```

### 7.4 Compilacao do Programa de Teste

```bash
./poxim-v/bin/riscv32-elf-gcc \
    -T poxim-v.ld -march=rv32imzicsr -mabi=ilp32 \
    -nostartfiles -nostdlib -Wall -O3 -g \
    poxim-v.s projeto/cauacorumba_202500020539_poximv2.s \
    -o out/teste_v2.elf

./poxim-v/bin/riscv32-elf-objcopy \
    -j '.text*' -j '.rodata*' -j '.data*' -j '.bss*' \
    -O verilog out/teste_v2.elf out/teste_v2.hex
```

### 7.5 Validacao do Programa de Teste

```bash
: > out/uart_vazia.in
./out/simulador_v2 out/teste_v2.hex out/teste_v2.out \
    out/uart_vazia.in out/teste_v2.tx
python3 poxim-v.py --poximv2 out/teste_v2.out   # exit 0 = OK
```

---

## 8. Fluxo de Trabalho e Validacao

### 8.1 Ciclo de Desenvolvimento

```
┌─────────────┐   ┌──────────────┐   ┌─────────────┐   ┌──────────────┐
│ Implementar │──▶│ Compilar e   │──▶│  diff com   │──▶│  Scanner no  │
│  fase N     │   │ gerar .hex   │   │  tests2/    │   │ trace proprio│
└─────────────┘   └──────────────┘   └──────┬──────┘   └──────┬───────┘
                                             │                 │
                                        diff OK?          --poximv2 OK?
                                        nao → corrigir    nao → ajustar
                                        sim ↓             sim ↓
                                       proxima branch    entrega/proxima etapa
```

### 8.2 Ordem de Teste Recomendada

| Ordem | Teste | O que valida |
|-------|-------|--------------|
| 1 | `2_exception` | CSRs, `ecall`, `mret`, excecoes sincronas e faults de memoria |
| 2 | `2_software_interruption` | CLINT e interrupcao de software |
| 3 | `2_timer` | `mtime`/`mtimecmp` e interrupcao de timer |
| 4 | `2_hello_world` | UART (entrada/saida) |
| 5 | `2_uart_interruption` | UART + PLIC + interrupção externa |
| 6 | `out/teste_v2.out` | scanner `--poximv2` (8 enderecos por instrucao; 13 operandos apenas para as que os possuem; CSRs e eventos) |
| 7 | `tests1/*` | regressao da V1 (diff identico) |

### 8.3 Comandos de Validacao Completos

```bash
# Build do simulador V2
mkdir -p out
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c -o out/simulador_v2
printf '%s' 'Poxim-V serially says: ' > out/uart_hello.in
: > out/uart_vazia.in

# Testes oficiais da V2
for t in 2_exception 2_hello_world 2_software_interruption 2_timer 2_uart_interruption; do
    rx=out/uart_vazia.in
    if [ "$t" = 2_hello_world ]; then rx=out/uart_hello.in; fi
    ./out/simulador_v2 "tests2/$t.hex" "out/$t.out" "$rx" "out/$t.tx"
    diff "tests2/$t.out" "out/$t.out" && echo "$t IDENTICO"
done

# Regressao da V1
for t in 1_empty 1_factorial 1_mul_div_rem; do
    ./out/simulador_v2 "tests1/$t.hex" "out/$t.out" \
        out/uart_vazia.in "out/$t.tx"
    diff "tests1/$t.out" "out/$t.out" && echo "$t IDENTICO"
done

# Programa de teste proprio
./out/simulador_v2 out/teste_v2.hex out/teste_v2.out \
    out/uart_vazia.in out/teste_v2.tx
python3 poxim-v.py --poximv2 out/teste_v2.out

# Opcional: comparador do professor para cada trace oficial
python3 poxim-v.py tests2/2_exception.out out/2_exception.out
```

### 8.4 Pontos de Atencao

1. **Coluna 38:** os eventos de trap tambem alinham em 38; qualquer espaco
   extra quebra o diff.
2. **`pc -= 4`:** o loop da V1 soma `pc += 4` no fim; traps e redirecionamentos
   devem compensar (`pc = destino - 4`).
3. **Ordem de leitura:** valor antigo do CSR e `x[rs1]` lidos antes do
   writeback.
4. **`mstatus` no trap:** `MPIE <= MIE`, `MIE <= 0`, `MPP <= 11b`; `mret`
   reverte.
5. **Determinismo:** os `.out` oficiais de software e timer foram comparados
   integralmente. O incremento de `mtime` ao fim do loop coincide nesses
   exemplos; o `-icount shift=0,align=on` nao estabelece sozinho uma regra
   universal para outros programas.
6. **MMIO x RAM:** nao confundir o acesso a RAM (`mem[]`) com perifericos; o
   barramento (Branch 3) faz o roteamento.
7. **`illegal_instruction`:** o `default` da V1 deixa de ser "erro + parada" e
   passa a ser trap.
8. **UART:** a referencia usa `qemu.terminal.in`, que nao esta publicado;
   reproduzir a sequencia observada em `2_hello_world.out`. Os exemplos
   oficiais sao para comparar comportamento, nao para passar individualmente
   no scanner de cobertura.
9. **Regressao:** a V2 nao pode quebrar os 3 testes oficiais da V1.

---

## Nota

Este plano descreve a **Versao 2** do simulador Poxim-V: a evolucao da V1
(RV32IM, ja concluida e validada) para **RV32IMZicsr** com tratamento de
traps e I/O por MMIO. Os documentos `BRANCH_FASE1_V2.md` ate
`BRANCH_FASE6_V2.md` registram a implementacao, os testes e a conclusao
de cada branch, no mesmo padrao dos registros da V1.
