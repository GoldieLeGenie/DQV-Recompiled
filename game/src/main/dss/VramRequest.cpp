#include <nitro/native_video.h>
#include "main/dss/VramRequest.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/dss/MainHeap.hpp"

THUMB void OamBuffer::init()
{
}

THUMB void OamBuffer::clear()
{
    func_02070224(0xc0, oam_, sizeof(oam_));
    prevCount_ = count_;
    count_ = 0;
    unused_408 = 0;
}

THUMB void OamBuffer::requestTransfer(int type)
{
    requestVramCopy(type, 0, oam_, sizeof(oam_));
}

THUMB GXOamAttr* OamBuffer::allocEntry()
{
    GXOamAttr* oam = &oam_[count_];
    count_++;
    return oam;
}

THUMB void PaletteBuffer::requestTransfer(int type)
{
    requestVramCopy(type, 0, color_, sizeof(color_));
}

THUMB void PaletteBuffer::setColor(int index, int color, unsigned short rgb)
{
    color_[index * 16 + color] = rgb;
}

THUMB void PaletteBuffer::loadColors(int index, int color, const void* src, int count)
{
    MI_CpuCopyU32(src, &color_[index * 16 + color], count * 2);
}

THUMB VramRequestQueue::VramRequestQueue()
{
    for (int i = 0; i < 128; i++) {
        request_[i].active_ = 0;
    }
    size_ = 0;
    lines_ = 0;
}

VramRequestQueue g_VramRequestQueue;

THUMB void flushVramRequests()
{
    int start;
    int size;
    VramRequest* request;
    int i;
    size = 0;
    start = *VIDEO_REG(volatile unsigned short, 0x04000006);
    request = g_VramRequestQueue.request_;
    for (i = 0; i < 128; i++, request++) {
        if (request->active_ == 1) {
            size += g_VramRequestQueue.executeRequest(request);
        }
    }
    int end = *VIDEO_REG(volatile unsigned short, 0x04000006);
    g_VramRequestQueue.size_ = size;
    g_VramRequestQueue.lines_ = end - start;
}

THUMB VramRequest* requestCompressedVramCopy(int type, int offset, void* data, int size)
{
    void* buffer = uncompressAlloc(data);
    VramRequest* request = requestVramCopy(type, offset, buffer, getUncompressedSize(data));
    if (request == NULL) {
        dssFree(&g_MainHeap, buffer);
        return NULL;
    }
    request->buffer_ = buffer;
    return request;
}

THUMB VramRequest* requestVramCopy(int type, int offset, const void* src, int size)
{
    for (int i = 0; i < 128; i++) {
        VramRequest* request = &g_VramRequestQueue.request_[i];
        if (request->active_ == 0) {
            void* base = g_VramRequestQueue.getDestination(type);
            request->active_ = 1;
            request->type_ = type;
            request->offset_ = offset;
            request->base_ = base;
            request->src_ = src;
            request->size_ = size;
            request->buffer_ = NULL;
            return request;
        }
    }
    return NULL;
}

THUMB void* VramRequestQueue::getDestination(int type)
{
    switch (type) {
    case 4:
        return func_020757fc();
    case 5:
        return func_02075850();
    case 6:
        return func_020758a4();
    case 7:
        return func_02075934();
    case 20:
        return func_02075830();
    case 21:
        return func_02075884();
    case 22:
        return func_020758f4();
    case 23:
        return func_0207598c();
    case 8:
        return func_02075564();
    case 9:
        return func_020755b8();
    case 10:
        return func_0207560c();
    case 11:
        return func_02075704();
    case 24:
        return func_02075598();
    case 25:
        return func_020755ec();
    case 26:
        return func_02075690();
    case 27:
        return func_02075788();
    case 15:
        return (void*)0x05000000;
    case 31:
        return (void*)0x05000400;
    case 19:
        return (void*)0x06400000;
    case 35:
        return (void*)0x06600000;
    case 14:
        return (void*)0x05000200;
    case 30:
        return (void*)0x05000600;
    case 18:
        return (void*)0x07000000;
    case 34:
        return (void*)0x07000400;
    }
    return NULL;
}

THUMB int VramRequestQueue::executeRequest(VramRequest* request)
{
#ifdef DQV_NATIVE
    pcVideoCopy((unsigned int)getDestination(request->type_) + request->offset_, request->src_, request->size_);
#else
    MI_CpuCopyU32(request->src_, (unsigned char*)getDestination(request->type_) + request->offset_, request->size_);
#endif
    if (request->buffer_ != NULL) {
        dssFree(&g_MainHeap, request->buffer_);
    }
    request->active_ = 0;
    return request->size_;
}

THUMB int getBgCharVramType(int bg)
{
    switch (bg) {
    case 0:
        return 4;
    case 1:
        return 5;
    case 2:
        return 6;
    case 3:
        return 7;
    case 4:
        return 20;
    case 5:
        return 21;
    case 6:
        return 22;
    case 7:
        return 23;
    }
    return -1;
}

THUMB int getBgScreenVramType(int bg)
{
    switch (bg) {
    case 0:
        return 8;
    case 1:
        return 9;
    case 2:
        return 10;
    case 3:
        return 11;
    case 4:
        return 24;
    case 5:
        return 25;
    case 6:
        return 26;
    case 7:
        return 27;
    }
    return -1;
}
