#IA
#GPT-6-SOL["leia o poxim-v.py e implemente um assembly que cumpra todos os requisitos do V1 no .py e que siga a convenção da distribuição de registradores adotado pelo risc-v"]
#GPT-6.1-SOL["Adapte o teste assembly da V1 para a cobertura V2 do scanner: instrucoes CSR, oito eventos de trap, handlers, UART, PLIC e CLINT; compile e valide o trace."]
#GPT-6.1-SOL["Analise o trace UART recebido do site, leia a contagem e os inteiros decimais com sinal, ordene os valores no assembly e transmita os inteiros ordenados; preserve o teste sem entrada para a cobertura V2."]
#GPT-6.1-SOL["Ajuste a saida ordenada ao terminal OUT oficial, separando os inteiros por virgulas; leia o primeiro byte direto do RBR, sem consultar o LSR antes, e use um indicador de digito lido para distinguir entrada vazia de contagem zero, mantendo a saida 123 sem entrada e a cobertura V2."]

# Poxim-V V2 coverage program. All control flow returns through the provided CRT.
.option norvc
.section .text
.globl main
.macro csr_batch rd, rs, imm
    csrrw \rd, mtval, \rs
    csrrs \rd, mtval, \rs
    csrrc \rd, mtval, \rs
    csrrwi \rd, mtval, \imm
    csrrsi \rd, mtval, \imm
    csrrci \rd, mtval, \imm
.endm
main:
    addi sp, sp, -64
    sw ra, 0(sp)
    sw s0, 4(sp)
    sw s1, 8(sp)
    sw s2, 12(sp)
    sw s3, 16(sp)
    sw s4, 20(sp)
    sw s5, 24(sp)
    sw s6, 28(sp)
    sw s7, 32(sp)
    sw s8, 36(sp)
    sw s9, 40(sp)
    sw s10, 44(sp)
    sw s11, 48(sp)
    la s11, scratch
    li a2, 19
    li a3, -7
    li a4, 5
    li a5, 3
    li a6, 31

    # Upper immediates
    lui t0, 1
    lui t1, 2
    lui t2, 3
    lui t3, 4
    lui t4, 5
    lui t5, 6
    lui t6, 7
    lui a1, 8
    auipc t0, 1
    auipc t1, 2
    auipc t2, 3
    auipc t3, 4
    auipc t4, 5
    auipc t5, 6
    auipc t6, 7
    auipc a1, 8

    # Immediate arithmetic and shifts
    addi t0, a2, 11
    addi t1, a3, 12
    addi t2, a4, 13
    addi t3, a5, 14
    addi t4, a6, 15
    addi t5, s0, 16
    addi t6, s1, 17
    addi a1, s2, 18
    andi t0, a2, 1
    andi t1, a3, 2
    andi t2, a4, 3
    andi t3, a5, 4
    andi t4, a6, 5
    andi t5, s0, 6
    andi t6, s1, 7
    andi a1, s2, 8
    slti t0, a2, 1
    slti t1, a3, 2
    slti t2, a4, 3
    slti t3, a5, 4
    slti t4, a6, 5
    slti t5, s0, 6
    slti t6, s1, 7
    slti a1, s2, 8
    sltiu t0, a2, 1
    sltiu t1, a3, 2
    sltiu t2, a4, 3
    sltiu t3, a5, 4
    sltiu t4, a6, 5
    sltiu t5, s0, 6
    sltiu t6, s1, 7
    sltiu a1, s2, 8
    ori t0, a2, 1
    ori t1, a3, 2
    ori t2, a4, 3
    ori t3, a5, 4
    ori t4, a6, 5
    ori t5, s0, 6
    ori t6, s1, 7
    ori a1, s2, 8
    xori t0, a2, 1
    xori t1, a3, 2
    xori t2, a4, 3
    xori t3, a5, 4
    xori t4, a6, 5
    xori t5, s0, 6
    xori t6, s1, 7
    xori a1, s2, 8
    slli t0, a2, 1
    slli t1, a3, 2
    slli t2, a4, 3
    slli t3, a5, 4
    slli t4, a6, 5
    slli t5, s0, 6
    slli t6, s1, 7
    slli a1, s2, 8
    srli t0, a2, 1
    srli t1, a3, 2
    srli t2, a4, 3
    srli t3, a5, 4
    srli t4, a6, 5
    srli t5, s0, 6
    srli t6, s1, 7
    srli a1, s2, 8
    srai t0, a2, 1
    srai t1, a3, 2
    srai t2, a4, 3
    srai t3, a5, 4
    srai t4, a6, 5
    srai t5, s0, 6
    srai t6, s1, 7
    srai a1, s2, 8

    # Register arithmetic, including the M extension
    add t0, a2, a4
    add t1, a3, a5
    add t2, a4, a6
    add t3, a5, a2
    add t4, a6, a3
    add t5, s0, a5
    add t6, s1, a4
    add a1, s2, a6
    sub t0, a2, a4
    sub t1, a3, a5
    sub t2, a4, a6
    sub t3, a5, a2
    sub t4, a6, a3
    sub t5, s0, a5
    sub t6, s1, a4
    sub a1, s2, a6
    sll t0, a2, a4
    sll t1, a3, a5
    sll t2, a4, a6
    sll t3, a5, a2
    sll t4, a6, a3
    sll t5, s0, a5
    sll t6, s1, a4
    sll a1, s2, a6
    slt t0, a2, a4
    slt t1, a3, a5
    slt t2, a4, a6
    slt t3, a5, a2
    slt t4, a6, a3
    slt t5, s0, a5
    slt t6, s1, a4
    slt a1, s2, a6
    sltu t0, a2, a4
    sltu t1, a3, a5
    sltu t2, a4, a6
    sltu t3, a5, a2
    sltu t4, a6, a3
    sltu t5, s0, a5
    sltu t6, s1, a4
    sltu a1, s2, a6
    xor t0, a2, a4
    xor t1, a3, a5
    xor t2, a4, a6
    xor t3, a5, a2
    xor t4, a6, a3
    xor t5, s0, a5
    xor t6, s1, a4
    xor a1, s2, a6
    srl t0, a2, a4
    srl t1, a3, a5
    srl t2, a4, a6
    srl t3, a5, a2
    srl t4, a6, a3
    srl t5, s0, a5
    srl t6, s1, a4
    srl a1, s2, a6
    sra t0, a2, a4
    sra t1, a3, a5
    sra t2, a4, a6
    sra t3, a5, a2
    sra t4, a6, a3
    sra t5, s0, a5
    sra t6, s1, a4
    sra a1, s2, a6
    or t0, a2, a4
    or t1, a3, a5
    or t2, a4, a6
    or t3, a5, a2
    or t4, a6, a3
    or t5, s0, a5
    or t6, s1, a4
    or a1, s2, a6
    and t0, a2, a4
    and t1, a3, a5
    and t2, a4, a6
    and t3, a5, a2
    and t4, a6, a3
    and t5, s0, a5
    and t6, s1, a4
    and a1, s2, a6
    mul t0, a2, a4
    mul t1, a3, a5
    mul t2, a4, a6
    mul t3, a5, a2
    mul t4, a6, a3
    mul t5, s0, a5
    mul t6, s1, a4
    mul a1, s2, a6
    mulh t0, a2, a4
    mulh t1, a3, a5
    mulh t2, a4, a6
    mulh t3, a5, a2
    mulh t4, a6, a3
    mulh t5, s0, a5
    mulh t6, s1, a4
    mulh a1, s2, a6
    mulhsu t0, a2, a4
    mulhsu t1, a3, a5
    mulhsu t2, a4, a6
    mulhsu t3, a5, a2
    mulhsu t4, a6, a3
    mulhsu t5, s0, a5
    mulhsu t6, s1, a4
    mulhsu a1, s2, a6
    mulhu t0, a2, a4
    mulhu t1, a3, a5
    mulhu t2, a4, a6
    mulhu t3, a5, a2
    mulhu t4, a6, a3
    mulhu t5, s0, a5
    mulhu t6, s1, a4
    mulhu a1, s2, a6
    div t0, a2, a4
    div t1, a3, a5
    div t2, a4, a6
    div t3, a5, a2
    div t4, a6, a3
    div t5, s0, a5
    div t6, s1, a4
    div a1, s2, a6
    divu t0, a2, a4
    divu t1, a3, a5
    divu t2, a4, a6
    divu t3, a5, a2
    divu t4, a6, a3
    divu t5, s0, a5
    divu t6, s1, a4
    divu a1, s2, a6
    rem t0, a2, a4
    rem t1, a3, a5
    rem t2, a4, a6
    rem t3, a5, a2
    rem t4, a6, a3
    rem t5, s0, a5
    rem t6, s1, a4
    rem a1, s2, a6
    remu t0, a2, a4
    remu t1, a3, a5
    remu t2, a4, a6
    remu t3, a5, a2
    remu t4, a6, a3
    remu t5, s0, a5
    remu t6, s1, a4
    remu a1, s2, a6

    # All memory accesses stay inside the local BSS buffer
    sb t0, 0(s11)
    sb t1, 4(s11)
    sb t2, 8(s11)
    sb t3, 12(s11)
    sb t4, 16(s11)
    sb t5, 20(s11)
    sb t6, 24(s11)
    sb a1, 28(s11)
    sh t0, 0(s11)
    sh t1, 4(s11)
    sh t2, 8(s11)
    sh t3, 12(s11)
    sh t4, 16(s11)
    sh t5, 20(s11)
    sh t6, 24(s11)
    sh a1, 28(s11)
    sw t0, 0(s11)
    sw t1, 4(s11)
    sw t2, 8(s11)
    sw t3, 12(s11)
    sw t4, 16(s11)
    sw t5, 20(s11)
    sw t6, 24(s11)
    sw a1, 28(s11)
    lb t0, 0(s11)
    lb t1, 4(s11)
    lb t2, 8(s11)
    lb t3, 12(s11)
    lb t4, 16(s11)
    lb t5, 20(s11)
    lb t6, 24(s11)
    lb a1, 28(s11)
    lh t0, 0(s11)
    lh t1, 4(s11)
    lh t2, 8(s11)
    lh t3, 12(s11)
    lh t4, 16(s11)
    lh t5, 20(s11)
    lh t6, 24(s11)
    lh a1, 28(s11)
    lw t0, 0(s11)
    lw t1, 4(s11)
    lw t2, 8(s11)
    lw t3, 12(s11)
    lw t4, 16(s11)
    lw t5, 20(s11)
    lw t6, 24(s11)
    lw a1, 28(s11)
    lbu t0, 0(s11)
    lbu t1, 4(s11)
    lbu t2, 8(s11)
    lbu t3, 12(s11)
    lbu t4, 16(s11)
    lbu t5, 20(s11)
    lbu t6, 24(s11)
    lbu a1, 28(s11)
    lhu t0, 0(s11)
    lhu t1, 4(s11)
    lhu t2, 8(s11)
    lhu t3, 12(s11)
    lhu t4, 16(s11)
    lhu t5, 20(s11)
    lhu t6, 24(s11)
    lhu a1, 28(s11)

    # Each branch lands at the following instruction whether taken or not
    beq a2, a4, 1f
1:
    beq a3, a5, 1f
1:
    beq a4, a6, 1f
1:
    beq a5, a2, 1f
1:
    beq a6, a3, 1f
1:
    beq s0, gp, 1f
1:
    beq s1, tp, 1f
1:
    beq s2, zero, 1f
1:
    bne a2, a4, 1f
1:
    bne a3, a5, 1f
1:
    bne a4, a6, 1f
1:
    bne a5, a2, 1f
1:
    bne a6, a3, 1f
1:
    bne s0, gp, 1f
1:
    bne s1, tp, 1f
1:
    bne s2, zero, 1f
1:
    blt a2, a4, 1f
1:
    blt a3, a5, 1f
1:
    blt a4, a6, 1f
1:
    blt a5, a2, 1f
1:
    blt a6, a3, 1f
1:
    blt s0, gp, 1f
1:
    blt s1, tp, 1f
1:
    blt s2, zero, 1f
1:
    bge a2, a4, 1f
1:
    bge a3, a5, 1f
1:
    bge a4, a6, 1f
1:
    bge a5, a2, 1f
1:
    bge a6, a3, 1f
1:
    bge s0, gp, 1f
1:
    bge s1, tp, 1f
1:
    bge s2, zero, 1f
1:
    bltu a2, a4, 1f
1:
    bltu a3, a5, 1f
1:
    bltu a4, a6, 1f
1:
    bltu a5, a2, 1f
1:
    bltu a6, a3, 1f
1:
    bltu s0, gp, 1f
1:
    bltu s1, tp, 1f
1:
    bltu s2, zero, 1f
1:
    bgeu a2, a4, 1f
1:
    bgeu a3, a5, 1f
1:
    bgeu a4, a6, 1f
1:
    bgeu a5, a2, 1f
1:
    bgeu a6, a3, 1f
1:
    bgeu s0, gp, 1f
1:
    bgeu s1, tp, 1f
1:
    bgeu s2, zero, 1f
1:

    # Direct jumps also target the following instruction
    jal t0, 1f
1:
    jal t1, 1f
1:
    jal t2, 1f
1:
    jal t3, 1f
1:
    jal t4, 1f
1:
    jal t5, 1f
1:
    jal t6, 1f
1:
    jal a1, 1f
1:

    # Indirect jumps: the target is exactly the instruction after jalr
    auipc t0, 0
    addi t0, t0, 12
    jalr t1, t0, 0
    auipc t0, 0
    addi t0, t0, 12
    jalr t2, t0, 0
    auipc t0, 0
    addi t0, t0, 12
    jalr t3, t0, 0
    auipc t0, 0
    addi t0, t0, 12
    jalr t4, t0, 0
    auipc t0, 0
    addi t0, t0, 12
    jalr t5, t0, 0
    auipc t0, 0
    addi t0, t0, 12
    jalr t6, t0, 0
    auipc t0, 0
    addi t0, t0, 12
    jalr a1, t0, 0
    auipc t0, 0
    addi t0, t0, 12
    jalr a2, t0, 0

    # Count read-only ABI registers without modifying their values
    add zero, ra, ra
    add zero, ra, ra
    add zero, ra, ra
    add zero, ra, ra
    add zero, ra, ra
    add zero, ra, ra
    add zero, ra, ra
    add zero, sp, sp
    add zero, sp, sp
    add zero, sp, sp
    add zero, sp, sp
    add zero, sp, sp
    add zero, sp, sp
    add zero, sp, sp
    add zero, gp, gp
    add zero, gp, gp
    add zero, gp, gp
    add zero, gp, gp
    add zero, gp, gp
    add zero, gp, gp
    add zero, gp, gp
    add zero, tp, tp
    add zero, tp, tp
    add zero, tp, tp
    add zero, tp, tp
    add zero, tp, tp
    add zero, tp, tp
    add zero, tp, tp
    add zero, a7, a7
    add zero, a7, a7
    add zero, a7, a7
    add zero, a7, a7
    add zero, a7, a7
    add zero, a7, a7
    add zero, a7, a7
    add zero, s0, s0
    add zero, s0, s0
    add zero, s0, s0
    add zero, s0, s0
    add zero, s0, s0
    add zero, s0, s0
    add zero, s0, s0
    add zero, s1, s1
    add zero, s1, s1
    add zero, s1, s1
    add zero, s1, s1
    add zero, s1, s1
    add zero, s1, s1
    add zero, s1, s1
    add zero, s2, s2
    add zero, s2, s2
    add zero, s2, s2
    add zero, s2, s2
    add zero, s2, s2
    add zero, s2, s2
    add zero, s2, s2
    add zero, s3, s3
    add zero, s3, s3
    add zero, s3, s3
    add zero, s3, s3
    add zero, s3, s3
    add zero, s3, s3
    add zero, s3, s3
    add zero, s4, s4
    add zero, s4, s4
    add zero, s4, s4
    add zero, s4, s4
    add zero, s4, s4
    add zero, s4, s4
    add zero, s4, s4
    add zero, s5, s5
    add zero, s5, s5
    add zero, s5, s5
    add zero, s5, s5
    add zero, s5, s5
    add zero, s5, s5
    add zero, s5, s5
    add zero, s6, s6
    add zero, s6, s6
    add zero, s6, s6
    add zero, s6, s6
    add zero, s6, s6
    add zero, s6, s6
    add zero, s6, s6
    add zero, s7, s7
    add zero, s7, s7
    add zero, s7, s7
    add zero, s7, s7
    add zero, s7, s7
    add zero, s7, s7
    add zero, s7, s7
    add zero, s8, s8
    add zero, s8, s8
    add zero, s8, s8
    add zero, s8, s8
    add zero, s8, s8
    add zero, s8, s8
    add zero, s8, s8
    add zero, s9, s9
    add zero, s9, s9
    add zero, s9, s9
    add zero, s9, s9
    add zero, s9, s9
    add zero, s9, s9
    add zero, s9, s9
    add zero, s10, s10
    add zero, s10, s10
    add zero, s10, s10
    add zero, s10, s10
    add zero, s10, s10
    add zero, s10, s10
    add zero, s10, s10
    add zero, s11, s11
    add zero, s11, s11
    add zero, s11, s11
    add zero, s11, s11
    add zero, s11, s11
    add zero, s11, s11
    add zero, s11, s11

    # The published scanner currently checks five GPR uses even though
    # POXIMV2_N_REGISTER is 21. Count at least 21 for every GPR anyway.
    .rept 5
        add zero, gp, gp
        add zero, tp, tp
        add zero, a7, a7
        add zero, s3, s3
        add zero, s4, s4
        add zero, s5, s5
        add zero, s6, s6
        add zero, s7, s7
        add zero, s8, s8
        add zero, s9, s9
        add zero, s10, s10
        add zero, s11, s11
    .endr

    # Complete the stricter V2 branch and jalr coverage.
    li t0, 0
    li t1, 1
    beq t0, t0, 1f
1:
    bne t0, t0, 1f
1:
    bge t0, t1, 1f
1:
    bltu t0, t1, 1f
1:
    bgeu t0, t1, 1f
1:
    auipc t0, 0
    addi t0, t0, 12
    jalr s10, t0, 0

    # Eight static locations for each CSR instruction, with varied operands.
    csr_batch t0, a1, 0
    csr_batch t1, a2, 1
    csr_batch t2, a3, 2
    csr_batch t3, a4, 3
    csr_batch t4, a5, 4
    csr_batch t5, a6, 5
    csr_batch t6, a7, 6
    csr_batch a0, t0, 7

    # Every supported CSR appears at least five times in the trace.
    .rept 5
        csrrs zero, mstatus, zero
        csrrs zero, mie, zero
        csrrs zero, mtvec, zero
        csrrs zero, mepc, zero
        csrrs zero, mcause, zero
        csrrs zero, mtval, zero
        csrrs zero, mip, zero
    .endr

    # The CRT vectors exception causes to exception_handler and interrupts
    # 3, 7 and 11 to their respective handlers.
    la t0, _trap_entry
    ori t0, t0, 1
    csrw mtvec, t0

    # Eight ecall sites give the required address coverage. The handler
    # advances mepc past each synchronous faulting instruction.
    .rept 8
        ecall
    .endr
    .rept 3
        .word 0xffffffff
    .endr
    lw t2, 0(zero)
    lw t2, 4(zero)
    lw t2, 8(zero)
    sw zero, 0(zero)
    sw zero, 4(zero)
    sw zero, 8(zero)

    # Fetch faults use three different invalid PCs. The recovery PC is
    # recorded before each jump because mepc then contains 0, 4 or 8.
    la t3, resume_pc
    la t1, fetch_resume_0
    sw t1, 0(t3)
    li t0, 0
    jr t0
fetch_resume_0:
    la t1, fetch_resume_4
    sw t1, 0(t3)
    li t0, 4
    jr t0
fetch_resume_4:
    la t1, fetch_resume_8
    sw t1, 0(t3)
    li t0, 8
    jr t0
fetch_resume_8:

    # Three distinct software-interrupt EPCs. The handler clears MSIP.
    li t0, 0x02000000
    li t2, 1
    li t1, 8
    csrw mie, t1
    csrs mstatus, t1
    sw t2, 0(t0)
    sw t2, 0(t0)
    sw t2, 0(t0)
    csrc mstatus, t1
    csrw mie, zero

    # Three timer events. The handler moves mtimecmp to the maximum value;
    # each low-half write below then makes MTIP pending again.
    li t0, 0x02004000
    li t2, -1
    sw t2, 0(t0)
    sw t2, 4(t0)
    li t1, 0x80
    csrw mie, t1
    csrsi mstatus, 8
    sw zero, 4(t0)
    sw zero, 0(t0)
    sw zero, 4(t0)
    sw zero, 0(t0)
    sw zero, 4(t0)
    sw zero, 0(t0)
    csrci mstatus, 8
    csrw mie, zero

    # The first decimal number is the vector length. Read exactly that
    # many signed 32-bit values. The first UART access is RBR; an empty
    # input returns 0 and leaves the count at zero.
    li s10, 0x10000000
    la s0, uart_values
    li s1, 0
    # s11 now marks whether the count contained a digit (including zero).
    li s11, 0
uart_read_count:
    lb t2, 0(s10)
    beq t2, zero, uart_count_done
    li t3, '0'
    bltu t2, t3, uart_count_separator
    li t3, '9'
    bltu t3, t2, uart_count_separator
    li t3, 10
    mul s1, s1, t3
    addi t2, t2, -48
    add s1, s1, t2
    li s11, 1
    j uart_read_count
uart_count_separator:
    beq s11, zero, uart_read_count
uart_count_done:
    li t3, 256
    bgeu t3, s1, uart_count_valid
    mv s1, t3
uart_count_valid:
    li s2, 0
uart_next_value:
    bgeu s2, s1, uart_sort_start
    li s4, 0
    li s5, 0
    li s6, 0
uart_read_value:
    lb t2, 0(s10)
    beq t2, zero, uart_value_eof
    li t3, '-'
    bne t2, t3, uart_check_digit
    beq s6, zero, uart_value_negative
    j uart_store_value
uart_value_negative:
    li s5, 1
    j uart_read_value
uart_check_digit:
    li t3, '0'
    bltu t2, t3, uart_value_separator
    li t3, '9'
    bltu t3, t2, uart_value_separator
    li s6, 1
    li t3, 10
    mul s4, s4, t3
    addi t2, t2, -48
    add s4, s4, t2
    j uart_read_value
uart_value_separator:
    beq s6, zero, uart_read_value
    j uart_store_value
uart_value_eof:
    beq s6, zero, uart_values_done
uart_store_value:
    beq s5, zero, uart_value_positive
    sub s4, zero, s4
uart_value_positive:
    slli t3, s2, 2
    add t3, s0, t3
    sw s4, 0(t3)
    addi s2, s2, 1
    j uart_next_value
uart_values_done:
    mv s1, s2

    # Signed insertion sort of the parsed words.
uart_sort_start:
    li s2, 1
uart_sort_outer:
    bgeu s2, s1, uart_sort_done
    slli t3, s2, 2
    add t3, s0, t3
    lw s4, 0(t3)
    mv s3, s2
uart_sort_inner:
    beq s3, zero, uart_sort_insert
    addi t3, s3, -1
    slli t3, t3, 2
    add t3, s0, t3
    lw t4, 0(t3)
    bge s4, t4, uart_sort_insert
    sw t4, 4(t3)
    addi s3, s3, -1
    j uart_sort_inner
uart_sort_insert:
    slli t3, s3, 2
    add t3, s0, t3
    sw s4, 0(t3)
    addi s2, s2, 1
    j uart_sort_outer
uart_sort_done:

    # UART transmitter interrupts travel through PLIC source 10. The
    # external handler claims and completes each transmitted byte.
    lb t4, 2(s10)
    li t1, 2
    sb t1, 1(s10)
    li t0, 0x0c000028
    li t1, 1
    sw t1, 0(t0)
    li t0, 0x0c002000
    li t1, 0x400
    sw t1, 0(t0)
    li t1, 0x800
    csrw mie, t1
    csrsi mstatus, 8
    li s9, 0
    beq s11, zero, uart_fallback_output
    li s2, 0
uart_print_value:
    bgeu s2, s1, uart_print_newline
    beq s2, zero, uart_print_no_space
    li a0, ','
    call uart_putc
uart_print_no_space:
    slli t3, s2, 2
    add t3, s0, t3
    lw s5, 0(t3)
    bge s5, zero, uart_print_positive
    li a0, '-'
    call uart_putc
    sub s6, zero, s5
    j uart_convert_value
uart_print_positive:
    mv s6, s5
uart_convert_value:
    la s7, uart_number_digits
    li s8, 0
uart_convert_digit:
    li t3, 10
    remu t2, s6, t3
    divu s6, s6, t3
    addi t2, t2, 48
    add t4, s7, s8
    sb t2, 0(t4)
    addi s8, s8, 1
    bne s6, zero, uart_convert_digit
uart_emit_digit:
    addi s8, s8, -1
    blt s8, zero, uart_print_next_value
    add t4, s7, s8
    lbu a0, 0(t4)
    call uart_putc
    j uart_emit_digit
uart_print_next_value:
    addi s2, s2, 1
    j uart_print_value
uart_print_newline:
    li a0, 10
    call uart_putc
    j uart_send_done
uart_fallback_output:
    # Empty input still exercises three distinct transmitter interrupt EPCs.
    li a0, '1'
    call uart_putc
    li a0, '2'
    call uart_putc
    li a0, '3'
    call uart_putc
uart_send_done:
    csrci mstatus, 8
    csrw mie, zero

    # Return to the CRT with a success code and restored callee state
    lw s0, 4(sp)
    lw s1, 8(sp)
    lw s2, 12(sp)
    lw s3, 16(sp)
    lw s4, 20(sp)
    lw s5, 24(sp)
    lw s6, 28(sp)
    lw s7, 32(sp)
    lw s8, 36(sp)
    lw s9, 40(sp)
    lw s10, 44(sp)
    lw s11, 48(sp)
    lw ra, 0(sp)
    addi sp, sp, 64
    li a0, 0
    ret

# The first three stores are separate PCs for external-interrupt coverage.
uart_putc:
    beq s9, zero, uart_putc_first
    li t3, 1
    beq s9, t3, uart_putc_second
    li t3, 2
    beq s9, t3, uart_putc_third
    sb a0, 0(s10)
    addi s9, s9, 1
    ret
uart_putc_first:
    sb a0, 0(s10)
    addi s9, s9, 1
    ret
uart_putc_second:
    sb a0, 0(s10)
    addi s9, s9, 1
    ret
uart_putc_third:
    sb a0, 0(s10)
    addi s9, s9, 1
    # Three distinct external EPCs satisfy coverage; stop requesting
    # transmitter interrupts for the remaining output characters.
    sb zero, 1(s10)
    csrw mie, zero
    csrci mstatus, 8
    ret

.globl exception_handler
.globl software_interruption_handler
.globl timer_interruption_handler
.globl external_interruption_handler
exception_handler:
software_interruption_handler:
timer_interruption_handler:
external_interruption_handler:
    addi sp, sp, -32
    sw t0, 0(sp)
    sw t1, 4(sp)
    sw t2, 8(sp)
    sw t3, 12(sp)
    sw t4, 16(sp)
    sw t5, 20(sp)
    csrr t0, mcause
    li t1, 1
    beq t0, t1, trap_fetch
    li t1, 0x80000003
    beq t0, t1, trap_software
    li t1, 0x80000007
    beq t0, t1, trap_timer
    li t1, 0x8000000b
    beq t0, t1, trap_external

    # ecall and the other synchronous faults resume after their opcode.
    csrr t1, mepc
    addi t1, t1, 4
    csrw mepc, t1
    j trap_return

trap_fetch:
    la t1, resume_pc
    lw t2, 0(t1)
    csrw mepc, t2
    j trap_return

trap_software:
    li t1, 0x02000000
    sw zero, 0(t1)
    j trap_return

trap_timer:
    li t1, 0x02004000
    li t2, -1
    sw t2, 0(t1)
    sw t2, 4(t1)
    j trap_return

trap_external:
    li t1, 0x0c200004
    lw t2, 0(t1)
    sw t2, 0(t1)

trap_return:
    # Rotate among eight distinct mret instruction addresses.
    la t0, trap_count
    lw t1, 0(t0)
    addi t1, t1, 1
    sw t1, 0(t0)
    andi t1, t1, 7
    la t6, mret_slots
    slli t1, t1, 2
    add t6, t6, t1
    lw t0, 0(sp)
    lw t1, 4(sp)
    lw t2, 8(sp)
    lw t3, 12(sp)
    lw t4, 16(sp)
    lw t5, 20(sp)
    addi sp, sp, 32
    jr t6

.balign 4
mret_slots:
    .rept 8
        mret
    .endr

.section .bss
.balign 4
scratch:
    .space 64
uart_values:
    .space 1024
uart_number_digits:
    .space 16
resume_pc:
    .word 0
trap_count:
    .word 0
