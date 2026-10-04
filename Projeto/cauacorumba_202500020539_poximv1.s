#IA
#GPT-6SOL["leia o poxim-v.py e implemente um assembly que cumpra todos os requisitos do V1 no .py e que siga a convenção da distribuição de registradores adotado pelo risc-v"]

# Poxim-V V1 coverage program. All control flow returns through the provided CRT.
.option norvc
.section .text
.globl main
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

.section .bss
.balign 4
scratch:
    .space 64
