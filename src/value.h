#ifndef VALUE_H
#define VALUE_H

#include "common.h"

typedef struct OnHeap OnHeap;
typedef struct OnHeapString OnHeapString;

typedef struct
{
    float x;
    float y;
}Vec2;


typedef enum{
    VAL_BOOL,
    VAL_NULL,
    VAL_NUMBER,
    VAL_VEC2,
    VAL_ONHEAP, // Will be used for strings, objects and functions probably
}ValueType;

typedef struct{
    ValueType type; // Type
    union  // Data
    {
        bool boolean;
        double number;
        Vec2 vec2;
        OnHeap *onheap;
    } as;
    
}Value;

// Make a Value type from C values
#define BOOL_VAL(value) ((Value) {VAL_BOOL,{.boolean = value}})
#define NULL_VAL ((Value) {VAL_NULL,{.number = 0}})
#define NUMBER_VAL(value) ((Value) {VAL_NUMBER,{.number = value}})
#define VEC2_VAL(x,y) ((Value) {VAL_VEC2, {.vec2 = {x, y}}})   
#define ONHEAP_VAL(value) ((Value) {VAL_ONHEAP,{.onheap = (OnHeap *)value}})
// Reverse
#define AS_BOOL(value) ((value).as.boolean)
#define AS_NUMBER(value) ((value).as.number)
#define AS_VEC2(value) ((value).as.vec2)
#define AS_ONHEAP(value) ((value).as.onheap)
// Check the type
#define IS_BOOL(value) ((value).type == VAL_BOOL)
#define IS_NULL(value) ((value).type == VAL_NULL)
#define IS_NUMBER(value) ((value).type == VAL_NUMBER)
#define IS_ONHEAP(value) ((value).type == VAL_ONHEAP )
#define IS_VEC2(value) ((value).type == VAL_VEC2)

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