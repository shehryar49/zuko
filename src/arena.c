#include "arena.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define ALIGNMENT 8

bool arena_init(arena* a, size_t size)
{
    arena_chunk* c = malloc(sizeof(arena_chunk));
    c->size = size;
    c->used = 0;
    c->memory = malloc(size);
    if(!(c -> memory))
    {
        fprintf(stderr,"Error allocating memory for arena!");
        return false;
    }
    c->next = NULL;
    a->chunks = c;
    return true;
}

//#define ARENA_DBG

static inline void print_slist(arena* a)
{
    arena_chunk* p = a->chunks;
    while(p)
    {
        printf("%p -> ",p);
        p = p->next;
    }
    puts("");
}
void* arena_alloc(arena* a, size_t size)
{
    arena_chunk* c = a->chunks; //first chunk   
    if(size >= c->size)
        return NULL; // this arena was supposed to be used in a parser
                     // where the Node sizes are always less than the arena's fixed chunk size (default 4096 bytes)
                     // therefore, larger allocations shouldn't be allowed

    size_t offset = c->used;
    offset += (ALIGNMENT - (offset & (ALIGNMENT - 1))) & (ALIGNMENT - 1);
    
    #ifdef ARENA_DBG
        if(offset & 7)
        {
            fprintf(stderr, "arena_alloc(): calculated offset not aligned!\n");
            return NULL;
        }
    #endif

    if(offset + size < c->size)
    {
        c->used = offset + size;
        return (void*)c->memory + offset;
    }
    arena_chunk* n = malloc(sizeof(arena_chunk));
    if(!n)
        return NULL;

    n->size = c->size;
    n->memory = malloc(c->size);
    n->next = c;
    n->used = size;
 
    if(!(n->memory))
    {
        free(n);
        return NULL;
    }

    a->chunks = n;

    return n->memory; // no alignment required, new chunk's idx 0 is already 8-byte aligned
}

char* alloc_str(arena* a, const char* value, size_t length)
{
    char* str = arena_alloc(a, length + 1);
    if(!str)
    {
        fprintf(stderr, "lexer.alloc_str() failed to allocate memory!\n");
        exit(1);
    }
    memcpy(str, value, length);
    str[length] = 0;
    return str;
}


void arena_usage_stats(arena* a)
{
    size_t chunks_count = 0;
    arena_chunk* c = a->chunks;
    while(c)
    {
        printf("Chunk %ld: used = %ld, size = %ld\n", chunks_count++, c->used, c->size);
        c = c->next;
    }
}


void arena_destroy(arena* a)
{
    arena_chunk* c = a->chunks;
    while(c)
    {
        arena_chunk* p = c;
        c = c->next;
        free(p->memory);
        free(p);
    }
    a->chunks = NULL;

}




