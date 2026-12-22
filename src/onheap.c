#include <stdio.h>
#include <string.h>

#include "memory.h"
#include "onheap.h"
#include "value.h"
#include "vm.h"

#define ALLOCATE_ONHEAP(type,onheapType) \
    (type*) allocate_onheap(sizeof(type),onheapType)

static OnHeap * allocate_onheap(size_t size, OnHeapType type)
{
    OnHeap * onheap = (OnHeap *) reallocate(NULL,0,size);
    onheap->type = type;

    onheap->next = vm.onheaps;
    vm.onheaps = onheap;

    return onheap;
}

static OnHeapString* allocateString(char *chars,int length)
{
    OnHeapString *string = ALLOCATE_ONHEAP(OnHeapString,ONHEAP_STRING);
    string->chars = chars;
    string->length = length;
    return string;
}

OnHeapString *copyString(const char *chars, int length)
{
    char *heapchars = ALLOCATE(char,length + 1);
    memcpy(heapchars,chars,length);
    heapchars[length] = '\0';
    return allocateString(heapchars,length);
}

OnHeapString *takeString(char *chars, int length)
{
    return allocateString(chars,length);
}

void printOnHeap(Value value)
{
    switch(ONHEAP_TYPE(value))
    {
        case ONHEAP_STRING:
            printf("%s",AS_CSTRING(value));
            break;
    }
}