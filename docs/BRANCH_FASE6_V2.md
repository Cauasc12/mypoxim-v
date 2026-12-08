# Branch Fase 6 V2 — Conclusao: assembly proprio e validacao final

## Visao Geral

**Estado:** concluida. **Programa:**
`projeto/cauacorumba_202500020539_poximv2.s`. O simulador V2 esta em
`projeto/cauacorumba_202500020539_poximv2.c`. A V1 deixou de ser mantida como arquivo separado e esta no historico do
Git (commit `9a93226`).

O programa V2 reutiliza a cobertura RV32IM do assembly V1, acrescenta as
seis instrucoes CSR, exercita os sete CSRs e provoca os cinco tipos de
excecao e as tres interrupcoes da V2. O CRT oficial `poxim-v.s` instala a
tabela de vetores e encerra a execucao no `ebreak` de semihosting.

## 1. Estrutura do programa

- O bloco herdado da V1 exercita as 45 instrucoes RV32IM e os 32 GPRs. Foram
  acrescentados casos de branch e `jalr` para os limites maiores da V2.
- A macro `csr_batch` expande oito locais estaticos para cada uma das seis
  instrucoes Zicsr, com registradores e imediatos variados. Leituras extras
  percorrem os sete CSRs sem alterar seu estado.
- O handler comum salva os temporarios, distingue a causa por `mcause`,
  ajusta `mepc` nas excecoes sincronas, limpa MSIP, afasta `mtimecmp` ou faz
  claim/complete da fonte UART 10. O retorno roda por oito locais `mret`.
- Os fetch faults usam os PCs invalidos 0, 4 e 8; um endereco de retorno
  salvo em RAM permite retomar o teste. Os outros eventos ocorrem em pelo
  menos tres EPCs estaticos diferentes.
- O programa le primeiro a quantidade de elementos pela UART e depois essa
  quantidade de inteiros decimais com sinal. Ordena os valores numericamente
  em ordem crescente e transmite os inteiros separados por virgulas, com uma
  quebra de linha final. Sem entrada, usa `123` para manter a cobertura das
  tres interrupcoes externas. A entrada de 30 valores antes reconstruida do
  trace foi confirmada byte a byte pelo terminal IN oficial.
- A UART e configurada antes de habilitar a fonte no PLIC, conforme o
  exemplo do professor. Assim nao ha uma interrupcao inicial por
  transmissor vazio no QEMU.
- O primeiro acesso a UART e uma leitura direta de RBR, sem consulta previa
  a LSR, como no exemplo `2_hello_world`. Entrada vazia devolve zero em RBR.
  O registrador `s11` indica se a contagem teve algum digito: sem digito,
  o programa transmite `123`; com contagem `0`, transmite apenas a quebra
  de linha.

## 2. Cobertura observada

O trace proprio termina no `ebreak` do CRT. O scanner
`poxim-v.py --poximv2` terminou com codigo 0, sem imprimir erros:

| Categoria | Minimo exigido | Minimo observado |
|---|---:|---:|
| Enderecos por instrucao com operandos | 8 | 8 |
| Operandos distintos por instrucao | 13 | 13 |
| Branches condicionais tomadas/nao tomadas | 4 / 4 | 4 / 4 |
| Enderecos de `ecall` e `mret` | 8 cada | 8 cada |
| Usos por CSR | 5 | 5 |
| Usos por GPR | 21 declarados | 21 |
| Causa/EPC/TVAL por evento | 1 / 3 / 1 | ao menos 1 / 3 / 1 |

O codigo publicado do scanner aplica incorretamente o limite de CSR aos
GPRs na verificacao final. O assembly foi contado separadamente e atinge
os 21 usos declarados mesmo sem depender dessa falha. No teste sem entrada,
o trace contem 29 eventos de trap: oito `environment_call` e tres de cada
um dos outros sete tipos. Com entrada, cada byte transmitido pode gerar
mais uma interrupcao externa.

## 3. Build e verificacao

```bash
mkdir -p out
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c \
    -o out/simulador_v2
./poxim-v/bin/riscv32-elf-gcc \
    -T poxim-v.ld -march=rv32imzicsr -mabi=ilp32 \
    -nostartfiles -nostdlib -Wall -O3 -g \
    poxim-v.s projeto/cauacorumba_202500020539_poximv2.s \
    -o out/teste_v2.elf
./poxim-v/bin/riscv32-elf-objcopy \
    -j '.text*' -j '.rodata*' -j '.data*' -j '.bss*' \
    -O verilog out/teste_v2.elf out/teste_v2.hex
: > out/uart_vazia.in
./out/simulador_v2 out/teste_v2.hex out/teste_v2.out \
    out/uart_vazia.in out/teste_v2.tx
python3 poxim-v.py --poximv2 out/teste_v2.out
```

As compilacoes C e assembly terminaram sem avisos. Os cinco exemplos V2 e
os tres V1 tiveram diff integral identico com o simulador. O programa
proprio foi executado tambem pelo QEMU/GDB do professor antes da rotina
de ordenacao numerica: seus 29 eventos tiveram a mesma sequencia de causa,
EPC e TVAL que o simulador. Com a rotina atual e entrada vazia, o simulador
preserva a saida `123`. Com a entrada oficial de 30 inteiros, o simulador
terminou e transmitiu exatamente os 334 bytes esperados pelo professor.
As submissoes de 28/10 divergiam do avaliador do site na primeira leitura
de RBR. A submissao de 05/11/2026 terminou com sucesso e sem linhas
`error:`. O `.out` e o `.terminal` dessa submissao, em `site/`, sao
identicos ao trace e a saida UART gerados localmente com a entrada oficial.
O historico do diagnostico esta em
[ANALISE_TERMINAL_OFICIAL.md](ANALISE_TERMINAL_OFICIAL.md).

## 4. Resultado do projeto

As seis branches da V2 estao concluidas nos limites verificados pelos
exemplos, pelo scanner publicado e pelo avaliador do site. O simulador e
o assembly V2 substituem os da V1, cujos arquivos estao no historico do Git
(commit `9a93226`). Os artefatos gerados localmente ficam em `out/`.
