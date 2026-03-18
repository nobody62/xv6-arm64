#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "arm64.h"
#include "defs.h"

void main();
void timerinit();

// entry.S needs one stack per CPU.
__attribute__ ((aligned (16))) char stack0[4096 * NCPU];

// entry.S jumps here in machine mode on stack0.
void
start()
{
  // get cpu id
  uint64 id = r_mpidr_el1();
  w_tpidr_el1(id);
  
  // change el
  if(r_currentel() == 2) {
    uint64 hcr = (1ULL << 31); // RW = 1
    asm volatile("msr hcr_el2, %0" : : "r" (hcr));
    
    // 准备跳转到 EL1 的状态 (SPSR_EL2)
    // 0x3c5: 屏蔽所有中断, 返回到 EL1h (使用 SP_EL1)
    asm volatile("msr spsr_el2, %0" : : "r" (0x3c5));
    
    // set pc and ret
    asm volatile("msr elr_el2, %0" : : "r" ((uint64)0));
    asm volatile("eret");
  } else {  // already in el1
    // disable INTR
    asm volatile("msr DAIFSet, #0xf");
    // set sp
    asm volatile("msr SPSel, #1");
    // disable MMU
    uint64 sctlr;
    asm volatile("mrs %0, sctlr_el1" : "=r" (sctlr));
    sctlr &= ~(1ULL << 0);  // M = 0
    sctlr |= (1ULL << 1);   // A = 1, for alignment checking
    asm volatile("msr sctlr_el1, %0" : : "r" (sctlr));
    main();
  }
}
