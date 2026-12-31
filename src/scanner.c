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

static bool isAlpha(char c)
{
    return ( c >= 'a' && c <= 'z' ) || (( c >= 'A' && c <= 'Z' )) || (c == '_');
}

static bool isDigit(char c)
{
    return (c >= '0') && (c <= '9');
}

static bool isAtEnd()
{
    return scanner.current[0] == '\0';
}

static char advance()
{
    scanner.current++;
    return scanner.current[-1];
}

static char peek()
{
    return scanner.current[0];
}
static char peekNext()
{
    if(isAtEnd()) return '\0';
    return scanner.current[1];
}

static bool match(char expected)
{
    if(isAtEnd()) return false;
    if(scanner.current[0] != expected) return false;
    scanner.current++;
    return true;
}

static Token makeToken(TokenType type)
{
    Token token;
    token.type = type;
    token.length = scanner.current - scanner.start;
    token.start = scanner.start;
    token.line = scanner.line;
    return token;
}

static Token errorToken(char *message)
{
    Token token;
    token.type = TOKEN_ERROR;
    token.line = scanner.line;
    token.start = message;
    token.length = strlen(message);
    return token;
}

static void skipWhiteSpace()
{ 
    while(1)
    {
        char c = peek();
        switch (c)
        {
        case ' ':
        case '\r':
        case '\t':
            advance();
            break;
        case '\n':
            scanner.line++;
            advance();
            break;
        case '/':
            if(peekNext() == '/'){
                while ((peek() != '\n') && (!isAtEnd()) ) advance();
            }else{
                return;
            }
        default:
            return;
        }
    }
}

static TokenType checkWord(int start, int length, char * rest, TokenType type)
{
    if(scanner.current - scanner.start == start + length && memcmp(rest,scanner.start + start,length) == 0)
    {
        return type;
    }
    return TOKEN_IDENTIFIER;
}

static TokenType identifierType()
{
    switch(scanner.start[0])
    {
        case 'a': return checkWord(1,2,"nd",TOKEN_AND);
        case 'b': return checkWord(1,4,"reak",TOKEN_BREAK);
        case 'c': return checkWord(1,7,"ontinue",TOKEN_CONTINUE);
        case 'e': return checkWord(1,3,"lse",TOKEN_ELSE);
        case 'f':
            if(scanner.current - scanner.start > 1)
            {
                switch(scanner.start[1])
                {
                    case 'a': return checkWord(2,3,"lse",TOKEN_FALSE);
                    case 'n': return checkWord(2,0,"",TOKEN_FN);
                    case 'o': return checkWord(2,1,"r",TOKEN_FOR);
                }
            }
            break;
        case 'i': return checkWord(1,1,"f",TOKEN_IF);
        case 'l': return checkWord(1,2,"et",TOKEN_LET);
        case 'n': return checkWord(1,3,"ull",TOKEN_NULL);
        case 'o':
            if(scanner.current - scanner.start > 1)
            {
                switch(scanner.start[1])
                {
                    case 'r': return checkWord(2,0,"",TOKEN_OR);
                    case 'b': return checkWord(2,4,"ject",TOKEN_OBJECT);
                }
            }
            break;
        case 'r': return checkWord(1,5,"eturn",TOKEN_RETURN);
        case 't': return checkWord(1,3,"rue",TOKEN_TRUE);
        case 'w': return checkWord(1,4,"hile",TOKEN_WHILE);
    }
    return TOKEN_IDENTIFIER;
}

static Token number()
{
    while(isDigit(peek())) advance();

    // Fractional part
    if(peek() == '.' && isDigit(peekNext()))
    {
        advance(); // . is consumed
        while(isDigit(peek())) advance();
    }

    return makeToken(TOKEN_NUMBER);
}

static Token identifier()
{
    while(isAlpha(peek()) || isDigit(peek())) advance();
    return makeToken(identifierType());
}

static Token string()
{
    while ((peek() != '"') && (!isAtEnd()) ){
        if(peek() == '\n') scanner.line++;
        advance();
    }
    if(isAtEnd()) return errorToken("Unterminated String.");

    // String Acheieved , end quote
    advance();
    return makeToken(TOKEN_STRING);
}

Token scanToken()
{
    skipWhiteSpace();
    scanner.start = scanner.current;

    if(isAtEnd()) return makeToken(TOKEN_EOF);

    char c = advance();
    if(isAlpha(c)) return identifier();
    if(isDigit(c)) return number();

    switch (c)
    {
    case '(':
        return makeToken(TOKEN_LEFT_PAREN);
    case ')':
        return makeToken(TOKEN_RIGHT_PAREN);
    case '{':
        return makeToken(TOKEN_LEFT_BRACE);
    case '}':
        return makeToken(TOKEN_RIGHT_BRACE);
    case '[':
        return makeToken(TOKEN_LEFT_SQUARE);
    case ']':
        return makeToken(TOKEN_RIGHT_SQUARE);
    case ',':
        return makeToken(TOKEN_COMMA);
    case '.':
        return makeToken(TOKEN_DOT);
    case '-':
        return makeToken(TOKEN_MINUS);
    case '+':
        return makeToken(TOKEN_PLUS);
    case ';':
        return makeToken(TOKEN_SEMICOLON);
    case '/':
        return makeToken(TOKEN_SLASH);
    case '*':
        return makeToken(TOKEN_STAR);
    case '%':
        return makeToken(TOKEN_PERCENT);
    case '!':
        return makeToken(match('=') ? TOKEN_BANG_EQUAL : TOKEN_BANG);
    case '=':
        return makeToken(match('=') ? TOKEN_EQUAL_EQUAL : TOKEN_EQUAL);
    case '<':
        return makeToken(match('=') ? TOKEN_LESS_EQUAL : TOKEN_LESS);
    case '>':
        return makeToken(match('=') ? TOKEN_GREATER_EQUAL : TOKEN_GREATER);
    case '"':
        return string();
    
    }

    return errorToken("Unexpected Character.");
}