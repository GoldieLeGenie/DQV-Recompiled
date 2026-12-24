#pragma once
#include <globaldefs.h>
#include <stdarg.h>

extern int g_DebugMPRoleMode;                       // wireless role mode
extern int g_DebugPrintEnable;                       // console print enable
extern int g_DebugMPForceError;

void clearDebugConsole(const char* title);       // clear the console and print a title
void debugConsolePrint(int x, int y, const char* str);
void debugConsolePrintfIfEnabled(int x, int y, const char* fmt, ...);  // control characters printed as spaces

extern "C" {
    int func_020873dc(char* dst, int size, const char* fmt, va_list args);  /* OS_VSNPrintf */
}
