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