#ifndef FLUIDOS_MEMORY_H
#define FLUIDOS_MEMORY_H
#include "limine.h"
#include "tty.h"

void memory_init(const struct limine_memmap_response *map);
void memory_print_summary(tty_t *tty);
void memory_print_map(tty_t *tty);
void memory_print_pages(tty_t *tty);
#endif
