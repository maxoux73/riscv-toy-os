#ifndef PAGE_H
#define PAGE_H

void page_allocator_init(const void *limit);
void *page_alloc(void);

#endif /* PAGE_H  */
