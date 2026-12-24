#pragma once
#ifdef __MWERKS__
#define AT_ADDRESS(xyz) : (xyz)
#define INIT __declspec(init)
#define EXPORT __declspec(export)
#define WEAK __declspec(weak)
#define ASM asm
#define ARM _Pragma("thumb off")
#define THUMB _Pragma("thumb on")
#else
#define AT_ADDRESS(xyz)
#define INIT
#define EXPORT
#define WEAK
#define ASM
#define ARM 
#define THUMB
#define __attribute__(x)
// Metrowerks builtin: zero-fill
#include <string.h>
#define __builtin__clear(p, n) memset((p), 0, (n))
#endif

// Functions the DS compiler emitted out of line for a vtable or another source file
#ifdef DQV_NATIVE
#define DQV_OUTLINE
#else
#define DQV_OUTLINE inline
#endif

#ifndef NULL
#define NULL 0
#endif

#if defined(__cplusplus) && !defined(DQV_NATIVE)
inline void operator delete(void*) {}
inline void operator delete[](void*) {}
#endif