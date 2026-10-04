#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
mkdir -p out
temporary_dir=$(mktemp -d)
trap 'rm -rf -- "$temporary_dir"' EXIT

gcc -Wall -Wextra -O3 \
    Projeto/cauacorumba_202500020539_poximv1.c \
    -o out/simulador_v1

for name in 1_empty 1_factorial 1_mul_div_rem; do
    ./out/simulador_v1 "tests/$name.hex" "$temporary_dir/$name.out"
    diff -u "tests/$name.out" "$temporary_dir/$name.out"
    echo "$name: trace identico"
done

./poxim-v/bin/riscv32-elf-gcc \
    -T poxim-v.ld -mabi=ilp32 -march=rv32imzicsr \
    -nostartfiles -nostdlib -Wall -O3 -g \
    poxim-v.s Projeto/cauacorumba_202500020539_poximv1.s \
    -o out/novo_v1.elf

./poxim-v/bin/riscv32-elf-objcopy \
    -j '.text*' -j '.rodata*' -j '.data*' -j '.bss*' \
    -O verilog out/novo_v1.elf out/novo_v1.hex

./out/simulador_v1 out/novo_v1.hex out/novo_v1.out
python3 poxim-v.py --poximv1 out/novo_v1.out
echo "V1: scanner aprovado ($(wc -l < out/novo_v1.out) linhas de trace)"
