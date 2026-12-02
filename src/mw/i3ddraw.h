#ifndef MW_I3DDRAW_H
#define MW_I3DDRAW_H

/* Drawing context kept by MagSystem. func_0021F1A8 reports its size. */
struct I3dDraw {
    unsigned char m_pad00[0xF4];
    unsigned int m_unkF4;
    unsigned char *m_unkF8;
    unsigned char m_padFC[0x118 - 0xF8 - sizeof(unsigned char *)];
    void *m_dmaTag;
    unsigned char m_pad11C[0x12168 - 0x118 - sizeof(void *)];
};

#ifndef __cplusplus
typedef struct I3dDraw I3dDraw;
#endif

#endif
