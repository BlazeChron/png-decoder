#pragma once
#include <stdio.h>
// Requires #define DEBUG_MODE
// add -DLOGGER_H to gcc compile

#ifdef DEBUG_MODE
#define DEBUG_PRINT(...) printf(__VA_ARGS__); fflush(stdout)
#else
#define DEBUG_PRINT(...)
#endif
