#ifndef VM_H
#define VM_H

#include "chunk.h"
#include "value.h"
#include "table.h"

#define STACKMAX 256

typedef struct 
{
    Chunk *chunk;
    uint8_t *ip;
    Value stack[STACKMAX];
    Value* stackTop;
    OnHeap * onheaps;
    Table strings;
    Table globals;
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
InterpretResult interpret(char *source);

void pushValue(Value value);
Value popValue();

#endif