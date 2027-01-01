#ifndef TABLE_H
#define TABLE_H

#include "common.h"
#include "value.h"

typedef struct 
{
    OnHeapString *key;
    Value value;
}Entry;


typedef struct
{
    // Ratio of count to capapcity will be out load factor
    int capacity;
    int count;
    bool hasValue;
    Entry *entries;
}Table;

void initTable(Table *table,bool hasValue);
bool tableSet(Table *table, OnHeapString *key, Value value);
bool tableGet(Table *table, OnHeapString *key, Value* value);
bool tableDelete(Table *table,OnHeapString *key);
void freeTable(Table *table);
void tableAddAll(Table *from, Table *to);
OnHeapString * tableFindString(Table *table,const char *chars, int length,uint32_t hash);

#endif