#include <stddef.h>
#include "page.h"
#include "vm.h"

void uart_putc(const char c);
void uart_put(const char *s);
void uart_puthex(const unsigned long value);
unsigned long timer_now(void);
long timer_set(unsigned long deadline);
void timer_enable(void);

typedef struct trap_frame {
	unsigned long x[32];
	unsigned long sepc;
	unsigned long sstatus;
	unsigned long scause;
	unsigned long stval;
} trap_frame_t;

_Static_assert(sizeof(struct trap_frame) == 288,
               "unexpected trap-frame size");

static volatile int flag = 0;
static pte_t *root = NULL;

#if VM_MAP_SELF_TEST
static void test_map_range(void)
{
	pte_t*root = (pte_t *) page_alloc();

	if (!root)
	{
		uart_put("error: L2 root table allocation failed\n");
		return;
	}

	int ret = map_identity_range(root, 0x80200000, 0x80202000, PTE_R | PTE_A);

	if (ret)
	{
		map_error_printf(ret);
		return;
	}

        pte_t *addr = (pte_t *)((root[2] >> 10) << 12);
        addr = (pte_t *)((addr[1] >> 10) << 12);

	if ((((addr[0] >> 10) << 12) != 0x80200000) || ((addr[0] & 0x3ff) != (PTE_R | PTE_A | PTE_V)))
	{
		uart_put("error: unexpected mapping; not 0x80200000\n");
	}
	else
	{
		uart_put("success: expected mapping 0x80200000\n");
	}


	if ((((addr[1] >> 10) << 12) != 0x80201000) || ((addr[1] & 0x3ff) != (PTE_R | PTE_A | PTE_V)))
	{
		uart_put("error: unexpected mapping; not 0x80201000\n");
	}
	else
	{
		uart_put("success: expected mapping 0x80201000\n");
	}

	if (addr[2] != 0)
	{
		uart_put("error: more than 2 pages mapped\n");
	}
	else
	{
		uart_put("success: only 2 pages mapped\n");
	}

	ret = map_identity_range(root, 0x80201000, 0x80203000, PTE_R | PTE_A);

	if (ret == VM_ERR_MAPPING_CONFLICT)
	{
		uart_put("success: mapping returned VM_ERR_MAPPING_CONFLICT\n");
	}
	else
	{
		uart_put("error: mapping returned an error different from VM_ERR_MAPPING_CONFLICT\n");
	}

        addr = (pte_t *)((root[2] >> 10) << 12);
        addr = (pte_t *)((addr[1] >> 10) << 12);

	if ((((addr[0] >> 10) << 12) != 0x80200000) || ((addr[0] & 0x3ff) != (PTE_R | PTE_A | PTE_V)))
	{
		uart_put("error: unexpected mapping; not 0x80200000\n");
	}
	else
	{
		uart_put("success: expected mapping 0x80200000\n");
	}


	if ((((addr[1] >> 10) << 12) != 0x80201000) || ((addr[1] & 0x3ff) != (PTE_R | PTE_A | PTE_V)))
	{
		uart_put("error: unexpected mapping; not 0x80201000\n");
	}
	else
	{
		uart_put("success: expected mapping 0x80201000\n");
	}

	if (addr[2] != 0)
	{
		uart_put("error: more than 2 pages mapped\n");
	}
	else
	{
		uart_put("success: only 2 pages mapped\n");
	}

	ret = map_identity_range(root, 0x80202000, 0x80202000, PTE_R | PTE_A);

	if (!ret)
	{
		uart_put("success: empty ranged mapping returnd 0\n");
	}
	else
	{
		uart_put("error: empty ranged mapping failed\n");
	}

        addr = (pte_t *)((root[2] >> 10) << 12);
        addr = (pte_t *)((addr[1] >> 10) << 12);

	if ((((addr[0] >> 10) << 12) != 0x80200000) || ((addr[0] & 0x3ff) != (PTE_R | PTE_A | PTE_V)))
	{
		uart_put("error: unexpected mapping; not 0x80200000\n");
	}
	else
	{
		uart_put("success: expected mapping 0x80200000\n");
	}


	if ((((addr[1] >> 10) << 12) != 0x80201000) || ((addr[1] & 0x3ff) != (PTE_R | PTE_A | PTE_V)))
	{
		uart_put("error: unexpected mapping; not 0x80201000\n");
	}
	else
	{
		uart_put("success: expected mapping 0x80201000\n");
	}

	if (addr[2] != 0)
	{
		uart_put("error: more than 2 pages mapped\n");
	}
	else
	{
		uart_put("success: only 2 pages mapped\n");
	}
}

static void test_map_page(void)
{
	pte_t *root = (pte_t *)page_alloc();

	if (!root)
	{
		uart_put("error: L2 root table allocation failed\n");
		return;
	}

	uintptr_t pa = (uintptr_t)page_alloc();

	if (!pa)
	{
		uart_put("error: PA allocation failed\n");
		return;
	}

	int ret = map_page(root, 0x00400000, pa, PTE_R | PTE_W | PTE_A | PTE_D);

	if (ret)
	{
		map_error_printf(ret);
		return;
	}

	uart_put("root addr ");
	uart_puthex((unsigned long)root);
	uart_putc('\n');
	uart_put("data-page addr ");
	uart_puthex((unsigned long)pa);
	uart_putc('\n');
	uart_put("map_page() returned value ");
	uart_puthex((unsigned long)ret);
	uart_put("\nFirst allocation: \n");
	uart_put("root[0] (L2[0]) ");
	uart_puthex((unsigned long)root[0]);
	uart_putc('\n');
	pte_t *addr = (pte_t *)((root[0] >> 10) << 12);
	uart_put("L1[2] ");
	uart_puthex((unsigned long)addr[2]);
	uart_putc('\n');
	addr = (pte_t *)((addr[2] >> 10) << 12);
	uart_put("L0[0] ");
	uart_puthex((unsigned long)addr[0]);
	uart_put("\nSecond allocation: \n");

	pa = (uintptr_t)page_alloc();

	if (!pa)
	{
		uart_put("error: PA allocation failed\n");
		return;
	}

	ret = map_page(root, 0x00401000, pa, PTE_R | PTE_W | PTE_A | PTE_D);

	if (ret)
	{
		map_error_printf(ret);
		return;
	}

	uart_put("second data-page addr ");
	uart_puthex((unsigned long)pa);
	uart_putc('\n');
	uart_put("root[0] (L2[0]) ");
	uart_puthex((unsigned long)root[0]);
	uart_putc('\n');
	addr = (pte_t *)((root[0] >> 10) << 12);
	uart_put("L1[2] ");
	uart_puthex((unsigned long)addr[2]);
	uart_putc('\n');
	addr = (pte_t *)((addr[2] >> 10) << 12);
	uart_put("L0[0] ");
	uart_puthex((unsigned long)addr[0]);
	uart_putc('\n');
	uart_put("L0[1] ");
	uart_puthex((unsigned long)addr[1]);
	uart_putc('\n');

	pte_t saved_L0i0 = addr[0];
	pte_t saved_L0i1 = addr[1];
	ret = map_page(root, 0x00400000, pa, PTE_R | PTE_W | PTE_A | PTE_D);

	switch(ret)
	{
		case VM_ERR_MISALIGNED:
			uart_put("error: VM_ERR_MISALIGNED\n");
			return;
		case VM_ERR_INVALID_ADDRESS:
			uart_put("error: VM_ERR_INVALID_ADDRESS\n");
			return;
		case VM_ERR_INVALID_FLAGS:
			uart_put("error: VM_ERR_INVALID_FLAGS\n");
			return;
		case VM_ERR_OUT_OF_MEM:
			uart_put("error: VM_ERR_OUT_OF_MEM\n");
			return;
		case VM_ERR_MAPPING_CONFLICT:
			if ((addr[0] == saved_L0i0) && (addr[1] == saved_L0i1))
			{
				uart_put("success: duplicate mapping rejected; both entries preserved\n");
			}
			else
			{
				uart_put("error: an existing L0 entry was replaced\n");
			}
			break;
		default:
			uart_put("error: map_page returned successfully on an already mapped VA\n");
			break;
	}

	ret = map_page(root, 0x00402001, pa, PTE_R | PTE_W | PTE_A | PTE_D);
	if (ret == VM_ERR_MISALIGNED)
	{
		uart_put("success: unaligned VA rejected\n");
	}
	else
	{
		uart_put("error: unaligned VA test accepted\n");
	}

	ret = map_page(root, 0x00402000, pa + 1, PTE_R | PTE_W | PTE_A | PTE_D);
	if (ret == VM_ERR_MISALIGNED)
	{
		uart_put("success: unaligned PA rejected\n");
	}
	else
	{
		uart_put("error: unaligned PA test failed\n");
	}

	ret = map_page(root, 0x00402000, pa, PTE_W | PTE_X | PTE_A | PTE_D);
	if (ret == VM_ERR_INVALID_FLAGS)
	{
		uart_put("success: (flags & PTE_W) && !(flags & PTE_R) rejected\n");
	}
	else
	{
		uart_put("error: test (flags & PTE_W) && !(flags & PTE_R) failed\n");
	}

	ret = map_page(root, 0x00402000, pa, PTE_A | PTE_D);
	if (ret == VM_ERR_INVALID_FLAGS)
	{
		uart_put("success: !(flags & PTE_R) && !(flags & PTE_X) rejected\n");
	}
	else
	{
		uart_put("error: test !(flags & PTE_R) && !(flags & PTE_X) failed\n");
	}

	ret = map_page(root, 0x00402000, pa, PTE_R | PTE_W | PTE_A | PTE_D | (1UL << 10));
	if (ret == VM_ERR_INVALID_FLAGS)
	{
		uart_put("success: flags & ~0xFFUL rejected\n");
	}
	else
	{
		uart_put("error: flags & ~0xFFUL test failed\n");
	}

	ret = map_page(root, 0x0000004000000000, pa, PTE_R | PTE_W | PTE_A | PTE_D);
	if (ret == VM_ERR_INVALID_ADDRESS)
	{
		uart_put("success: noncanonical VA rejected\n");
	}
	else
	{
		uart_put("error: noncanonical VA test failed\n");
	}

	ret = map_page(root, 0x00402000, 0x0100000000000000, PTE_R | PTE_W | PTE_A | PTE_D);
	if (ret == VM_ERR_INVALID_ADDRESS)
	{
		uart_put("success: 0x0100000000000000 PA rejected\n");
	}
	else
	{
		uart_put("error: 0x0100000000000000 PA test failed\n");
	}

	if ((addr[0] == saved_L0i0) && (addr[1] == saved_L0i1))
	{
		uart_put("success: existing PTE preserved\n");
	}
	else
	{
		uart_put("error: invalid map_page call affected existing PTE\n");
	}
	
	ret = 0;
	int entry_count = PAGE_SIZE / sizeof(pte_t);

	for (int i = 2; i < entry_count; i++)
	{
		if (addr[i] != 0)
		{
			uart_put("error: L0 at index ");
			uart_puthex((unsigned long) i);
			uart_put("is not NULL\n");
			ret++;
		}
	}

	if (!ret)
	{
		uart_put("success: no unwanted mapping created\n");
	}
}
#endif

#if PAGE_CLEAR_SELF_TEST
static void test_page_is_cleared(const void *limit)
{
	unsigned long page = 0;
	unsigned long saved_page;
	uint64_t *entry = 0;

	page = (unsigned long) page_alloc();
	if (!page)
	{
		uart_put("first allocation failed\n");
		return;
	}
	saved_page = page;
	entry = (uint64_t *)page;
	for (unsigned long l = 0; l < PAGE_SIZE/sizeof(*entry); l++)
	{
		*(entry++) = 42;
	}
	page_allocator_init(limit);
	page = (unsigned long) page_alloc();
	if (!page)
	{
	        uart_put("second allocation failed\n");
                return;
	}
	if (page == saved_page)
	{
		int err = 0;
		entry = (uint64_t *)page;
		for (unsigned long l = 0; l < PAGE_SIZE/sizeof(*entry); l++)
		{
			if (*(entry++) != 0)
			{
				err = 1;
				break;
			}
		}
		if (err)
		{
			uart_put("error: page is not cleared\n");
		}
		else
		{
			uart_put("success: page is cleared\n");
		}
	}
	else
	{
		uart_put("allocator reset failed, the second allocated page was not the same as the first\n");
	}
}
#endif

#if PAGE_ALLOCATOR_SELF_TEST
static void test_exhaust_all_physical_pages(void)
{
	unsigned long page = 0;
	unsigned long last_page = 0;

	unsigned long successful_allocations = 0;
	while (1)
	{
		page = (unsigned long) page_alloc();

		if (page)
		{
			last_page = page;
			successful_allocations++;
		}
		else
		{
			break;
		}
	}
	uart_put("last allocated physical pages address ");
	uart_puthex(last_page);
	uart_putc('\n');
	uart_put("total number of allocated physical pages ");
	uart_puthex(successful_allocations);
	uart_putc('\n');

	//check next allocations are still null
	page = (unsigned long) page_alloc();
	if (page)
	{
		uart_put("error: physical page allocation succeeded after ENOMEM reached\n");
	}
	else
	{
		uart_put("success: physical page allocation failed after ENOMEM reached\n");
	}
	page = (unsigned long) page_alloc();
        if (page)
        {
                uart_put("error: physical page allocation succeeded after ENOMEM reached\n");
        }
        else
        {
                uart_put("success: physical page allocation failed after ENOMEM reached\n");
        }

	while (1);
}
#endif

void trap_handler(trap_frame_t *trap_frame)
{
        uart_put("cause = ");
        uart_puthex(trap_frame->scause);
        uart_putc('\n');
        uart_put("sepc = ");
        uart_puthex(trap_frame->sepc);         
        uart_putc('\n');
        uart_put("stval = ");
        uart_puthex(trap_frame->stval);
        uart_putc('\n');

	//interrupt flag = bit 63
	if ((trap_frame->scause >> 63) == 1)
	{
		if ((trap_frame->scause & ~(1UL << 63)) == 5)
		{
			static unsigned long tick = 0;
			long ret = 0;
	        	unsigned long deadline = timer_now() + 10000000UL;
        		ret = timer_set(deadline);
			if (ret != 0)
			{
				uart_put("timer_set error, ret = ");
				uart_puthex(ret);
				uart_putc('\n');
				while (1);
			}
			uart_put("tick ");
			uart_puthex(++tick);
			uart_putc('\n');
        		uart_put("timer is armed\n");
		}
		else
		{
			// not supported
			uart_put("unsupported, interrupt bit set and cause != 5\n");
			while (1);
		}
	}
	else //interrupt bit is 0 (not set)
	{
		if (trap_frame->scause == 3)
		{
			const unsigned short instr = *((const unsigned short *)trap_frame->sepc);

			if ((instr & 0b11) != 0b11)
			{
				//16 bits instruction
				trap_frame->sepc += 2;
			}
			else
			{
				//at least 32 bits instruction
				trap_frame->sepc += 4;
			}
		}
		else if ((trap_frame->scause == 15) && (trap_frame->stval == 0x00400000) && flag)
		{
			flag = 0;
			int ret = vm_protect_page(root, trap_frame->stval, PTE_R | PTE_W);

			if (ret)
			{
				map_error_printf(ret);
				while(1);
			}

			uart_put("page fault recovery succeded\n");
		}
		else
		{
			//not supported
			uart_put("unsupported, interrupt bit not set and cause != 3\n");
			while (1);
		}	
	}
}

void kernel_main(unsigned long hart_id, const void *device_tree)
{
	(void)hart_id;

	long ret = 0;

	uart_put("ebreak\n");

	__asm__ volatile ("ebreak");

	uart_put("returned from ebreak\n");

	page_allocator_init(device_tree);

#if PAGE_CLEAR_SELF_TEST
	test_page_is_cleared(device_tree);
#endif

#if PAGE_ALLOCATOR_SELF_TEST
	test_exhaust_all_physical_pages();
#endif

#if VM_MAP_SELF_TEST
	test_map_page();
	test_map_range();
#endif
	
	root = (pte_t *)page_alloc();

	if (!root)
	{
		uart_put("root page table allocation failed\n");
		while (1);
	}

	ret = (long) map_kernel_image(root);

	if (ret)
	{
		map_error_printf(ret);
		while(1);
	}

	uart_put("kernel-imnage mappings were successfully built\n");

	ret = (long) map_kernel_runtime(root, (const uintptr_t)device_tree);

	if (ret)
	{
		map_error_printf(ret);
		while(1);
	}

	uart_put("kernel-runtime mappings were successfully built\n");

	uint64_t satp = (8UL << 60) /* MODE */| ((uint64_t)root >> 12) /* root PPN */;

	uart_put("satp register requested value ");
	uart_puthex((unsigned long)satp);
	uart_putc('\n');

	uart_put("root PT address ");
	uart_puthex((unsigned long)root);
	uart_putc('\n');

	unsigned long page = (unsigned long)page_alloc();	

	if (!page)
	{
		uart_put("error: page_alloc failed\n");
		while(1);
	}

	ret = (long)map_page(root, 0x00400000, (uintptr_t)page, PTE_R | PTE_A | PTE_D);

	if (ret)
	{
		map_error_printf(ret);
		while(1);
	}

	uint64_t ret_satp = vm_enable(satp);

	if (satp != ret_satp)
	{
		uart_put("error: requested satp and returned satp differ\n");
		while(1);
	}

	uart_put("Sv39 enabled\n");

	volatile uint64_t *test_pa = (volatile uint64_t *)page;
	volatile uint64_t *test_va = (volatile uint64_t *)0x00400000;
	*test_pa = 42;
	uart_put("read value from alias ");
	uart_puthex((unsigned long)*test_va);
	uart_putc('\n');
	ret = (long)vm_protect_page(root, 0x00400128, PTE_R | PTE_W);
	if (ret)
	{
		map_error_printf(ret);
		while(1);
	}
	*test_va = 12345;
	if (*test_pa == 12345)
	{
		uart_put("read value from identity-mapped pointer ");
		uart_puthex((unsigned long)*test_pa);
		uart_putc('\n');
	}
	else
	{
		uart_put("error: read value from identity-mapped pointer != 12345: ");
		uart_puthex((unsigned long)*test_pa);
		uart_putc('\n');
		while(1);
	}
	ret = (long)vm_protect_page(root, 0x00400000, PTE_R);
	if (ret)
	{
		map_error_printf(ret);
		while(1);
	}
	uart_put("attempting to write on VA address without write permission\n");
	flag = 1;
	*test_va = 84756;
	if (*test_pa == 84756 && flag == 0)
	{
		uart_put("read value from identity-mapped pointer ");
		uart_puthex((unsigned long)*test_pa);
		uart_putc('\n');
	}
	else
	{
		uart_put("error: read value from identity-mapped pointer != 84756: ");
		uart_puthex((unsigned long)*test_pa);
		uart_put(" or flag not clear: ");
		uart_puthex(flag);
		uart_putc('\n');
		while(1);
	}

	unsigned long deadline = timer_now() + 10000000UL;
	ret = timer_set(deadline);
	if (ret != 0)
	{
		uart_put("timer_set error, ret = ");
		uart_puthex(ret);
		uart_putc('\n');
		while (1);
	}
	timer_enable(); // only call it here, after the handler sret does reset the registers
	uart_put("timer is armed\n");
	while (1)
	{
		__asm__ volatile ("wfi");
	}
}

