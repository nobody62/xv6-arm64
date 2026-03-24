#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "arm64.h"
#include "defs.h"
#include "fs.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "buf.h"
#include "proc.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
void
main()
{
  if(r_tpidr_el1() == 0){
    // uartinit();
    consoleinit();
    printfinit();
    printf("\n");
    printf("xv6 kernel is booting\n");
    printf("\n");
    kinit();         // physical page allocator
    kvminit();
    kvminithart();   // turn on paging
    procinit();
    trapinit();
    trapinithart();
    gicv2_init();
    gicv2_inithart();
    timerinithart();
    intr_on();
    binit();
    iinit();
    virtio_disk_init();
    // while(1);
    fileinit();      // file table
    userinit();
    __sync_synchronize();
    printf("Finish!\n");
    started = 1;
  } else {
    while(started == 0)
      ;
    return;
    // __sync_synchronize();
    // printf("hart %d starting\n", cpuid());
    // kvminithart();    // turn on paging
    // trapinithart();   // install kernel trap vector
    // plicinithart();   // ask PLIC for device interrupts
  }
  scheduler();        
}
