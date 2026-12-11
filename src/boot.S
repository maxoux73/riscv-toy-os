.section .text.boot
.globl _start
.type _start, @function

_start:
	csrw sscratch, zero
	la sp, __boot_stack_top
	la t0, __bss_start
        la t1, __bss_end

.Lclear_bss:
	bgeu t0, t1, .Lbss_done
	sb zero, 0(t0)
	addi t0, t0, 1
	j .Lclear_bss


.Lbss_done:
	la t0, trap_entry
	csrw stvec, t0
	call kernel_main

.Lhang:
	j .Lhang
