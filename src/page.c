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

static unsigned char page_is_available(void)
{
	if (next_free_page <= allocator_end)
	{
		return (allocator_end - next_free_page) >= PAGE_SIZE; // subtraction cannot underflow due to if
	}

	return 0;
}

void *page_alloc(void)
{
	uintptr_t page = 0;
	
	// check if memory is available
	if (page_is_available())
	{
		page = next_free_page;
		next_free_page += PAGE_SIZE; // next page is already 4k aligned
	}

	return (void*)page;
}
