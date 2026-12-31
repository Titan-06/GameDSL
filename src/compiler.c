#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "compiler.h"
#include "scanner.h"
#include "onheap.h"

#ifdef DEBUG_PRINT_CODE
#include "debug.h"
#endif

typedef struct 
{
    Token current;
    Token previous;
    bool hadError;
    bool panicMode;
}Parser;

typedef enum
{
    PREC_NONE,
    PREC_ASSIGNMENT, // =
    PREC_OR, // or
    PREC_AND, // and
    PREC_EQUALITY, // == and !=
    PREC_COMPARISON, // < > <= >=
    PREC_TERM, // + -
    PREC_FACTOR, // * /
    PREC_UNARY, // ! -
    PREC_CALL, // . () []
    PREC_PRIMARY, 
}Precedence;

typedef void (*ParseFn)(bool canAssign);

typedef struct 
{
    ParseFn prefix;
    ParseFn infix;
    Precedence precedence;
}ParseRule;

typedef struct
{
    Token name;
    int depth;
}Local;

typedef enum
{
    TYPE_FUNCTION,
    TYPE_SCRIPT,
}FunctionType;

typedef struct Compiler
{
    struct Compiler * enclosing;
    OnHeapFunction *function;
    FunctionType type;

    Local locals[UINT8_COUNT];
    int localCount;
    int scopeDepth;
}Compiler;

typedef struct loop
{
    struct loop * enclosing;
    int start;
    int end;
}loop;

Parser parser;
Compiler * current = NULL; // We need different compilers alive at same time
loop * currentLoop = NULL;
Chunk * compilingChunk;

static void startLoop(loop * newloop)
{
    newloop->enclosing = currentLoop;
    currentLoop = newloop;
}

static void endLoop(loop * newloop)
{
    currentLoop = currentLoop->enclosing;
}

static Chunk *currentChunk()
{
    return &current->function->chunk;
}

static void errorAt(Token *token, const char *message)
{
    if(parser.panicMode) return;
    parser.panicMode = true;
    fprintf(stderr,"[line %d] Error",token->line);

    if(token->type == TOKEN_EOF)
    {
        fprintf(stderr," at end.");
    }
    else if(token->type == TOKEN_ERROR)
    {
        // Nothing
    }
    else{
        fprintf(stderr," at '%.*s' with token type %d",token->length,token->start,token->type);
    }
    fprintf(stderr,": %s\n",message);
    parser.hadError = true;
}

// One for the previous for token, One for current

static void error(const char *message)
{
    errorAt(&parser.previous,message);
}

static void errorAtCurrent(const char *message)
{
    errorAt(&parser.current,message);
}

static void advance()
{
    // Both previous and current token are saved at the same time
    parser.previous = parser.current;

    while(1)
    {
        parser.current = scanToken();
        if(parser.current.type != TOKEN_ERROR) break;

        errorAtCurrent(parser.current.start);
    }
}

static void consume(TokenType type, const char *message)
{
    if(parser.current.type == type) 
    {
        advance();
        return;
    }

    errorAtCurrent(message);
}

static bool check(TokenType type)
{
    return parser.current.type == type;
}

static bool match(TokenType type)
{
    if(!check(type)) return false;
    advance();
    return true;
}

static void emitByte(uint8_t byte)
{
    writeChunk(currentChunk(),byte,parser.current.line);
}

static void emitByteS(uint8_t byte1, uint8_t byte2)
{
    emitByte(byte1);
    emitByte(byte2);
}

static void emitLoop(int loopStart)
{
    emitByte(OP_LOOP);

    int offset = currentChunk()->count - loopStart + 2;
    if(offset > UINT16_MAX) error("Loop body too large");

    // This is what you call Big Endian (I think)
    emitByte((offset >> 8) & 0xFF);
    emitByte(offset & 0xFF);
}

static int emitJump(uint8_t instruction)
{
    emitByte(instruction);
    // Using two byte operand beacuse we will need larger jump distances
    emitByte(0xFF);
    emitByte(0xFF);
    return currentChunk()->count - 2;
}

static void emitReturn()
{
    emitByte(OP_NULL);
    emitByte(OP_RETURN);
}

static uint8_t makeConstant(Value number)
{
    int constant = addConstant(currentChunk(),number);

    if(constant > UINT8_MAX){
        error("To many constants in one chunk.");
        return 0;
    }

    return constant;
}

static void patchJump(int offset)
{
    // -2 is adjust for the bytecode for the jump offset itself
    int jump = currentChunk()->count - offset -2;

    if(jump > UINT8_MAX)
    {
        error("Too much code to jump over.");
    }

    currentChunk()->code[offset] = (jump >> 8) & 0xFF;
    currentChunk()->code[offset + 1] = jump & 0xFF;
}

static void emitConstant(Value number)
{
    emitByteS(OP_CONSTANT,makeConstant(number));
}

static void initCompiler(Compiler * compiler,FunctionType type)
{
    compiler->enclosing = current;
    compiler->function = NULL;
    compiler->type = type;
    compiler->localCount = 0;
    compiler->scopeDepth = 0;
    compiler->function = newFunction();
    current = compiler;

    if(type != TYPE_SCRIPT)
    {
        current->function->name = copyString(parser.previous.start,parser.previous.length);
    }

    // The compiler is claiming the slot zero for VM's use
    Local *local =&current->locals[current->localCount++];
    local->depth = 0;
    local->name.start = "";
    local->name.length = 0;
}

static OnHeapFunction* endCompiler()
{
    emitReturn();
    OnHeapFunction *function = current->function; 

    #ifdef DEBUG_PRINT_CODE
        if(!parser.hadError)
        {
            disassembleChunk(currentChunk(),function->name != NULL ? function->name->chars : "<script>");
        }  
    #endif
    current = current->enclosing;
    return function;
}

static void beginScope()
{
    current->scopeDepth++;
}
static void endScope()
{
    current->scopeDepth--;
    // Run till we pop all the values above our current tscope depth
    while(current->localCount > 0 && current->locals[current->localCount - 1].depth > current->scopeDepth)
    {
        emitByte(OP_POP);
        current->localCount--;
    }
}

static void expression();
static void statement();
static void declaration();
static ParseRule * getRule(TokenType type);
static void parsePrecedence(Precedence precedence);

static void markInitialized()
{
    if(current->scopeDepth == 0) return;
    current->locals[current->localCount - 1].depth = current->scopeDepth;
}

static void defineVariable(uint8_t global)
{
    if(current->scopeDepth > 0)
    {
        // This stops the use of the variable until its initialzed
        markInitialized();
        return;
    }
    emitByteS(OP_DEFINE_GLOBAL,global); // global is the index here
}

static uint8_t argunmentList()
{
    uint8_t argcount = 0;
    if(!check(TOKEN_RIGHT_PAREN))
    {
        do{
            expression();

            if(argcount == 255)
            {
                error("Cant have more than 255 argunments.");
            }

            argcount++;
        }while(match(TOKEN_COMMA));
    }

    consume(TOKEN_RIGHT_PAREN,"Expect ')' after argunment.");
    return argcount;
}

static void and_(bool canAssign)
{
    // Jump directly if the first condition is false
    int endJump = emitJump(OP_JUMP_IF_FALSE);

    // else pop the evaluated value off the stack and then evaluate next expression
    emitByte(OP_POP);
    parsePrecedence(PREC_AND);

    patchJump(endJump);
}

static uint8_t identifierConstant(Token *name)
{
    return makeConstant(ONHEAP_VAL(copyString(name->start,name->length)));
}

static bool identifiersEqual(Token *a,Token *b)
{
    if(a->length != b->length) return false;
    return memcmp(a->start,b->start,a->length) == 0;
}

static int resolveLocal(Compiler *compiler,Token *name)
{
    for(int i = compiler->localCount - 1; i >= 0; i--)
    {
        Local *local = &compiler->locals[i];
        if(identifiersEqual(&local->name,name))
        {
            if(local->depth == -1) error("Can't read local variable in its own intializer.");                     
            return i;
        }
    }
    return -1;
}

static void addLocal(Token name)
{
    if(current->localCount == UINT8_COUNT)
    {
        error("Too many local variables in a function.");
        return;
    }

    Local * local = &current->locals[current->localCount++];
    // The string here is directly from the token of the identifer which stores name directly from source code
    local->name = name; 
    local->depth = -1; // uinitizalized
}

static void declareVariable()
{
    // GLobal variables are implicity declared
    if(current->scopeDepth == 0) return;

    Token *name = &parser.previous;
    // To see if we have another variable declared in the same scope with same name
    for(int i = current->localCount - 1; i >= 0; i--)
    {
        Local *local = &current->locals[i];
        if(local->depth != -1 && local->depth < current->scopeDepth)
        {
            break;
        }
        if(identifiersEqual(name,&local->name))
        {
            error("Already variable with this name in scope.");
        }
    }
    addLocal(*name);
}

static uint8_t parseVariable(const char *errorMessage)
{
    consume(TOKEN_IDENTIFIER,errorMessage);

    declareVariable();
    if(current->scopeDepth > 0) return 0; // Anything thats not global scope

    return identifierConstant(&parser.previous);
}

static void binary( bool canAssign)
{
    // Remember the operator
    TokenType operatorType = parser.previous.type;

    ParseRule * rule = getRule(operatorType);
    // We then parse it one higher precdence , to continue left associativity of binary operators
    // 1 + 2 + 3 + 4 = ( ( 1 + 2 ) + 3 ) + 4 ; we want it like this
    parsePrecedence((Precedence)(rule->precedence + 1)); 

    switch(operatorType)
    {
        case TOKEN_PLUS: emitByte(OP_ADD); break;
        case TOKEN_MINUS: emitByte(OP_SUBTRACT); break;
        case TOKEN_STAR: emitByte(OP_MULTIPLY); break;
        case TOKEN_SLASH: emitByte(OP_DIVIDE); break;
        case TOKEN_PERCENT: emitByte(OP_REMAINDER); break;
        case TOKEN_GREATER: emitByte(OP_GREATER); break;
        case TOKEN_LESS: emitByte(OP_LESS); break;
        case TOKEN_EQUAL_EQUAL: emitByte(OP_EQUAL); break;
        case TOKEN_GREATER_EQUAL: emitByteS(OP_LESS,OP_NOT); break;
        case TOKEN_LESS_EQUAL: emitByteS(OP_GREATER,OP_NOT); break;
        case TOKEN_BANG_EQUAL: emitByteS(OP_EQUAL,OP_NOT); break;
        default: return; // Unreachable
    }
}

static void call(bool canAssign)
{
    uint8_t argcount = argunmentList();
    emitByteS(OP_CALL,argcount);
}

static void indexing(bool canAssign)
{
    if(!match(TOKEN_RIGHT_SQUARE))
    {
        expression();
        consume(TOKEN_RIGHT_SQUARE,"Expect ']' after indexing.");
    }else{
        error("Expect '[' for indexing in a array.");
        return;
    }
    if(canAssign && match(TOKEN_EQUAL))
    {
        expression();
        emitByte(OP_SET_INDEX);
    }else{
        emitByte(OP_GET_INDEX);
    }
}

static void literal(bool canAssign)
{
    TokenType type = parser.previous.type;
    switch(type)
    {
        case TOKEN_TRUE: emitByte(OP_TRUE); break;
        case TOKEN_FALSE: emitByte(OP_FALSE); break;
        case TOKEN_NULL: emitByte(OP_NULL); break;
        default: return;
    }
}


static void grouping(bool canAssign)
{
    // Consumes any expression inside the brackets , and then the closing bracket
    expression();
    consume(TOKEN_RIGHT_PAREN,"Expected ')' after experssion.");
}

static void number(bool canAssign)
{
    double value = strtod(parser.previous.start,NULL);
    emitConstant(NUMBER_VAL(value));
}

static void or_(bool canAssign)
{
    
    int elseJump = emitJump(OP_JUMP_IF_FALSE); // If its falsy , it does a tiny jump and just skips the next JUMP statement
    int endJump = emitJump(OP_JUMP); // If the value is truthy it jumps and goes directly to exuting code 

    patchJump(elseJump);
    emitByte(OP_POP);

    parsePrecedence(PREC_OR);
    patchJump(endJump);
}

static void string(bool canAssign)
{
    // The +1 and -2 trim the quotation marks
    emitConstant(ONHEAP_VAL(copyString(parser.previous.start + 1,parser.previous.length-2)));
}

static void array(bool canAssign)
{
    int length = 0;    
    if(!check(TOKEN_RIGHT_SQUARE))
    {
        do{
            expression();
            length++;
            if(length > 255)
            {
                errorAtCurrent("Too many elements in the array. Max is 256.");
                return;
            }
        }while(match(TOKEN_COMMA));
    }
    consume(TOKEN_RIGHT_SQUARE,"Expect ']' at the end of a array");
    emitByteS(OP_ARR_FILL,length);
}

static void dot(bool canAssign)
{
    consume(TOKEN_IDENTIFIER,"Expect a identifer after a dot.");
    uint8_t name = identifierConstant(&parser.previous);

    if(canAssign && match(TOKEN_EQUAL))
    {
        expression();
        emitByteS(OP_SET_PROP,name);

    }else{
        emitByteS(OP_GET_PROP,name);
    }
    
}

static void namedVariable(Token name, bool canAssign)
{
    uint8_t getOp,setOp;
    int arg = resolveLocal(current,&name);  
    if(arg != -1)
    {
        getOp = OP_GET_LOCAL;
        setOp = OP_SET_LOCAL;
    }else{
        arg = identifierConstant(&name);
        getOp = OP_GET_GLOBAL;
        setOp = OP_SET_GLOBAL;
    }
    if(canAssign && match(TOKEN_EQUAL))
    {
        expression();
        emitByteS(setOp,(uint8_t)arg);
    }else{
        emitByteS(getOp,(uint8_t)arg);
    }
}

static void variable(bool canAssign)
{
    namedVariable(parser.previous,canAssign);
}

static void unary(bool canAssign)
{
    TokenType opertaorType = parser.previous.type;

    // Compile the operand
    parsePrecedence(PREC_UNARY);

    // Emit the operator instruction
    switch(opertaorType){
        case TOKEN_MINUS: emitByte(OP_NEGATE); break;
        case TOKEN_BANG: emitByte(OP_NOT); break;
        default: return;
    }
}

// Prefix , infix and precedence Table 
ParseRule rules[] = {
  [TOKEN_LEFT_PAREN]    = {grouping, call,   PREC_CALL},
  [TOKEN_RIGHT_PAREN]   = {NULL,     NULL,   PREC_NONE},
  [TOKEN_LEFT_BRACE]    = {NULL,     NULL,   PREC_NONE}, 
  [TOKEN_RIGHT_BRACE]   = {NULL,     NULL,   PREC_NONE},
  [TOKEN_LEFT_SQUARE]    = {array,   indexing,   PREC_CALL}, 
  [TOKEN_RIGHT_SQUARE]   = {NULL,     NULL,   PREC_NONE},
  [TOKEN_COMMA]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_DOT]           = {NULL,     dot,   PREC_CALL},
  [TOKEN_MINUS]         = {unary,    binary, PREC_TERM},
  [TOKEN_PLUS]          = {NULL,     binary, PREC_TERM},
  [TOKEN_SEMICOLON]     = {NULL,     NULL,   PREC_NONE},
  [TOKEN_SLASH]         = {NULL,     binary, PREC_FACTOR},
  [TOKEN_STAR]          = {NULL,     binary, PREC_FACTOR},
  [TOKEN_PERCENT]     = {NULL,     binary, PREC_FACTOR},
  [TOKEN_BANG]          = {unary,     NULL,   PREC_NONE},
  [TOKEN_BANG_EQUAL]    = {NULL,     binary,   PREC_EQUALITY},
  [TOKEN_EQUAL]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_EQUAL_EQUAL]   = {NULL,     binary,   PREC_EQUALITY},
  [TOKEN_GREATER]       = {NULL,     binary,   PREC_COMPARISON},
  [TOKEN_GREATER_EQUAL] = {NULL,     binary,   PREC_COMPARISON},
  [TOKEN_LESS]          = {NULL,     binary,   PREC_COMPARISON},
  [TOKEN_LESS_EQUAL]    = {NULL,     binary,   PREC_COMPARISON},
  [TOKEN_IDENTIFIER]    = {variable,     NULL,   PREC_NONE},
  [TOKEN_STRING]        = {string,     NULL,   PREC_NONE},
  [TOKEN_NUMBER]        = {number,   NULL,   PREC_NONE},
  [TOKEN_AND]           = {NULL,     and_,   PREC_AND},
  [TOKEN_ELSE]          = {NULL,     NULL,   PREC_NONE},
  [TOKEN_FALSE]         = {literal,     NULL,   PREC_NONE},
  [TOKEN_FOR]           = {NULL,     NULL,   PREC_NONE},
  [TOKEN_FN]           = {NULL,     NULL,   PREC_NONE},
  [TOKEN_IF]            = {NULL,     NULL,   PREC_NONE},
  [TOKEN_NULL]           = {literal,     NULL,   PREC_NONE},
  [TOKEN_OR]            = {NULL,     or_,   PREC_OR},
  [TOKEN_RETURN]        = {NULL,     NULL,   PREC_NONE},
  [TOKEN_TRUE]          = {literal,     NULL,   PREC_NONE},
  [TOKEN_LET]           = {NULL,     NULL,   PREC_NONE},
  [TOKEN_WHILE]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_ERROR]         = {NULL,     NULL,   PREC_NONE},
  [TOKEN_EOF]           = {NULL,     NULL,   PREC_NONE},
};

static void parsePrecedence(Precedence precedence)
{
    advance();
    ParseFn prefixRule = getRule(parser.previous.type)->prefix;
    if(prefixRule == NULL)
    {
        error("Expected expression.");
        return;
    }

    bool canAssign = precedence <= PREC_ASSIGNMENT;
    prefixRule(canAssign);

    while (precedence <= getRule(parser.current.type)->precedence)
    {
        advance();
        ParseFn infixRule = getRule(parser.previous.type)->infix;
        infixRule(canAssign);
    }

    // Assignment aint valid if we already in some expression 
    if(canAssign && match(TOKEN_EQUAL))
    {
        error("Invalid assignment target.");
    }
}

static ParseRule * getRule(TokenType type)
{
    return &rules[type];
}

static void expression()
{
    parsePrecedence(PREC_ASSIGNMENT);
}

static void block()
{
    while(!check(TOKEN_RIGHT_BRACE) && !check(TOKEN_EOF))
    {
        declaration();
    }
    consume(TOKEN_RIGHT_BRACE,"Expect '}' after a block.");
}

static void function(FunctionType type)
{
    Compiler compiler;
    initCompiler(&compiler,type);
    beginScope();

    // Compiler the paramter list 
    consume(TOKEN_LEFT_PAREN,"Expect '(' after a function name.");
    if(!check(TOKEN_RIGHT_PAREN))
    {
        do{
            current->function->arity++;
            if(current->function->arity > 255)
            {
                errorAtCurrent("Cant have more than 255 parameters.");
            }
            uint8_t paramConstant = parseVariable("Expect a parameter name.");
            defineVariable(paramConstant);
        }while(match(TOKEN_COMMA));
    }
    consume(TOKEN_RIGHT_PAREN,"Expect ')' after the parameters.");

    // The body
    consume(TOKEN_LEFT_BRACE,"Expect '{' before a function body.");
    block();

    // Create a function object
    OnHeapFunction * function = endCompiler();
    emitByteS(OP_CONSTANT,makeConstant(ONHEAP_VAL(function)));

}

static void fnDeclaration()
{
    uint8_t global = parseVariable("Expect function name.");
    markInitialized();
    function(TYPE_FUNCTION);
    defineVariable(global);
}

static void varDeclaration()
{
    uint8_t global = parseVariable("Expect a variable name.");

    if(match(TOKEN_EQUAL))
    {
        expression();
    }else{
        // This assigns null to variable that are declared without assignment
        emitByte(OP_NULL);
    }
    consume(TOKEN_SEMICOLON,"Expect ';' after variable declaration.");
    defineVariable(global);
}

static void objectDeclaration()
{
    consume(TOKEN_IDENTIFIER,"Expect object name.");
    uint8_t nameConstant = identifierConstant(&parser.previous);
    declareVariable();

    int fieldCount = 0;
    
    consume(TOKEN_LEFT_BRACE,"Expect '{' before object body.");
    do{
        if(fieldCount == 255)
        {
            errorAtCurrent("Cant have more than 255 fields.");
        }
        consume(TOKEN_IDENTIFIER,"Expect a field in a object body.");
        uint8_t field = identifierConstant(&parser.previous);
        emitByteS(OP_CONSTANT,field); // All the fields Stored
        fieldCount++;
    }while(match(TOKEN_COMMA));

    emitConstant(NUMBER_VAL(fieldCount));
    emitByteS(OP_OBJ,nameConstant);

    consume(TOKEN_RIGHT_BRACE,"Expect '}' after object body.");

    defineVariable(nameConstant); // Dont want the body to refer to the class in anyway.
}

static void ifStatement()
{
    // By how calculation is done,
    // If, If is false , ip goes to OP_POP and then executes the else statement
    // If, If is true, ip skips the jump, executes the then branch and then jumps skipping else
    consume(TOKEN_LEFT_PAREN,"Expect '(' after an if.");
    expression();
    consume(TOKEN_RIGHT_PAREN,"Expect ')' after an condition.");

    int thenJump = emitJump(OP_JUMP_IF_FALSE);
    emitByte(OP_POP);
    statement();

    int elseJump = emitJump(OP_JUMP);

    patchJump(thenJump);
    emitByte(OP_POP);

    if(match(TOKEN_ELSE)) statement();

    patchJump(elseJump);
}

static void expressionStatement()
{
    expression();
    consume(TOKEN_SEMICOLON,"Expect semicolon ';' after a expression.");
    emitByte(OP_POP);
}

static void forStatement()
{
    loop newloop;
    startLoop(&newloop);

    beginScope();
    consume(TOKEN_LEFT_PAREN,"Expect '(' after a for statement.");
    if(match(TOKEN_SEMICOLON)){
        // No intializer
    }else if(match(TOKEN_LET)){
        varDeclaration();
    }else{
        expressionStatement();
    }                                                                                                                   

    int loopStart = currentChunk()->count;

    int exitJump = -1;
    if(!match(TOKEN_SEMICOLON))
    {
        expression();
        consume(TOKEN_SEMICOLON,"Expect ';' after a condition.");

        //Jump out if the condition is false
        exitJump = emitJump(OP_JUMP_IF_FALSE);
        emitByte(OP_POP);
    }

    if(!match(TOKEN_RIGHT_PAREN))
    {
        int bodyJump = emitJump(OP_JUMP);

        int incrementStart = currentChunk()->count;
        expression();
        emitByte(OP_POP);
        consume(TOKEN_RIGHT_PAREN,"Expect ')' after the for clauses.");

        emitLoop(loopStart);
        loopStart = incrementStart;
        patchJump(bodyJump);
    }
    newloop.start =  loopStart;
    newloop.end = -1; // Since we dont know rn

    statement();

    emitLoop(loopStart);

    if(exitJump != -1)
    {
        patchJump(exitJump);
        emitByte(OP_POP);
    }
    if(currentLoop->end != -1) patchJump(currentLoop->end); // Patching after pop since they are unconditional jumps

    endLoop(&newloop);
    endScope();
}

static void returnStatement()
{
    if(current->type == TYPE_SCRIPT)
    {
        error("Can't return from top-level code.");
    }

    if(match(TOKEN_SEMICOLON))
    {
        emitReturn();
    }else{
        expression();
        consume(TOKEN_SEMICOLON,"Expect ';' after a return value.");
        emitByte(OP_RETURN);
    }
}

static void whileStatement()
{
    loop newloop;
    startLoop(&newloop);

    int loopStart = currentChunk()->count; // Record where to jump back to, once body is execeuted 

    consume(TOKEN_LEFT_PAREN,"Expect '(' after a while.");
    expression();
    consume(TOKEN_RIGHT_PAREN,"Expect ')' after condition.");

    int exitJump = emitJump(OP_JUMP_IF_FALSE);
    emitByte(OP_POP);

    newloop.start = loopStart;
    newloop.end = -1; // Since we dont know rn

    statement();

    emitLoop(loopStart);
    
    patchJump(exitJump);
    emitByte(OP_POP);

    patchJump(currentLoop->end); // Patching after pop since they are unconditional jumps
    endLoop(&newloop);
}

static void continueStatement()
{
    consume(TOKEN_SEMICOLON,"Expect a ';' after a continue statement.");
    if(currentLoop == NULL)
    {
        error("Can't use continue statement outside of a loop.");
        return;
    }
    emitLoop(currentLoop->start);
}

static void breakStatement()
{
    consume(TOKEN_SEMICOLON,"Expect a ';' after a break statement.");
    if(currentLoop->end == -1)
    {
        currentLoop->end = emitJump(OP_JUMP);
    }else{
        emitLoop(currentLoop->end); // Just go to the break statement to jump
    }
}

static void synchronize()
{
    parser.panicMode = false;

    while(parser.current.type != TOKEN_EOF)
    {
        if(parser.previous.type == TOKEN_SEMICOLON) return;

        switch(parser.current.type)
        {
            case TOKEN_FN:
            case TOKEN_LET:
            case TOKEN_FOR:
            case TOKEN_IF:
            case TOKEN_WHILE:
            case TOKEN_RETURN:
                return;
            
            default:
                // Do nothing
                ;

        }
        advance();
    }
}

static void declaration()
{
    if(match(TOKEN_FN))
    {
        fnDeclaration();
    }
    else if(match(TOKEN_LET))
    {
        varDeclaration();
    }else if(match(TOKEN_OBJECT))
    {
        objectDeclaration();
    }
    else{
        statement();
    }
    if(parser.panicMode) synchronize();
}

static void statement()
{
    if(match(TOKEN_IF))
    {
        ifStatement();
    } 
    else if(match(TOKEN_FOR))
    {
        forStatement();
    }else if(match(TOKEN_RETURN))
    {
        returnStatement();
    }
    else if(match(TOKEN_WHILE))
    {
        whileStatement();
    }
    else if(match(TOKEN_LEFT_BRACE))
    {
        beginScope();
        block();
        endScope();
    }else if(match(TOKEN_BREAK))
    {
        breakStatement();
    }else if(match(TOKEN_CONTINUE))
    {
        continueStatement();
    }
    else{
        expressionStatement();
    }
}

OnHeapFunction* compile(const char *source)
{
    initScanner(source);

    Compiler compiler;
    initCompiler(&compiler,TYPE_SCRIPT);

    parser.hadError = false;
    parser.panicMode = false;

    advance();
    while(!match(TOKEN_EOF))
    {
        declaration();
    }

    OnHeapFunction* function = endCompiler();
    return parser.hadError ? NULL : function;
}