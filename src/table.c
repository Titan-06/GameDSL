#include <stdlib.h>
#include <string.h>

#include "memory.h"
#include "onheap.h"
#include "table.h"
#include "value.h"

#define TABLE_MAX_LOAD 0.75

void initTable(Table *table,bool hasValue)
{
    table->hasValue = hasValue;
    table->capacity = 0;
    table->count = 0;
    table->entries = NULL;
}

static Entry * findEntry(Entry *entries,int capacity,OnHeapString *key)
{
    uint32_t index = key->hash % capacity;
    Entry * tombstone = NULL;
    // Implemnted Linear probing to find entries or return empty/tombstone bucket
    // It returns something, when it encounters a empty bucket
    while(1)
    {
        Entry *entry = &entries[index];
        if(entry->key == NULL)
        {
            if(IS_NULL(entry->value))
            {
                // EMPTY ENTRY
                return tombstone != NULL ? tombstone : entry;
            }else{
                // We found a tombstone
                if(tombstone == NULL) tombstone = entry;
            }
        }else if(entry->key == key)
        {
            // WE have the key normally
            return entry;
        }
        index = (index+1) % capacity;
    }
}

bool tableGet(Table *table, OnHeapString *key, Value* value)
{
    if(table->count == 0) return false;

    Entry *entry = findEntry(table->entries,table->capacity,key);
    if(entry->key == NULL) return false;

    *value = entry->value;
    return true;
}

// This aint like a dynamic array, 
// since hash is based on capacity; We need to put key/value pairs back again.
static void adjustCapacity(Table *table, int newSize)
{
    Entry *entries = ALLOCATE(Entry,newSize);

    // Zeroing everything in a new entry table
    for(int i = 0 ; i < newSize; i++)
    {
        entries[i].key = NULL;
        entries[i].value = NULL_VAL;
    }

    table->count = 0;
    // Copying/Refactoring the Table back in the new entry table
    for(int j= 0; j < table->capacity; j++)
    {
        Entry *entry = &table->entries[j];
        if(entry->key == NULL) continue;

        Entry *dest = findEntry(entries,newSize,entry->key);
        dest->key = entry->key;
        dest->value = entry->value;
        table->count++; // dont count tombstones
    }
    FREE_ARRAY(Entry,table->entries,table->capacity);
    table->entries = entries;
    table->capacity = newSize;
    
}

bool tableSet(Table *table, OnHeapString *key, Value value)
{
    // Table grows when it hits 75% fullness
    if(table->count + 1 > table->capacity * TABLE_MAX_LOAD)
    {
        int capacity = GROW_CAPACITY(table->capacity);
        adjustCapacity(table,capacity);
    }
    Entry *entry = findEntry(table->entries,table->capacity,key);
    bool isNewKey = entry->key == NULL;

    // Dont increase count when encountering tombstones
    if(isNewKey && IS_NULL(entry->value)){
        if(table->hasValue)
        {
            incRef(ONHEAP_VAL(key));
            incRef(value);
        }
        table->count++;
    } 

    // For the gc
    if(!isNewKey && table->hasValue)
    {
        incRef(value);
        decRef(entry->value);
    }

    // Yes its overwriting if a key is already there
    entry->key = key;
    entry->value = value;
    return isNewKey;
}

void tableAddAll(Table *from, Table *to)
{
    for(int i = 0; i < from->capacity; i++)
    {
        Entry *entry = &from->entries[i];
        if(entry->key == NULL)
        {
            tableSet(to,entry->key,entry->value);
        }
    }
}

OnHeapString * tableFindString(Table *table,const char *chars, int length,uint32_t hash)
{
    if(table->count == 0 ) return NULL;

    uint32_t index = hash % table->capacity;
    while(1)
    {
        Entry *entry = &table->entries[index];
        if(entry->key == NULL)
        {
            // Stop if we find an empty bucket
            if(IS_NULL(entry->value)) return NULL;
        }else if(entry->key->length == length && entry->key->hash == hash && 
                    memcmp(entry->key->chars,chars,length) == 0)
        {
            // We found our string 
            return entry->key;
        }
        index = (index+1) % table->capacity;
    }
}

bool tableDelete(Table *table,OnHeapString *key)
{
    if(table->count == 0) return false;

    // Find entry
    Entry * entry = findEntry(table->entries,table->capacity,key);
    if(entry->key == NULL) return false;

    if(table->hasValue)
    {
        decRef(ONHEAP_VAL(key));
        decRef(entry->value);
    }
    

    // Place a tombstone 
    entry->key = NULL;
    entry->value = BOOL_VAL(true);
    return true;
}

void freeTable(Table *table)
{
    if(table->hasValue && table->entries != NULL){
        for(int i = 0; i < table->capacity; i++)
        {
            Entry * entry = &table->entries[i];
            if(entry->key != NULL)
            {
                decRef(ONHEAP_VAL(entry->key));
                decRef(entry->value);
            }
        }
    }
    FREE_ARRAY(Entry,table->entries,table->capacity);
    initTable(table,table->hasValue);
}