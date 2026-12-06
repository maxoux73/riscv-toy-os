#include "page.h"

extern char __kernel_end[];
static uintptr_t allocator_end;
static uintptr_t next_free_page;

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

static void clear_page(unsigned long page)
{
	uint64_t *entry = (uint64_t *)page;

	for (unsigned long l = 0; l < PAGE_SIZE/sizeof(*entry); l++)
	{
		*(entry++) = 0;
	}
}

void *page_alloc(void)
{
	uintptr_t page = 0;
	
	// check if memory is available
	if (page_is_available())
	{
		page = next_free_page;
		next_free_page += PAGE_SIZE; // next page is already 4k aligned
		clear_page(page);
	}

	return (void*)page;
}
