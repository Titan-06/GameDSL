#include <stdio.h>

#include "common.h"
#include "debug.h"
#include "vm.h"

VM vm;

// Remember the StackTop always points past the top element 
// (So empty stack is it pointing at index 0)
static void resetStack()
{
    vm.stackTop = vm.stack;
}

void pushValue(Value value)
{
    *(vm.stackTop) = value;
    vm.stackTop++;
}

Value popValue()
{
    vm.stackTop--; // Element is not removed exactly but the way functions are setup, Its gone.
    return *(vm.stackTop);
}



void initVM()
{
    resetStack();
}
void freeVM()
{

}
InterpretResult run()
{
    #define READ_BYTE() (*vm.ip++)
    #define READ_CONSTANT() (vm.chunk->constants.values[READ_BYTE()])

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
        disassembleInstruction(vm.chunk,(vm.ip - vm.chunk->code));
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
        case OP_RETURN:
            printvalue(popValue());
            printf("\n");
            return INTERPRET_OK;
        
        default:
            break;
        }
    }

    #undef READ_BYTE
    #undef READ_CONSTANT
}

InterpretResult interpret(Chunk *chunk)
{
    vm.chunk = chunk;
    vm.ip = vm.chunk->code;
    return run();
}
