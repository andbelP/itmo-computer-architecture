.text
main:
    lui t0, 5
    auipc t1, 6

    addi t2, zero, 7
    slti t0, t2, 10
    sltiu t1, t2, 11
    xori t2, t2, 12
    ori t0, t2, 13
    andi t1, t2, 14

    slli t2, t2, 3
    srli t0, t2, 2
    srai t1, t2, 1

    add t2, t2, t0
    sub t0, t2, t0
    sll t1, t2, t0
    slt t2, t2, t0
    sltu t0, t2, t0
    xor t1, t2, t0
    srl t2, t2, t0
    sra t0, t2, t0
    or t1, t2, t0
    and t2, t2, t0

    lb t0, 0(sp)
    lh t1, 4(sp)
    lw t2, 8(sp)
    lbu t0, 12(sp)
    lhu t1, 16(sp)

    sb t2, 20(t0)
    sh t0, 24(t1)
    sw t1, 28(t2)

    mul t2, t2, t0
    mulh t0, t2, t0
    mulhsu t1, t2, t0
    mulhu t2, t2, t0
    div t0, t2, t0
    divu t1, t2, t0
    rem t2, t2, t0
    remu t0, t2, t0

    beq t0, t1, label1
    bne t0, t1, label1
    blt t0, t1, label1
    bge t0, t1, label1
    bltu t0, t1, label1
    bgeu t0, t1, label1

    jal ra, label1
    jal ra, .L5

    fence iorw, iorw
    fence.tso
    ecall
    ebreak


label1:
    addi t0, zero, 52
    jalr zero, 0(ra)

.L5:
    addi t0, zero, 52
    jalr zero, 0(ra)
    

# компилировать riscv32-linux-gnu-as main.s -o main.elf -mno-relax (последний флаг нужен чтобы .L5 не попал в symtab)
