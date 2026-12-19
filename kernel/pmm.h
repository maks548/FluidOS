#ifndef FLUIDOS_PMM_H
#define FLUIDOS_PMM_H
#include "limine.h"

#define PMM_PAGE_SIZE 4096ULL
void pmm_init(const struct limine_memmap_response *map);
uint64_t pmm_allocate(void);
int pmm_release(uint64_t address);
uint64_t pmm_total_pages(void);
uint64_t pmm_free_pages(void);
#endif
