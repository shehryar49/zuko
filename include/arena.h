#ifndef ZUKO_ARENA_H_
#define ZUKO_ARENA_H_

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct arena_chunk {
    void* memory;
    struct arena_chunk* next;
    size_t size;
    size_t used;
     
}arena_chunk;

typedef struct arena {
    arena_chunk* chunks;
}arena;

bool arena_init(arena* a, size_t size);
void* arena_alloc(arena* a, size_t size);
char* alloc_str(arena* a, const char*, size_t);
void arena_usage_stats(arena* a);
void arena_destroy(arena* a);

#endif
