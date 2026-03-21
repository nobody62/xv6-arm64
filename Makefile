K=kernel
U=user

OBJS = \
  $K/entry.o \
  $K/start.o \
  $K/console.o \
  $K/printf.o \
  $K/uart.o \
  $K/early_uart.o \
  $K/test_uart.o \
  $K/kalloc.o \
  $K/spinlock.o \
  $K/string.o \
  $K/main.o \
  $K/proc.o \
  $K/vm.o \
  $K/trap.o \
  $K/swtch.o \
  $K/vector.o \
  $K/initcode.o

TOOLPREFIX = aarch64-linux-gnu-

QEMU = qemu-system-aarch64
MIN_QEMU_VERSION = 7.2

CC = $(TOOLPREFIX)gcc
AS = $(TOOLPREFIX)gas
LD = $(TOOLPREFIX)ld
OBJCOPY = $(TOOLPREFIX)objcopy
OBJDUMP = $(TOOLPREFIX)objdump

# ARM64 相关的编译选项
CFLAGS = -Wall -Werror -O0 -fno-omit-frame-pointer -ggdb -gdwarf-2
CFLAGS += -march=armv8-a      # 指定 ARMv8-A 架构
CFLAGS += -MD
CFLAGS += -ffreestanding
CFLAGS += -fno-common -nostdlib
CFLAGS += -I.
CFLAGS += -fno-stack-protector

# Disable PIE when possible (for Ubuntu 16.10 toolchain)
CFLAGS += -fno-pie -no-pie

CFLAGS += -mno-outline-atomics
CFLAGS += -mgeneral-regs-only	# for printf

LDFLAGS = -z max-page-size=4096

$K/kernel: $(OBJS) $K/kernel.ld
	$(LD) $(LDFLAGS) -T $K/kernel.ld -o $K/kernel $(OBJS) 
	$(OBJDUMP) -S $K/kernel > $K/kernel.asm
	$(OBJDUMP) -t $K/kernel | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $K/kernel.sym

$K/%.o: $K/%.S
	$(CC) -march=armv8-a -g -c -o $@ $<

# 1. 直接编译成 .o（包含机器码，但也有 ELF 头）
$K/initcode.o_raw: $K/initcode.S
	$(CC) -march=armv8-a -c $K/initcode.S -o $K/initcode.o_raw

# 2. 绕过 ld，直接用 objcopy 把 .text 段（那12字节）抠出来
$K/initcode: $K/initcode.o_raw
	$(OBJCOPY) -S -O binary -j .text $K/initcode.o_raw $K/initcode

# 3. 包装回内核可见的 .o
$K/initcode.o: $K/initcode
	cd $K && $(OBJCOPY) -I binary -O elf64-littleaarch64 -B aarch64 initcode initcode.o
# Prevent deletion of intermediate files, e.g. cat.o, after first build, so
# that disk image changes after first build are persistent until clean.  More
# details:
# http://www.gnu.org/software/make/manual/html_node/Chained-Rules.html
.PRECIOUS: %.o

-include kernel/*.d user/*.d

clean: 
	rm -f *.tex *.dvi *.idx *.aux *.log *.ind *.ilg \
	*/*.o */*.d */*.asm */*.sym */initcode */initcode.o* \
	$K/kernel fs.img \
	mkfs/mkfs .gdbinit \
        $U/usys.S \
	$(UPROGS)

# try to generate a unique GDB port
GDBPORT = $(shell expr `id -u` % 5000 + 25000)
# QEMU's gdb stub command line changed in 0.11
QEMUGDB = $(shell if $(QEMU) -help | grep -q '^-gdb'; \
	then echo "-gdb tcp::$(GDBPORT)"; \
	else echo "-s -p $(GDBPORT)"; fi)
ifndef CPUS
CPUS := 1
endif

QEMUOPTS = -machine virt -cpu cortex-a57 -machine type=virt -nographic -smp 1 -m 128M -kernel $K/kernel
# QEMUOPTS += -serial stdio
# -device loader,file=kernel/kernel,addr=0x40000000 -serial stdio
qemu: $K/kernel 
	$(QEMU) $(QEMUOPTS)

.gdbinit: .gdbinit.tmpl-arm
	sed "s/:1234/:$(GDBPORT)/" < $^ > $@

qemu-gdb: $K/kernel .gdbinit
	@echo "*** Now run 'gdb' in another window." 1>&2
	$(QEMU) $(QEMUOPTS) -S $(QEMUGDB)

print-gdbport:
	@echo $(GDBPORT)
