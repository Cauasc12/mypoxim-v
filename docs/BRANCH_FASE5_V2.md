# Branch Fase 5 V2 — Conclusao: UART, PLIC e interrupcao externa

## Visao Geral

**Estado:** concluida. **Arquivo do simulador:**
`projeto/cauacorumba_202500020539_poximv2.c`. A V1 deixou de ser mantida como arquivo separado e esta no historico do
Git (commit `9a93226`).

A UART fornece entrada e saida por MMIO. A escrita no transmissor gera um
pedido quando a interrupcao de transmissao esta habilitada. O PLIC recebe
esse pedido como fonte 10, controla prioridade e atendimento, e sinaliza
`mip.MEIP`. O loop entrega a interrupcao externa pelo mecanismo de trap das
branches anteriores.

## 1. Estado e acessos da UART

| Endereco | Registrador | Comportamento implementado |
|---|---|---|
| `0x10000000`, leitura | RBR | devolve e consome o proximo byte de `uart_rx`; devolve zero ao fim do arquivo |
| `0x10000000`, escrita | THR | escreve o byte menos significativo em `uart_tx` |
| `0x10000001` | IER | guarda as habilitacoes; o bit 1 habilita o pedido de transmissao |
| `0x10000002`, leitura | IIR | `0x02` com indicacao de transmissor vazio pendente, `0x01` sem ela; a leitura limpa a indicacao |
| `0x10000005`, leitura | LSR | `0x61` com dado disponivel para recepcao, `0x60` com entrada vazia |

O arquivo de entrada e aberto em `argv[3]`, o de saida em `argv[4]`. O
primeiro byte de recepcao e carregado antes do loop e cada leitura de RBR
avanca para o seguinte. O modelo transmite imediatamente com `fputc()`;
por isso THRE e TEMT permanecem ativos em LSR. Apos uma escrita bem-sucedida
em THR, se `IER & 0x02`, `uart_tx_int_pending` recebe 1. Esse pedido e
transferido uma vez ao PLIC no inicio da proxima iteracao.

## 2. PLIC e entrega da interrupcao

O modelo implementa a fonte 10 (UART) nos registradores de 32 bits:

| Endereco | Estado/acao |
|---|---|
| `0x0c000028` | prioridade da fonte 10 |
| `0x0c001000` | bits de pendencia; bit 10 representa a UART; escritas sao ignoradas |
| `0x0c002000` | bits de habilitacao; bit 10 representa a UART |
| `0x0c200000` | threshold do contexto |
| `0x0c200004`, leitura | claim: devolve 10, limpa sua pendencia e marca atendimento, ou devolve 0 |
| `0x0c200004`, escrita | complete: ao escrever 10, encerra o atendimento da fonte |

O PLIC solicita `mip.MEIP` (bit 11) quando a fonte esta pendente e
habilitada, nao esta em atendimento e sua prioridade supera o threshold.
`update_mip()` recompoe MEIP, MSIP e MTIP a cada iteracao. A CPU so atende
MEIP quando `mie.MEIE` e `mstatus.MIE` estao ativos; MEI e conferida antes de
MSI e MTI. A causa e `0x8000000b`, com `mtval=0`, e `mepc` aponta para a
proxima instrucao ainda nao executada. O handler do exemplo le claim,
escreve complete e retorna por `mret`.

## 3. Validacao

A compilacao do arquivo C principal terminou sem erros ou avisos:

```bash
mkdir -p out
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c \
    -o out/simulador_v2
```

Para reproduzir a entrada do exemplo `2_hello_world`, criar um arquivo com
os 23 bytes ASCII de `Poxim-V serially says: `, sem quebra de linha. O
arquivo de entrada usado pelo QEMU no material publicado nao esta presente
no repositorio; essa sequencia foi inferida das leituras do trace oficial.
O exemplo `2_uart_interruption` usa entrada vazia:

```bash
printf '%s' 'Poxim-V serially says: ' > out/uart_hello.in
: > out/uart_vazia.in

for t in 2_exception 2_hello_world 2_software_interruption 2_timer 2_uart_interruption; do
    rx=out/uart_vazia.in
    if [ "$t" = 2_hello_world ]; then rx=out/uart_hello.in; fi
    timeout 5s ./out/simulador_v2 "tests2/$t.hex" "out/$t.out" "$rx" "out/$t.tx"
    diff -u "tests2/$t.out" "out/$t.out"
done

for t in 1_empty 1_factorial 1_mul_div_rem; do
    timeout 5s ./out/simulador_v2 "tests1/$t.hex" "out/$t.out" \
        out/uart_vazia.in "out/$t.tx"
    diff -u "tests1/$t.out" "out/$t.out"
done
```

Em 27/10/2026, os cinco diffs V2 e os tres diffs V1 foram integrais e
identicos. `2_hello_world` transmitiu a frase
`Poxim-V serially says: Hello world!` seguida de `\n`.
`2_uart_interruption` transmitiu `123\n` e produziu quatro
eventos `>interrupt:external`, um depois de cada byte. Cada claim devolveu
a fonte 10; o handler completou o atendimento e retornou por `mret`, sem
perda ou repeticao de pedidos no exemplo.

## 4. Ajuste da interrupcao de transmissao

Apos a conclusao da Branch 6, o modelo da UART e do PLIC foi ajustado
(marcado com `#IA` no arquivo C):

- A indicacao de transmissor vazio no IIR (`uart_iir_tx_pending`) ficou
  separada do pedido enviado ao PLIC (`uart_tx_int_pending`). Ela e ativada
  por uma escrita em THR com `IER & 0x02` e quando o bit 1 do IER passa de 0
  para 1; e desativada pela leitura do IIR ou quando o bit 1 do IER e
  zerado.
- `uart_tx_irq_asserted` registra que a UART entregou um pedido ao PLIC. O
  MEIP so e sinalizado enquanto esse pedido estiver ativo, e o claim da
  fonte 10 o encerra.
- O registrador de pendencia do PLIC passou a ser somente leitura para o
  programa; a pendencia muda apenas pelo pedido da UART e pelo claim.

Os oito exemplos publicados continuaram com traces identicos, e o programa
proprio continuou passando no scanner e produzindo a saida oficial. Nesses
casos o trace e o mesmo da versao anterior do simulador; o ajuste altera
apenas programas que leem o IIR, mudam o IER depois de transmitir ou
escrevem na pendencia do PLIC.

## 5. Proxima branch

A Branch 6 cria o assembly proprio da V2 e valida sua cobertura com
`poxim-v.py --poximv2`. Os oito exemplos oficiais validam o simulador
contra os traces publicados; a cobertura exigida do programa proprio ainda
nao foi medida. Se esse programa revelar outro caso, o arquivo C principal
continuara sendo o lugar de qualquer ajuste do simulador.
