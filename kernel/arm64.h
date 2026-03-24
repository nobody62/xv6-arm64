#ifndef __ASSEMBLER__

static inline uint64 
r_mpidr_el1() {
  uint64 x;
  asm volatile("mrs %0, mpidr_el1" : "=r" (x));
  return x & 0xFF;
}

static inline void 
w_tpidr_el1(uint64 x) {
  asm volatile("msr tpidr_el1, %0" : : "r" (x));
}

static inline uint64 
r_tpidr_el1() {
  uint64 x;
  asm volatile("mrs %0, tpidr_el1" : "=r" (x));
  return x;
}

static inline uint64 
r_currentel() {
  uint64 x;
  asm volatile("mrs %0, CurrentEL" : "=r" (x));
  return x >> 2;
}

static inline uint64
r_spsr_el1()
{
  uint64 x;
  asm volatile("mrs %0, spsr_el1" : "=r" (x));
  return x;
}

#define SPSR_MASK_D   (1L << 9)  // Debug exception mask
#define SPSR_MASK_A   (1L << 8)  // SError interrupt mask
#define SPSR_MASK_I   (1L << 7)  // IRQ interrupt mask
#define SPSR_MASK_F   (1L << 6)  // FIQ interrupt mask

static inline uint64
r_daif()
{
  uint64 x;
  asm volatile("mrs %0, daif" : "=r" (x));
  return x;
}

static inline void
w_vbar_el1(uint64 x)
{
  asm volatile("msr vbar_el1, %0" : : "r" (x));
}

static inline uint64
r_elr_el1()
{
  uint64 x;
  asm volatile("mrs %0, elr_el1" : "=r" (x));
  return x;
}

static inline void
w_esr_el1(uint64 x)
{
  asm volatile("msr esr_el1, %0" : : "r" (x));
}

static inline uint64
r_esr_el1()
{
  uint64 x;
  asm volatile("mrs %0, esr_el1" : "=r" (x));
  return x;
}

// are device interrupts enabled?
static inline int
intr_get()
{
  uint64 x = r_daif();
  return (x & SPSR_MASK_I) == 0;
}

// disable device interrupts
static inline void
intr_off()
{
  asm volatile("msr daifset, #2" : : : "memory");
}

// enable device interrupts
static inline void
intr_on()
{
  asm volatile("msr daifclr, #2" : : : "memory");
}

// MMU
static inline void 
w_ttbr0_el1(uint64 x) {
  asm volatile("msr ttbr0_el1, %0" : : "r" (x));
  asm volatile("dsb sy");
  asm volatile("tlbi vmalle1is");
  asm volatile("dsb sy");
  asm volatile("isb");
}

static inline void 
w_ttbr1_el1(uint64 x) {
  asm volatile("msr ttbr1_el1, %0" : : "r" (x));
}

static inline void 
w_tcr_el1(uint64 x) {
  asm volatile("msr tcr_el1, %0" : : "r" (x));
}

static inline void
w_mair_el1(uint64 x) {
  asm volatile("msr mair_el1, %0" : : "r" (x));
}

static inline void
isb()
{
  asm volatile("isb");
}

// 获取计数器频率 (每秒多少个 tick)
static inline uint64 
r_cntfrq_el0() {
  uint64 x;
  asm volatile("mrs %0, cntfrq_el0" : "=r" (x));
  return x;
}

// 设置定时器比较值 (什么时候触发中断)
static inline void 
w_cntp_tval_el0(uint64 x) {
  asm volatile("msr cntp_tval_el0, %0" : : "r" (x));
}

// 控制寄存器 (启用/屏蔽/状态)
static inline void 
w_cntp_ctl_el0(uint64 x) {
  asm volatile("msr cntp_ctl_el0, %0" : : "r" (x));
}

// SMP
#define PSCI_0_2_FN64_BASE           0xc4000000
#define PSCI_0_2_FN64_CPU_ON         (PSCI_0_2_FN64_BASE + 3)

static inline void
psci_cpu_on(uint64 cpu_id, uint64 entry, uint64 context)
{
  // ARM64 使用寄存器传递参数给 HVC/SMC 调用：
  // X0: 功能号
  // X1: 目标 CPU 编号
  // X2: 启动地址 (物理地址)
  // X3: 参数
  asm volatile(
    "mov x0, %0\n"
    "mov x1, %1\n"
    "mov x2, %2\n"
    "mov x3, %3\n"
    "hvc #0\n"
    :
    : "r" (PSCI_0_2_FN64_CPU_ON), "r" (cpu_id), "r" (entry), "r" (context)
    : "x0", "x1", "x2", "x3"
  );
}

typedef uint64 pte_t;
typedef uint64 *pagetable_t; // 512 PTEs

#endif // __ASSEMBLER__

// for TCR_EL1
#define TCR_T0SZ(n)    ((n) & 0x3F)
#define TCR_T1SZ(n)    (((n) & 0x3F) << 16)
#define TCR_IRGN0_WBWA (1L << 8)
#define TCR_ORGN0_WBWA (1L << 10)
#define TCR_IRGN1_WBWA (1L << 24)
#define TCR_ORGN1_WBWA (1L << 26)
#define TCR_SH0_INNER  (3L << 12)
#define TCR_SH1_INNER  (3L << 28)
#define TCR_TG0_4KB    (0L << 14)
#define TCR_TG1_4KB    (2L << 30)

// for pagetable
#define PGSIZE 4096 // bytes per page
#define PGSHIFT 12  // bits of offset within a page

#define PGROUNDUP(sz)  (((sz)+PGSIZE-1) & ~(PGSIZE-1))
#define PGROUNDDOWN(a) (((a)) & ~(PGSIZE-1))

#define PTE_V     (1L << 0)
#define PTE_U     (1L << 6)
#define PTE_PAGE  (1L << 1)
#define PTE_AF    (1L << 10)
#define PTE_NM    (1L << 2) // Normal Memory (MAIR Index 1)
#define PTE_DV    (0L << 2) // Device Memory (MAIR Index 0)

#define AP_K_RW   (0L << 6)  // kernel rw
#define AP_K_RO   (2L << 6)  // kernel ro
#define AP_U_RW   (1L << 6)  // user rw
#define AP_U_RO   (3L << 6)  // user ro

#define PTE_PXN   (1ULL << 53) // kernel exec never
#define PTE_UXN   (1ULL << 54) // user exec never

#define K_TEXT    (PTE_V | PTE_PAGE | PTE_AF | AP_K_RO | PTE_NM)           // kernel code
#define K_DATA    (PTE_V | PTE_PAGE | PTE_AF | AP_K_RW | PTE_PXN | PTE_NM) // kernel data
#define K_DEVICE  (PTE_V | PTE_PAGE | PTE_AF | AP_K_RW | PTE_PXN | PTE_DV) // io

#define U_PAGE  (PTE_V | PTE_PAGE | PTE_AF | PTE_NM | AP_U_RW | PTE_PXN)

#define PTE_PA_MASK  0x0000007FFFFFF000ULL
// #define PTE_PA_MASK     0x7FFFFF0000ULL
#define PA2PTE(pa)   ((uint64)(pa) & PTE_PA_MASK)
#define PTE2PA(pte)  ((uint64)(pte) & PTE_PA_MASK)
#define PTE_FLAGS(pte) ((pte) & ~PTE_PA_MASK)

#define PXMASK          0x1FF // 9 bits
#define PXSHIFT(level)  (PGSHIFT+(9*(level)))
#define PX(level, va) ((((uint64) (va)) >> PXSHIFT(level)) & PXMASK)

// one beyond the highest possible virtual address.
// MAXVA is actually one bit less than the max allowed by
// Sv39, to avoid having to sign-extend virtual addresses
// that have the high bit set.
#define MAXVA   (1L << (9 + 9 + 9 + 12 - 1))
#define VAMASK  0x7FFFFFFFFFULL