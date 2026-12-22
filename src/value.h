#ifndef VALUE_H
#define VALUE_H

#include "common.h"

typedef enum{
    VAL_BOOL,
    VAL_NULL,
    VAL_NUMBER,
    // Will add more value to it
}ValueType;

typedef struct{
    ValueType type; // Type
    union  // Data
    {
        bool Boolean;
        double number;
    } as;
    
}Value;

// Make a Value type from C values
#define BOOL_VAL(value) ((Value) {VAL_BOOL,{.Boolean = value}})
#define NULL_VAL ((Value) {VAL_NULL,{.number = 0}})
#define NUMBER_VAL(value) ((Value) {VAL_NUMBER,{.number = value}})
// Reverse
#define AS_BOOL(value) ((value).as.Boolean)
#define AS_NUMBER(value) ((value).as.number)
// Check the type
#define IS_BOOL(value) ((value).type == VAL_BOOL)
#define IS_NULL(value) ((value).type == VAL_NULL)
#define IS_NUMBER(value) ((value).type == VAL_NUMBER)

typedef struct 
{
    int capacity;
    int count;
    Value* values;
}ValueArray;

bool valuesEqual(Value a , Value b);
void initValueArray(ValueArray *valarr);
void writeValueArray(ValueArray *valarr, Value val);
void freeValueArray(ValueArray *valarr);
void printvalue(Value value);

#endif