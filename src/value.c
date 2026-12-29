#include <stdio.h>
#include <string.h>

#include "memory.h"
#include "value.h"
#include "onheap.h"

void initValueArray(ValueArray *valarr)
{
    valarr->capacity = 0;
    valarr->count = 0;
    valarr->values = NULL;
}

void writeValueArray(ValueArray *valarr, Value val)
{
    if(valarr->capacity < valarr->count + 1)
    {
        int oldcapacity = valarr->capacity;
        valarr->capacity = GROW_CAPACITY(oldcapacity);
        valarr->values = GROW_ARRAY(Value,valarr->values,oldcapacity,valarr->capacity);
    }
    valarr->values[valarr->count] = val;
    valarr->count++;
}

void freeValueArray(ValueArray *valarr)
{
    FREE_ARRAY(Value,valarr->values,valarr->capacity);
    initValueArray(valarr);
}

void printvalue(Value value)
{
    switch (value.type)
    {
    case VAL_NUMBER:
        printf("%g",AS_NUMBER(value));
        break;
    case VAL_NULL:
        printf("null");
        break;
    case VAL_BOOL:
        printf(AS_BOOL(value) ? "true" : "false");
        break;
    case VAL_ONHEAP:
        printOnHeap(value);
        break;
    case VAL_VEC2:
        printf("(%.3f,%.3f)",AS_VEC2(value).x,AS_VEC2(value).y);
        break;
    default:
        break;
    }
    
}

bool valuesEqual(Value a , Value b)
{
    if(a.type != b.type) return false; // Types dont match , returns False instead of error
    switch(a.type)
    {
        case VAL_NUMBER: return (AS_NUMBER(a) == AS_NUMBER(b));
        case VAL_BOOL: return (AS_BOOL(a) == AS_BOOL(b));
        case VAL_NULL: return true;
        case VAL_ONHEAP: return AS_ONHEAP(a) == AS_ONHEAP(b);
        case VAL_VEC2:
        {
            Vec2 avec2 = AS_VEC2(a);
            Vec2 bvec2 = AS_VEC2(b);
            return (avec2.x == bvec2.x) && (avec2.y == bvec2.y);
        }
        default: return false;
    }
}