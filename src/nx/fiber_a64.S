.text
.p2align 2
.global nx_fiber_swap
.type nx_fiber_swap, %function
nx_fiber_swap:
    stp x19, x20, [x0, #0]
    stp x21, x22, [x0, #16]
    stp x23, x24, [x0, #32]
    stp x25, x26, [x0, #48]
    stp x27, x28, [x0, #64]
    stp x29, x30, [x0, #80]
    mov x2, sp
    mrs x3, fpcr
    mrs x4, fpsr
    stp x2, x3, [x0, #96]
    str x4, [x0, #112]
    stp q8,  q9,  [x0, #128]
    stp q10, q11, [x0, #160]
    stp q12, q13, [x0, #192]
    stp q14, q15, [x0, #224]

    ldp q8,  q9,  [x1, #128]
    ldp q10, q11, [x1, #160]
    ldp q12, q13, [x1, #192]
    ldp q14, q15, [x1, #224]
    ldp x2, x3, [x1, #96]
    ldr x4, [x1, #112]
    msr fpcr, x3
    msr fpsr, x4
    ldp x19, x20, [x1, #0]
    ldp x21, x22, [x1, #16]
    ldp x23, x24, [x1, #32]
    ldp x25, x26, [x1, #48]
    ldp x27, x28, [x1, #64]
    ldp x29, x30, [x1, #80]
    mov sp, x2
    ret
.size nx_fiber_swap, .-nx_fiber_swap

.global nx_fiber_trampoline
.type nx_fiber_trampoline, %function
nx_fiber_trampoline:
    mov x0, x20
    blr x19
    brk #0
.size nx_fiber_trampoline, .-nx_fiber_trampoline

.section .note.GNU-stack,"",%progbits
