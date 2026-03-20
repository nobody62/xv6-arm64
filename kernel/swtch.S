# Context switch
#
#   void swtch(struct context *old, struct context *new);
# 
# Save current registers in old. Load from new.	


.globl swtch
swtch:
        mov x2, sp
        stp x30, x2,  [x0], #16
        stp x19, x20, [x0], #16
        stp x21, x22, [x0], #16
        stp x23, x24, [x0], #16
        stp x25, x26, [x0], #16
        stp x27, x28, [x0], #16
        str x29, [x0]

        ldp x30, x2, [x1], #16  
        mov sp, x2      
        ldp x19, x20, [x1], #16
        ldp x21, x22, [x1], #16
        ldp x23, x24, [x1], #16
        ldp x25, x26, [x1], #16
        ldp x27, x28, [x1], #16
        ldr x29, [x1]

        ret

	
