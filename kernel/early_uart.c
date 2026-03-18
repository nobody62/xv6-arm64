#include "types.h"

#define UART0 0x09000000L
#define PL011_DR (UART0 + 0x00) // Data Register
#define PL011_FR (UART0 + 0x18) // Flag Register

void
early_putc(char c)
{
  // PL011 的 FR 寄存器第 5 位是 TXFF (Transmit FIFO Full)
  // 如果 FIFO 满了 (1)，就等；如果没满 (0)，就写
  while(*(volatile unsigned int *)PL011_FR & (1 << 5))
    ;
  
  *(volatile unsigned int *)PL011_DR = c;
}

void
early_puts(char *s) {
  while(*s) {
    if(*s == '\n') early_putc('\r'); // 处理换行
    early_putc(*s++);
  }
}

// void
// panic(char *s)
// {
//   early_puts("\n!!!! KERNEL PANIC !!!!\n");
//   early_puts("Reason: ");
//   early_puts(s);
//   early_puts("\n");
  
//   // 停止所有活动
//   // 在 ARM64 中，wfe (Wait For Event) 可以让 CPU 进入低功耗等待
//   for(;;) {
//     asm volatile("wfe");
//   }
// }

// void
// printptr(uint64 adr)
// {
//   static char hex[] = "0123456789abcdef";
  
//   early_puts("0x");
  
//   // 从最高位开始，每 4 位（1 个 hex 数字）取一次
//   // 64 位地址共有 16 个十六进制位
//   for (int i = 60; i >= 0; i -= 4) {
//     int digit = (adr >> i) & 0xf;
//     early_putc(hex[digit]);
//   }
// }