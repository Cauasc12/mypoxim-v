# Poxim-V — simulador RISC-V RV32IMZicsr

Projeto acadêmico com simuladores em C e programas de teste em assembly para
as versões 1 e 2 do Poxim-V. A V2 executa instruções RV32IMZicsr, gera o
trace especificado em `OUTPUT` e modela UART, CLINT, PLIC, exceções e
interrupções. Seu programa assembly lê inteiros da UART, ordena-os e
transmite a lista em ordem crescente.

## Estrutura do repositório

| Caminho | Conteúdo |
|---|---|
| [`projeto/`](projeto/) | Os quatro arquivos de entrega: simulador e assembly de V1 e V2 |
| [`tests1/`](tests1/) e [`tests2/`](tests2/) | Exemplos oficiais `.s`, `.hex` e `.out` das duas versões |
| [`fixtures/`](fixtures/) | Entrada local reconstruída de 30 números e saída ordenada correspondente |
| [`scripts/verify.sh`](scripts/verify.sh) | Compilação, regressão dos exemplos e cobertura V1/V2 |
| [`docs/`](docs/) | Planos, relatórios por fase e PDFs de referência; veja o [índice](docs/README.md) |
| `out/` | Binários, traces e saídas gerados localmente; ignorados pelo Git |

`INFO`, `OUTPUT`, `TUTORIAL`, `Makefile`, `Makefile.toolchain`, `poxim-v.gdb`,
`poxim-v.ld` e `poxim-v.s` são materiais de apoio do professor. O
`poxim-v.py` foi adaptado neste repositório para verificar a cobertura V2.
O toolchain local em `poxim-v/` também é ignorado pelo Git.

## Requisitos e verificação

- `gcc`, `python3` e Bash;
- toolchain RISC-V em `poxim-v/bin/riscv32-elf-{gcc,objcopy}` **ou**
  `riscv64-unknown-elf-{gcc,objcopy}` no `PATH`.

Na raiz do repositório, execute:

```bash
bash scripts/verify.sh
```

O script compila as duas versões, compara os traces dos três exemplos V1 e
dos cinco exemplos V2 com os `.out` oficiais, executa os programas assembly
próprios e aplica os scanners `--poximv1` e `--poximv2`. Também verifica que
a saída UART do vetor de 30 números é idêntica à
[`fixtures/vetor30_ordenado.txt`](fixtures/vetor30_ordenado.txt).

Para usar somente o simulador V2 após a verificação:

```bash
out/simulador_v2 <programa.hex> <trace.out> <terminal.in> <terminal.out>
```

Os quatro argumentos são, nessa ordem, o programa em formato Verilog, o
trace gerado, os bytes de entrada UART e o arquivo que receberá a saída UART.

## Entrada e saída do programa V2

O assembly em
[`projeto/cauacorumba_202500020539_poximv2.s`](projeto/cauacorumba_202500020539_poximv2.s)
lê primeiro a quantidade de elementos e depois essa quantidade de inteiros
decimais com sinal. A saída contém os números em ordem crescente, separados
por espaços e terminados por uma quebra de linha. Sem dados na UART, o
programa transmite `123` para exercitar as interrupções de transmissão.

A entrada de 30 números em `fixtures/` foi **reconstruída a partir de um
trace**, pois o terminal IN exato do site ainda não foi divulgado. Ela serve
para um teste local reproduzível e não é apresentada como entrada oficial.
Com essa entrada, simulador e QEMU/GDB transmitiram os mesmos 334 bytes. A
comparação final com o site permanece pendente até a divulgação do terminal
IN. Os `.out` baixados do site e os traces locais ficam em `out/`, fora do
controle de versão.

## Estado da validação

Em 27/10/2026, o simulador V2 produziu traces idênticos aos oito `.out`
oficiais (três da V1 e cinco da V2), e ambos os programas próprios passaram
nos respectivos scanners. Os oito exemplos foram executados no QEMU/GDB;
suas saídas UART coincidiram com as do simulador. No exemplo `2_exception`,
o QEMU registra um `mtval` diferente do `.out` publicado para uma instrução
ilegal. O simulador segue o `.out` publicado nesse caso. Para os dois fetch
faults do programa próprio, o simulador usa `mtval=0`, de acordo com a
correção confirmada pelo log mais recente do site; o QEMU registra os PCs
inválidos.
