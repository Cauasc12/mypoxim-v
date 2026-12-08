#!/usr/bin/env bash
set -euo pipefail

repo_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
cd "$repo_dir"
mkdir -p out

if [[ -x poxim-v/bin/riscv32-elf-gcc && -x poxim-v/bin/riscv32-elf-objcopy ]]; then
    cross_gcc=poxim-v/bin/riscv32-elf-gcc
    cross_objcopy=poxim-v/bin/riscv32-elf-objcopy
elif command -v riscv64-unknown-elf-gcc >/dev/null && command -v riscv64-unknown-elf-objcopy >/dev/null; then
    cross_gcc=riscv64-unknown-elf-gcc
    cross_objcopy=riscv64-unknown-elf-objcopy
else
    echo "Toolchain RISC-V não encontrada. Consulte README.md." >&2
    exit 1
fi

gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv1.c -o out/simulador_v1
gcc -Wall -Wextra -O3 projeto/cauacorumba_202500020539_poximv2.c -o out/simulador_v2

for name in 1_empty 1_factorial 1_mul_div_rem; do
    out/simulador_v1 "tests1/$name.hex" "out/${name}_v1.out"
    cmp "tests1/$name.out" "out/${name}_v1.out"
    echo "V1 $name: trace idêntico"
done

: > out/uart_vazia.in
printf '%s' 'Poxim-V serially says: ' > out/uart_hello.in

for name in 1_empty 1_factorial 1_mul_div_rem; do
    out/simulador_v2 "tests1/$name.hex" "out/${name}_v2.out" out/uart_vazia.in "out/${name}_v2.tx"
    cmp "tests1/$name.out" "out/${name}_v2.out"
    echo "V2 $name: trace idêntico"
done

for name in 2_exception 2_hello_world 2_software_interruption 2_timer 2_uart_interruption; do
    uart_input=out/uart_vazia.in
    if [[ $name == 2_hello_world ]]; then
        uart_input=out/uart_hello.in
    fi
    out/simulador_v2 "tests2/$name.hex" "out/$name.out" "$uart_input" "out/$name.tx"
    cmp "tests2/$name.out" "out/$name.out"
    echo "V2 $name: trace idêntico"
done

"$cross_gcc" -T poxim-v.ld -march=rv32imzicsr -mabi=ilp32 \
    -nostartfiles -nostdlib -Wall -O3 -g \
    poxim-v.s projeto/cauacorumba_202500020539_poximv1.s -o out/teste_v1.elf
"$cross_objcopy" -j '.text*' -j '.rodata*' -j '.data*' -j '.bss*' \
    -O verilog out/teste_v1.elf out/teste_v1.hex
out/simulador_v1 out/teste_v1.hex out/teste_v1.out
python3 poxim-v.py --poximv1 out/teste_v1.out
echo 'V1: cobertura aprovada'

"$cross_gcc" -T poxim-v.ld -march=rv32imzicsr -mabi=ilp32 \
    -nostartfiles -nostdlib -Wall -O3 -g \
    poxim-v.s projeto/cauacorumba_202500020539_poximv2.s -o out/teste_v2.elf
"$cross_objcopy" -j '.text*' -j '.rodata*' -j '.data*' -j '.bss*' \
    -O verilog out/teste_v2.elf out/teste_v2.hex

out/simulador_v2 out/teste_v2.hex out/teste_v2.out out/uart_vazia.in out/teste_v2.tx
python3 poxim-v.py --poximv2 out/teste_v2.out
echo 'V2 sem entrada: cobertura aprovada'

out/simulador_v2 out/teste_v2.hex out/site_vector_ordenado.out \
    fixtures/terminal_professor.input out/site_vector_ordenado.tx
python3 poxim-v.py --poximv2 out/site_vector_ordenado.out
cmp fixtures/terminal_professor.output out/site_vector_ordenado.tx
echo 'V2 com 30 valores: cobertura e saída oficial aprovadas'
