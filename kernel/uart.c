#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "arm64.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

// --- PL011 寄存器定义 ---
#define UART_DR    0x00
#define UART_FR    0x18
#define UART_LCRH  0x2c
#define UART_CR    0x30
#define UART_IMSC  0x38
#define UART_ICR   0x44

// --- 标志位 ---
#define TXFF (1 << 5)       // Transmit FIFO full
#define RXFE (1 << 4)       // Receive FIFO empty
#define TXFE (1 << 7)       // Transmit FIFO empty (用于判断完全发送完毕)

volatile uint64 uart_base = (uint64)UART0;

#define ReadReg(reg) (*(volatile uint32 *)((uint64)uart_base + (reg)))
#define WriteReg(reg, v) (*(volatile uint32 *)((uint64)uart_base + (reg)) = (v))

static struct spinlock tx_lock;
// static int tx_busy;           // 标记 UART 是否正在发送
// static int tx_chan;           // 用于 sleep/wakeup 的等待通道

extern volatile int panicking;
extern volatile int panicked;

void
uartinit(void)
{
  initlock(&tx_lock, "uart");

  WriteReg(UART_CR, 0);       // 先关闭 UART
  WriteReg(UART_ICR, 0x7FF);  // 清除中断

  // 设置 LCRH: 8位数据, 使能 FIFO
  WriteReg(UART_LCRH, (3 << 5) | (1 << 4));

  // 使能接收中断 (RXIM) 和 发送中断 (TXIM)
  // 当 FIFO 包含的数据少于触发阈值时，发送中断会触发
  WriteReg(UART_IMSC, (1 << 4) | (1 << 5));

  // 开启 UART, 使能收、发
  WriteReg(UART_CR, (1 << 0) | (1 << 8) | (1 << 9));
}

// 供 printf.c 或 console.c 同步打印单个字符
void
uartputc_sync(int c)
{
  if(panicking == 0)
    push_off();

  if(panicked){
    for(;;)
      ;
  }

  // 等待发送 FIFO 有空间
  while(ReadReg(UART_FR) & TXFF)
    ;
  WriteReg(UART_DR, c);

  if(panicking == 0)
    pop_off();
}

// 供上层 write() 系统调用使用的异步写函数
// void
// uartwrite(char buf[], int n)
// {
//   acquire(&tx_lock);

//   int i = 0;
//   while(i < n){
//     // 如果上一次发送还没触发中断清除 tx_busy，则休眠
//     while(tx_busy != 0){
//       // sleep(&tx_chan, &tx_lock);
//     }

//     // 填入字符并标记忙
//     WriteReg(UART_DR, buf[i]);
//     i += 1;
//     tx_busy = 1;
//   }

//   release(&tx_lock);
// }

void
uartwrite(char buf[], int n)
{
  for(int i = 0; i < n; i++){
    uartputc_sync(buf[i]);
  }
}

// 尝试读取一个字符
int
uartgetc(void)
{
  if(ReadReg(UART_FR) & RXFE)
    return -1;
  return ReadReg(UART_DR) & 0xFF;
}

// UART 中断处理函数
// void
// uartintr(void)
// {
//   // 1. 读取并确认中断（此处简单清除所有中断）
//   WriteReg(UART_ICR, 0x7FF);

//   // 2. 处理发送中断：如果发送 FIFO 不再满了
//   acquire(&tx_lock);
//   if(!(ReadReg(UART_FR) & TXFF)){
//     tx_busy = 0;
//     // wakeup(&tx_chan);
//   }
//   release(&tx_lock);

//   // 3. 处理接收中断：读取所有可用字符送往 console
//   while(1){
//     int c = uartgetc();
//     if(c == -1)
//       break;
//     consoleintr(c);
//   }
// }