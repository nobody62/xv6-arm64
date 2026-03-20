#include "types.h"
#include "param.h"
#include "memlayout.h"
// #include "riscv.h"
// #include "proc.h"
#include "arm64.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
void
main()
{
  if(r_tpidr_el1() == 0){
    // uartinit();
    consoleinit();
    printfinit();
    printf("xv6 kernel is booting...\n");
    // printf("Booting...\n");
    kinit();         // physical page allocator
    kvminit();
    kvminithart();   // turn on paging
    procinit();
    trapinit();
    trapinithart();
    userinit();
    printf("Finish!\n");
    // while(1);
    // early_puts("main!\n");
    // return;
    // while(1);
    // panic("Finish!\n");
    // uartinit();
    // consoleinit();
    // printfinit();
    // printf("\n");
    // printf("xv6 kernel is booting\n");
    // printf("\n");
    // kinit();         // physical page allocator
    // kvminit();       // create kernel page table
    // kvminithart();   // turn on paging
    // procinit();      // process table
    // trapinit();      // trap vectors
    // trapinithart();  // install kernel trap vector
    // plicinit();      // set up interrupt controller
    // plicinithart();  // ask PLIC for device interrupts
    // binit();         // buffer cache
    // iinit();         // inode table
    // fileinit();      // file table
    // virtio_disk_init(); // emulated hard disk
    // userinit();      // first user process
    // __sync_synchronize();
    // started = 1;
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
