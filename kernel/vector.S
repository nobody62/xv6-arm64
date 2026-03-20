#include "memlayout.h"

// 每个槽位必须严格按 128 字节对齐 (2^7)
.macro ventry label
    .align 7
    b \label
.endm

.globl vectors
.align 11 // 整个向量表必须 2048 字节对齐
vectors:
    /* --- Case 1: Current EL with SP0 (不用，xv6 始终使用 SP_ELx) --- */
    ventry verror
    ventry verror
    ventry verror
    ventry verror

    /* --- Case 2: Current EL with SPx (内核态发生的异常/中断) --- */
    ventry kernelvec       // Synchronous
    ventry kernelvec       // IRQ
    ventry verror          // FIQ
    ventry verror          // SError

    /* --- Case 3: Lower EL using AArch64 (用户态发生的异常/中断) --- */
    ventry uservec         // Synchronous (SVC / Page Fault)
    ventry uservec         // IRQ
    ventry verror          // FIQ
    ventry verror          // SError

    /* --- Case 4: Lower EL using AArch32 (xv6 不支持 32 位用户态) --- */
    ventry verror
    ventry verror
    ventry verror
    ventry verror

/* ================================================================
   USERVEC: 处理来自用户态 (EL0) 的异常
   ================================================================ */
.globl uservec
uservec:
    stp x29, x30, [sp, #-16]! 
    stp x27, x28, [sp, #-16]!
    stp x25, x26, [sp, #-16]!
    stp x23, x24, [sp, #-16]!
    stp x21, x22, [sp, #-16]!
    stp x19, x20, [sp, #-16]!
    stp x17, x18, [sp, #-16]!
    stp x15, x16, [sp, #-16]!
    stp x13, x14, [sp, #-16]!
    stp x11, x12, [sp, #-16]!
    stp x9, x10, [sp, #-16]!
    stp x7, x8, [sp, #-16]!
    stp x5, x6, [sp, #-16]!
    stp x3, x4, [sp, #-16]!
    stp x1, x2, [sp, #-16]! 

    mrs x4, tpidr_el0
    mrs x3, elr_el1
    mrs x2, spsr_el1
    mrs x1, sp_el0
    stp x3, x0, [sp, #-16]!
    stp x1, x2, [sp, #-16]!
    stp xzr, x4, [sp, #-16]!

    mov x0, sp
    bl usertrap

.globl userret
userret:
    ldp xzr, x4, [sp], #16
    ldp x1, x2, [sp], #16
    ldp x3, x0, [sp], #16
    msr tpidr_el0, x4
    msr sp_el0, x1
    msr spsr_el1, x2
    msr elr_el1, x3

    ldp x1, x2, [sp], #16
    ldp x3, x4, [sp], #16
    ldp x5, x6, [sp], #16
    ldp x7, x8, [sp], #16
    ldp x9, x10, [sp], #16
    ldp x11, x12, [sp], #16
    ldp x13, x14, [sp], #16
    ldp x15, x16, [sp], #16
    ldp x17, x18, [sp], #16
    ldp x19, x20, [sp], #16
    ldp x21, x22, [sp], #16
    ldp x23, x24, [sp], #16
    ldp x25, x26, [sp], #16
    ldp x27, x28, [sp], #16
    ldp x29, x30, [sp], #16

    eret

.global usertrapret
usertrapret:
    mov sp, x0
    b   userret

.globl kernelvec
kernelvec:
    b panic

verror:
    // 可以在这里通过 x0 传递 type，然后 bl panic
    b verror