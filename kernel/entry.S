        # qemu -kernel loads the kernel at 0x80000000
        # and causes each hart (i.e. CPU) to jump there.
        # kernel.ld causes the following code to
        # be placed at 0x80000000.
.section .text
.global _entry
_entry:
        adrp x0, stack0
        add x0, x0, :lo12:stack0
        
        mov x1, #4096
        mrs x2, mpidr_el1
        and x2, x2, #0xff
        add x2, x2, #1
        mul x1, x1, x2
        add x0, x0, x1
        mov sp, x0
        bl start
spin:
        b spin
