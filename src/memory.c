#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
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
    if(onheap->prev != NULL)
    {
        onheap->prev->next = onheap->next;
    }else{
        vm.onheaps = onheap->next;
    }
    if(onheap->next != NULL)
    {
        onheap->next->prev = onheap->prev;
    }
    switch(onheap->type)
    {
        case ONHEAP_STRING:
        {
            vm.liveOnHeap--;
            OnHeapString * string = (OnHeapString *) onheap;
            tableDelete(&vm.strings,string);
            FREE_ARRAY(char,string->chars,string->length+1);
            FREE(OnHeapString,onheap);
            break;
        }
        case ONHEAP_NATIVE:
        {
            vm.liveOnHeap--;
            FREE(ONHEAP_NATIVE,onheap);
            break;
        }
        case ONHEAP_FUNCTION:
        {
            vm.liveOnHeap--;
            OnHeapFunction * function = (OnHeapFunction *)onheap;
            freeChunk(&function->chunk);
            FREE(OnHeapFunction,onheap);
            break;
        }
        case ONHEAP_ARRAY:
        {
            vm.liveOnHeap--;
            OnHeapArray * arr = (OnHeapArray *)onheap;
            for(int i = 0; i < arr->length; i++)
            {
                decRef(arr->arr[i]);
            }
            FREE_ARRAY(Value,arr->arr,arr->capacity);
            FREE(OnHeapArray,arr);
            break;
        }
        case ONHEAP_OBJ:
        {
            vm.liveOnHeap--;
            OnHeapObj * obj = (OnHeapObj *)onheap;
            FREE_ARRAY(OnHeapString*,obj->fields,obj->fieldcount);
            FREE(OnHeapObj,onheap);
            break;
        }
        case ONHEAP_INSTANCE:
        {
            vm.liveOnHeap--;
            OnHeapInstance* instance = (OnHeapInstance *)onheap;
            for(int i = 0; i < instance->object->fieldcount; i++)
            {
                decRef(instance->values[i]);
            }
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

// The Ref counting GC

void decRef(Value value)
{
    if(IS_ONHEAP(value))
    {
        assert(AS_ONHEAP(value)->refCount > 0);
        if(--AS_ONHEAP(value)->refCount == 0)
        {
            freeOnHeap(AS_ONHEAP(value));
        }
    }
}

void incRef(Value value)
{
    if(IS_ONHEAP(value))
    {
        AS_ONHEAP(value)->refCount++;
    }
}
