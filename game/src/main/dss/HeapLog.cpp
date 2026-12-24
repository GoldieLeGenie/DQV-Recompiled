#include "main/dss/HeapLog.hpp"
#include "main/dss/DssUtils.hpp"
#include "nnsys/fnd.hpp"

char g_heapLogText[0x400];
HeapLog g_HeapLog;

ARM void HeapLog::initialize()
{
    HeapLogEntry* entry = entries_;
    for (int i = 0; i < 256; i++) {
        entry->state_ = 0;
        entry->addr_ = NULL;
        entry->size_ = 0;
        entry->caller_ = NULL;
        entry++;
    }
    enabled_ = 1;
    unused_1004 = 0;
}

ARM void HeapLog::recordAlloc(const char* name, void* addr, int size, void* caller, void** heap)
{
    func_0207e908(*heap);
    func_0207e920(*heap, 4);
    if (enabled_ == 0) {
        return;
    }
    HeapLogEntry* entry = entries_;
    for (int i = 0; i < 256; i++) {
        if (entry->state_ == 0) {
            entry->state_ = 1;
            entry->addr_ = addr;
            entry->size_ = size;
            entry->caller_ = caller;
            return;
        }
        entry++;
    }
    getLogText();
}

ARM void HeapLog::recordFree(const char* name, void* addr, void* caller, void** heap)
{
    func_0207e908(*heap);
    func_0207e920(*heap, 4);
    if (enabled_ == 0) {
        return;
    }
    HeapLogEntry* entry = entries_;
    for (int i = 0; i < 256; i++) {
        if (entry->state_ == 1 && entry->addr_ == addr) {
            entry->state_ = 0;
            entry->addr_ = NULL;
            entry->size_ = 0;
            entry->caller_ = NULL;
            return;
        }
        entry++;
    }
    getLogText();
}

ARM char* HeapLog::getLogText()
{
    g_heapLogText[0] = 0;
    HeapLogEntry* entry = entries_;
    for (int i = 0; i < 256; i++) {
        if (entry->state_ != 0 && entry->state_ == 1) {
            char buf[0x100];
            dss::sprintf_s(buf, sizeof(buf), "A=%07x Z=%d F=%07x\n", entry->addr_, entry->size_, entry->caller_);
            dss::strcat_s(g_heapLogText, sizeof(g_heapLogText), buf);
        }
        entry++;
    }
    return g_heapLogText;
}

ARM void HeapLog::markLoggedEntries()
{
    if (enabled_ == 0) {
        return;
    }
    HeapLogEntry* entry = entries_;
    for (int i = 0; i < 256; i++) {
        if (entry->state_ == 1) {
            entry->state_ = 2;
        }
        entry++;
    }
}
