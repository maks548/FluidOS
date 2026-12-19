#include "heap.h"
#include "pmm.h"

typedef struct block {
    uint64_t size;
    struct block *next, *previous;
    uint64_t free;
} block_t;
typedef struct page {
    struct page *next;
    uint64_t physical, reserved[2];
} page_t;
_Static_assert(sizeof(block_t) == 32 && sizeof(page_t) == 32, "Heap alignment");

static page_t *pages;
static uint64_t direct_offset, page_count, used_bytes;
static int ready;

void heap_init(const struct limine_hhdm_response *hhdm) {
    ready = hhdm != 0;
    direct_offset = hhdm ? hhdm->offset : 0;
    pages = 0;
    page_count = used_bytes = 0;
}

static block_t *first_block(page_t *page) {
    return (block_t *)((uint8_t *)page + sizeof(page_t));
}

static page_t *new_page(void) {
    uint64_t physical = pmm_allocate();
    if (!physical) return 0;
    page_t *page = (page_t *)(direct_offset + physical);
    page->physical = physical;
    page->next = pages;
    pages = page;
    ++page_count;
    block_t *block = first_block(page);
    block->size = PMM_PAGE_SIZE - sizeof(page_t) - sizeof(block_t);
    block->next = block->previous = 0;
    block->free = 1;
    return page;
}

void *heap_allocate(uint64_t size) {
    if (!ready || !size || size > PMM_PAGE_SIZE - sizeof(page_t) - sizeof(block_t)) return 0;
    size = (size + 15) & ~15ULL;
    page_t *page = pages;
    for (;;) {
        if (!page && !(page = new_page())) return 0;
        for (block_t *block = first_block(page); block; block = block->next) {
            if (!block->free || block->size < size) continue;
            if (block->size >= size + sizeof(block_t) + 16) {
                block_t *split = (block_t *)((uint8_t *)(block + 1) + size);
                split->size = block->size - size - sizeof(block_t);
                split->free = 1;
                split->previous = block;
                split->next = block->next;
                if (split->next) split->next->previous = split;
                block->next = split;
                block->size = size;
            }
            block->free = 0;
            used_bytes += block->size;
            return block + 1;
        }
        page = page->next;
    }
}

static void merge_next(block_t *block) {
    block_t *next = block->next;
    if (!next || !next->free) return;
    block->size += sizeof(block_t) + next->size;
    block->next = next->next;
    if (block->next) block->next->previous = block;
}

int heap_release(void *pointer) {
    if (!pointer) return 0;
    page_t **link = &pages;
    while (*link) {
        page_t *page = *link;
        for (block_t *block = first_block(page); block; block = block->next) {
            if ((void *)(block + 1) != pointer || block->free) continue;
            used_bytes -= block->size;
            block->free = 1;
            merge_next(block);
            if (block->previous && block->previous->free) {
                block = block->previous;
                merge_next(block);
            }
            if (block == first_block(page) && !block->next) {
                uint64_t physical = page->physical;
                *link = page->next;
                --page_count;
                pmm_release(physical);
            }
            return 1;
        }
        link = &page->next;
    }
    return 0;
}

int heap_check(void) {
    uint8_t *a = heap_allocate(32), *b = heap_allocate(64);
    if (!a || !b) return 0;
    a[0] = 42; b[63] = 73;
    int valid = a[0] == 42 && b[63] == 73;
    int released_a = heap_release(a), released_b = heap_release(b);
    return valid && released_a && released_b && !heap_release(b);
}

static void decimal(tty_t *tty, uint64_t value) {
    char buffer[21];
    unsigned int pos = 20;
    buffer[pos] = '\0';
    do { buffer[--pos] = (char)('0' + value % 10); value /= 10; } while (value);
    tty_write(tty, buffer + pos);
}
void heap_print(tty_t *tty) {
    tty_write(tty, "Heap pages: "); decimal(tty, page_count);
    tty_write(tty, "\nAllocated bytes: "); decimal(tty, used_bytes);
    tty_write(tty, "\n");
}
