#pragma once
#include <globaldefs.h>
#include "main/dss/DssCore.hpp"
#include "nnsys/fnd.hpp"

// touch panel state
struct TouchPanel {
    char calibrationData_[0x18];                          // 0x00
    int touch_;                                 // 0x18
    int x_;                                     // 0x1C
    int y_;                                     // 0x20
    int trigger_;                                 // 0x24
    int release_;                                 // 0x28
    int oldTouch_;                                 // 0x2C

    TouchPanel();
};

// main heap: system, sub and application expanded heaps
struct MainHeap {
    void* heap0_;                               // 0x00
    void* heap1_;                               // 0x04 system heap
    void* heap2_;                               // 0x08 application heap
    NNSFndAllocator allocator0_;                // 0x0C
    NNSFndAllocator allocator1_;                // 0x1C
    NNSFndAllocator allocator2_;                // 0x2C
    unsigned int size0_;                        // 0x3C
    unsigned int size1_;                        // 0x40
    unsigned int size2_;                        // 0x44
    unsigned int free0_;                        // 0x48
    unsigned int free1_;                        // 0x4C
    unsigned int free2_;                        // 0x50
    unsigned int programSize_;                        // 0x54 program size
};

extern TouchPanel g_TouchPanel;
extern void* g_uncompressBuffers[2];                  // compressed data, uncompressed data
extern MainHeap g_MainHeap;

void setCompressedData(void* src);               // set the compressed data
void uncompressData(void* dst);               // uncompress
unsigned int getUncompressedSize(void* src);       // uncompressed size
int isCompressed(void* data);               // is compressed
void* uncompressAlloc(void* data);             // uncompress (allocates)
void initHeap(MainHeap* heap, unsigned int size0, unsigned int size1, unsigned int size2, int mode);    // init
int roundUp(int value, int alignment);  // round up
void freeSystemHeap(MainHeap* heap, void* p);  // free (system heap)
void* allocAppHeap(MainHeap* heap, int size, int align);     // alloc
void freeAppHeap(MainHeap* heap, void* p);  // free
void* dssAlloc(MainHeap* heap, int size, int align);     // alloc
void dssFree(MainHeap* heap, void* p);  // free
unsigned int getHeap0FreeSize(MainHeap* heap);   // free size of the heap 0
unsigned int getSystemHeapFreeSize(MainHeap* heap);   // free size of the system heap
unsigned int getAppHeapFreeSize(MainHeap* heap);   // free size of the application heap
unsigned int getAppHeapTotalFreeSize(MainHeap* heap);   // free size of the application heap
void** getHeap0(MainHeap* heap);         // heap 0
void** getSystemHeap(MainHeap* heap);         // system heap
void** getAppHeap(MainHeap* heap);         // heap 2
void markHeapBlocks(MainHeap* heap);           // mark the allocated blocks
void freeSystemMemory(void* p);                 // free (system heap)

extern "C" {
    void func_02070620(const void* src, void* dst);         // MI_UncompressLZ8
    void func_02070720(const void* src, void* dst);         // MI_UncompressHuffman
    void func_02070818(const void* src, void* dst);         // MI_UncompressRL8
}
