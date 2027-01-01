#ifndef VM_H
#define VM_H

#include "onheap.h"
#include "chunk.h"
#include "value.h"
#include "table.h"

#define FRAMES_MAX 64

#define STACKMAX (FRAMES_MAX * UINT8_COUNT)

typedef struct
{
    OnHeapFunction* function;
    uint8_t *ip;
    Value *slots;
}CallFrame;


typedef struct 
{
    CallFrame frames[FRAMES_MAX];
    int framecount;

    Chunk *chunk;
    uint8_t *ip;
    Value stack[STACKMAX];
    Value* stackTop;
    OnHeap * onheaps;
    Table strings;
    Table globals;
    int liveOnHeap; // For Diagonstic only
}VM;

typedef enum
{
    INTERPRET_OK,
    INTERPRET_COMPILE_ERROR,
    INTERPRET_RUNTIME_ERROR
}InterpretResult;

extern VM vm;

void initVM();
void freeVM();
InterpretResult interpret(const char *source);

void runTimeError(const char *format,...); // To be used in native.h

void pushValue(Value value);
Value popValue();

#endif