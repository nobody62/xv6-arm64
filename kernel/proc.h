// Saved registers for kernel context switches.
struct context {
  uint64 lr;
  uint64 sp;

  // callee-saved
  uint64 x19;
  uint64 x20;
  uint64 x21;
  uint64 x22;
  uint64 x23;
  uint64 x24;
  uint64 x25;
  uint64 x26;
  uint64 x27;
  uint64 x28;
  uint64 x29; // FP
};

// Per-CPU state.
struct cpu {
  struct proc *proc;          // The process running on this cpu, or null.
  struct context context;     // swtch() here to enter scheduler().
  int noff;                   // Depth of push_off() nesting.
  int intena;                 // Were interrupts enabled before push_off()?
};

extern struct cpu cpus[NCPU];

// per-process data for the trap handling code in trampoline.S.
// sits in a page by itself just under the trampoline page in the
// user page table. not specially mapped in the kernel page table.
// uservec in trampoline.S saves user registers in the trapframe,
// then initializes registers from the trapframe's
// kernel_sp, kernel_hartid, kernel_satp, and jumps to kernel_trap.
// usertrapret() and userret in trampoline.S set up
// the trapframe's kernel_*, restore user registers from the
// trapframe, switch to the user page table, and enter user space.
// the trapframe includes callee-saved user registers like s0-s11 because the
// return-to-user path via usertrapret() doesn't return through
// the entire kernel call stack.
struct trapframe {
            uint64 xzr;
  /*   0 */ uint64 tpidr_el0;
  /*   8 */ uint64 sp_el0;
  /*  16 */ uint64 spsr_el1;
  /*  24 */ uint64 elr_el1;           // saved user program counter
  /*  32 */ uint64 x0;
  /*  40 */ uint64 x1;
  /*  48 */ uint64 x2;
  /*  56 */ uint64 x3;
  /*  64 */ uint64 x4;
  /*  72 */ uint64 x5;
  /*  80 */ uint64 x6;
  /*  88 */ uint64 x7;
  /*  96 */ uint64 x8;
  /* 104 */ uint64 x9;
  /* 112 */ uint64 x10;
  /* 120 */ uint64 x11;
  /* 128 */ uint64 x12;
  /* 136 */ uint64 x13;
  /* 144 */ uint64 x14;
  /* 152 */ uint64 x15;
  /* 160 */ uint64 x16;
  /* 168 */ uint64 x17;
  /* 176 */ uint64 x18;
  /* 184 */ uint64 x19;
  /* 192 */ uint64 x20;
  /* 200 */ uint64 x21;
  /* 208 */ uint64 x22;
  /* 216 */ uint64 x23;
  /* 224 */ uint64 x24;
  /* 232 */ uint64 x25;
  /* 240 */ uint64 x26;
  /* 248 */ uint64 x27;
  /* 256 */ uint64 x28;
  /* 264 */ uint64 x29;
  /* 272 */ uint64 x30;
  // /* 280 */ uint64 t6;
};

enum procstate { UNUSED, USED, SLEEPING, RUNNABLE, RUNNING, ZOMBIE };

// Per-process state
struct proc {
  struct spinlock lock;

  // p->lock must be held when using these:
  enum procstate state;        // Process state
  void *chan;                  // If non-zero, sleeping on chan
  int killed;                  // If non-zero, have been killed
  int xstate;                  // Exit status to be returned to parent's wait
  int pid;                     // Process ID

  // wait_lock must be held when using this:
  struct proc *parent;         // Parent process

  // these are private to the process, so p->lock need not be held.
  uint64 kstack;               // Virtual address of kernel stack
  uint64 sz;                   // Size of process memory (bytes)
  pagetable_t pagetable;       // User page table
  struct trapframe *trapframe; // data page for trampoline.S
  struct context context;      // swtch() here to run process
  struct file *ofile[NOFILE];  // Open files
  struct inode *cwd;           // Current directory
  char name[16];               // Process name (debugging)
};
