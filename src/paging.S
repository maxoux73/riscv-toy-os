.globl vm_enable
.globl vm_flush_tlb
.type vm_enable, @function
.type vm_flush_tlb, @function

vm_enable:
	sfence.vma x0, x0
	csrw satp, a0
	sfence.vma x0, x0
	csrr a0, satp
	ret

vm_flush_tlb:
	sfence.vma x0, x0
	ret
