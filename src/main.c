#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common.h"
#include "chunk.h"
#include "debug.h"
#include "vm.h"

static void repl()
{
    char line[1024];
    while(1){
        printf(">> ");
        if(!fgets(line,sizeof(line),stdin)){
            printf("\n");
            break;
        }
        interpret(line);
    }
}

static char * readFile(char *path)
{
    FILE * fptr = fopen(path,"rb");
    if(fptr==NULL)
    {
        fprintf(stderr,"ERROR: File didn't open.\n");
        exit(74);
    }

    // To get the file size
    fseek(fptr,0L,SEEK_END);
    size_t fsize = ftell(fptr);
    rewind(fptr);

    char * file = malloc(fsize + 1);
    if(file == NULL){
        fprintf(stderr,"ERROR: Not enough memory to read your file.\n");
        exit(74);
    }
    size_t bytesread = fread(file,sizeof(char),fsize,fptr);
    if(bytesread < fsize)
    {
        fprintf(stderr,"ERROR: Couldn't read file properly.\n");
        exit(74);
    }
    file[bytesread] = '\0';
    

    return file;
}

static void runFile(char *path)
{
    char *source = readFile(path);
    InterpretResult result = interpret(source);
    free(source);
    if(result == INTERPRET_COMPILE_ERROR) exit(65);
    if(result == INTERPRET_RUNTIME_ERROR) exit(70);
}

int main(int argc, char *argv[])
{
    srand(time(NULL)); // Set the seed for the random() function

    initVM();

    if(argc == 1){
        repl(); // Execute line one by one
    }else if(argc == 2)
    {
        runFile(argv[1]);
    }else{
        fprintf(stderr,"Usage: dsl [path]\n"); //dsl is a placeholder for name for now
        exit(64);
    }

    freeVM();

    return 0;
}