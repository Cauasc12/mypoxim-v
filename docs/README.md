# Documentação

## Versão 2

- [Plano e requisitos](PLANO_PROJETO_V2.md)
- [Resumo da implementação](PLANO_IMPLEMENTACAO_V2.md)
- [Análise do terminal oficial e do log do site](ANALISE_TERMINAL_OFICIAL.md)
- Relatórios: [fase 1](BRANCH_FASE1_V2.md), [fase 2](BRANCH_FASE2_V2.md),
  [fase 3](BRANCH_FASE3_V2.md), [fase 4](BRANCH_FASE4_V2.md),
  [fase 5](BRANCH_FASE5_V2.md), [fase 6](BRANCH_FASE6_V2.md)

## Versão 1 (histórico)

- [Plano original](PLANO_PROJETO_V1.md)
- Relatórios: [fase 1](BRANCH_FASE1_V1.md), [fase 2](BRANCH_FASE2_V1.md),
  [fase 3](BRANCH_FASE3_V1.md), [fase 4](BRANCH_FASE4_V1.md),
  [fase 5](BRANCH_FASE5_V1.md), [fase 6](BRANCH_FASE6_V1.md)

Os documentos V1 registram o desenvolvimento na estrutura antiga. Onde
aparecem `Projeto/` e `tests/`, use `projeto/` e `tests1/` na estrutura atual.
Os arquivos da V1 não são mais mantidos separadamente; estão no histórico do
Git (commit `9a93226`).
Os comandos atuais de compilação e verificação estão no [README da raiz](../README.md).

## Materiais do professor

`INFO`, `OUTPUT`, `TUTORIAL`, `Makefile`, `Makefile.toolchain`, `poxim-v.gdb`,
`poxim-v.ld` e `poxim-v.s` estão na raiz. Os exemplos oficiais, com código,
binário Verilog e trace esperado, estão em `tests1/` e `tests2/`. Os traces
da V3 estão em `tests3/`; `profiling.c` e `pthread.c`, códigos de aula, estão
em `apoio/`.

`poxim-v.py` é o verificador de cobertura do professor, na versão de
13/11/2026 (opções `--poximv1`, `--poximv2` e `--poximv3`).

## Manuais de referência

Cópias dos PDFs distribuídos pelo professor, mantidas neste diretório:

| Arquivo | Conteúdo |
|---|---|
| [riscv-unpriv-isa-asciidoc.pdf](riscv-unpriv-isa-asciidoc.pdf) | ISA não privilegiada (RV32I, M, Zicsr) |
| [riscv-priv-isa-asciidoc.pdf](riscv-priv-isa-asciidoc.pdf) | Arquitetura privilegiada (CSRs, traps, CLINT) |
| [riscv-plic-1.0.0.pdf](riscv-plic-1.0.0.pdf) | Controlador de interrupções PLIC |
| [riscv-uart-16550.pdf](riscv-uart-16550.pdf) | UART 16550 (RBR, THR, IER, IIR, LSR) |
| [riscv-asm-manual.pdf](riscv-asm-manual.pdf) | Manual do assembly RISC-V |
| [riscv-semihosting.pdf](riscv-semihosting.pdf) | Semihosting usado por `poxim-v.s` |
