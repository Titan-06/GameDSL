#include <stdio.h>

#include "memory.h"
#include "value.h"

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
        default: return false;
    }
}