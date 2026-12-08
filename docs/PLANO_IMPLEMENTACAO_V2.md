# Plano de implementacao V2 — Indice das branches

O [plano geral](PLANO_PROJETO_V2.md) descreve os requisitos da V2. Cada
branch possui seu proprio plano, transformado em relatorio no mesmo arquivo
apos a conclusao. O simulador V2 esta em
`projeto/cauacorumba_202500020539_poximv2.c`. A V1 deixou de ser mantida como arquivo separado e esta no historico do
Git (commit `9a93226`).

| Branch | Escopo | Estado | Documento |
|---:|---|---|---|
| 1 | Banco de CSRs e Zicsr | Concluida | [Relatorio da Branch 1](BRANCH_FASE1_V2.md) |
| 2 | Traps, `ecall`, `mret`, instrucao ilegal | Concluida | [Relatorio da Branch 2](BRANCH_FASE2_V2.md) |
| 3 | Barramento e faults de memoria | Concluida | [Relatorio da Branch 3](BRANCH_FASE3_V2.md) |
| 4 | CLINT, software e timer | Concluida | [Relatorio da Branch 4](BRANCH_FASE4_V2.md) |
| 5 | UART, PLIC e interrupcao externa | Concluida | [Relatorio da Branch 5](BRANCH_FASE5_V2.md) |
| 6 | Assembly proprio e cobertura | Concluida | [Relatorio da Branch 6](BRANCH_FASE6_V2.md) |

## Verificacao Comum

Compilar com `-Wall -Wextra -O3`, comparar os cinco traces V2 e os tres
traces V1 integralmente e validar a entrada e saida UART. O resultado do
trace deve manter o formato da V1; eventos de trap seguem os `.out`
oficiais. O assembly proprio da Branch 6 passou no scanner `--poximv2`.

```bash
mkdir -p out
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c \
    -o out/simulador_v2
printf '%s' 'Poxim-V serially says: ' > out/uart_hello.in
: > out/uart_vazia.in
./out/simulador_v2 tests2/2_hello_world.hex out/2_hello_world.out \
    out/uart_hello.in out/2_hello_world.tx
diff -u tests2/2_hello_world.out out/2_hello_world.out
```

Ao concluir uma branch, registrar no proprio arquivo implementacao,
comandos, resultados, decisoes e pendencias reais. Atualizar esta tabela e
o resumo da secao 6 do [plano geral](PLANO_PROJETO_V2.md). Compilacao
isolada nao basta para declarar a branch concluida.
