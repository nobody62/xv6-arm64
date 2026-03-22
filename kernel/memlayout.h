// Physical memory layout for ARM64 QEMU 'virt' board:
//
// 08000000 -- GIC Distributor (PLIC)
// 08010000 -- GIC Redistributors
// 09000000 -- UART0 (PL011)
// 0a000000 -- Virtio MMIO
// 40000000 -- RAM (Kernel)

// qemu puts UART registers here in physical memory.
#define UART0 0x09000000ULL
// #define UART0_IRQ 1
#define UART0_IRQ 33
// virtio mmio interface
#define VIRTIO0 P2V(0x0a000000ULL)
// #define VIRTIO0_IRQ 16
#define VIRTIO0_IRQ 48

#define GIC_SIZE  0x20000
#define GICD_BASE P2V(0x08000000ULL)
#define GICR_BASE P2V(0x08010000ULL)
#define TIMER_IRQ 30

// the kernel expects there to be RAM
// for use by the kernel and user pages
// from physical address 0x40000000 to PHYSTOP.
#define KERNBASE 0x40000000L
#define PHYSTOP (KERNBASE + 128*1024*1024)
#define PHYSTOP_VA P2V(KERNBASE + 128*1024*1024)

#define KERN_OFFSET     0xFFFFFF8000000000ULL
// #define V2P(va)         ((va)ULL - KERN_OFFSET)
#define V2P(va) ((uint64)(va) & VAMASK)
// #define P2V(pa)         ((pa) + KERN_OFFSET)
#define P2V(pa) ((uint64)(pa) | KERN_OFFSET)

#define KERNBASE_VA     P2V(KERNBASE)

// map the trampoline page to the highest address,
// in both user and kernel space.
// #define TRAMPOLINE (MAXVA - PGSIZE)
#define TRAPFRAME (MAXVA - PGSIZE)

// map kernel stacks beneath the trampoline,
// each surrounded by invalid guard pages.
#define KSTACK(p) (TRAPFRAME - ((p)+1)* 2*PGSIZE)

// User memory layout.
// Address zero first:
//   text
//   original data and bss
//   fixed-size stack
//   expandable heap
//   ...
//   TRAPFRAME (p->trapframe, used by the trampoline)
//   TRAMPOLINE (the same page as in the kernel)

// #define GIC_BASE         0x08000000L
// #define GIC_DIST_BASE    (GIC_BASE + 0x0000)    // 分发器
// #define GIC_CPU_BASE     (GIC_BASE + 0x10000)   // CPU 接口
// #define GIC_SIZE         0x20000
