#ifndef NATIVE_H
#define NATIVE_H

#include "value.h"

static bool clockNative(int argcount, Value *args,Value *result);
static bool sqrtNative(int argcount, Value *args,Value *result);
static bool sinNative(int argcount, Value *args,Value *result);
static bool cosNative(int argcount, Value *args,Value *result);
static bool randomNative(int argcount, Value *args,Value *result);
static bool printNative(int argcount, Value *args,Value *result);
static bool fmtNative(int argcount, Value *args,Value *result);

#endif