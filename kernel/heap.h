#ifndef FLUIDOS_HEAP_H
#define FLUIDOS_HEAP_H
#include <stdint.h>
#include "limine.h"
#include "tty.h"
void heap_init(const struct limine_hhdm_response *hhdm);
void *heap_allocate(uint64_t size);
int heap_release(void *pointer);
int heap_check(void);
void heap_print(tty_t *tty);
#endif
