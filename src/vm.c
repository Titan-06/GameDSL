#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

#include "common.h"
#include "debug.h"
#include "compiler.h"
#include "vm.h"
#include "onheap.h"
#include "memory.h"
#include "native.h"

VM vm;

// Remember the StackTop always points past the top element 
// (So empty stack is it pointing at index 0)
static void resetStack()
{
    vm.stackTop = vm.stack;
    vm.framecount = 0;
}

void runTimeError(const char *format,...)
{
    va_list args;
    va_start(args,format);
    vfprintf(stderr,format,args);
    va_end(args);
    fputs("\n",stderr);

    // Take which instruction it is at in the chunk, print the line of error through it
    // -1 because vm has already advanced to the next bytecode
    CallFrame * frame = &vm.frames[vm.framecount - 1];
    size_t instruction = frame->ip - frame->function->chunk.code - 1;
    int line = frame->function->chunk.lines[instruction];

    for(int i = vm.framecount - 1; i >= 0; i--)
    {
        CallFrame* frame = &vm.frames[i];
        OnHeapFunction * function = frame->function;

        // -1 because the ip is at next instruction to be executed
        size_t instruction = frame->ip - function->chunk.code - 1; // Byte offset
        fprintf(stderr,"[line %d] in ",function->chunk.lines[instruction]);

        if(function->name == NULL)
        {
            fprintf(stderr,"script\n");
        }else{
            fprintf(stderr,"%s()\n",function->name->chars);
        }
    }

    resetStack();
}

static void defineNative(const char *name,NativeFn function)
{
    // Name and function put on the stack to avoid GC collection
    pushValue(ONHEAP_VAL(copyString(name,(int)strlen(name))));
    pushValue(ONHEAP_VAL(newNative(function)));
    // Set as global
    tableSet(&vm.globals,AS_STRING(vm.stack[0]),vm.stack[1]);
    // popped off since we aint need them
    popValue();
    popValue();
}

void pushValue(Value value)
{
    incRef(value);
    *(vm.stackTop) = value;
    vm.stackTop++;
}

Value popValue()
{
    vm.stackTop--; // Element is not removed exactly but the way functions are setup, Its gone.
    decRef(*(vm.stackTop));
    return *(vm.stackTop);
}

// How far down to look a stack; 0 is top
static Value peek(int distance)
{
    return vm.stackTop[-1 - distance];
}

static bool call(OnHeapFunction* function,int argcount)
{
    if(function->arity != argcount)
    {
        runTimeError("Expected %d argunments but got %d.",function->arity,argcount);
        return false;
    }
    if(vm.framecount == FRAMES_MAX)
    {
        runTimeError("Stack Overflow.");
        return false;
    }

    CallFrame * frame = &vm.frames[vm.framecount++];
    frame->function = function;
    frame->ip = function->chunk.code;

    // Getting the call frame
    frame->slots = vm.stackTop - argcount - 1;
    return true;
}

static bool callValue(Value callee,int argcount)
{
    // The value needs to be a function or a object
    if(IS_ONHEAP(callee))
    {
        switch (ONHEAP_TYPE(callee))
        {
        case ONHEAP_FUNCTION:
            return call(AS_FUNCTION(callee),argcount);
        case ONHEAP_NATIVE:
        {
            NativeFn native = AS_NATIVE(callee);
            Value result = NULL_VAL;
            // Functions fails for any reason (runTime error has alreaady ran inside the fn)
            if(!native(argcount,vm.stackTop-argcount,&result)){
                return false;
            }
            vm.stackTop -= argcount + 1;
            pushValue(result);
            return true;
        }
        case ONHEAP_OBJ:
        {
            OnHeapObj* object = AS_OBJ(callee);
            if(argcount != object->fieldcount)
            {
                runTimeError("Objects need all fields to be initialized.");
                return false;
            }
            Value * values = ALLOCATE(Value,argcount);
            for(int arg = argcount - 1; arg >= 0; arg--)
            {
                values[arg] = popValue();
            }
            popValue();
            pushValue(ONHEAP_VAL(newInstance(object,values)));
            return true;
        }
        default:
            break;
        }
    }

    runTimeError("Can only call functions and classes.");
    return false;
}

static bool isFalsey(Value value)
{
    return (IS_NULL(value) || (IS_BOOL(value) && !AS_BOOL(value)));
}

static void concatenate()
{
    OnHeapString * b = AS_STRING(peek(0));
    OnHeapString * a = AS_STRING(peek(1));

    int length = b->length + a->length;
    char * chars = ALLOCATE(char,length+1);
    memcpy(chars,a->chars,a->length);
    memcpy(chars + a->length,b->chars,b->length);
    chars[length] = '\0';

    popValue();
    popValue();
    OnHeapString *result = takeString(chars,length);
    pushValue(ONHEAP_VAL(result));

}



void initVM()
{
    resetStack();
    vm.onheaps = NULL;
    vm.liveOnHeap = 0;
    initTable(&vm.strings,false);
    initTable(&vm.globals,true);

    // All the Native functions
    defineNative("clock",clockNative);
    defineNative("sqrt",sqrtNative);
    defineNative("sin",sinNative);
    defineNative("cos",cosNative);
    defineNative("random",randomNative);
    defineNative("print",printNative);
    defineNative("fmt",fmtNative);
    defineNative("push",pushNative);
    defineNative("pop",popNative);
    defineNative("vec2",vec2Native);
    defineNative("floor",floorNative);
    defineNative("abs",absNative);
    defineNative("len",lenNative);
    defineNative("str",strNative);
}

void freeVM()
{
    // Supposed to be more than 0 but constant for a script
    printf("------Live Before Free VM: %d\n\n",vm.liveOnHeap);
    
    freeTable(&vm.strings);
    freeTable(&vm.globals);
    freeOnHeaps();
    printf("------Live after the Free VM: %d\n\n",vm.liveOnHeap);
}



InterpretResult run()
{
    CallFrame * frame = &vm.frames[vm.framecount - 1];

    #define READ_BYTE() (*frame->ip++) // WE get the bytecode and move ip forward
    #define READ_CONSTANT() (frame->function->chunk.constants.values[READ_BYTE()])
    #define READ_SHORT() \
        (frame->ip += 2,(uint16_t) ((frame->ip[-2] << 8) | frame->ip[-1]))
    
    // Constant is treated as the index
    #define READ_STRING() AS_STRING(READ_CONSTANT()) 
    
    //Do while is done to ensure they are in the same scope
    #define BINARY_OP(op) \  
        do{ \
            if(IS_NUMBER(peek(0)) && IS_NUMBER(peek(1))) \
            { \
                double b = AS_NUMBER(popValue()); \
                double a = AS_NUMBER(popValue()); \
                pushValue(NUMBER_VAL(a op b)); \
            }else if(IS_VEC2(peek(0)) && IS_VEC2(peek(1))) \
            { \
                Vec2 b = AS_VEC2(popValue()); \
                Vec2 a = AS_VEC2(popValue()); \
                Value result = VEC2_VAL(a.x op b.x, a.y op b.y); \
                pushValue(result); \
            }else \
            { \
                runTimeError("Operands must be Vec2 or Number."); \
                return INTERPRET_RUNTIME_ERROR; \
            } \
        }while(false)

    while(1)
    {
        #ifdef DEBUG_TRACE_EXEC
        printf("     ");
        for(Value *slot = vm.stack; slot < vm.stackTop; slot++){
            printf("[");
            printvalue(*slot);
            printf("]");
        }
        printf("\n");
        disassembleInstruction(&frame->function->chunk,(int)(frame->ip - frame->function->chunk.code));
        #endif
        uint8_t instruction;
        switch (instruction = READ_BYTE())
        {
        case OP_CONSTANT:
            Value constant = READ_CONSTANT(); // Whatever after the opcode is used as a index
            printvalue(constant);
            pushValue(constant);
            printf("\n");
            break;
        case OP_ARR_FILL:
        {
            uint8_t size = READ_BYTE();
            OnHeapArray* arr = NULL;
            if(size <= 0)
            {
                arr = makeArray(0,NULL);
            }else{
                arr = makeArray(size,vm.stackTop - size);
                for(int i = 0; i < size;i++) popValue();
            }
            pushValue(ONHEAP_VAL(arr));
            break;
        }
        case OP_GET_INDEX:
        {
            if(!IS_NUMBER(peek(0)) || AS_NUMBER(peek(0)) < 0 || AS_NUMBER(peek(0)) != (int)AS_NUMBER(peek(0)))
            {
                runTimeError("Index has to be positive integer.");
                return INTERPRET_RUNTIME_ERROR;
            }

            if(IS_ARRAY(peek(1)))
            {
                Value idx = popValue();
                OnHeapArray* array = AS_ARRAY(popValue());
                double index = AS_NUMBER(idx);
                if(index > array->length - 1){
                    runTimeError("Indexing out of bounds.");
                    return INTERPRET_RUNTIME_ERROR;
                }
                pushValue(array->arr[(int)index]);
            }else if(IS_STRING(peek(1)))
            {
                Value idx = popValue();
                OnHeapString* str = AS_STRING(popValue());
                double index = AS_NUMBER(idx);
                if(index > str->length - 1)
                {
                    runTimeError("Indexing out of bounds.");
                    return INTERPRET_RUNTIME_ERROR;
                }
                OnHeapString * character = copyString(&str->chars[(int)index],1);
                pushValue(ONHEAP_VAL(character));
            }else{
                runTimeError("Can only use getting index for arrays and strings.");
                return INTERPRET_RUNTIME_ERROR;
            }
            
            break;
        }
        case OP_SET_INDEX:
        {
            
            if(!IS_NUMBER(peek(1)) || (AS_NUMBER(peek(1)) < 0) || AS_NUMBER(peek(1)) != (int)AS_NUMBER(peek(1)))
            {
                runTimeError("Index has to be positive integer.");
                return INTERPRET_RUNTIME_ERROR;
            }
            if(!IS_ARRAY(peek(2)))
            {
                runTimeError("Can only use setting index for arrays.");
                return INTERPRET_RUNTIME_ERROR;
            }
            Value newvalue = popValue();
            Value arg = popValue();
            OnHeapArray* array = AS_ARRAY(popValue());
            double index = AS_NUMBER(arg);
            if(index > array->length - 1){
                runTimeError("Indexing out of bounds.");
                return INTERPRET_RUNTIME_ERROR;
            }
            incRef(newvalue);
            decRef(array->arr[(int)index]);
            array->arr[(int)index] = newvalue;
            pushValue(newvalue);
            break;
        }
        case OP_NULL: pushValue(NULL_VAL); break;
        case OP_TRUE: pushValue(BOOL_VAL(true)); break;
        case OP_FALSE: pushValue(BOOL_VAL(false)); break;
        case OP_POP: popValue(); break;
        case OP_GET_LOCAL:
        {
            // look somewhere below the stack , push that value again on the stack
            uint8_t slot = READ_BYTE();
            pushValue(frame->slots[slot]);
            break;
        }
        case OP_SET_LOCAL:
        {
            // Look at top of the stack to change some slot from below
            uint8_t slot = READ_BYTE();
            frame->slots[slot] = peek(0);
            incRef(peek(0));
            break;
        }
        case OP_DEFINE_GLOBAL:
        {
            OnHeapString * name = READ_STRING();
            tableSet(&vm.globals,name,peek(0));
            popValue();
            break;
        }
        case OP_GET_GLOBAL:
        {
            OnHeapString * name = READ_STRING();
            Value value;
            if(!tableGet(&vm.globals,name,&value))
            {
                runTimeError("Undefined Variable '%s'.",name->chars);
                return INTERPRET_RUNTIME_ERROR;
            }
            pushValue(value);
            break;
        }
        case OP_SET_GLOBAL:
        {
            OnHeapString * name = READ_STRING();
            if(tableSet(&vm.globals,name,peek(0))) // If it is a new key
            {
                tableDelete(&vm.globals,name);
                runTimeError("Undefined Variable '%s'.",name->chars);
                return INTERPRET_RUNTIME_ERROR;
            }else{
                Value value;
                tableGet(&vm.globals,name,&value);
            }
            break;
        }
        case OP_GET_PROP:
        {
            if(IS_VEC2(peek(0)))
            {
                OnHeapString * name = READ_STRING();
                Value val = popValue();
                if(strcmp("x",name->chars)== 0)
                {
                    pushValue(NUMBER_VAL(AS_VEC2(val).x));
                }else if(strcmp("y",name->chars)== 0)
                {
                    pushValue(NUMBER_VAL(AS_VEC2(val).y));
                }else{
                    runTimeError("Vec2 only has properties x and y.");
                    return INTERPRET_RUNTIME_ERROR;
                }
            }else if(IS_INSTANCE(peek(0)))
            {
                OnHeapInstance * inst = AS_INSTANCE(peek(0));
                OnHeapString * name = READ_STRING();
                int field = propInFields(inst->object->fields,name,inst->object->fieldcount);
                if(field == -1)
                {
                    runTimeError("Property doesn't exist in the object.");
                    return INTERPRET_RUNTIME_ERROR;
                }
                popValue();
                pushValue(inst->values[field]);
            }else{
                runTimeError("Getting properties is only supported for vec2 and objects.");
                return INTERPRET_RUNTIME_ERROR;
            }
            break;
        }
        case OP_SET_PROP:
        {
            if(IS_INSTANCE(peek(1)))
            {
                OnHeapInstance * inst = AS_INSTANCE(peek(1));
                OnHeapString * name = READ_STRING();
                int field = propInFields(inst->object->fields,name,inst->object->fieldcount);
                if(field == -1)
                {
                    runTimeError("Property doesn't exist in the object.");
                    return INTERPRET_RUNTIME_ERROR;
                }
                Value toset = popValue();
                incRef(toset);
                decRef(inst->values[field]);
                inst->values[field] = toset;
                popValue();
                pushValue(toset);
            }else{
                runTimeError("Setting properties is only supported for objects.");
                return INTERPRET_RUNTIME_ERROR;
            }
            break;
        }
        case OP_NEGATE:
            if(!IS_NUMBER(peek(0)))
            {
                runTimeError("Operand must be a number.");
                return INTERPRET_RUNTIME_ERROR;
            }
            pushValue(NUMBER_VAL(-AS_NUMBER(popValue())));
            break;
        case OP_ADD :{
            if(IS_STRING(peek(0)) && IS_STRING(peek(1)))
            {
                concatenate();
            }else if(IS_NUMBER(peek(0)) && IS_NUMBER(peek(1)))
            {
                double b = AS_NUMBER(popValue());
                double a = AS_NUMBER(popValue());
                pushValue(NUMBER_VAL(a + b));
            }else if(IS_VEC2(peek(0)) && IS_VEC2(peek(1)))
            {
                Vec2 b = AS_VEC2(popValue());
                Vec2 a = AS_VEC2(popValue());
                Value result = VEC2_VAL(a.x + b.x, a.y + b.y);
                pushValue(result);
            }
            else{
                runTimeError("Both operands must be of either string or number type.");
                return INTERPRET_RUNTIME_ERROR;
            }
            break;
        }
        case OP_SUBTRACT: BINARY_OP(-); break;
        case OP_MULTIPLY: BINARY_OP(*); break;
        case OP_DIVIDE: BINARY_OP(/); break;
        case OP_REMAINDER:
        {
            if(!IS_NUMBER(peek(0)) || !IS_NUMBER(peek(1))) 
            { 
                runTimeError("Operands must be number."); 
                return INTERPRET_RUNTIME_ERROR; 
            } 
            double b = AS_NUMBER(popValue()); 
            double a = AS_NUMBER(popValue()); 
            pushValue(NUMBER_VAL(fmod(a,b)));
            break;
        }
        case OP_NOT: pushValue(BOOL_VAL(isFalsey(popValue()))); break;
        case OP_EQUAL:{
            Value b = popValue();
            Value a = popValue();
            pushValue(BOOL_VAL(valuesEqual(a,b)));
            break;
        }
        case OP_GREATER:
        case OP_LESS:
        {
            if(!IS_NUMBER(peek(0)) || !IS_NUMBER(peek(1)))
            {
                runTimeError("Operands must be numbers.");
                return INTERPRET_RUNTIME_ERROR;
            }
            double b = AS_NUMBER(popValue());
            double a = AS_NUMBER(popValue());
            pushValue(BOOL_VAL(instruction == OP_GREATER ? a > b : a < b));
            break;
        }   
        case OP_JUMP:
        {
            uint16_t offset = READ_SHORT();
            frame->ip += offset;
            break;
        }
        case OP_JUMP_IF_FALSE:
        {
            uint16_t offset = READ_SHORT();
            if(isFalsey(peek(0))) frame->ip += offset;
            break;
        }
        case OP_LOOP:
        {
            uint16_t offset = READ_SHORT();
            frame->ip -= offset;
            break;
        }
        case OP_CALL:
        {
            int argcount = READ_BYTE();
            if(!callValue(peek(argcount),argcount))
            {
                return INTERPRET_RUNTIME_ERROR;
            }
            frame = &vm.frames[vm.framecount - 1];
            break;
        }
        case OP_RETURN:
        {
            Value result = *(--vm.stackTop);
            vm.framecount--;

            while(vm.stackTop > frame->slots)
            {
                Value discarded = *(--vm.stackTop);
                decRef(discarded);
            }
            
            if(vm.framecount == 0)
            {
                decRef(result);
                return INTERPRET_OK;
            }

            *vm.stackTop = result;
            vm.stackTop++;

            frame = &vm.frames[vm.framecount - 1];
            break;
        }
        case OP_OBJ:
        {
            int fieldCount = AS_NUMBER(popValue());

            OnHeapString * name = READ_STRING();
            OnHeapString ** fields = ALLOCATE(OnHeapString *,fieldCount);
            for(int i = fieldCount - 1; i >= 0; i--)
            {
                OnHeapString * name = AS_STRING(popValue());
                if(propInFields(fields,name,fieldCount) != -1)
                {
                    FREE_ARRAY(OnHeapString*,fields,fieldCount);
                    runTimeError("Can't have duplicate fields in the object.");
                    return INTERPRET_RUNTIME_ERROR;
                }
                fields[i] = name;
            } 
            pushValue(ONHEAP_VAL(newObj(name,fields,fieldCount)));
            break;
        }
        
        default:
            break;
        }
    }

    #undef READ_BYTE
    #undef READ_CONSTANT
    #undef READ_STRING
    #undef READ_SHORT
    #undef BINARY_OP
}

InterpretResult interpret(const char *source)
{
    OnHeapFunction* function = compile(source);
    if(function == NULL) return INTERPRET_COMPILE_ERROR;

    incRef(ONHEAP_VAL(function));
    pushValue(ONHEAP_VAL(function));
    callValue(ONHEAP_VAL(function),0);

    return run();
}
