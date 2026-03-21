#include "syscall.h"

.globl init
init:
    mov x8, #SYS_exec
    svc #0             // 触发同步异常，跳入 VBAR_EL1 + 0x400
    
loop:
    b loop             // 即使 svc 返回了，也在这里原地踏步，防止跑飞