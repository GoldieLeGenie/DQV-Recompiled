#include "main/debug/PerfMonitor.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/MainHeap.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "main/fld/FldCollision.hpp"
#include "main/fld/FldStage.hpp"
#include "main/global/Global.hpp"

THUMB PerfRecord::PerfRecord()
{
    clear();
}

THUMB void PerfRecord::clear()
{
    mapId_ = -1;
    value_ = -1;
}

THUMB void PerfRecord::set(int mapId, int value)
{
    mapId_ = mapId;
    value_ = value;
}

THUMB int PerfRecord::getMapId()
{
    return mapId_;
}

THUMB int PerfRecord::getValue()
{
    return value_;
}

THUMB void keepLowestPerfRecord(PerfRecord* records, int count, int mapId, int value)
{
    int max = -1;
    int index = -1;
    for (int i = 0; i < count; i++) {
        int v = records[i].getValue();
        if (v == -1) {
            index = i;
            break;
        }
        if (value < v && v > max) {
            max = v;
            index = i;
        }
    }
    if (index != -1) {
        records[index].set(mapId, value);
    }
}

THUMB void keepHighestPerfRecord(PerfRecord* records, int count, int mapId, int value)
{
    int min = -1;
    int index = -1;
    for (int i = 0; i < count; i++) {
        int v = records[i].getValue();
        if (v == -1) {
            index = i;
            break;
        }
        if (value > v && v < min) {
            min = v;
            index = i;
        }
    }
    if (index != -1) {
        records[index].set(mapId, value);
    }
}

THUMB void sortPerfRecordsDescending(PerfRecord* records, int count)
{
    for (int n = count - 1; n >= 1; n--) {
        for (int i = 0; i < n; i++) {
            if (records[i].getValue() < records[i + 1].getValue()) {
                int mapId = records[i].getMapId();
                int value = records[i].getValue();
                records[i].set(records[i + 1].getMapId(), records[i + 1].getValue());
                records[i + 1].set(mapId, value);
            }
        }
    }
}

THUMB void sortPerfRecordsAscending(PerfRecord* records, int count)
{
    for (int n = count - 1; n >= 1; n--) {
        for (int i = 0; i < n; i++) {
            if (records[i].getValue() > records[i + 1].getValue()) {
                int mapId = records[i].getMapId();
                int value = records[i].getValue();
                records[i].set(records[i + 1].getMapId(), records[i + 1].getValue());
                records[i + 1].set(mapId, value);
            }
        }
    }
}

THUMB void printPerfRecord(PerfRecord* record, const char* label)
{
    char name[0x80];
    g_Global.getMapNameById(name, record->mapId_);
}

THUMB void PerfMonitor::initialize()
{
    done_ = 0;
    active_ = 0;
    for (int i = 0; i < 16; i++) {
        draw0_[i].clear();
        draw1_[i].clear();
        collision0_[i].clear();
        collision1_[i].clear();
        heap_[i].clear();
        vram_[i].clear();
    }
    drawTick0_ = 0;
    drawTick1_ = 0;
    collisionTick0_ = 0;
    collisionTick1_ = 0;
    freeHeap_ = 0;
    freeVram_ = 0;
}

THUMB void PerfMonitor::update()
{
    if (active_ && fadeEffector.isFadeEnd()) {
        if (wait_ != 0) {
            wait_--;
            return;
        }
        measure();
    }
}

THUMB void PerfMonitor::start()
{
    active_ = 1;
    wait_ = 2;
    drawTick0_ = 0;
    drawTick1_ = 0;
    collisionTick0_ = 0;
    collisionTick1_ = 0;
    freeHeap_ = 0x7fffffff;
    freeVram_ = 0x7fffffff;
}

THUMB void PerfMonitor::stop()
{
    active_ = 0;
    int mapId = g_Global.nextMapNameId;
    keepHighestPerfRecord(draw0_, 16, mapId, drawTick0_);
    keepHighestPerfRecord(draw1_, 16, mapId, drawTick1_);
    keepHighestPerfRecord(collision0_, 16, mapId, collisionTick0_);
    keepHighestPerfRecord(collision1_, 16, mapId, collisionTick1_);
    keepLowestPerfRecord(heap_, 16, mapId, freeHeap_);
    keepLowestPerfRecord(vram_, 16, mapId, freeVram_);
}

THUMB void PerfMonitor::finish()
{
    sortPerfRecordsDescending(draw0_, 16);
    sortPerfRecordsDescending(draw1_, 16);
    sortPerfRecordsDescending(collision0_, 16);
    sortPerfRecordsDescending(collision1_, 16);
    sortPerfRecordsAscending(heap_, 16);
    sortPerfRecordsAscending(vram_, 16);
    for (int i = 0; i < 16; i++) {
        printPerfRecord(&draw0_[i], "");
    }
    for (int i = 0; i < 16; i++) {
        printPerfRecord(&draw1_[i], "");
    }
    for (int i = 0; i < 16; i++) {
        printPerfRecord(&collision0_[i], "");
    }
    for (int i = 0; i < 16; i++) {
        printPerfRecord(&collision1_[i], "");
    }
    for (int i = 0; i < 16; i++) {
        printPerfRecord(&heap_[i], "");
    }
    for (int i = 0; i < 16; i++) {
        printPerfRecord(&vram_[i], "");
    }
    done_ = 1;
}

THUMB void PerfMonitor::measure()
{
    if (getDisplayFrame() & 1) {
        int draw = FldStage::getDrawTick();
        int collision = FldCollision::getCollisionTick();
        if (drawTick0_ < draw) {
            drawTick0_ = draw;
        }
        if (collisionTick0_ < collision) {
            collisionTick0_ = collision;
        }
    } else {
        int draw = FldStage::getDrawTick();
        int collision = FldCollision::getCollisionTick();
        if (drawTick1_ < draw) {
            drawTick1_ = draw;
        }
        if (collisionTick1_ < collision) {
            collisionTick1_ = collision;
        }
    }
    int heap = (int)getAppHeapFreeSize(&g_MainHeap) / 1024;
    int vram = (int)g_VramTransferManager.texVramFree_ / 1024;
    if (freeHeap_ > heap) {
        freeHeap_ = heap;
    }
    if (freeVram_ > vram) {
        freeVram_ = vram;
    }
}
