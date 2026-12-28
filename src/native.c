#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

#include "vm.h"
#include "onheap.h"
#include "memory.h"

typedef struct 
{
    int capacity;
    int length;
    char *chars;
}buffer;



static void copy2buff(char * string,int length,buffer* buff)
{
    while(buff->length + length + 1 > buff->capacity)
    {
        int oldcap = buff->capacity;
        buff->capacity = GROW_CAPACITY(oldcap);
        buff->chars = GROW_ARRAY(char,buff->chars,oldcap,buff->capacity);
    }
    memcpy(&buff->chars[buff->length],string,length);
    buff->length += length;
}

static void formatValues(Value value,buffer * buff)
{
    switch(value.type)
    {
        case VAL_BOOL:
        {
            if(AS_BOOL(value) == true)
            {
                copy2buff("true",4,buff);
            }else{
                copy2buff("false",5,buff);
            }
            break;
        }
        case VAL_NUMBER:
        {
            char temp[32];
            int length = snprintf(temp,32,"%g",AS_NUMBER(value));
            copy2buff(temp,length,buff);
            break;
        }
        case VAL_ONHEAP:
        {
            OnHeapString * string = AS_STRING(value);
            copy2buff(string->chars,string->length,buff);
            break;
        }
        case VAL_NULL:
            break;
    }
}

bool clockNative(int argcount, Value *args,Value *result)
{
    // Checking the argunments
    if(argcount != 0){
        runTimeError("clock() expects no argunments.");
        return false;
    }
    *result = NUMBER_VAL((double) clock() / CLOCKS_PER_SEC);
    return true;
}

bool sqrtNative(int argcount, Value *args,Value *result)
{
    if(argcount != 1 || !IS_NUMBER(args[0])){
        runTimeError("sqrt() expects only one number argunment.");
        return false;
    }
    *result = NUMBER_VAL(sqrt(AS_NUMBER(args[0])));
    return true;
}

bool sinNative(int argcount, Value *args,Value *result)
{
    if(argcount != 1 || !IS_NUMBER(args[0])){
        runTimeError("sin() expects only one number argunment.");
        return false;
    }
    *result = NUMBER_VAL(sin(AS_NUMBER(args[0])));
    return true;
}

bool cosNative(int argcount, Value *args,Value *result)
{
    if(argcount != 1 || !IS_NUMBER(args[0])){
        runTimeError("cos() expects only one number argunment.");
        return false;
    }
    *result = NUMBER_VAL(cos(AS_NUMBER(args[0])));
    return true;
}

bool randomNative(int argcount, Value *args,Value *result)
{
    if(argcount != 0){
        runTimeError("random() expects no argunments.");
        return false;
    }
    *result = NUMBER_VAL(rand());
    return true;
}

bool printNative(int argcount, Value *args,Value *result)
{
    if(argcount < 1)
    {
        runTimeError("print() expects atleast 1 argunment.");
        return false;
    }
    for(int i = 0; i < argcount; i++)
    {
        printvalue(args[i]);
    }
    printf("\n");
    *result = NULL_VAL;
    return true;
}

bool fmtNative(int argcount, Value *args,Value *result)
{
    if(argcount < 1)
    {
        runTimeError("fmt() expects atleast 1 argunment.");
        return false;
    }
    if(!IS_STRING(args[0]))
    {
        runTimeError("fmt() expects 1st argunment to be a string.");
        return false;
    }
    // String info
    char * string = AS_CSTRING(args[0]);
    int length = AS_STRING(args[0])->length;
    int placeholder = 1;

    // Growable buffer and init
    buffer buff;
    buff.capacity = 0;
    buff.length = 0;
    buff.chars = NULL;

    for(int i = 0; string[i] != '\0'; i++)
    {
        
        if(string[i] == '{' && string[i+1]== '}')
        {
            if(argcount <= 0)
            {
                FREE_ARRAY(char,buff.chars,0);
                runTimeError("fmt() has no argunment left for placeholder %d.",placeholder);
                return false;
            }
            Value value = args[placeholder];
            if(!IS_BOOL(value) && !IS_STRING(value) && !IS_NUMBER(value)){
                FREE_ARRAY(char,buff.chars,0);
                runTimeError("fmt() doesn't support any type of value other than number, string or bool.");
                return false;
            }
            formatValues(value,&buff);
            argcount--;
            placeholder++;

            i++; // Skip the braces
        }else{
            copy2buff(&string[i],1,&buff);
        }
        
    }
    copy2buff("\0",1,&buff);
    OnHeapString * rtrString = takeString(buff.chars,buff.length);

    *result = ONHEAP_VAL(rtrString);
    return true;
    
}
