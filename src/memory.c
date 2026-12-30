#include <stdlib.h>
#include "memory.h"
#include "vm.h"
#include "onheap.h"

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

static void freeOnHeap(OnHeap * onheap)
{
    switch(onheap->type)
    {
        case ONHEAP_STRING:
        {
            OnHeapString * string = (OnHeapString *) onheap;
            FREE_ARRAY(char,string->chars,string->length+1);
            FREE(OnHeapString,onheap);
            break;
        }
        case ONHEAP_NATIVE:
        {
            FREE(ONHEAP_NATIVE,onheap);
            break;
        }
        case ONHEAP_FUNCTION:
        {
            OnHeapFunction * function = (OnHeapFunction *)onheap;
            freeChunk(&function->chunk);
            FREE(OnHeapFunction,onheap);
            break;
        }
        case ONHEAP_ARRAY:
        {
            OnHeapArray * arr = (OnHeapArray *)onheap;
            FREE_ARRAY(Value,arr->arr,arr->capacity);
            FREE(OnHeapArray,arr);
            break;
        }
        case ONHEAP_OBJ:
        {
            OnHeapObj * obj = (OnHeapObj *)onheap;
            FREE_ARRAY(OnHeapString*,obj->fields,obj->fieldcount);
            FREE(OnHeapObj,onheap);
            break;
        }
        case ONHEAP_INSTANCE:
        {
            OnHeapInstance* instance = (OnHeapInstance *)onheap;
            FREE_ARRAY(Value,instance->values,instance->object->fieldcount);
            FREE(OnHeapInstance,onheap);
            break;
        }
    }
}

void freeOnHeaps()
{
    OnHeap * onheap = vm.onheaps;
    while(onheap != NULL)
    {
        OnHeap * next = onheap->next;
        freeOnHeap(onheap);
        onheap = next;
    }
}
