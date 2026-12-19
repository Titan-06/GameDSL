#include "common.h"
#include "chunk.h"
#include <stdio.h>
int main(int argc, char *argv[])
{
    Chunk fatman;
    initChunk(&fatman);
    writeChunk(&fatman,OP_RETURN);
    printf("%d\n",fatman.code[0]);
    freeChunk(&fatman);
    return 0;
}