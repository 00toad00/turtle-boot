#include <mm/alloc.h>
#include <string.h>

alloc_map map;
malloc_entry *mptr;
uint32_t malloc_pages;

void alloc_init(alloc_map *m, e820_entry *e) {
    m->base = 0;
    m->pages = 0;

    for (int i = 0; i < m->entries; i++) {
        if (e[i].base < (uint64_t)m->min || e[i].base >> 32 || e[i].type != 1) { continue; }

        uint32_t pages = (uint32_t)e[i].length / m->page_size;
        if (pages > m->pages) {
            m->base = (uint32_t)e[i].base;
            m->pages = pages;
        }
    }

    uint32_t map_size = (m->pages+7)/8;
    uint32_t map_pages = (map_size + m->page_size - 1) / m->page_size;
    if (m->pages <= map_pages) { m->pages = 0; return; }

    m->map = (uint8_t*)m->base;
    m->base += map_pages*m->page_size;
    m->pages -= map_pages;

    uint32_t aligned = (m->base + 4095) & ~4095u;           // next 4 KiB boundary
    uint32_t skip    = (aligned - m->base) / m->page_size;  // blocks lost to alignment
    if (m->pages <= skip) { m->pages = 0; return; }
    m->base   = aligned;
    m->pages -= skip;

    memset(m->map, 0, map_size);
}

static int  bit_get(alloc_map *m, uint32_t p) { return (m->map[p >> 3] >> (p & 7)) & 1; }
static void bit_set(alloc_map *m, uint32_t p) { m->map[p >> 3] |=  (uint8_t)(1u << (p & 7)); }
static void bit_clr(alloc_map *m, uint32_t p) { m->map[p >> 3] &= (uint8_t)~(1u << (p & 7)); }

void *alloc_page(int count) {
    if (count <= 0 || (uint32_t)count > map.pages) return NULL;

    uint32_t run = 0;                       
    for (uint32_t p = 0; p < map.pages; p++) {
        if (bit_get(&map, p)) { run = 0; continue; }
        if (++run == (uint32_t)count) {
            uint32_t first = p + 1 - run;
            for (uint32_t k = first; k <= p; k++) bit_set(&map, k);
            return (void *)(uintptr_t)(map.base + first * map.page_size);
        }
    }
    return NULL;
}

void free_page(void *ptr, int count) {
    uint32_t addr = (uint32_t)(uintptr_t)ptr;
    if (addr < map.base || count <= 0) return;
    uint32_t first = (addr - map.base) / map.page_size;
    for (uint32_t k = first; k < first + (uint32_t)count && k < map.pages; k++)
        bit_clr(&map, k);
}

#define MALLOC_USED  0xA110C8EDu
#define MALLOC_FREE  0xF4EEB10Cu
#define HDR          sizeof(malloc_entry)
#define MIN_SPLIT    16                     // smallest leftover worth splitting off

static char *heap_start, *heap_end;

void malloc_init(uint32_t pages) {
    mptr = (malloc_entry *)alloc_page(pages);
    if (!mptr) { malloc_pages = 0; return; }

    malloc_pages = pages;
    heap_start   = (char *)mptr;
    heap_end     = heap_start + pages * map.page_size;

    mptr->prev  = NULL;
    mptr->next  = NULL;
    mptr->size  = pages * map.page_size - HDR;
    mptr->magic = MALLOC_FREE;
}

void *malloc(size_t n) {
    if (!mptr || n == 0 || n > SIZE_MAX - 15) { return NULL; }
    n = (n + 15) & ~(size_t)15;

    for (malloc_entry *b = mptr; b; b = b->next) {
        if (b->magic != MALLOC_FREE || b->size < n) { continue; }

        // Split if the leftover can hold a header plus a useful payload
        if (b->size >= n + HDR + MIN_SPLIT) {
            malloc_entry *rest = (malloc_entry *)((char *)(b + 1) + n);
            rest->prev  = b;
            rest->next  = b->next;
            rest->size  = b->size - n - HDR;
            rest->magic = MALLOC_FREE;
            if (b->next) { b->next->prev = rest; }
            b->next = rest;
            b->size = n;
        }

        b->magic = MALLOC_USED;
        return b + 1;
    }
    return NULL;                            // out of heap
}

void *calloc(size_t num, size_t size) {
    if (size && num > SIZE_MAX / size) { return NULL; }   // overflow
    size_t n = num * size;
    void *p = malloc(n);
    if (p) { memset(p, 0, n); }
    return p;
}

// Absorb b->next into b (both must be free)
static void merge_next(malloc_entry *b) {
    malloc_entry *n = b->next;
    b->size += HDR + n->size;
    b->next  = n->next;
    if (n->next) { n->next->prev = b; }
    n->magic = 0;                           // stale header, make it unrecognisable
}

void free(void *p) {
    if (!p) { return; }
    malloc_entry *b = (malloc_entry *)p - 1;

    // Reject pointers outside the heap, double frees and garbage
    if ((char *)b < heap_start || (char *)p >= heap_end) { return; }
    if (b->magic != MALLOC_USED) { return; }

    b->magic = MALLOC_FREE;
    if (b->next && b->next->magic == MALLOC_FREE) { merge_next(b); }
    if (b->prev && b->prev->magic == MALLOC_FREE) { merge_next(b->prev); }
}