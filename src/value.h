#ifndef VALUE_H
#define VALUE_H

#include "common.h"

typedef double Value;
typedef struct 
{
    int capacity;
    int count;
    Value* values;
}ValueArray;

void initValueArray(ValueArray *valarr);
void writeValueArray(ValueArray *valarr, Value val);
void freeValueArray(ValueArray *valarr);
void printvalue(Value value);

#endif