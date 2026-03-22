#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "arm64.h"
#include "defs.h"

// Distributor
#define GICD_CTLR       ((volatile uint32*)(GICD_BASE + 0x000))
#define GICD_ISENABLER(n) ((volatile uint32*)(GICD_BASE + 0x100 + (n)*4))
#define GICD_ICENABLER(n) ((volatile uint32*)(GICD_BASE + 0x180 + (n)*4))
#define GICD_IPRIORITY(n) ((volatile uint32*)(GICD_BASE + 0x400 + (n)*4))
#define GICD_ITARGETSR(n) ((volatile uint32*)(GICD_BASE + 0x800 + (n)*4))
#define GICD_ICFGR(n)     ((volatile uint32*)(GICD_BASE + 0xC00 + (n)*4))

// CPU Interface(Private)
#define GICC_CTLR       ((volatile uint32*)(GICR_BASE + 0x000))
#define GICC_PMR        ((volatile uint32*)(GICR_BASE + 0x004))
#define GICC_IAR        ((volatile uint32*)(GICR_BASE + 0x00C))
#define GICC_EOIR       ((volatile uint32*)(GICR_BASE + 0x10))

void
gicv2_init(void)
{
  // Disable Distributor
  *GICD_CTLR = 0;

  // Config UART and VirtIO
  // UART_IRQ = 33, VIRTIO_IRQ = 48
  int irqs[] = {UART0_IRQ, VIRTIO0_IRQ};
  for(int i = 0; i < 2; i++){
    int irq = irqs[i];
    
    // Set Priority
    int reg_idx = irq / 4;
    int shift = (irq % 4) * 8;
    uint32 prio = *GICD_IPRIORITY(reg_idx);
    prio &= ~(0xFF << shift);
    prio |= (0xA0 << shift); // 0xA0 Mid Priority
    *GICD_IPRIORITY(reg_idx) = prio;

    // Set target： Core 0 (0x01)
    uint32 target = *GICD_ITARGETSR(reg_idx);
    target &= ~(0xFF << shift);
    target |= (0x01 << shift);
    *GICD_ITARGETSR(reg_idx) = target;

    // Enable Irq
    *GICD_ISENABLER(irq / 32) = (1 << (irq % 32));
  }

  // Enable Distributor
  *GICD_CTLR = 1;
}

void
gicv2_inithart(void)
{
  // Set Priority Mask
  *GICC_PMR = 0xF0;

  // For Timer
  *GICD_ISENABLER(0) = (1 << TIMER_IRQ);
  int reg_idx = TIMER_IRQ / 4;
  int shift = (TIMER_IRQ % 4) * 8;
  uint32 prio = *GICD_IPRIORITY(reg_idx);
  prio &= ~(0xFF << shift);
  prio |= (0x00 << shift);
  *GICD_IPRIORITY(reg_idx) = prio;
  // Enable CPU Interface
  *GICC_CTLR = 1;
}

int
gicv2_claim(void)
{
  uint32 iar = *GICC_IAR;
  int irq = iar & 0x3FF; // 获取低10位 ID
  
  if(irq == 1023)
    return -1;
    
  return irq;
}

void
gicv2_complete(int irq)
{
  *GICC_EOIR = irq;
}
