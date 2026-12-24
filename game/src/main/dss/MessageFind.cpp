#include "main/dss/MessageFind.hpp"

int gFoundMessageSize = -1;
int gFoundMessageId = -1;
unsigned char* gFoundMessage;

ARM char* findMessage(char* addr, unsigned int msg_id)
{
    if (addr == NULL) {
        return NULL;
    }
    MessageFile* file = (MessageFile*)addr;
    unsigned int first = file->firstId_;
    unsigned int last = file->lastId_;
    unsigned int count = file->count_;
    int offset1 = file->entriesOffset_;
    int offset2 = file->entriesSize_;
    gFoundMessageId = -1;
    gFoundMessage = NULL;
    gFoundMessageSize = -1;
    if (first > msg_id) {
        return NULL;
    }
    if (last < msg_id) {
        return NULL;
    }
    msg_id -= first;
    MessageEntry* entry = file->entries_;
    for (unsigned int i = 0; i < count; i++) {
        if (entry->id_ == msg_id) {
            int size = entry->size_;
            char* msg = addr + (offset1 + offset2 + (entry->offset_ << 2));
            gFoundMessageId = msg_id;
            gFoundMessage = (unsigned char*)msg;
            gFoundMessageSize = size;
            return msg;
        }
        entry++;
    }
    return NULL;
}
