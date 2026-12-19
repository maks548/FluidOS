 .section .text
 .code64
.global exception_0
exception_0:
    pushq $0
    pushq $0
    jmp exception_common
.global exception_1
exception_1:
    pushq $0
    pushq $1
    jmp exception_common
.global exception_2
exception_2:
    pushq $0
    pushq $2
    jmp exception_common
.global exception_3
exception_3:
    pushq $0
    pushq $3
    jmp exception_common
.global exception_4
exception_4:
    pushq $0
    pushq $4
    jmp exception_common
.global exception_5
exception_5:
    pushq $0
    pushq $5
    jmp exception_common
.global exception_6
exception_6:
    pushq $0
    pushq $6
    jmp exception_common
.global exception_7
exception_7:
    pushq $0
    pushq $7
    jmp exception_common
.global exception_8
exception_8:
    pushq $8
    jmp exception_common
.global exception_9
exception_9:
    pushq $0
    pushq $9
    jmp exception_common
.global exception_10
exception_10:
    pushq $10
    jmp exception_common
.global exception_11
exception_11:
    pushq $11
    jmp exception_common
.global exception_12
exception_12:
    pushq $12
    jmp exception_common
.global exception_13
exception_13:
    pushq $13
    jmp exception_common
.global exception_14
exception_14:
    pushq $14
    jmp exception_common
.global exception_15
exception_15:
    pushq $0
    pushq $15
    jmp exception_common
.global exception_16
exception_16:
    pushq $0
    pushq $16
    jmp exception_common
.global exception_17
exception_17:
    pushq $17
    jmp exception_common
.global exception_18
exception_18:
    pushq $0
    pushq $18
    jmp exception_common
.global exception_19
exception_19:
    pushq $0
    pushq $19
    jmp exception_common
.global exception_20
exception_20:
    pushq $0
    pushq $20
    jmp exception_common
.global exception_21
exception_21:
    pushq $21
    jmp exception_common
.global exception_22
exception_22:
    pushq $0
    pushq $22
    jmp exception_common
.global exception_23
exception_23:
    pushq $0
    pushq $23
    jmp exception_common
.global exception_24
exception_24:
    pushq $0
    pushq $24
    jmp exception_common
.global exception_25
exception_25:
    pushq $0
    pushq $25
    jmp exception_common
.global exception_26
exception_26:
    pushq $0
    pushq $26
    jmp exception_common
.global exception_27
exception_27:
    pushq $0
    pushq $27
    jmp exception_common
.global exception_28
exception_28:
    pushq $0
    pushq $28
    jmp exception_common
.global exception_29
exception_29:
    pushq $29
    jmp exception_common
.global exception_30
exception_30:
    pushq $30
    jmp exception_common
.global exception_31
exception_31:
    pushq $0
    pushq $31
    jmp exception_common

.global timer_irq_entry
timer_irq_entry:
    pushq $0
    pushq $32
    jmp exception_common

.global keyboard_irq_entry
keyboard_irq_entry:
    pushq $0
    pushq $33
    jmp exception_common

.global syscall_entry
syscall_entry:
    pushq $0
    pushq $128
    jmp exception_common

 exception_common:
    cld
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp, %r12
    movq %rsp, %rdi
    andq $-16, %rsp
    call exception_dispatch
    movq %r12, %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $16, %rsp
    iretq

 .section .rodata
 .global exception_vectors
exception_vectors:
    .quad exception_0
    .quad exception_1
    .quad exception_2
    .quad exception_3
    .quad exception_4
    .quad exception_5
    .quad exception_6
    .quad exception_7
    .quad exception_8
    .quad exception_9
    .quad exception_10
    .quad exception_11
    .quad exception_12
    .quad exception_13
    .quad exception_14
    .quad exception_15
    .quad exception_16
    .quad exception_17
    .quad exception_18
    .quad exception_19
    .quad exception_20
    .quad exception_21
    .quad exception_22
    .quad exception_23
    .quad exception_24
    .quad exception_25
    .quad exception_26
    .quad exception_27
    .quad exception_28
    .quad exception_29
    .quad exception_30
    .quad exception_31
