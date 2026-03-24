#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "arm64.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

struct spinlock tickslock;
uint ticks;

// extern char trampoline[], uservec[];

// in kernelvec.S, calls kerneltrap().
extern char vectors[];
extern void kernelvec();

int devintr();

void
trapinit(void)
{
  initlock(&tickslock, "time");
}

// set up to take exceptions and traps while in the kernel.
void
trapinithart(void)
{
  // w_stvec((uint64)kernelvec);
  w_vbar_el1((uint64)vectors);
}

//
// handle an interrupt, exception, or system call from user space.
// called from, and returns to, trampoline.S
// return value is user satp for trampoline.S to switch to.
//
uint64
usertrap(struct trapframe* trapframe)
{
  int which_dev = 0;

  uint64 spsr = r_spsr_el1();

  // send interrupts and exceptions to kerneltrap(),
  // since we're now in the kernel.
  // w_vbar_el1((uint64)kernelvec);

  struct proc *p = myproc();
  
  // save user program counter.
  // trapframe->elr_el1 = r_elr_el1();
  
  uint64 esr = r_esr_el1();
  w_esr_el1(0);
  uint64 ec = (esr >> 26) & 0x3F;

  if(ec == 0x15){
    // 检查 M[3:2] 位是否为 0 (EL0)
    // 如果低 4 位不是 0000，说明不是从用户态来的
    // printf("ESR: %lx\n", esr);
    if((spsr & 0xF) != 0) {
      printf("spsr = 0x%lx\n", spsr);
      panic("syscall: not from user mode");
    }
    if(p && killed(p))
      kexit(-1);
    // intr_on();
    syscall();
  } else if((which_dev = devintr()) != 0){
    // ok
  } else{
    // printf("usertrap : %lx\n", ec);
    printf("usertrap(): unexpected ESR=0x%lx pid=%d\n", esr, myproc()->pid);
    printf("            ELR=0x%lx SPSR=0x%lx\n", r_elr_el1(), r_spsr_el1());
    printf("x30: %lx\n", trapframe->x30);
    // panic("usertrap");
    if(p)
      setkilled(p);
  }

  if((spsr & 0xF) == 0){
    if(p && killed(p))
      kexit(-1);
    if(which_dev == 2){
      // printf("===== yield =====\n");
      yield();
    }
  }
  return 0;
}

void
timerintr()
{
  // 重新加载计数值，准备下一次中断
  w_cntp_tval_el0(r_cntfrq_el0() / 100);
  
  acquire(&tickslock);
  ticks++;
  wakeup(&ticks);
  release(&tickslock);
}

// check if it's an external interrupt or software interrupt,
// and handle it.
// returns 2 if timer interrupt,
// 1 if other device,
// 0 if not recognized.

int
devintr()
{
  int irq = gicv2_claim();
  if(irq == TIMER_IRQ){
    // printf("Timer IRQ: %d\n", irq);
    timerintr();
    gicv2_complete(irq);
    return 2;
  } else if(irq == UART0_IRQ){
    // printf("UART0 IRQ: %d\n", irq);
    uartintr(); // 处理串口输入
    gicv2_complete(irq);
    return 1;
  } else if(irq == VIRTIO0_IRQ){
    // printf("Virtio IRQ: %d\n", irq);
    virtio_disk_intr(); // 处理磁盘中断
    gicv2_complete(irq);
    return 1;
  } else if(irq != -1){
    // 收到未知中断
    printf("Unknown IRQ: %d\n", irq);
    gicv2_complete(irq);
    return irq;
  }

  return 0;
}
