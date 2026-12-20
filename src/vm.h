#ifndef VM_H
#define VM_H

#include "chunk.h"
#include "value.h"

#define STACKMAX 256

typedef struct 
{
    Chunk *chunk;
    uint8_t *ip;
    Value stack[STACKMAX];
    Value* stackTop;
}VM;

typedef enum
{
    INTERPRET_OK,
    INTERPRET_COMPILE_ERROR,
    INTERPRET_RUNTIME_ERROR
}InterpretResult;

void initVM();
void freeVM();
InterpretResult interpret(Chunk *chunk);

void pushValue(Value value);
Value popValue();

#endif