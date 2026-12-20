#include "common.h"
#include "chunk.h"
#include "debug.h"
#include "vm.h"

#include <stdio.h>

int main(int argc, char *argv[])
{
    initVM();

    Chunk fatman;
    initChunk(&fatman);

    int constant = addConstant(&fatman,1.2);
    writeChunk(&fatman,OP_CONSTANT,122);
    writeChunk(&fatman,constant,122);

    constant = addConstant(&fatman,3.8);
    writeChunk(&fatman,OP_CONSTANT,122);
    writeChunk(&fatman,constant,122);

    writeChunk(&fatman,OP_ADD,122);

    constant = addConstant(&fatman,0.8);
    writeChunk(&fatman,OP_CONSTANT,122);
    writeChunk(&fatman,constant,122);

    writeChunk(&fatman,OP_DIVIDE,122);

    writeChunk(&fatman,OP_NEGATE,123);

    writeChunk(&fatman,OP_RETURN,124);

    disassembleChunk(&fatman,"test chunk");

    interpret(&fatman);

    freeChunk(&fatman);

    freeVM();

    return 0;
}