#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "arm64.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

struct cpu cpus[NCPU];

struct proc proc[NPROC];

struct proc *initproc;

int nextpid = 1;
struct spinlock pid_lock;

void forkret(void);
// static void freeproc(struct proc *p);

struct spinlock wait_lock;

extern char _binary_initcode_start[];
extern char _binary_initcode_size[];

int
cpuid()
{
  int id = r_tpidr_el1();
  return id;
}

// Return this CPU's cpu struct.
// Interrupts must be disabled.
struct cpu*
mycpu(void)
{
  int id = cpuid();
  struct cpu *c = &cpus[id];
  return c;
}

void
proc_mapstacks(pagetable_t kpgtbl)
{
  struct proc *p;
  
  for(p = proc; p < &proc[NPROC]; p++) {
    char *pa = kalloc();
    if(pa == 0)
      panic("kalloc");
    uint64 va = P2V(KSTACK((int) (p - proc)));
    // printf("KSTACK: %lx\n", va);
    kvmmap(kpgtbl, va, (uint64)pa, PGSIZE, K_DATA);
  }
}

void
procinit(void)
{
  struct proc *p;
  
  initlock(&pid_lock, "nextpid");
  initlock(&wait_lock, "wait_lock");
  for(p = proc; p < &proc[NPROC]; p++) {
      initlock(&p->lock, "proc");
      p->state = UNUSED;
      p->kstack = P2V(KSTACK((int) (p - proc)));
  }
}

struct proc*
myproc(void)
{
  push_off();
  struct cpu *c = mycpu();
  struct proc *p = c->proc;
  pop_off();
  return p;
}

int
allocpid()
{
  int pid;
  
  acquire(&pid_lock);
  pid = nextpid;
  nextpid = nextpid + 1;
  release(&pid_lock);

  return pid;
}

pagetable_t
proc_pagetable(struct proc *p)
{
  pagetable_t pagetable;

  // An empty page table.
  pagetable = uvmcreate();
  if(pagetable == 0)
    return 0;

  // map the trapframe page
  // if(mappages(pagetable, P2V(TRAPFRAME), PGSIZE,
  //             (uint64)(p->trapframe), K_DATA) < 0){
  //   uvmfree(pagetable, 0);
  //   return 0;
  // }

  return pagetable;
}

void
proc_freepagetable(pagetable_t pagetable, uint64 sz)
{
  uvmfree(pagetable, sz);
}

// free a proc structure and the data hanging from it,
// including user pages.
// p->lock must be held.
static void
freeproc(struct proc *p)
{
  // if(p->trapframe)
  //   kfree((void*)p->trapframe);
  p->trapframe = 0;
  if(p->pagetable)
    proc_freepagetable(p->pagetable, p->sz);
  p->pagetable = 0;
  p->sz = 0;
  p->pid = 0;
  p->parent = 0;
  p->name[0] = 0;
  p->chan = 0;
  p->killed = 0;
  p->xstate = 0;
  p->state = UNUSED;
}

static struct proc*
allocproc(void)
{
  struct proc *p;

  for(p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if(p->state == UNUSED) {
      goto found;
    } else {
      release(&p->lock);
    }
  }
  return 0;

found:
  p->pid = allocpid();
  p->state = USED;

  // Allocate a trapframe page.
  // if((p->trapframe = (struct trapframe *)kalloc()) == 0){
  //   freeproc(p);
  //   release(&p->lock);
  //   return 0;
  // }

  uint64 sp = p->kstack + PGSIZE;
  sp -= sizeof(struct trapframe);
  p->trapframe = (struct trapframe*)sp;
  memset(p->trapframe, 0, sizeof(struct trapframe));

  // An empty user page table.
  p->pagetable = proc_pagetable(p);
  if(p->pagetable == 0){
    freeproc(p);
    release(&p->lock);
    return 0;
  }

  // Set up new context to start executing at forkret,
  // which returns to user space.
  memset(&p->context, 0, sizeof(p->context));
  p->context.lr = (uint64)forkret;
  p->context.sp = sp;

  return p;
}

// Set up first user process.
void
userinit(void)
{
  struct proc *p;

  p = allocproc();
  initproc = p;

  uvminit(p->pagetable, _binary_initcode_start, PGSIZE);
  
  p->trapframe->elr_el1 = 0;
  p->trapframe->sp_el0 = PGSIZE;
  p->trapframe->spsr_el1 = 0;
  p->trapframe->x30 = 0;

  strncpy(p->name, "initproc", sizeof(p->name));

  printf("Proc[%d] : %s : Pagetable : %p\n", p->pid, p->name, p->pagetable);
  // p->cwd = namei("/");
  p->cwd = 0;
  p->state = RUNNABLE;

  release(&p->lock);
}

// Per-CPU process scheduler.
// Each CPU calls scheduler() after setting itself up.
// Scheduler never returns.  It loops, doing:
//  - choose a process to run.
//  - swtch to start running that process.
//  - eventually that process transfers control
//    via swtch back to the scheduler.
void
scheduler(void)
{
  struct proc *p;
  struct cpu *c = mycpu();

  c->proc = 0;
  for(;;){
    // The most recent process to run may have had interrupts
    // turned off; enable them to avoid a deadlock if all
    // processes are waiting. Then turn them back off
    // to avoid a possible race between an interrupt
    // and wfi.
    intr_on();
    intr_off();

    int found = 0;
    for(p = proc; p < &proc[NPROC]; p++) {
      acquire(&p->lock);
      if(p->state == RUNNABLE) {
        // Switch to chosen process.  It is the process's job
        // to release its lock and then reacquire it
        // before jumping back to us.
        p->state = RUNNING;
        c->proc = p;

        w_ttbr0_el1(V2P((uint64)p->pagetable));
        swtch(&c->context, &p->context);

        // Process is done running for now.
        // It should have changed its p->state before coming back.
        c->proc = 0;
        found = 1;
      }
      release(&p->lock);
    }
    if(found == 0) {
      // nothing to run; stop running on this core until an interrupt.
      // asm volatile("wfi");
      panic("found == 0");
    }
  }
}

// A fork child's very first scheduling by scheduler()
// will swtch to forkret.
void
forkret(void)
{
  // extern char userret[];
  static int first = 1;
  struct proc *p = myproc();

  // Still holding p->lock from scheduler.
  release(&p->lock);

  if (first) {
    // File system initialization must be run in the context of a
    // regular process (e.g., because it calls sleep), and thus cannot
    // be run from main().
    // fsinit(ROOTDEV);

    first = 0;
    // ensure other cores see first=0.
    __sync_synchronize();

    // We can invoke kexec() now that file system is initialized.
    // Put the return value (argc) of kexec into a0.
    // p->trapframe->x0 = kexec("/init", (char *[]){ "/init", 0 });
    p->trapframe->x0 = 0;
    if (p->trapframe->x0 == -1) {
      panic("exec");
    }
  }

  usertrapret((uint64)p->trapframe);
  // return to user space, mimicing usertrap()'s return.
  // prepare_return();
  // uint64 satp = MAKE_SATP(p->pagetable);
  // uint64 trampoline_userret = TRAMPOLINE + (userret - trampoline);
  // ((void (*)(uint64))trampoline_userret)(satp);
}

