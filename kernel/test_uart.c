#include "types.h"
#include "memlayout.h" // P2V 宏通常在这里

// 修改基地址定义
#define UART0_PA 0x09000000L
#define UART0_VA P2V(UART0_PA)

// 此时你可以定义一个全局变量或宏来动态获取地址
// 或者干脆全部改为虚拟地址，前提是你已经通过 kvmmap 映射了它
#define UART0_ADDR UART0_VA 

#define PL011_DR (UART0_ADDR + 0x00)
#define PL011_FR (UART0_ADDR + 0x18)

void
test_putc(char c)
{
  // 注意：在 MMU 开启前调用这个函数会失败，除非你还没把 UART 切换到 VA
  // 建议在 kvminithart 飞升后，立即更新 UART 的访问基址
  while(*(volatile unsigned int *)PL011_FR & (1 << 5))
    ;
  *(volatile unsigned int *)PL011_DR = c;
}

void
test_puts(char *s) {
  while(*s) {
    if(*s == '\n') test_putc('\r'); // 处理换行
    test_putc(*s++);
  }
}