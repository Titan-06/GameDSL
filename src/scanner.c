#include <stdio.h>
#include <string.h>

#include "common.h"
#include "scanner.h"

typedef struct{
    char *start; // This points to the start of "token" being scanned
    char *current;
    int line;
}Scanner;

Scanner scanner;

void initScanner(char *source)
{
    scanner.start = source;
    scanner.current = source;
    scanner.line = 1;
}