#include <stddef.h>
#include "uart.h"
#include "vm.h"

extern char __text_start[];
extern char __text_end[];
extern char __rodata_start[];
extern char __rodata_end[];
extern char __data_start[];
extern char __kernel_end[];

/* get index in L0/L1/L2 PT so level is between 0 and 2 */
static unsigned int vpn_index(uintptr_t virtual_address, unsigned int level)
{
	unsigned int shift = PAGE_OFFSET_BITS + level * VPN_BIT_SIZE;
	return (virtual_address >> shift) & 0x1ff;
}

/* PTE with no flags */
static pte_t pa_to_pte(uintptr_t physical_address)
{
	return (pte_t)((physical_address >> PAGE_OFFSET_BITS) << PTE_PPN_SHIFT);
}

/* 4KiB aligned PA from PTE */
static uintptr_t pte_to_pa(pte_t entry)
{
	uintptr_t pa = (uintptr_t)(entry >> PTE_PPN_SHIFT);
	pa &= (UINT64_C(1) << PPN_BIT_SIZE) - 1; // pa & (2^N - 1) where N is PTN_BIT_SIZE
	return pa << PAGE_OFFSET_BITS;
}

static pte_t *get_pte_from_va(pte_t *root, uintptr_t virtual_address);

void map_error_printf(int err)
{
	switch(err)
	{
		case VM_ERR_MISALIGNED:
			uart_put("error: VM_ERR_MISALIGNED\n");
			break;
		case VM_ERR_INVALID_ADDRESS:
			uart_put("error: VM_ERR_INVALID_ADDRESS\n");
			break;
		case VM_ERR_INVALID_FLAGS:
			uart_put("error: VM_ERR_INVALID_FLAGS\n");
			break;
		case VM_ERR_OUT_OF_MEM:
			uart_put("error: VM_ERR_OUT_OF_MEM\n");
			break;
		case VM_ERR_MAPPING_CONFLICT:
			uart_put("error: VM_ERR_MAPPING_CONFLICT\n");
			break;
		default:
			break;
	}
}

int map_page(
	pte_t *root,
    	uintptr_t virtual_address,
    	uintptr_t physical_address,
	uint64_t flags)
{
	if (!(IS_PAGE_ALIGNED(virtual_address)) || !(IS_PAGE_ALIGNED(physical_address)))
	{
		return VM_ERR_MISALIGNED;
	}

	if (physical_address >> (PPN_BIT_SIZE + PAGE_OFFSET_BITS))
	{
		return VM_ERR_INVALID_ADDRESS;
	}

	if (!GET_BIT(virtual_address, 38UL) && (virtual_address >> 39UL))
	{
		return VM_ERR_INVALID_ADDRESS;	
	}

	if (GET_BIT(virtual_address, 38UL) && ((virtual_address >> 39UL) != ((1UL << 25) - 1)))
	{
		return VM_ERR_INVALID_ADDRESS;
	}

	if ((flags & PTE_W) && !(flags & PTE_R))
	{
		return VM_ERR_INVALID_FLAGS;
	}

	if (!(flags & PTE_R) && !(flags & PTE_X))
	{
		return VM_ERR_INVALID_FLAGS;
	}

	if (flags & ~0xFFUL)
	{
		return VM_ERR_INVALID_FLAGS;
	}

	pte_t *entry = NULL;

	for (uint8_t lvl = PT_LVL_2; lvl >= PT_LVL_1; lvl--)
	{
		entry = &root[vpn_index(virtual_address, lvl)];

		if ((*entry & PTE_V) == 0)
		{
			uintptr_t page = (uintptr_t)page_alloc();
			if (page)
			{
				*entry = pa_to_pte(page) | PTE_V;
			}
			else
			{
				return VM_ERR_OUT_OF_MEM;
			}
		}
		else
		{
			pte_t mask = PTE_R | PTE_W | PTE_X;
			if (*entry & mask)
			{
				return VM_ERR_MAPPING_CONFLICT;
			}
		}

		root = (pte_t *)(pte_to_pa(*entry));
		entry = &root[vpn_index(virtual_address, lvl - 1)];
	}

	if ((*entry & PTE_V) == 0)
	{
		*entry = pa_to_pte(physical_address) | PTE_V | flags;
	}
	else
	{
		return VM_ERR_MAPPING_CONFLICT;
	}
	
	return 0;
}

int map_identity_range(
	pte_t *root,
	uintptr_t start,
	uintptr_t end,
	uint64_t flags)
{
	if (!(IS_PAGE_ALIGNED(start)) || !(IS_PAGE_ALIGNED(end)))
	{
		return VM_ERR_MISALIGNED;
	}

	if (start > end)
	{
		return VM_ERR_INVALID_ADDRESS;
	}
	
	int ret = 0;

	while (start < end)
	{
		ret = map_page(root, start, start, flags);

		if (ret)
		{
			return ret;
		}

		start += PAGE_SIZE;
	}

	return 0;
}

int map_kernel_image(pte_t *root)
{
	int ret = map_identity_range(root, (uintptr_t)__text_start, (uintptr_t)__text_end, PTE_R | PTE_X | PTE_A);

	if (!ret)
	{
		ret = map_identity_range(root, (uintptr_t)__rodata_start, (uintptr_t)__rodata_end, PTE_R | PTE_A);
	
	}

	if (!ret)
	{
		ret = map_identity_range(root, (uintptr_t)__data_start, (uintptr_t)__kernel_end, PTE_R | PTE_W | PTE_A | PTE_D);
	}
	
	return ret;
}

int map_kernel_runtime(pte_t *root, uintptr_t allocation_limit)
{
	// Round allocation_limit down to a page boundary
	uintptr_t rounded_limit = allocation_limit & ~(0xfff);
	int ret = map_identity_range(root, (uintptr_t)__kernel_end, rounded_limit, PTE_R | PTE_W | PTE_A | PTE_D);

	if (!ret)
	{
		ret = map_identity_range(root, 0x10000000, 0x10001000, PTE_R | PTE_W | PTE_A | PTE_D);
	}

	return ret;
}

static pte_t *get_pte_from_va(pte_t *root, uintptr_t virtual_address)
{
	if (!root)
	{
		return NULL;
	}
	
	if (!GET_BIT(virtual_address, 38UL) && (virtual_address >> 39UL))
	{
		return NULL;	
	}

	if (GET_BIT(virtual_address, 38UL) && ((virtual_address >> 39UL) != ((1UL << 25) - 1)))
	{
		return NULL;
	}

	pte_t *entry = NULL;

	for (uint8_t lvl = PT_LVL_2; lvl >= PT_LVL_1; lvl--)
	{
		entry = &root[vpn_index(virtual_address, lvl)];
		pte_t mask = PTE_R | PTE_W | PTE_X;

		if (((*entry & PTE_V)) == 0 || (*entry & mask))
		{
			return NULL;
		}
		
		root = (pte_t *)(pte_to_pa(*entry));
		entry = &root[vpn_index(virtual_address, lvl - 1)];
	}

	int flags = *entry & 0x1ff;
	if (((*entry & PTE_V) == 0) || ((flags & PTE_W) && !(flags & PTE_R)) || (!(flags & PTE_R) && !(flags & PTE_X)))
	{
		return NULL;
	}

	return entry;
}

int vm_protect_page(pte_t *root, uintptr_t virtual_address, int permissions)
{
	uint64_t permission_mask = PTE_R | PTE_W | PTE_X;

	if ((permissions & ~(permission_mask)) != 0)
	{
		return VM_ERR_INVALID_FLAGS;
	}

	if ((permissions & PTE_W) && !(permissions & PTE_R))
	{
		return VM_ERR_INVALID_FLAGS;
	}

	if (!(permissions & PTE_R) && !(permissions & PTE_X))
	{
		return VM_ERR_INVALID_FLAGS;
	}

	pte_t *entry = get_pte_from_va(root, virtual_address);

	if (!entry)
	{
		return VM_ERR_INVALID_ADDRESS;	
	}

	*entry = (*entry & ~permission_mask) | permissions;
	vm_flush_tlb();
	return 0;
}

