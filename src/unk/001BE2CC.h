// unk/001BE2CC.h: FileReader / FileReadReq and font canvas structures for
// unk/001BE2CC.cpp.
#ifndef UNK_001BE2CC_H
#define UNK_001BE2CC_H

#include "target.h"
#include "utl/fntcanvas.h"

struct FileReadReq {
    int m_fd;                           // +0x00
    int m_state;                        // +0x04
    int m_unk08;                        // +0x08
    int m_path;                         // +0x0C
    int m_seekOffset;                   // +0x10
    int m_seekWhence;                   // +0x14
    int m_buf;                          // +0x18
    int m_size;                         // +0x1C
    int m_closeFlag;                    // +0x20
}; // size 0x24

class FileReader {
public:
    FileReadReq *m_req;                 // +0x00
    int m_fd;                           // +0x04

    FileReader();
    ~FileReader();
}; // size 0x08

STATIC_ASSERT(sizeof(FileReadReq) == 0x24, FileReadReq_size);
STATIC_ASSERT(sizeof(FileReader) == 0x08, FileReader_size);

#endif // UNK_001BE2CC_H
