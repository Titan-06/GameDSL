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
    printf("%g",AS_NUMBER(value));
}