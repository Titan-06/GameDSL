#ifndef ONHEAP_H
#define ONHEAP_H

#include "common.h"
#include "value.h"

#define ONHEAP_TYPE(value) (AS_ONHEAP(value)->type)
#define IS_STRING(value) isOnHeapType(value,ONHEAP_STRING)

#define AS_STRING(value) ((OnHeapString *)AS_ONHEAP(value))
#define AS_CSTRING(value) (((OnHeapString *)AS_ONHEAP(value))->chars)


typedef enum 
{
    ONHEAP_STRING,
}OnHeapType;


struct OnHeap
{
    OnHeapType type;
    struct OnHeap *next;
};

// Having OnHeap first, you can safely type cast between OnHeap* and OnHeapString*
// C mandates that , there is no padding at the begining
// We will be passing the OnHeap* around in a general sense and will typecast to whatever we need.
struct OnHeapString
{
    OnHeap onheap;
    int length;
    char *chars;
    uint32_t hash;
};

OnHeapString *takeString(char *chars, int length); // This make a OnHeapString from already allocated string
OnHeapString *copyString(const char *chars, int length); // This allocates the string and then makes the OnHeapString

void printOnHeap(Value value);

static inline bool isOnHeapType(Value value,OnHeapType type)
{
    return IS_ONHEAP(value) && (AS_ONHEAP(value)->type == type);
}

#endif