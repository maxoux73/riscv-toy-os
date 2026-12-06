#ifndef PAGE_H
#define PAGE_H

#include <stdint.h>

#define PAGE_SIZE 0x1000UL
#define IS_PAGE_ALIGNED(addr) (((uintptr_t)(addr) & (PAGE_SIZE - 1UL)) == 0)

#define PAGE_CLEAR_SELF_TEST 0
#define PAGE_ALLOCATOR_SELF_TEST 0

void page_allocator_init(const void *limit);
void *page_alloc(void);

#endif /* PAGE_H  */
