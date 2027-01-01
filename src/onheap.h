#ifndef ONHEAP_H
#define ONHEAP_H

#include "common.h"
#include "chunk.h"
#include "value.h"

#define ONHEAP_TYPE(value) (AS_ONHEAP(value)->type)
#define IS_STRING(value) isOnHeapType(value,ONHEAP_STRING)
#define IS_FUNCTION(value) isOnHeapType(value,ONHEAP_FUNCTION)
#define IS_NATIVE(value) isOnHeapType(value,ONHEAP_NATIVE)
#define IS_ARRAY(value) isOnHeapType(value,ONHEAP_ARRAY)
#define IS_OBJ(value) isOnHeapType(value,ONHEAP_OBJ)
#define IS_INSTANCE(value) isOnHeapType(value,ONHEAP_INSTANCE)

#define AS_FUNCTION(value) ((OnHeapFunction *)AS_ONHEAP(value))
#define AS_NATIVE(value) (((OnHeapNative*)AS_ONHEAP(value))->function)
#define AS_STRING(value) ((OnHeapString *)AS_ONHEAP(value))
#define AS_ARRAY(value) ((OnHeapArray *)AS_ONHEAP(value))
#define AS_OBJ(value) ((OnHeapObj *) AS_ONHEAP(value))
#define AS_INSTANCE(value) ((OnHeapInstance *) AS_ONHEAP(value))
#define AS_CSTRING(value) (((OnHeapString *)AS_ONHEAP(value))->chars)


typedef enum 
{
    ONHEAP_STRING,
    ONHEAP_NATIVE,
    ONHEAP_FUNCTION,
    ONHEAP_ARRAY,
    ONHEAP_OBJ,
    ONHEAP_INSTANCE,
}OnHeapType;


struct OnHeap
{
    OnHeapType type;
    struct OnHeap *next;
    struct OnHeap *prev;
    int refCount;
};

typedef struct 
{
    OnHeap onheap;
    int arity; // No of parameters it expects
    Chunk chunk; // Functions own code
    OnHeapString * name;
}OnHeapFunction;

typedef bool (*NativeFn) (int argcount,Value *args,Value * result);

typedef struct{
    OnHeap onheap;
    NativeFn function;
}OnHeapNative;

typedef struct
{
    OnHeap onheap;
    int length;
    int capacity;
    Value* arr;
}OnHeapArray;

typedef struct
{
    OnHeap onheap;
    OnHeapString* name;
    OnHeapString** fields; // An Array of fields
    int fieldcount;
}OnHeapObj;

typedef struct 
{
    OnHeap onheap;
    OnHeapObj* object;
    Value* values;
}OnHeapInstance;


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

OnHeapFunction * newFunction();
OnHeapNative * newNative(NativeFn function);
OnHeapString *takeString(char *chars, int length); // This make a OnHeapString from already allocated string
OnHeapString *copyString(const char *chars, int length); // This allocates the string and then makes the OnHeapString
OnHeapArray * makeArray(int length,Value *arr);
void pushArray(OnHeapArray *arr, Value value, int index);
Value popArray(OnHeapArray *arr, int index);
OnHeapObj* newObj(OnHeapString* name,OnHeapString ** fields, uint8_t fieldcount);
OnHeapInstance * newInstance(OnHeapObj* object,Value* values);
int propInFields(OnHeapString ** fields,OnHeapString * name,int fieldCount);
void printOnHeap(Value value);

static inline bool isOnHeapType(Value value,OnHeapType type)
{
    return IS_ONHEAP(value) && (AS_ONHEAP(value)->type == type);
}

#endif