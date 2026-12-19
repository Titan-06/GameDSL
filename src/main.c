#include "common.h"
#include "chunk.h"
#include "debug.h"
#include <stdio.h>
int main(int argc, char *argv[])
{
    Chunk fatman;
    initChunk(&fatman);
    int constant = addConstant(&fatman,1.2);
    writeChunk(&fatman,OP_CONSTANT,123);
    writeChunk(&fatman,constant,123);
    writeChunk(&fatman,OP_RETURN,124);
    disassembleChunk(&fatman,"test chunk");
    freeChunk(&fatman);
    return 0;
}