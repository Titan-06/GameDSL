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
    writeChunk(&fatman,OP_CONSTANT,123);
    writeChunk(&fatman,constant,123);
    writeChunk(&fatman,OP_RETURN,124);
    disassembleChunk(&fatman,"test chunk");

    interpret(&fatman);

    freeChunk(&fatman);

    freeVM();

    return 0;
}