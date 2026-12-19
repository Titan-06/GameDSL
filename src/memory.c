#include <stdlib.h>
#include "memory.h"

void* reallocate(void *ptr,size_t oldsize, size_t newsize)
{
    if(newsize <= 0 ) 
    {
        free(ptr);
        return NULL;
    }
    void * result = realloc(ptr,newsize);
    if(result == NULL) exit(1);
    return result;
}