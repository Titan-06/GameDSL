#include <stdio.h>

#include "common.h"
#include "compiler.h"
#include "scanner.h"

void compileSource(char *source)
{
    initScanner(source);

    while(1)
    {
        int line = -1;
        Token token = scanToken();
        // Change the line number , when token comes from next line
        if(token.line != line)
        {
            printf("%4d ",token.line);
            line = token.line;
        }else{
            printf("   | ");
        }
        // The %.*s format specifer is limiting tokens length to token.length
        printf("%2d '%.*s'\n",token.type,token.length,token.start);

        if(token.type == TOKEN_EOF) break;
    }
}