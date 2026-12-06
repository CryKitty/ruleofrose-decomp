#ifndef MW_I3DDRAW_H
#define MW_I3DDRAW_H

#include "mw/i3dpicture.h"

typedef unsigned long long I3dDmaEndTag[2];
typedef I3dDmaEndTag *(*I3dDrawEndCallback)(I3dDmaEndTag *, void *);

typedef struct I3dTextureCacheLink {
    I3dTextureCacheNode *m_prev;
    I3dTextureCacheNode *m_next;
} I3dTextureCacheLink;

struct I3dTextureCacheNode {
    I3dTextureCacheLink m_links[6];
    unsigned int m_unk30;
    unsigned int m_unk34;
    unsigned int m_unk38;
    unsigned int m_unk3C;
    I3dTextureResource *m_unk40;
};

typedef struct I3dTextureCache {
    int m_unk00;
    int m_unk04;
    unsigned int m_unk08;
    unsigned char m_pad0C[4];
    I3dTextureCacheNode *m_unk10;
    unsigned int m_unk14;
    I3dTextureCacheNode m_sentinel;
    I3dTextureCacheNode **m_unk5C;
    unsigned int m_unk60;
    unsigned int m_unk64;
    unsigned int m_unk68;
    unsigned int m_unk6C;
} I3dTextureCache;

/* Drawing context kept by MagSystem. func_0021F1A8 reports its size. */
struct I3dDraw {
    I3dTextureCache m_unk00;
    I3dTextureCache m_unk70;
    struct I3dPacketState *m_unkE0;
    unsigned char m_padE4[0xF4 - 0xE0 - sizeof(struct I3dPacketState *)];
    unsigned int m_unkF4;
    unsigned char *m_unkF8;
    unsigned char m_padFC[0x104 - 0xF8 - sizeof(unsigned char *)];
    int m_unk104;
    int m_unk108;
    int m_unk10C;
    int m_unk110;
    unsigned char m_pad114[4];
    void *m_dmaTag;
    unsigned char m_pad11C[0x12128 - 0x118 - 2 * sizeof(void *) - sizeof(I3dDrawEndCallback)
                           - (2 * sizeof(I3dTextureCache) - 0xE0)];
    I3dDrawEndCallback m_unk12120;
    void *m_unk12124;
    float m_unk12128;
    int m_unk1212C;
    unsigned int m_unk12130;
    unsigned int m_unk12134;
    unsigned int m_unk12138;
    unsigned int m_unk1213C;
    unsigned char m_pad12140[0x12168 - 0x12140];
};

#ifndef __cplusplus
typedef struct I3dDraw I3dDraw;
#endif

#endif
