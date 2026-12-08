#ifndef VM_H
#define VM_H

#include <stdint.h>
#include "page.h"

#define VM_MAP_SELF_TEST 0

#define VM_ERR_MISALIGNED       -1
#define VM_ERR_OUT_OF_MEM       -2
#define VM_ERR_MAPPING_CONFLICT -3
#define VM_ERR_INVALID_FLAGS    -4
#define VM_ERR_INVALID_ADDRESS  -5

#define PAGE_OFFSET_BITS 12
#define VPN_BIT_SIZE      9
#define PPN_BIT_SIZE     44
#define PTE_PPN_SHIFT    10

typedef uint64_t pte_t;

// PTE flag bits
#define PTE_V (1UL << 0) // Valid
#define PTE_R (1UL << 1) // Read
#define PTE_W (1UL << 2) // Write
#define PTE_X (1UL << 3) // Execute
#define PTE_U (1UL << 4) // User accessible
#define PTE_G (1UL << 5) // Global
#define PTE_A (1UL << 6) // Accessed
#define PTE_D (1UL << 7) // Dirty

#define PT_LVL_2 2UL
#define PT_LVL_1 1UL
#define PT_LVL_0 0UL

#define GET_BIT(x, n) (((x) >> (n)) & 1UL)

void map_error_printf(int err);

int map_page(
	pte_t *root,
	uintptr_t virtual_address,
	uintptr_t physical_address,
	uint64_t flags);

int map_identity_range(
	pte_t *root,
	uintptr_t start,
	uintptr_t end,
	uint64_t flags);

int map_kernel_image(pte_t *root);

int map_kernel_runtime(pte_t *root, uintptr_t allocation_limit);

uint64_t vm_enable(uint64_t satp_value);

int vm_protect_page(pte_t *root, uintptr_t virtual_address, int permissions);

void vm_flush_tlb(void);
#endif /* VM_H */
