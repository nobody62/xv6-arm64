#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "arm64.h"
#include "defs.h"

void
timerinithart(void)
{
  uint64 interval = r_cntfrq_el0() / 100; // 100Hz (10ms per tick)
  
  w_cntp_tval_el0(interval);
  w_cntp_ctl_el0(1); // Bit 0: Enable, Bit 1: Imask
}