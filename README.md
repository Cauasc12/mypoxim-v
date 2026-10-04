# Simulador Poxim-V — RV32IM (V1)

Projeto da primeira etapa do Poxim-V: um simulador em C que carrega um arquivo
Verilog `.hex`, executa instrucoes RISC-V RV32IM em 32 KiB de memoria a partir
de `0x80000000` e grava um trace `.out`. O assembly de teste exercita as 45
instrucoes verificadas pelo scanner V1 do professor e os 32 registradores.

## Organizacao

| Caminho | Conteudo |
| --- | --- |
| `Projeto/cauacorumba_202500020539_poximv1.c` | Simulador entregue |
| `Projeto/cauacorumba_202500020539_poximv1.s` | Programa de teste entregue |
| `tests/` | Tres exemplos oficiais (`.s`, `.hex`, `.out`) |
| `INFO`, `OUTPUT`, `TUTORIAL`, `Makefile*`, `poxim-v.*` | Arquivos oficiais usados na raiz |
| `referencias_professor/` | Outros exemplos e PDFs oficiais, sem copias dos arquivos da raiz |
| `docs/` | Plano e registros historicos das seis fases |
| `scripts/verify.sh` | Build e validacao local da V1 |
| `out/` | Binarios, traces e logs gerados localmente; ignorados pelo Git |

Os arquivos oficiais vieram de
[bruno.dcomp.ufs.br/aulas/arq/projeto](https://bruno.dcomp.ufs.br/aulas/arq/projeto/).
A lista e a localizacao de cada arquivo estao em
[referencias_professor/ORIGEM.md](referencias_professor/ORIGEM.md).

## Preparacao

Sao necessarios `gcc`, `python3`, `make` e a toolchain RISC-V/QEMU instalada em
`poxim-v/`. Essa instalacao tem varios gigabytes e nao faz parte do repositorio.
Consulte o `TUTORIAL` e `Makefile.toolchain` do professor para instala-la.

## Compilar e verificar

Na raiz do projeto:

```bash
./scripts/verify.sh
```

O script compila o simulador e o assembly, compara os traces dos tres exemplos
oficiais com os `.out` fornecidos e executa `python3 poxim-v.py --poximv1`
no trace do assembly. O scanner atual fica silencioso quando passa e retorna 0.
Os resultados sao criados em `out/`.

Para observar o assembly no QEMU/GDB depois do build:

```bash
make run PROJECT=out/novo_v1 > out/novo_v1.qemu.log 2>&1
tail -5 out/novo_v1.qemu.log
```

O `main` do assembly retorna ao codigo de inicializacao `poxim-v.s`, que faz o
encerramento por semihosting. O `ebreak` final pertence a esse codigo, nao ao
assembly de teste.

## Escopo

A V1 cobre as 45 instrucoes exigidas por `poxim-v.py --poximv1`, alem do
`ebreak` de encerramento no trace. Eventos de interrupcao, CSR, cache e
perifericos descritos no `OUTPUT` pertencem a etapas posteriores. Os arquivos
em `docs/BRANCH_FASE*.md` registram o desenvolvimento e podem mencionar
caminhos e testes intermediarios antigos; use este README para executar a
versao atual.
