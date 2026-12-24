// Function trace (a DQV_TRACE build, for naming the decompiled game's functions): every
// function of the game's sources is compiled with /Gh, so it calls _penter as it starts.
// The first frame and scene each one runs in, and how often it runs, are kept; at the end
// they are written to saves/trace.txt with their names (from the PDB).
#ifdef DQV_TRACE
#include <windows.h>
#include <dbghelp.h>
#include <cstdio>
#include <string>

extern "C" {
volatile unsigned g_traceFrame;
volatile int g_traceScene = -1;
}

namespace {
struct Entry {
    unsigned address; // a return address inside the function (just after its _penter call)
    unsigned first;   // first frame
    int scene;        // scene then
    unsigned count;
};

const unsigned SIZE = 1u << 17;
Entry table[SIZE];

extern "C" void __cdecl traceHit(unsigned address) {
    unsigned i = (address * 2654435761u) >> 15 & (SIZE - 1);
    for (unsigned n = 0; n < SIZE; n++, i = (i + 1) & (SIZE - 1)) {
        Entry& e = table[i];
        if (e.address == address) {
            e.count++;
            return;
        }
        if (e.address == 0) {
            e.address = address;
            e.first = g_traceFrame;
            e.scene = g_traceScene;
            e.count = 1;
            return;
        }
    }
}
} // namespace

// Called at the start of every /Gh function, before its prologue: keeps every register.
extern "C" __declspec(naked) void __cdecl _penter() {
    __asm {
        push eax
        push ecx
        push edx
        mov eax, [esp + 12]
        push eax
        call traceHit
        add esp, 4
        pop edx
        pop ecx
        pop eax
        ret
    }
}

void writeFunctionTrace(const std::string& path) {
    HANDLE process = GetCurrentProcess();
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
    SymInitialize(process, nullptr, TRUE);
    FILE* out = std::fopen(path.c_str(), "w");
    if (!out) {
        return;
    }
    char buffer[sizeof(SYMBOL_INFO) + 512];
    SYMBOL_INFO* symbol = reinterpret_cast<SYMBOL_INFO*>(buffer);
    for (const Entry& e : table) {
        if (!e.address) {
            continue;
        }
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = 511;
        DWORD64 displacement = 0;
        const char* name = SymFromAddr(process, e.address, &displacement, symbol) ? symbol->Name : "?";
        std::fprintf(out, "%s\t%u\t%d\t%u\n", name, e.first, e.scene, e.count);
    }
    std::fclose(out);
    SymCleanup(process);
}
#endif
