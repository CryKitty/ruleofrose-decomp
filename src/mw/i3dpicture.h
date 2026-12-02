// i3d picture data embedded at the start of DogTexData.
#ifndef MW_I3DPICTURE_H
#define MW_I3DPICTURE_H

#if !defined(__cplusplus) || defined(TARGET_PC)
typedef struct I3dTextureCacheNode I3dTextureCacheNode;

typedef struct I3dTextureResource {
    struct I3dTextureResource *m_unk00;
    unsigned int m_unk04;
    I3dTextureCacheNode *m_cacheNode;
    unsigned int m_unk0C;
} I3dTextureResource;
#endif

struct I3dPicture {
    // Preserve the legacy C++ layout for the PS2 matching build.
#if defined(__cplusplus) && !defined(TARGET_PC)
    unsigned char m_pad00[8];
    unsigned char m_pad08[8];
#else
    I3dTextureResource m_resource;
#endif
    unsigned int m_unk10;
    unsigned int m_unk14;
    unsigned long long m_tex0;      // +0x18: GS TEX0 register
    unsigned long long m_tex1;      // +0x20: GS TEX1 register
#if defined(__cplusplus) && !defined(TARGET_PC)
    unsigned char m_pad28[0x28];
#else
    unsigned char m_pad28[0x38 - sizeof(I3dTextureResource)];
#endif
    void *m_pixels;                 // +0x50: the picture's pixel data (asserted non-null in MagScene::func_00131A28)
    unsigned char m_pad54[0xDC];
}; // size 0x130

typedef char I3dPicture_size_check[sizeof(struct I3dPicture) == 0x130 ? 1 : -1];

#endif
