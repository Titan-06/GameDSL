#include <stdio.h>
#include <string.h>

#include "memory.h"
#include "onheap.h"
#include "value.h"
#include "vm.h"
#include "table.h"

#define ALLOCATE_ONHEAP(type,onheapType) \
    (type*) allocate_onheap(sizeof(type),onheapType)

static OnHeap * allocate_onheap(size_t size, OnHeapType type)
{
    OnHeap * onheap = (OnHeap *) reallocate(NULL,0,size);
    onheap->type = type;
    onheap->refCount = 0;

    if(vm.onheaps == NULL)
    {
        onheap->next = NULL;
        onheap->prev = NULL;
        vm.onheaps = onheap;
    }else{
        onheap->next = vm.onheaps;
        onheap->prev = NULL;

        vm.onheaps->prev = onheap;
        vm.onheaps = onheap;
    }
    
    vm.liveOnHeap++;
    return onheap;
}

OnHeapFunction * newFunction()
{
    OnHeapFunction * function = ALLOCATE_ONHEAP(OnHeapFunction,ONHEAP_FUNCTION);

    function->arity = 0;
    function->name = NULL;
    initChunk(&function->chunk);
    return function;
}

OnHeapNative * newNative(NativeFn function)
{
    OnHeapNative* native = ALLOCATE_ONHEAP(OnHeapNative,ONHEAP_NATIVE);
    native->function = function;
    return native;
}

static OnHeapString* allocateString(char *chars,int length,uint32_t hash)
{
    OnHeapString *string = ALLOCATE_ONHEAP(OnHeapString,ONHEAP_STRING);
    string->chars = chars;
    string->length = length;
    string->hash = hash;
    tableSet(&vm.strings,string,NULL_VAL);
    return string;
}

// FNV 1a hash algorithm is used
static uint32_t hashString(const char *key,int length)
{
    uint32_t hash = 2166136261u;
    for(int i = 0; i < length; i++)
    {
        hash ^= (uint8_t)key[i];
        hash *= 16777619;
    }
    return hash;
}

OnHeapString *copyString(const char *chars, int length)
{ 
    uint32_t hash = hashString(chars,length);
    // If its already there, just use that
    OnHeapString * interned = tableFindString(&vm.strings,chars,length,hash);
    if(interned != NULL) return interned;

    char *heapchars = ALLOCATE(char,length + 1);
    memcpy(heapchars,chars,length);
    heapchars[length] = '\0';
    return allocateString(heapchars,length,hash);
}

static void printFunction(OnHeapFunction* function)
{
    if(function->name == NULL)
    {
        printf("<script>");
        return;
    }
    printf("<fn %s>",function->name->chars);
}

OnHeapString *takeString(char *chars, int length)
{
    uint32_t hash = hashString(chars,length);

    OnHeapString * interned = tableFindString(&vm.strings,chars,length,hash);
    if(interned != NULL)
    {
        FREE_ARRAY(char,chars,length);
        return interned;
    }
    return allocateString(chars,length,hash);
}

OnHeapArray * makeArray(int length,Value *arr)
{
    OnHeapArray *newarr = ALLOCATE_ONHEAP(OnHeapArray,ONHEAP_ARRAY);
    newarr->length = length;
    newarr->capacity = 0;
    newarr->arr = NULL;
    if(length == 0) return newarr;
    
    while(length > newarr->capacity){
        int oldcap = newarr->capacity;
        newarr->capacity = GROW_CAPACITY(oldcap);
        newarr->arr = GROW_ARRAY(Value,newarr->arr,oldcap,newarr->capacity);
    }
    for(int i = 0 ; i < length; i++)
    {
        incRef(arr[i]);
    }
    memcpy(newarr->arr,arr,newarr->length * sizeof(Value));
    return newarr;
}

void pushArray(OnHeapArray *arr, Value value, int index)
{
    if(arr->capacity <= arr->length)
    {
        int oldcap = arr->capacity;
        arr->capacity = GROW_CAPACITY(oldcap);
        arr->arr = GROW_ARRAY(Value,arr->arr,oldcap,arr->capacity);
    }
    incRef(value);
    if(index == arr->length){
        arr->arr[arr->length] = value;
        arr->length++;
        return;
    }
    // Shift everything from that index
    memmove(&arr->arr[index+1],&arr->arr[index],(arr->length - index) * sizeof(Value));
    arr->arr[index] = value;
    arr->length++;
}

Value popArray(OnHeapArray *arr, int index)
{
    arr->length--;
    if(index == arr->length){
        return arr->arr[arr->length];
    }
    // Shift everything from that index
    Value val = arr->arr[index];
    decRef(val);
    memmove(&arr->arr[index],&arr->arr[index + 1],(arr->length - index) * sizeof(Value));
    return val;
}

OnHeapObj* newObj(OnHeapString* name,OnHeapString ** fields, uint8_t fieldcount)
{
    OnHeapObj * obj = ALLOCATE_ONHEAP(OnHeapObj,ONHEAP_OBJ);
    obj->name = name;
    obj->fields = fields;
    obj->fieldcount = fieldcount;
    for(int i = 0 ; i < fieldcount; i++)
    {
        incRef(ONHEAP_VAL(fields[i]));
    }
    return obj;
}

OnHeapInstance * newInstance(OnHeapObj* object,Value* values)
{
    OnHeapInstance * inst = ALLOCATE_ONHEAP(OnHeapInstance,ONHEAP_INSTANCE);
    inst->object = object;
    inst->values = values;
    for(int i = 0 ; i < object->fieldcount; i++)
    {
        incRef(values[i]);
    }
    return inst;
}

int propInFields(OnHeapString ** fields,OnHeapString * name,int fieldCount)
{
    for(int i = 0; i < fieldCount; i++)
    {
        if(fields[i] == name) // Strings are interned
        {
            return i;
        }
    }
    return -1;
}

void printOnHeap(Value value)
{
    switch(ONHEAP_TYPE(value))
    {
        case ONHEAP_STRING:
            printf("%s",AS_CSTRING(value));
            break;
        case ONHEAP_FUNCTION:
            printFunction(AS_FUNCTION(value));
            break;
        case ONHEAP_NATIVE:
            printf("<native fn>");
            break;
        case ONHEAP_ARRAY:
            printf("Array-%d",AS_ARRAY(value)->length);
            break;
        case ONHEAP_OBJ:
            printf("%s",AS_OBJ(value)->name->chars);
            break;
        case ONHEAP_INSTANCE:
            printf("instance %s",AS_INSTANCE(value)->object->name->chars);

    }
}