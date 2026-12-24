#pragma once
#include <globaldefs.h>

// message entry of a message file
struct MessageEntry {
    unsigned short id_;                         // 0x00 id - first id
    unsigned short size_;                       // 0x02
    unsigned short offset_;                     // 0x04 in words
};

// message file header
struct MessageFile {
    int signature_;                                 // 0x00
    int fileSize_;                                 // 0x04
    unsigned int firstId_;                      // 0x08
    unsigned int lastId_;                       // 0x0C
    unsigned int count_;                        // 0x10
    int entriesOffset_;                                 // 0x14
    int entriesSize_;                                 // 0x18
    int dataSize_;                                 // 0x1C
    MessageEntry entries_[1];                // 0x20
};

extern int gFoundMessageId;                       // last found message id
extern int gFoundMessageSize;                       // last found message size
extern unsigned char* gFoundMessage;            // last found message

char* findMessage(char* addr, unsigned int msg_id);    // find a message (NULL: not found)
