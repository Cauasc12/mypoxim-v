# Poxim-V — simulador RISC-V RV32IMZicsr

Projeto acadêmico com um simulador em C e um programa de teste em assembly
para o Poxim-V. Cada versão estende a anterior; a V1 está no histórico do
Git (commit `9a93226`) e a V3 está em preparação. A V2 executa instruções RV32IMZicsr, gera o
trace especificado em `OUTPUT` e modela UART, CLINT, PLIC, exceções e
interrupções. Seu programa assembly lê inteiros da UART, ordena-os e
transmite a lista em ordem crescente.

## Estrutura do repositório

| Caminho | Conteúdo |
|---|---|
| [`projeto/`](projeto/) | Simulador e assembly da versão atual (V2) |
| [`tests1/`](tests1/) e [`tests2/`](tests2/) | Exemplos oficiais `.s`, `.hex` e `.out` das versões 1 e 2 |
| [`tests3/`](tests3/) | Traces oficiais `.out` da versão 3 (os programas são os de `tests1/` e `tests2/`) |
| [`fixtures/`](fixtures/) | Entrada e saída oficiais do terminal para o caso de 30 números |
| [`scripts/verify.sh`](scripts/verify.sh) | Compilação, regressão dos exemplos e cobertura V2 |
| [`scripts/compare_qemu_trace.py`](scripts/compare_qemu_trace.py) | Comparação por operação entre o trace C e o log GDB/QEMU |
| [`docs/`](docs/) | Planos, relatórios por fase e manuais RISC-V em PDF; veja o [índice](docs/README.md) |
| [`apoio/`](apoio/) | Códigos de aula do professor (`profiling.c`, `pthread.c`), fora do simulador |
| `out/` | Binários, traces e saídas gerados localmente; ignorados pelo Git |

`INFO`, `OUTPUT`, `TUTORIAL`, `Makefile`, `Makefile.toolchain`, `poxim-v.gdb`,
`poxim-v.ld`, `poxim-v.s` e `poxim-v.py` são materiais de apoio do
professor. O `poxim-v.py` é a versão de 13/11/2026, com as coberturas
`--poximv1`, `--poximv2` e `--poximv3`.
O toolchain local em `poxim-v/` também é ignorado pelo Git.

## Requisitos e verificação

- `gcc`, `python3` e Bash;
- toolchain RISC-V em `poxim-v/bin/riscv32-elf-{gcc,objcopy}` **ou**
  `riscv64-unknown-elf-{gcc,objcopy}` no `PATH`.

Na raiz do repositório, execute:

```bash
bash scripts/verify.sh
```

O script compila o simulador, compara os traces dos três exemplos V1 e
dos cinco exemplos V2 com os `.out` oficiais, executa o programa assembly
próprio e aplica o scanner `--poximv2`. Também verifica que
a saída UART do vetor de 30 números é idêntica à
[`fixtures/terminal_professor.output`](fixtures/terminal_professor.output).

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
por vírgulas e terminados por uma quebra de linha. Sem dados na UART, o
programa transmite `123` para exercitar as interrupções de transmissão.

A entrada oficial de 30 números em `fixtures/` é byte a byte igual à que
havia sido reconstruída a partir do trace. O terminal OUT divulgado pelo
professor usa vírgulas; a versão anterior do assembly transmitia espaços.
O caso e o diagnóstico do trace estão em
[`docs/ANALISE_TERMINAL_OFICIAL.md`](docs/ANALISE_TERMINAL_OFICIAL.md).
Os arquivos baixados do site (em `site/`) e os traces locais ficam fora do
controle de versão.

## Estado da validação

Em 28/10/2026, o simulador V2 produziu traces idênticos aos oito `.out`
oficiais (três da V1 e cinco da V2), e ambos os programas próprios passaram
nos respectivos scanners. Os oito exemplos foram executados no QEMU/GDB;
suas saídas UART coincidiram com as do simulador. No exemplo `2_exception`,
o QEMU registra um `mtval` diferente do `.out` publicado para uma instrução
ilegal. O simulador segue o `.out` publicado nesse caso. Em 31/10/2026,
os dois fetch faults do programa próprio foram ajustados para registrar
em `mtval` o PC inválido (4 e 8), como no QEMU. A comparação por operação
com o QEMU passou sem diferenças de GPR, CSR, endereços de memória, traps
ou saída UART.

No reteste completo de 31/10/2026, os oito exemplos publicados continuaram
idênticos aos respectivos `.out`, e todos encerraram no QEMU com a mesma
saída UART. A comparação de estados com o QEMU encontrou duas diferenças
nos exemplos: `2_exception` registra `mtval=0xf0c0f0fe` no `.out` oficial,
mas `0x0000f0fe` no QEMU; `2_uart_interruption` registra pendência PLIC
`0` no `.out` oficial, mas `0x400` no QEMU antes da transmissão. Os
assemblies próprios V1 e V2 não apresentaram diferenças de estado nessa
comparação, inclusive com a entrada oficial de 30 números.

A submissão da V2 ao site em 05/11/2026 terminou com sucesso e sem linhas
`error:` no log. O trace e a saída UART baixados são idênticos byte a byte
aos gerados localmente com a entrada oficial. Depois disso, o modelo da
interrupção de transmissão da UART e do PLIC foi ajustado
([Branch 5](docs/BRANCH_FASE5_V2.md#4-ajuste-da-interrupcao-de-transmissao));
os oito exemplos e o caso de 30 números continuam com traces idênticos.
