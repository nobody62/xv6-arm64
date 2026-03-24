# xv6-arm64

This project is a complete port of the classic teaching operating system **[xv6](https://github.com/mit-pdos/xv6-riscv)** from the RISC-V architecture to the **ARM64 (AArch64)** architecture.

**[中文介绍](README-zh.md)** 

## Memory Management

- **Dual Address Spaces**: Leverages AArch64-specific `TTBR0_EL1` (User-space) and `TTBR1_EL1` (Kernel-space) to isolate address spaces. The kernel space uses a 39-bit address width, with the address range narrowed via `TCR_EL1` configuration. User-space virtual addresses have the upper 25 bits as all 0s, while kernel-space addresses have them as all 1s. The MMU selects the corresponding translation table based on the **MSB** (Most Significant Bit) of the virtual address.
- **Startup Transition Logic**: Since the kernel executes in high-address space, a temporary **Identity Mapping** via `TTBR0` is implemented during the early boot stage to facilitate a smooth physical-to-virtual transition. Once the "Leap of Faith" (PC/SP transition) is complete, the low-memory mapping is unmapped.
- **Address Translation Macros**: Encapsulates `P2V` and `V2P` static offset macros. By utilizing AArch64's sign-extension properties, O(1) complexity for virtual address seeking is achieved.

## Exception Handling

- **Transparent Context Switching**: Since page table switching is no longer required during system calls, this project discards the `Trampoline` mechanism. Upon an exception, the CPU branches directly to the exception vector address stored in the `VBAR_EL1` register.
- **Stack Frame Optimization**: Replaces the fixed-mapped `Trapframe` with a dynamic approach, saving the user context directly onto the **top of the kernel stack** for easier manipulation and improved memory efficiency.
- **Unified Exception Dispatcher**: By eliminating the need for manual SP and page table switching, the project unifies user-mode and kernel-mode exception handling (retaining the `usertrap` naming convention). The exception source (User vs. Kernel) is dynamically determined by inspecting the `SPSR_EL1` register.

## Miscellaneous

- **GICv2 Integration**: Implements interrupt management using the ARM **GICv2** (Generic Interrupt Controller) framework.
- **PL011 UART**: Adapted the UART driver to **PL011**, as QEMU's default bus device for ARM64 is PL011 (replacing the 16550a used in RISC-V).
- **PSCI Multi-core Boot**: Since ARM64 secondary cores are powered off by default, the kernel utilizes **HVC** (Hypervisor Calls) to trigger **PSCI** (Power State Coordination Interface) calls to wake up secondary CPUs.

## TODO

- [ ] MMU & Cache Optimization (Write-back policies, Shareability attributes).
- [ ] FPU/SIMD Support (CPACR_EL1 configuration and lazy switching).