.section .text
.code64
.global user_enter
user_enter:
    pushfq
    pushq %rbp
    pushq %rbx
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rdi, saved_kernel_rsp_ptr(%rip)
    movq %rsp, (%rdi)
    movq %rsi, %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbx
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %r8
    popq %r9
    popq %r10
    popq %r11
    popq %rax
    addq $16, %rsp
    iretq

.global user_return
user_return:
    movq saved_kernel_rsp_ptr(%rip), %rax
    movq (%rax), %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbx
    popq %rbp
    popfq
    ret

.section .bss
.align 8
saved_kernel_rsp_ptr: .skip 8
