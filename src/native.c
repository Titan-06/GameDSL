#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <float.h>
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
    if(buff->chars[buff->length] != '\0') buff->length += length;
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
            copy2buff("null",4,buff);
            break;
        case VAL_VEC2:
        {
            char temp[64];
            int length = snprintf(temp,32,"(%g,%g)",AS_VEC2(value).x,AS_VEC2(value).y);
            copy2buff(temp,length,buff);
            break;
        }
    }
}

static bool float_fit(double num)
{
    if(!isfinite(num)){
        return false;
    }
    if(fabs(num) > (double)FLT_MAX)
    {
        return false;
    }
    return true;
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
            if(IS_FUNCTION(value) || IS_NATIVE(value) || IS_ARRAY(value)){
                FREE_ARRAY(char,buff.chars,0);
                runTimeError("fmt() doesn't support functions or arrays.");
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


bool pushNative(int argcount, Value *args,Value *result)
{
    *result = NULL_VAL;
    if(argcount == 2)
    {
        if(!IS_ARRAY(args[0]))
        {
            // Goes to usage error.
        }else{
            if(AS_ARRAY(args[0])->length > 255)
            {
                runTimeError("Arrays are capped at 256 length.");
                return false;
            }
            pushArray(AS_ARRAY(args[0]),args[1],AS_ARRAY(args[0])->length);
            return true;
        }
    }else if(argcount == 3)
    {
        
        if(!IS_ARRAY(args[0]))
        {
            // Goes to usage error.

        } // Alot of checking to get the correct index
        else if(!IS_NUMBER(args[2]) || AS_NUMBER(args[2]) > AS_ARRAY(args[0])->length || AS_NUMBER(args[2]) < 0 || AS_NUMBER(args[2]) != (int)AS_NUMBER(args[2]))
        {
            runTimeError("Invalid index given. It can not be greater than array's length, negative or not a integer.");
            return false;
        }else{
            if(AS_NUMBER(args[2]) > 255)
            {
                runTimeError("Arrays are capped at 256 length.");
                return false;
            }
            if(AS_NUMBER(args[2]))
            pushArray(AS_ARRAY(args[0]),args[1],AS_NUMBER(args[2]));
            return true;
        }
    }
    runTimeError("Invalid argunments. Usage: push(array, value) or push(array, value, index).");
    return false;


}

bool popNative(int argcount, Value *args,Value *result)
{
    if(argcount == 1)
    {
        if(!IS_ARRAY(args[0]))
        {
            // Goes to usage error.
        }else if(AS_ARRAY(args[0])->length < 1)
        {
            runTimeError("Can't use pop() on a empty array.");
            return false;
        }
        else{
            *result = popArray(AS_ARRAY(args[0]),AS_ARRAY(args[0])->length - 1);
            return true;
        }
    }else if(argcount == 2)
    {
        if(!IS_ARRAY(args[0]))
        {
            // Goes to usage error.

        } // Alot of checking to get the correct index
        else if(!IS_NUMBER(args[1]) || AS_NUMBER(args[1]) > (AS_ARRAY(args[0])->length - 1) || AS_NUMBER(args[1]) < 0 || AS_NUMBER(args[1]) != (int)AS_NUMBER(args[1]))
        {
            runTimeError("Invalid index given. It can not be greater than array's max index, negative or not a integer.");
            return false;
        }else{
            *result = popArray(AS_ARRAY(args[0]),AS_NUMBER(args[1]));
            return true;
        }
    }

    runTimeError("Invalid argunments. Usage: pop(array) or pop(array, index).");
    return false;
}

bool vec2Native(int argcount, Value *args,Value *result)
{
    if(argcount != 2 || !IS_NUMBER(args[0]) || !IS_NUMBER(args[1]))
    {
        runTimeError("Invalid argunments. Usage: vec2(x,y) [x and y being float]");
        return false;
    }
    if(!float_fit(AS_NUMBER(args[0])) || !float_fit(AS_NUMBER(args[1])))
    {
        runTimeError("Number is too large to be stored inside float values x and y.");
        return false;
    }
    float x = AS_NUMBER(args[0]);
    float y = AS_NUMBER(args[1]);
    *result = VEC2_VAL(x,y);
    return true;
}

bool floorNative(int argcount, Value *args,Value *result)
{
    if(argcount != 1 || !IS_NUMBER(args[0]))
    {
        runTimeError("Invalid argunments. Usage: floor(x) [x being a number]");
        return false;
    }
    *result = NUMBER_VAL(floor(AS_NUMBER(args[0])));
    return true;
}

bool absNative(int argcount, Value *args,Value *result)
{
    if(argcount != 1 || !IS_NUMBER(args[0]))
    {
        runTimeError("Invalid argunments. Usage: abs(x) [x being a number]");
        return false;
    }
    double a = AS_NUMBER(args[0]);
    if(a < 0)
    {
        *result = NUMBER_VAL(-a);
    }else{
        *result = NUMBER_VAL(a);
    }
    return true;
}

bool lenNative(int argcount, Value *args,Value *result)
{
    if(argcount != 1 || (!IS_STRING(args[0]) && !IS_ARRAY(args[0])))
    {
        runTimeError("Invalid argunments. Usage: len(x) [x being a array or a string]");
        return false;
    }
    if(IS_STRING(args[0]))
    {
        *result = NUMBER_VAL(AS_STRING(args[0])->length);
    }else if(IS_ARRAY(args[0]))
    {
        *result = NUMBER_VAL(AS_ARRAY(args[0])->length);
    }
    return true;
}

bool strNative(int argcount, Value *args,Value *result)
{
    if(argcount != 1)
    {
        runTimeError("Invalid argunments. Usage: str(a) [a can't be a function.]");
        return false;
    }
    if(IS_FUNCTION(args[0]) || IS_NATIVE(args[0]) || IS_ARRAY(args[0]))
    {
        runTimeError("str() doesn't support functions or arrays.");
        return false;
    }
    // Growable buffer and init
    buffer buff;
    buff.capacity = 0;
    buff.length = 0;
    buff.chars = NULL;

    formatValues(args[0],&buff);
    copy2buff("\0",1,&buff);
    OnHeapString * rtrString = copyString(buff.chars,buff.length);

    FREE_ARRAY(char,buff.chars,0);

    *result = ONHEAP_VAL(rtrString);
    return true;
}