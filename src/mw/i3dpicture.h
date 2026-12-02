// i3d picture data embedded at the start of DogTexData.
#ifndef MW_I3DPICTURE_H
#define MW_I3DPICTURE_H

struct I3dPicture {
    unsigned char m_pad00[8];
    unsigned char m_pad08[8];
    unsigned int m_unk10;
    unsigned int m_unk14;
    unsigned long long m_tex0;      // +0x18: GS TEX0 register
    unsigned long long m_tex1;      // +0x20: GS TEX1 register
    unsigned char m_pad28[0x28];
    void *m_pixels;                 // +0x50: the picture's pixel data (asserted non-null in MagScene::func_00131A28)
    unsigned char m_pad54[0xDC];
}; // size 0x130

typedef char I3dPicture_size_check[sizeof(struct I3dPicture) == 0x130 ? 1 : -1];

#endif
