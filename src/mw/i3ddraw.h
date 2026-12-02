#ifndef MW_I3DDRAW_H
#define MW_I3DDRAW_H

typedef unsigned long long I3dDmaEndTag[2];
typedef I3dDmaEndTag *(*I3dDrawEndCallback)(I3dDmaEndTag *, void *);

/* Drawing context kept by MagSystem. func_0021F1A8 reports its size. */
struct I3dDraw {
    unsigned char m_pad00[0xE0];
    struct I3dPacketState *m_unkE0;
    unsigned char m_padE4[0xF4 - 0xE0 - sizeof(struct I3dPacketState *)];
    unsigned int m_unkF4;
    unsigned char *m_unkF8;
    unsigned char m_padFC[0x118 - 0xF8 - sizeof(unsigned char *)];
    void *m_dmaTag;
    unsigned char m_pad11C[0x12128 - 0x118 - 2 * sizeof(void *) - sizeof(I3dDrawEndCallback)];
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
