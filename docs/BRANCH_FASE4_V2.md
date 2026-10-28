# Branch Fase 4 V2 — Conclusao: CLINT e interrupcoes de software e timer

## Visao Geral

A Branch 4 foi concluida no arquivo C principal. O simulador reconhece os
registradores MMIO do CLINT, atualiza `mip.MSIP/MTIP` e entrega interrupcoes
de software e timer somente quando os bits de habilitacao correspondentes
estao ativos. O ponto de entrega, as causas e os traces dos dois exemplos
oficiais coincidem integralmente com a referencia.

**Arquivo atual:** `projeto/cauacorumba_202500020539_poximv2.c`.
Durante esta fase, a V2 era desenvolvida no arquivo C principal da V1.
Posteriormente, os codigos foram separados e a V1 original foi restaurada.

## 1. Estado e mapa do CLINT

| Registrador | Endereco MMIO | Largura | Comportamento |
|---|---|---:|---|
| `msip` | `0x02000000` | 32 bits | escrita guarda o bit 0; leitura devolve o estado |
| `mtimecmp` baixo/alto | `0x02004000` / `0x02004004` | 32 bits cada | duas escritas compoem o valor de 64 bits |
| `mtime` baixo/alto | `0x0200bff8` / `0x0200bffc` | 32 bits cada | leitura e escrita das duas metades de 64 bits |

`mem_read()` e `mem_write()` encaminham os acessos validos ao estado do
CLINT. A escrita de uma metade preserva a outra. A rotina `update_mip()`,
chamada no inicio do loop, define `mip.MSIP` (bit 3) a partir de `msip` e
`mip.MTIP` (bit 7) quando `mtime >= mtimecmp`, preservando os demais bits
de `mip`. Com ambos os contadores inicialmente em zero, MTIP comeca
pendente, como no trace oficial; isso nao entrega interrupcao sem habilitacao.

## 2. Tempo e entrega da interrupcao

O modelo implementado incrementa `mtime` uma vez ao final de cada iteracao
que alcanca o fim do loop de execucao. Os traces oficiais de software e
timer tiveram diff integral identico com essa regra. Ela e a regra
**observada nos exemplos usados**, nao uma afirmacao de que a opcao
`-icount` do QEMU exige esse incremento em todo programa.

Antes do fetch, depois de atualizar `mip`, o simulador exige
`mstatus.MIE=1` e o mesmo bit ativo em `mie` e `mip`. Software usa
MSIE/MSIP (bit 3) e causa `0x80000003`; timer usa MTIE/MTIP (bit 7) e
causa `0x80000007`. `raise_trap()` recebe o `pc` da proxima instrucao
como `epc`, grava `tval=0`, limpa MIE e escolhe o destino em `mtvec`.
Como a checagem usa `continue`, o chamador soma 4 ao retorno
`destination - 4` de `raise_trap()` para entrar no endereco correto.

Quando os dois pedidos estao habilitados, software e atendido primeiro.
A ordem esta de acordo com a prioridade M-mode da referencia local
`docs/riscv-priv-isa-asciidoc.pdf`: MEI, MSI, MTI. A interrupcao externa
MEI sera acrescentada antes dessas duas na Branch 5.

## 3. Validacao

Compilacao:

```bash
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c \
    -o out/simulador_v2
```

A compilacao terminou sem erros. Permanecem cinco avisos
`-Wunused-variable` dos indices CSR locais mantidos por escolha do autor;
a Branch 4 nao introduziu avisos novos.

Os traces completos foram comparados com `diff`:

```bash
for t in 2_software_interruption 2_timer 2_exception; do
    timeout 5s ./out/simulador_v2 "tests2/$t.hex" "out/$t.out"
    diff -u "tests2/$t.out" "out/$t.out"
done
for t in 1_empty 1_factorial 1_mul_div_rem; do
    timeout 5s ./out/simulador_v2 "tests1/$t.hex" "out/$t.out"
    diff -u "tests1/$t.out" "out/$t.out"
done
```

Os seis diffs foram identicos. No exemplo de software, o trap ocorre
apos a escrita de MSIP com `cause=0x80000003` e `epc=0x80000134`;
o handler escreve zero em MSIP, le `mip=0x00000080` e retorna por
`mret`, sem repeticao. No exemplo de timer, o trap ocorre apos a
habilitacao global com `cause=0x80000007` e `epc=0x8000011c`;
o handler escreve `0xffffffffffffffff` em `mtimecmp` e retorna sem
novo pedido.

Testes sinteticos temporarios foram montados a partir de copias dos
exemplos `.s` em `/tmp`, sem modificar o C:

| Caso | Resultado observado |
|---|---|
| MSIP pendente com `mstatus.MIE=0` | `mip=0x00000088`, nenhum trap; terminou em `ebreak` |
| MSIP pendente com `mie.MSIE=0` | `mip=0x00000088`, nenhum trap; terminou em `ebreak` |
| Habilitar MIE ou MSIE depois da pendencia | um trap de software antes da proxima instrucao, `epc=0x80000138`; handler limpa MSIP |
| MTIP pendente com `mie.MTIE=0` | `mip=0x00000080`, nenhum trap; terminou em `ebreak` |
| MSIP e MTIP simultaneos, ambos habilitados | software primeiro, timer apos o primeiro `mret`; ambos com `epc=0x80000114`; `mip=0` apos os handlers |

Os testes temporarios foram executados com o mesmo CRT `poxim-v.s`, linker
`poxim-v.ld` e toolchain dos exemplos oficiais. A prioridade simultanea
nao possui `.out` oficial; o teste verifica a sequencia implementada,
conferida com a ordem da referencia de ISA.

## 4. Proxima branch

A Branch 5 pode reutilizar `mem_read()`, `mem_write()`,
`update_mip()` e `raise_trap()` para UART, PLIC e interrupcao externa.
Quando `mip.MEIP` for implementado, a checagem de MEI deve preceder MSI e
MTI, preservando a prioridade da referencia. O estado e os acessos MMIO
da UART/PLIC ainda pertencem a essa proxima branch.
