# Branch Fase 1 V2 — Conclusao: Banco de CSRs e instrucoes Zicsr

## Visao Geral

A Fase 1 da V2 foi concluida no arquivo C principal. O simulador possui os
sete CSRs previstos e executa `csrrw`, `csrrs`, `csrrc`, `csrrwi`, `csrrsi`
e `csrrci`, incluindo o trace no formato de `OUTPUT`.

**Nao implementado nesta fase:** `ecall`, `mret`, traps, excecoes,
interrupcoes e perifericos MMIO. Os exemplos V2 completos dependem das
proximas branches.

---

## 1. Arquivo de Origem

**Arquivo atual:** `projeto/cauacorumba_202500020539_poximv2.c`.

Durante esta fase, a V2 era desenvolvida no arquivo C principal da V1.
Posteriormente, os codigos foram separados e a V1 original foi restaurada.

**Compilacao a partir da raiz:**

```bash
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c \
    -o out/simulador
```

---

## 2. Banco de CSRs

O estado fica em `uint32_t csr_values[7]`, com nomes na mesma ordem em
`csr_label[7]`. O banco e inicializado uma vez antes do loop.

| Indice | CSR | Endereco | Valor inicial |
|---:|---|---:|---:|
| 0 | `mstatus` | `0x300` | `0x00000000` |
| 1 | `mie` | `0x304` | `0x00000000` |
| 2 | `mtvec` | `0x305` | `0x00000000` |
| 3 | `mepc` | `0x341` | `0x00000000` |
| 4 | `mcause` | `0x342` | `0x00000000` |
| 5 | `mtval` | `0x343` | `0x00000000` |
| 6 | `mip` | `0x344` | `0x00000080` |

`csr_index()` traduz o endereco para um indice de 0 a 6. Endereco
desconhecido devolve 7; o `case 0x73` verifica esse valor antes de acessar
os vetores, informa o erro e para a execucao.

O valor inicial de `mip.MTIP` segue o estado observado na referencia. A
atualizacao dinamica de `mip` pelo CLINT fica para a Branch 4.

---

## 3. Decodificacao de SYSTEM

O `opcode 0x73` trata `ebreak` pelo encoding completo `0x00100073`, evitando
confundir outra instrucao SYSTEM com a parada. `funct3` seleciona as seis
instrucoes CSR:

| `funct3` | Instrucao | Operacao |
|---:|---|---|
| `0x01` | `csrrw` | substitui CSR por `x[rs1]` |
| `0x02` | `csrrs` | CSR OR `x[rs1]` |
| `0x03` | `csrrc` | CSR AND complemento de `x[rs1]` |
| `0x05` | `csrrwi` | substitui CSR por `zimm` |
| `0x06` | `csrrsi` | CSR OR `zimm` |
| `0x07` | `csrrci` | CSR AND complemento de `zimm` |

O endereco do CSR vem dos bits `[31:20]`; `zimm` vem de `[19:15]` e e um
numero de cinco bits. `funct3 == 0` e as demais codificacoes nao suportadas
encerram a execucao com mensagem em `stderr`.

---

## 4. Ordem de Execucao e Casos Especiais

O codigo le o CSR antigo e captura a fonte antes do writeback. Depois aplica
a operacao, gera o trace e, se `rd != 0`, grava o valor antigo em `x[rd]`.
O `pc += 4` do loop continua avancando a execucao.

- `csrrw` com `rs1 == zero` e `csrrwi` com `zimm == 0` escrevem zero.
- `csrrs` e `csrrc` com indice `rs1 == 0` apenas leem o CSR.
- `csrrsi` e `csrrci` com `zimm == 0` apenas leem o CSR.
- `rd == rs1` preserva a fonte antiga antes de atualizar `rd`.
- `rd == zero` descarta o valor antigo e mantem `x[0]` em zero.

Nesta fase os valores gravados nos CSRs nao recebem mascaras adicionais.
Regras de bits controlados por hardware devem ser conferidas com traps e
perifericos nas branches seguintes.

---

## 5. Trace das Instrucoes CSR

`write_trace_CSR()` tem prototipo junto aos demais helpers e implementacao
no fim do arquivo. Ele recebe `old_csr`, fonte e `new_csr`, monta os nomes
pelos vetores `x_label` e `csr_label` e chama `write_trace()`. A chamada
ocorre antes de escrever em `x[rd]`.

Imediatos aparecem como `0x%02x`; valores de 32 bits usam `0x%08x`.
O resultado comeca na coluna 38, como no trace da V1. Linha conferida com
`tests2/2_exception.out`:

```text
0x80000114:csrrw  zero,mtvec,t0       zero=mtvec=0x00000000,mtvec=t0=0x80000004
```

O uso de IA para esse helper esta declarado com `//#IA` e `//#Codex[...]`
junto ao prototipo, seguindo o registro dos helpers de trace da V1.

---

## 6. Testes Realizados

### 6.1 Compilacao e regressao V1

`gcc -Wall -Wextra -O3` terminou sem erros nem avisos. Os traces gerados
para `1_empty`, `1_factorial` e `1_mul_div_rem` tiveram diff identico aos
respectivos `.out` de `tests1/`. O `ebreak` continua emitindo sua linha e
encerrando a execucao.

### 6.2 Programas sinteticos temporarios

Foram executados `.hex` temporarios em `/tmp` para conferir a leitura e a
escrita dos sete enderecos CSR, as seis operacoes, `rd == rs1`, fonte zero,
`rd == zero` e endereco desconhecido. Os valores observados e as linhas CSR
corresponderam aos esperados. Codificacoes SYSTEM desconhecidas emitiram
erro, sem linha de trace. Esses arquivos de teste nao fazem parte do repo.

### 6.3 Comparacao com a referencia V2

- `2_exception`: as 21 linhas alcancadas antes do primeiro fault foram
  identicas a referencia, incluindo `csrrw` em `mtvec`.
- `2_software_interruption`: em uma copia temporaria do `.hex` que substituiu
  o primeiro acesso MMIO por `ebreak`, as 29 linhas anteriores coincidiram
  com a referencia; cinco eram instrucoes CSR.
- `2_timer`: o primeiro acesso MMIO vem antes de qualquer linha CSR; nao ha
  trecho CSR alcancavel para comparar nesta fase.

O diff integral dos exemplos V2 depende das proximas branches.

---

## 7. Decisoes de Implementacao

| Decisao | Escolhido | Motivo |
|---|---|---|
| Arquivo de trabalho | atualizar o `.c` principal | preferencia do autor |
| CSR desconhecido | indice sentinela 7 | evita acesso fora do vetor |
| `ebreak` | comparar a instrucao inteira | evita reconhecer outra SYSTEM como parada |
| Trace CSR | helper unico chamado apos `switch(func3)` | preserva valores antigos e segue o molde V1 |
| Fonte zero em `s/c` | testar `rs1` ou `zimm` | a regra depende do campo da instrucao |

---

## 8. Pendente para as Proximas Branches

- **Branch 2:** `ecall`, `mret`, traps e `illegal_instruction`.
- **Branch 3:** barramento e faults de fetch, load e store.
- **Branch 4:** CLINT, atualizacao dinamica de `mip`, software e timer.
- **Branch 5:** UART, PLIC e interrupcao externa.
- **Branch 6:** programa de teste V2 e cobertura pelo scanner.

O simulador ainda retorna codigo de processo zero apos alguns erros de
instrucao; a mensagem e a parada existem, mas a Branch 2 deve substituir
esses caminhos por traps.
