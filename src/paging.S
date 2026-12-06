.globl vm_enable
.type vm_enable, @function

vm_enable:
	sfence.vma x0, x0
	csrw satp, a0
	sfence.vma x0, x0
	csrr a0, satp
	ret

