#ifndef CHUNK_H
#define CHUNK_H

#include "common.h"
#include "value.h"

typedef enum{
    OP_CONSTANT,
    OP_ARR_FILL,
    OP_GET_INDEX,
    OP_SET_INDEX,
    OP_NULL,
    OP_TRUE,
    OP_FALSE,
    OP_POP,
    OP_SET_LOCAL,
    OP_GET_LOCAL,
    OP_DEFINE_GLOBAL,
    OP_GET_GLOBAL,
    OP_SET_GLOBAL,
    OP_OBJ,
    OP_OBJ_FIELDS,
    OP_GET_PROP,
    OP_SET_PROP,
    OP_NEGATE,
    OP_PRINT,
    OP_JUMP,
    OP_JUMP_IF_FALSE,
    OP_LOOP,
    OP_CALL,
    OP_NOT,
    OP_EQUAL,
    OP_LESS,
    OP_GREATER,
    OP_ADD,
    OP_SUBTRACT,
    OP_MULTIPLY,
    OP_DIVIDE,
    OP_REMAINDER,
    OP_RETURN,
}Opcode;

typedef struct{
    int capacity;
    int count;
    uint8_t *code;
    int *lines;
    ValueArray constants;
}Chunk;

void initChunk(Chunk *chunk);
void writeChunk(Chunk *chunk, uint8_t byte, int line);
void freeChunk(Chunk *chunk);
int addConstant(Chunk *Chunk, Value value);

#endif