# Branch Fase 3 V2 — Conclusao: barramento e faults de memoria

## Visao Geral

A Branch 3 foi concluida no arquivo C principal. Fetch, loads e stores usam
funcoes de acesso que validam a largura e o intervalo inteiro antes de tocar
na RAM. Acessos invalidos durante a execucao geram `instruction_fault`,
`load_fault` ou `store_fault`, conforme a operacao.

O roteamento reconhece os registradores MMIO usados pelos exemplos de CLINT,
UART e PLIC. Seus comportamentos permanecem para as Branches 4 e 5; nesta
fase, esses caminhos retornam falha sem inventar valores de dispositivos.

## 1. Implementacao

**Arquivo atual:** `projeto/cauacorumba_202500020539_poximv2.c`.
Durante esta fase, a V2 era desenvolvida no arquivo C principal da V1.
Posteriormente, os codigos foram separados e a V1 original foi restaurada.

`mem_acess_validation(adress, size)` aceita apenas 1, 2 ou 4 bytes e exige
que o acesso inteiro caiba na RAM `[0x80000000, 0x80008000)`. Assim, uma
leitura ou escrita que ultrapassa `0x80007fff` falha antes de alterar bytes.
`mem_read()` monta o resultado em ordem little endian; `mem_write()` separa
os bytes nessa mesma ordem.

Funcoes de validacao separadas reconhecem os enderecos e larguras dos
registradores usados pelos exemplos:

| Dispositivo | Enderecos reconhecidos | Largura |
|---|---|---:|
| CLINT | `0x02000000`, `0x02004000`, `0x02004004`, `0x0200bff8`, `0x0200bffc` | 4 bytes |
| UART | `0x10000000`, `0x10000001`, `0x10000002`, `0x10000005` | 1 byte |
| PLIC | `0x0c000028`, `0x0c001000`, `0x0c002000`, `0x0c200000`, `0x0c200004` | 4 bytes |

O parser `.hex` usa `mem_write()` para carregar bytes e encerra com erro
caso um endereco nao seja valido. Isso e erro de entrada, sem gerar trap
da CPU.

## 2. Fetch, loads e stores

O fetch le quatro bytes por `mem_read()`. Quando a leitura falha, chama
`raise_trap()` com causa 1, `mepc=pc` e `mtval=pc`, e continua no handler.

As cinco instrucoes de load e as tres de store escolhem a largura pela
codificacao da instrucao e usam os helpers. `func3` invalido segue para
`illegal_instruction`. Uma falha de acesso gera causa 5 ou 7, com
`mepc=pc` e `mtval` igual ao endereco acessado. Nessa situacao nao ha
writeback, escrita parcial nem linha normal de load/store. A linha de
trap aparece antes da primeira instrucao do handler. Para acessos validos,
o formato de trace da V1 foi preservado.

## 3. Validacao

Compilacao a partir da raiz:

```bash
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c \
    -o /tmp/poxim-b3-final-check
```

A compilacao passou. Permanecem os cinco avisos `-Wunused-variable` dos
indices CSR locais mantidos por escolha do autor; a Branch 3 nao introduziu
avisos novos.

Os traces de `1_empty`, `1_factorial` e `1_mul_div_rem` tiveram diff exato
com os respectivos `.out` de `tests1/`. `2_exception.hex` produziu as 141
linhas identicas a `tests2/2_exception.out`, incluindo os cinco eventos de
excecao.

Um teste temporario em `/tmp` cobriu acessos de 1, 2 e 4 bytes no inicio e
no fim da RAM, leitura e escrita little endian, rejeicao de largura
invalida e acessos que cruzam o limite superior. A escrita que cruzou o
limite nao alterou o ultimo byte valido. O mesmo teste verificou os
enderecos e larguras reconhecidos para CLINT, UART e PLIC. Todos os casos
passaram; o teste temporario nao faz parte do repositorio.

## 4. Decisoes e Pendencias Seguintes

- **Branch 4:** implementar o estado do CLINT e as interrupcoes de software
  e timer nos pontos de roteamento existentes.
- **Branch 5:** implementar os registradores UART e PLIC e a interrupcao
  externa. Quando MMIO passar a retornar leituras validas, manter o fetch
  restrito a RAM para nao executar dados de dispositivos.

Na epoca, o simulador permanecia no mesmo arquivo C principal.
