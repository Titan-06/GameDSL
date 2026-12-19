#ifndef MEMORY_H
#define MEMORY_H

// In general functions for any type dynamic array you might make
#define GROW_CAPACITY(capacity) ((capacity) < 8 ? 8 : (capacity)*2)

#define GROW_ARRAY(type,ptr,oldcap,newcap) \
        (type *) reallocate(ptr,(oldcap) * (sizeof(type)), (newcap) * (sizeof(type)))

#define FREE_ARRAY(type,ptr,capacity) \
        reallocate(ptr,(capacity) * (sizeof(type)), 0)

void* reallocate(void *ptr,size_t oldsize, size_t newsize);

#endif