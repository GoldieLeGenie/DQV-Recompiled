#include "main/menu/IconFile.hpp"
#include "main/dss/MainHeap.hpp"
#include "main/dss/MessageFind.hpp"

THUMB void IconFile::setup(const char* file)
{
    setupStream(file, NULL, 0, 0);
}

THUMB void IconFile::setupStream(const char* file, const char* streamFile, int entrySize, int cacheNum)
{
    file_ = file;
    streamFile_ = streamFile;
    if (file != NULL) {
        data_.setup(file, 1, 0);
    }
    if (streamFile != NULL) {
        setupCache(entrySize, cacheNum);
    }
}

THUMB void* IconFile::getData(int index)
{
    char* data = NULL;
    if (file_ != NULL) {
        data = findMessage((char*)data_.getAddr(), index);
    }
    if (data != NULL) {
        return data;
    }
    if (streamFile_ != NULL) {
        data = findCachedEntry(index);
        if (data != NULL) {
            return data;
        }
        char* entry = findMessage((char*)header_, index);
        if (entry != NULL) {
            int maxAge = 0;
            int minAge = 99999999;
            int oldest = -1;
            for (int i = 0; i < cacheNum_; i++) {
                int age = ages_[i];
                if (age > maxAge) {
                    maxAge = age;
                }
                if (age < minAge) {
                    minAge = age;
                    oldest = i;
                }
            }
            dss::g_File.loadPartToBuffer(streamFile_, cache_ + oldest * entrySize_, entry - (char*)header_, gFoundMessageSize, 0);
            data = cache_ + oldest * entrySize_;
            keys_[oldest] = index;
            ages_[oldest] = maxAge + 1;
        }
    }
    if (data == NULL) {
        data = NULL;
    }
    return data;
}

THUMB void IconFile::clearCache()
{
    if (streamFile_ != NULL) {
        for (int i = 0; i < cacheNum_; i++) {
            keys_[i] = -1;
            ages_[i] = -1;
        }
    }
}

THUMB void IconFile::setupCache(int entrySize, int cacheNum)
{
    entrySize_ = entrySize;
    cacheNum_ = cacheNum;
    keys_ = (int*)allocAppHeap(&g_MainHeap, cacheNum * 4, 0x20);
    ages_ = (int*)allocAppHeap(&g_MainHeap, cacheNum * 4, 0x20);
    cache_ = (char*)allocAppHeap(&g_MainHeap, entrySize * cacheNum, 0x20);
    clearCache();
    DataObject header;
    header.setup(streamFile_, 1, 0);
    MessageFile* file = (MessageFile*)header.getAddr();
    int size = file->entriesOffset_ + file->entriesSize_;
    header.cleanup();
    header_ = allocAppHeap(&g_MainHeap, size, 0x20);
    dss::g_File.loadPartToBuffer(streamFile_, header_, 0, size, 0);
}

THUMB char* IconFile::findCachedEntry(int index)
{
    for (int i = 0; i < cacheNum_; i++) {
        if (keys_[i] == index) {
            return cache_ + i * entrySize_;
        }
    }
    return NULL;
}
