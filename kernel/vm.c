#include "param.h"
#include "types.h"
#include "memlayout.h"
#include "elf.h"
#include "arm64.h"
#include "defs.h"
#include "spinlock.h"
#include "proc.h"
// #include "fs.h"

/*
 * the kernel's page table.
 */
pagetable_t kernel_pagetable;

extern char etext[];  // kernel.ld sets this to end of kernel code.

// extern char trampoline[]; // trampoline.S

pte_t*
walk(pagetable_t pagetable, uint64 va, int alloc)
{
  if((va & VAMASK) >= MAXVA)
    panic("walk");

  for(int level = 2; level > 0; level--) {
    pte_t *pte = &pagetable[PX(level, va)];
    if(*pte & PTE_V) {
      pagetable = (pagetable_t)P2V(PTE2PA(*pte));
    } else {
      if(!alloc || (pagetable = (pde_t*)kvalloc()) == 0){
        return 0;
      }
        
      memset(pagetable, 0, PGSIZE);
      *pte = PA2PTE(V2P(pagetable)) | PTE_V | PTE_PAGE;
    }
  }
  return &pagetable[PX(0, va)];
}

pte_t*
walk1(pagetable_t pagetable, uint64 va, int alloc)
{
  if((va & VAMASK) >= MAXVA)
    panic("walk");

  for(int level = 2; level > 0; level--) {
    pte_t *pte = &pagetable[PX(level, va)];
    if(*pte & PTE_V) {
      pagetable = (pagetable_t)PTE2PA(*pte);
    } else {
      if(!alloc || (pagetable = (pde_t*)kalloc()) == 0){
        return 0;
      }
        
      memset(pagetable, 0, PGSIZE);
      *pte = PA2PTE(pagetable) | PTE_V | PTE_PAGE;
    }
  }
  return &pagetable[PX(0, va)];
}

// Look up a virtual address, return the physical address,
// or 0 if not mapped.
// Can only be used to look up user pages.
uint64
walkaddr(pagetable_t pagetable, uint64 va)
{
  pte_t *pte;
  uint64 pa;

  if(va >= MAXVA)
    return 0;

  pte = walk(pagetable, va, 0);
  if(pte == 0)
    return 0;
  if((*pte & PTE_V) == 0)
    return 0;
  if((*pte & PTE_U) == 0)
    return 0;
  pa = PTE2PA(*pte);
  return pa;
}

int
mappages(pagetable_t pagetable, uint64 va, uint64 size, uint64 pa, uint64 perm)
{
  uint64 a, last;
  pte_t *pte;

  if((va % PGSIZE) != 0)
    panic("mappages: va not aligned");

  if((size % PGSIZE) != 0)
    panic("mappages: size not aligned");

  if(size == 0)
    panic("mappages: size");
  
  a = va;
  last = va + size - PGSIZE;
  for(;;){
    if((pte = walk(pagetable, a, 1)) == 0)
      return -1;
    // pte = walk(pagetable, a, 1);
    if(*pte & PTE_V)
      panic("mappages: remap");
    *pte = PA2PTE(pa) | perm | PTE_V | PTE_PAGE | PTE_AF;
    if(a == last)
      break;
    a += PGSIZE;
    pa += PGSIZE;
  }
  return 0;
}

int
mappages1(pagetable_t pagetable, uint64 va, uint64 size, uint64 pa, uint64 perm)
{
  uint64 a, last;
  pte_t *pte;

  if((va % PGSIZE) != 0)
    panic("mappages: va not aligned");

  if((size % PGSIZE) != 0)
    panic("mappages: size not aligned");

  if(size == 0)
    panic("mappages: size");
  
  a = va;
  last = va + size - PGSIZE;
  for(;;){
    if((pte = walk1(pagetable, a, 1)) == 0)
      return -1;
    // pte = walk(pagetable, a, 1);
    if(*pte & PTE_V)
      panic("mappages: remap");
    *pte = PA2PTE(pa) | perm | PTE_V | PTE_PAGE | PTE_AF;
    if(a == last)
      break;
    a += PGSIZE;
    pa += PGSIZE;
  }
  return 0;
}

void
kvmmap(pagetable_t kpgtbl, uint64 va, uint64 pa, uint64 sz, uint64 perm)
{
  if(mappages1(kpgtbl, va, sz, pa, perm) != 0)
    panic("kvmmap");
}

pagetable_t
kvmmake(void)
{
  pagetable_t kpgtbl;

  kpgtbl = (pagetable_t) kalloc();
  memset(kpgtbl, 0, PGSIZE);

  // uart registers
  kvmmap(kpgtbl, P2V(UART0), UART0, PGSIZE, K_DEVICE);

  // virtio mmio disk interface
  kvmmap(kpgtbl, VIRTIO0, V2P(VIRTIO0), PGSIZE, K_DEVICE);

  // GIC
  kvmmap(kpgtbl, GICD_BASE, V2P(GICD_BASE), GIC_SIZE, K_DEVICE);

  // map kernel text executable and read-only.
  uint64 text_sz = V2P((uint64)etext) - KERNBASE;
//   uint64 text_sz = ((uint64)etext & VAMASK) - KERNBASE;
  kvmmap(kpgtbl, KERNBASE_VA, KERNBASE, text_sz, K_TEXT);

  // map kernel data and the physical RAM we'll make use of.
  uint64 data_pa = KERNBASE + text_sz;
  kvmmap(kpgtbl, (uint64)etext, data_pa, PHYSTOP-data_pa, K_DATA);

  // kvmmap(kpgtbl, P2V(0x80000000ULL), 0x80000000ULL, PGSIZE, K_DATA); // Higher-half

  // map the trampoline for trap entry/exit to
  // the highest virtual address in the kernel.
//   kvmmap(kpgtbl, TRAMPOLINE, (uint64)trampoline, PGSIZE, PTE_R | PTE_X);

  // allocate and map a kernel stack for each process.
  proc_mapstacks(kpgtbl);
  
  return kpgtbl;
}

void
kvminit(void)
{
  kernel_pagetable = kvmmake();
}

// Switch the current CPU's h/w page table register to
// the kernel's page table, and enable paging.

void
kvminithart()
{
  w_ttbr1_el1((uint64)kernel_pagetable);
  w_ttbr0_el1((uint64)kernel_pagetable); // Identity mapping 期间仍需 TTBR0
  w_tcr_el1(0x00190019ULL);
  // w_mair_el1(0xFF00);

  isb();

  uint64 sctlr;
  asm volatile("mrs %0, sctlr_el1" : "=r"(sctlr));
  sctlr |= 0x1; // M = 1
  asm volatile("msr sctlr_el1, %0" : : "r"(sctlr));

  isb();

  asm volatile(
    "adr x0, 1f         \n\t"
    "orr x0, x0, %0     \n\t" // 准备虚拟 PC
    "mov x1, sp         \n\t"
    "orr x1, x1, %0     \n\t" // 准备虚拟 SP
    "msr spsel, #1      \n\t"
    "mov sp, x1         \n\t" // 更新 SP
    "br  x0             \n\t" // 信仰飞跃
    "1:                 \n\t"
    "isb                \n\t"
    : : "r" (KERN_OFFSET) : "x0", "x1"
  );
  w_ttbr0_el1((uint64)0);
  kernel_pagetable = (pagetable_t)P2V(kernel_pagetable);
  uart_base = (uint64)P2V(UART0);
  // test_puts("ok3!\n");
  asm volatile(
    "nop                      \n\t"
    "ldp	x29, x30, [sp], #32 \n\t"
    "orr lr, lr, %0           \n\t"
    "ret                      \n\t"
    : : "r" (KERN_OFFSET)
  );
  // printf("ok4!\n");
}

// create an empty user page table.
// returns 0 if out of memory.
pagetable_t
uvmcreate()
{
  pagetable_t pagetable;
  pagetable = (pagetable_t) kvalloc();
  if(pagetable == 0)
    return 0;
  memset(pagetable, 0, PGSIZE);
  return pagetable;
}

// Remove npages of mappings starting from va. va must be
// page-aligned. It's OK if the mappings don't exist.
// Optionally free the physical memory.
void
uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int do_free)
{
  uint64 a;
  pte_t *pte;

  if((va % PGSIZE) != 0)
    panic("uvmunmap: not aligned");

  for(a = va; a < va + npages*PGSIZE; a += PGSIZE){
    if((pte = walk(pagetable, a, 0)) == 0) // leaf page table entry allocated?
      continue;   
    if((*pte & PTE_V) == 0)  // has physical page been allocated?
      continue;
    if(do_free){
      uint64 pa = PTE2PA(*pte);
      kvfree((void*)P2V(pa));
    }
    *pte = 0;
  }
}

// Deallocate user pages to bring the process size from oldsz to
// newsz.  oldsz and newsz need not be page-aligned, nor does newsz
// need to be less than oldsz.  oldsz can be larger than the actual
// process size.  Returns the new process size.
uint64
uvmdealloc(pagetable_t pagetable, uint64 oldsz, uint64 newsz)
{
  if(newsz >= oldsz)
    return oldsz;

  if(PGROUNDUP(newsz) < PGROUNDUP(oldsz)){
    int npages = (PGROUNDUP(oldsz) - PGROUNDUP(newsz)) / PGSIZE;
    uvmunmap(pagetable, PGROUNDUP(newsz), npages, 1);
  }

  return newsz;
}

// Allocate PTEs and physical memory to grow a process from oldsz to
// newsz, which need not be page aligned.  Returns new size or 0 on error.
uint64
uvmalloc(pagetable_t pagetable, uint64 oldsz, uint64 newsz, int xperm)
{
  char *mem;
  uint64 a;

  if(newsz < oldsz)
    return oldsz;

  oldsz = PGROUNDUP(oldsz);
  for(a = oldsz; a < newsz; a += PGSIZE){
    mem = kvalloc();
    if(mem == 0){
      uvmdealloc(pagetable, a, oldsz);
      return 0;
    }
    memset(mem, 0, PGSIZE);
    if(mappages(pagetable, a, PGSIZE, (uint64)mem, U_PAGE|xperm) != 0){
      kvfree(mem);
      uvmdealloc(pagetable, a, oldsz);
      return 0;
    }
  }
  return newsz;
}

void
freewalk(pagetable_t pagetable, int level)
{
  for(int i = 0; i < 512; i++){
    pte_t pte = pagetable[i];
    
    if(pte & PTE_V){
      // Level < 3
      if(level < 3 && (pte & 0x2)){ 
        uint64 child = PTE2PA(pte);
        freewalk((pagetable_t)P2V(child), level + 1);
        pagetable[i] = 0;
      } 
      // level 3
      else {
        panic("freewalk: leaf");
      }
    }
  }
  kvfree((void*)pagetable);
}

// Free user memory pages,
// then free page-table pages.
void
uvmfree(pagetable_t pagetable, uint64 sz)
{
  if(sz > 0)
    uvmunmap(pagetable, 0, PGROUNDUP(sz)/PGSIZE, 1);
  freewalk(pagetable, 0);
}

// Given a parent process's page table, copy
// its memory into a child's page table.
// Copies both the page table and the
// physical memory.
// returns 0 on success, -1 on failure.
// frees any allocated pages on failure.
int
uvmcopy(pagetable_t old, pagetable_t new, uint64 sz)
{
  pte_t *pte;
  uint64 pa, i;
  uint flags;
  char *mem;

  for(i = 0; i < sz; i += PGSIZE){
    if((pte = walk(old, i, 0)) == 0)
      continue;   // page table entry hasn't been allocated
    if((*pte & PTE_V) == 0)
      continue;   // physical page hasn't been allocated
    pa = PTE2PA(*pte);
    flags = PTE_FLAGS(*pte);
    if((mem = kvalloc()) == 0)
      goto err;
    memmove(mem, (char*)P2V(pa), PGSIZE);
    if(mappages(new, i, PGSIZE, (uint64)mem, flags) != 0){
      kvfree(mem);
      goto err;
    }
  }
  return 0;

 err:
  uvmunmap(new, 0, i / PGSIZE, 1);
  return -1;
}

// mark a PTE invalid for user access.
// used by exec for the user stack guard page.
void
uvmclear(pagetable_t pagetable, uint64 va)
{
  pte_t *pte;
  
  pte = walk(pagetable, va, 0);
  if(pte == 0)
    panic("uvmclear");
  *pte &= ~PTE_U;
}

void
uvminit(pagetable_t pagetable, char* src, uint64 sz)
{
  if(sz > PGSIZE)
    panic("inituvm: more than a page");
  char* mem = kvalloc();
  if(mem == 0)
    panic("inituvm: kalloc");
  memset(mem, 0, PGSIZE);

  if(mappages(pagetable, 0, PGSIZE, V2P((uint64)mem), AP_U_RW|PTE_U) < 0)
    panic("inituvm: mappages");
  memmove(mem, src, sz);
}

int
ismapped(pagetable_t pagetable, uint64 va)
{
  pte_t *pte = walk(pagetable, va, 0);
  if (pte == 0) {
    return 0;
  }
  if (*pte & PTE_V){
    return 1;
  }
  return 0;
}

// // allocate and map user memory if process is referencing a page
// // that was lazily allocated in sys_sbrk().
// // returns 0 if va is invalid or already mapped, or if
// // out of physical memory, and physical address if successful.
// uint64
// vmfault(pagetable_t pagetable, uint64 va, int read)
// {
//   uint64 mem;
//   struct proc *p = myproc();

//   if (va >= p->sz)
//     return 0;
//   va = PGROUNDDOWN(va);
//   if(ismapped(pagetable, va)) {
//     return 0;
//   }
//   mem = (uint64) kalloc();
//   if(mem == 0)
//     return 0;
//   memset((void *) mem, 0, PGSIZE);
//   if (mappages(p->pagetable, va, PGSIZE, mem, PTE_W|PTE_U|PTE_R) != 0) {
//     kfree((void *)mem);
//     return 0;
//   }
//   return mem;
// }

// Copy from kernel to user.
// Copy len bytes from src to virtual address dstva in a given page table.
// Return 0 on success, -1 on error.
int
copyout(pagetable_t pagetable, uint64 dstva, char *src, uint64 len)
{
  uint64 n, va0, pa0;
  pte_t *pte;

  while(len > 0){
    va0 = PGROUNDDOWN(dstva);
    if(va0 >= MAXVA)
      return -1;
  
    pa0 = walkaddr(pagetable, va0);
    if(pa0 == 0) {
      // if((pa0 = vmfault(pagetable, va0, 0)) == 0) {
      //   return -1;
      panic("copyout");
      // }
    }

    pte = walk(pagetable, va0, 0);
    // forbid copyout over read-only user text pages.
    // if((*pte & AP_U_RW) != AP_U_RW)
    if(*pte & (1 << 7))
      return -1;
      
    n = PGSIZE - (dstva - va0);
    if(n > len)
      n = len;
    memmove((void *)P2V(pa0 + (dstva - va0)), src, n);

    len -= n;
    src += n;
    dstva = va0 + PGSIZE;
  }
  return 0;
}

// Copy from user to kernel.
// Copy len bytes to dst from virtual address srcva in a given page table.
// Return 0 on success, -1 on error.
int
copyin(pagetable_t pagetable, char *dst, uint64 srcva, uint64 len)
{
  uint64 n, va0, pa0;

  while(len > 0){
    va0 = PGROUNDDOWN(srcva);
    pa0 = walkaddr(pagetable, va0);
    if(pa0 == 0) {
      // if((pa0 = vmfault(pagetable, va0, 0)) == 0) {
      //   return -1;
      // }
      panic("copyin");
    }
    n = PGSIZE - (srcva - va0);
    if(n > len)
      n = len;
    memmove(dst, (void *)P2V(pa0 + (srcva - va0)), n);

    len -= n;
    dst += n;
    srcva = va0 + PGSIZE;
  }
  return 0;
}

// Copy a null-terminated string from user to kernel.
// Copy bytes to dst from virtual address srcva in a given page table,
// until a '\0', or max.
// Return 0 on success, -1 on error.
int
copyinstr(pagetable_t pagetable, char *dst, uint64 srcva, uint64 max)
{
  uint64 n, va0, pa0;
  int got_null = 0;

  while(got_null == 0 && max > 0){
    va0 = PGROUNDDOWN(srcva);
    pa0 = walkaddr(pagetable, va0);
    if(pa0 == 0)
      return -1;
    n = PGSIZE - (srcva - va0);
    if(n > max)
      n = max;

    char *p = (char *)P2V(pa0 + (srcva - va0));
    while(n > 0){
      if(*p == '\0'){
        *dst = '\0';
        got_null = 1;
        break;
      } else {
        *dst = *p;
      }
      --n;
      --max;
      p++;
      dst++;
    }

    srcva = va0 + PGSIZE;
  }
  if(got_null){
    return 0;
  } else {
    return -1;
  }
}
