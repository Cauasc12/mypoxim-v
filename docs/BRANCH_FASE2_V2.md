# Branch Fase 2 V2 — Conclusao: traps e excecoes sincronas

## Visao Geral

A Branch 2 foi concluida no arquivo C principal. O simulador agora entra em
trap, retorna por `mret`, executa `ecall` e transforma instrucoes ilegais
em `illegal_instruction`. A funcao de trap tambem calcula os destinos direto
e vetorizado das interrupcoes, que serao entregues nas branches seguintes.

**Fora desta fase:** faults de fetch, load e store dependem do barramento da
Branch 3; CLINT e entrega de interrupcoes dependem da Branch 4.

---

## 1. Arquivo de Origem

**Arquivo atual:** `projeto/cauacorumba_202500020539_poximv2.c`.

Durante esta fase, a V2 era desenvolvida no arquivo C principal da V1.
Posteriormente, os codigos foram separados e a V1 original foi restaurada.

**Compilacao a partir da raiz:**

```bash
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c \
    -o /tmp/poxim-branch2-final
```

A compilacao terminou sem erros. Na versao atual do arquivo, as mascaras
de `mstatus` e os indices CSR locais permanecem no loop por escolha do
autor; cinco indices nao usados geram avisos `-Wunused-variable`.

---

## 2. Entrada em Trap

`raise_trap(output, csr_values, epc, cause, tval)` recebe o PC original,
a causa e o valor associado. Ela grava `mepc`, `mcause` e `mtval` e
atualiza `mstatus`:

- `MPIE` recebe o valor anterior de `MIE`;
- `MIE` passa a zero;
- `MPP` passa a 3 (modo maquina).

A base do handler e `mtvec & ~3UL`. Excecoes vao sempre para essa base;
interrupcoes no modo vetorizado vao para `base + 4 * cause_code`. A funcao
retorna `destination - 4`, compensando o `pc += 4` no fim do loop.

A linha `>exception:` ou `>interrupt:` e emitida antes de a proxima
iteracao executar a primeira instrucao do handler. O nome do evento e
escolhido pelo codigo de causa e pelo bit de interrupcao; `cause`, `epc`
e `tval` seguem o formato hexadecimal de oito digitos da referencia.

---

## 3. SYSTEM: `ecall`, `mret` e `ebreak`

No `case 0x73`, os encodings completos sao tratados antes da consulta ao
endereco CSR:

| Instrucao | Encoding | Comportamento |
|---|---:|---|
| `ebreak` | `0x00100073` | emite sua linha e encerra normalmente |
| `ecall` | `0x00000073` | emite a linha `ecall` e entra em `environment_call`, causa `0xb`, `tval=0`, `mepc=pc` |
| `mret` | `0x30200073` | retorna a `mepc`, restaura `MIE <- MPIE`, define `MPIE=1`, limpa `MPP` e emite `pc=...` |

Cada caminho termina com `break` antes da logica CSR. O handler pode
alterar `mepc` para escolher a instrucao de retorno; `mret` compensa o
incremento final do loop com `pc = mepc - 4`.

---

## 4. Instrucao Ilegal

O `default` principal e os caminhos rejeitados de R-type, I-type, load,
store, branch, JALR e SYSTEM marcam a instrucao como ilegal. Ao fim do
`switch(opcode)`, ocorre o trap de causa 2, com `mepc=pc` original e
`mtval` igual ao encoding completo da instrucao. Enderecos CSR fora dos
sete implementados seguem o mesmo caminho.

Os testes de `func7` separam operacoes basicas (`0x00`), extensao M
(`0x01`) e `sub`/`sra` (`0x20`); os deslocamentos imediatos tambem rejeitam
combinacoes invalidas. O writeback e o trace normal sao evitados quando
`ilegal` e verdadeiro. As antigas mensagens de instrucao desconhecida em
`stderr` foram removidas desses caminhos; o evento de trap informa a causa
no arquivo de saida.

---

## 5. Trace e Testes Realizados

### 5.1 Programa sintetico temporario

Um `.hex` temporario em `/tmp` configurou `mtvec`, executou `ecall`, leu
`mcause`, `mepc` e `mtval` no handler, ajustou `mepc`, retornou com `mret`,
executou uma instrucao ilegal e repetiu o retorno ate `ebreak`. Os traces
confirmaram `environment_call` com causa `0xb` e `tval=0` e
`illegal_instruction` com causa 2 e `tval` igual ao encoding. Excecoes
usaram a base de `mtvec` nos modos direto e vetorizado.

Um teste isolado de `raise_trap()` confirmou que uma interrupcao de software
usa a base no modo direto e `base + 12` no modo vetorizado. Isso verifica
o calculo do destino, nao a entrega de interrupcoes por CLINT.

Tambem foram exercitadas as 18 operacoes R-type, `sub` valido e encodings
invalidos de R-type, deslocamento imediato, JALR, store, SYSTEM e CSR
desconhecido. Os invalidos emitiram `illegal_instruction` no PC e com o
`tval` esperados, sem mensagem extra em `stderr` apos a limpeza final.
Os arquivos sinteticos nao fazem parte do repositorio.

### 5.2 Referencias oficiais

Os traces de `1_empty`, `1_factorial` e `1_mul_div_rem` tiveram diff
identico aos `.out` de `tests1/` com o binario final.

`tests2/2_exception.hex` produziu 21 linhas identicas ao inicio de
`tests2/2_exception.out`. A proxima linha esperada e
`>exception:instruction_fault` apos um salto para PC zero; o fetch fora da
RAM ainda encerra a execucao e sera convertido em trap na Branch 3.
Nao se exige diff integral V2 nesta fase.

---

## 6. Decisoes e Pendencias Seguintes

| Decisao | Motivo |
|---|---|
| Manter um unico C principal | preferencia do autor |
| Comparar encodings completos de SYSTEM | evita confundir `ecall`, `mret`, `ebreak` e CSR |
| Retornar `destination - 4` em `raise_trap()` | compensa o incremento comum do PC |
| Usar `ilegal` antes do writeback | impede efeito normal de instrucao que gera trap |

- **Branch 3:** barramento e `instruction_fault`, `load_fault` e
  `store_fault`; completar o diff de `2_exception`.
- **Branch 4:** CLINT, pendencia e entrega real de interrupcoes de software
  e timer; validar o despacho vetorizado no loop completo.
- **Branch 5:** UART, PLIC e interrupcao externa.

O arquivo C continua sendo atualizado nas proximas branches.
