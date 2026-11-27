#include <stdint.h>
#include "page.h"

extern char __kernel_end[];
static uintptr_t allocator_end;
static uintptr_t next_free_page;

#define PAGE_SIZE 0x1000UL

void page_allocator_init(const void *limit)
{
	allocator_end = (uintptr_t)limit;
	next_free_page = (uintptr_t)__kernel_end; // kernel end is already 4k aligned
}

void *page_alloc(void)
{
	uintptr_t page = 0;
	
	// check if memory is available
	if ((next_free_page + PAGE_SIZE) <= allocator_end)
	{
		page = next_free_page;
		next_free_page += PAGE_SIZE; // next page is already 4k aligned
	}

	return (void*)page;
}
