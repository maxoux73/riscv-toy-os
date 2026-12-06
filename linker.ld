OUTPUT_ARCH(riscv)
ENTRY(_start)

SECTIONS {
	. = 0x80200000;

	__text_start = .;
	.text : {
		*(.text.boot)
    		*(.text)
    		*(.text.*)
	}
	. = ALIGN(4096);
	__text_end = .;

	__rodata_start = .;
	.rodata : {
    		*(.rodata)
    		*(.rodata.*)
	}
	. = ALIGN(4096);
	__rodata_end = .;

	__data_start = .;
	.data : {
    		*(.data)
   		*(.data.*)
	}
	. = ALIGN(4096);

	.bss (NOLOAD) : {
		__bss_start = .;
    		*(.bss)  
   		*(.bss.*)
		*(COMMON)
		__bss_end = .;
	}

	. = ALIGN(16);
	.stack (NOLOAD) : {
		__boot_stack_bottom = .;
		. += 16K;
		__boot_stack_top = .;
	}

	. = ALIGN(4096);
	__kernel_end = .;
}
