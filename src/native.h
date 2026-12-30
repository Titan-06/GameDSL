#ifndef NATIVE_H
#define NATIVE_H

#include "value.h"

bool clockNative(int argcount, Value *args,Value *result);
bool sqrtNative(int argcount, Value *args,Value *result);
bool sinNative(int argcount, Value *args,Value *result);
bool cosNative(int argcount, Value *args,Value *result);
bool randomNative(int argcount, Value *args,Value *result);
bool printNative(int argcount, Value *args,Value *result);
bool fmtNative(int argcount, Value *args,Value *result);
bool pushNative(int argcount, Value *args,Value *result);
bool popNative(int argcount, Value *args,Value *result);
bool vec2Native(int argcount, Value *args,Value *result);
bool floorNative(int argcount, Value *args,Value *result);
bool absNative(int argcount, Value *args,Value *result);
bool lenNative(int argcount, Value *args,Value *result);
bool strNative(int argcount, Value *args,Value *result);

#endif