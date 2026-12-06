/* mw/i3ditem.h: the i3r items as the i3d library's own C code sees them
   (built as C with ee-gcc 3.2, so this header is plain C). Names ours. */
#ifndef MW_I3DITEM_H
#define MW_I3DITEM_H

#include "mw/i3ddraw.h"
#include "mw/i3dpicture.h"
#include "target.h"

/* An i3r item and its data, as the per-type accessors after the fixup
   pairs see them (0x22C5A0..0x22E840). */
typedef struct I3rItemEntry {       /* 0x10 */
    int m_unk0;
    int m_unk4;
    int m_unk8;
    int m_unkC;
} I3rItemEntry;

typedef struct I3rQuadwordList {
    u_long128 *m_entries;
    unsigned int m_count;
} I3rQuadwordList;

typedef struct I3rAnimationEntry {
    float *m_unk0;
    unsigned int m_unk4;
    unsigned int m_unk8;
    unsigned int m_unkC;
} I3rAnimationEntry;

typedef struct I3rAnimationState {
    float m_unk0;
    unsigned char m_pad04[4];
    unsigned short m_unk8;
    unsigned char m_pad0A[2];
    unsigned char m_unkC;
} I3rAnimationState;

typedef struct I3dScalarCurve I3dScalarCurve;
typedef struct I3dVectorCurve I3dVectorCurve;

typedef struct I3dAnimationCurveRef {
    const void *m_unk00;
} I3dAnimationCurveRef;

typedef struct I3dAnimatedValue {
    const void *m_unk00;
    unsigned int m_unk04;
    const I3dAnimationCurveRef *m_unk08;
    unsigned int m_unk0C;
} I3dAnimatedValue;

/* One list of an item's data: an item's m_data is an array of them
   (accessors read list i at 0x10 * i). */
typedef struct I3rItemData {             /* 0x10 */
    int m_unk0;                     /* +0x00 */
    unsigned int m_unk4;            /* +0x04: low 24 bits: entries */
    I3rItemEntry *m_entries;        /* +0x08 */
    int m_unkC;                     /* +0x0C */
} I3rItemData;

typedef struct I3rItem {
    int m_unk0;                     /* +0x00 */
    int m_unk4;                     /* +0x04 */
    I3rItemData *m_data;            /* +0x08 */
} I3rItem;

typedef struct I3rItemFixupData {
    unsigned char m_pad00[0x20];
    unsigned int m_unk20;
    unsigned int m_unk24;
    unsigned int m_unk28;
} I3rItemFixupData;

typedef struct I3rItemOffsetPair {
    unsigned char m_pad00[0x14];
    unsigned int m_unk14;
    unsigned int m_unk18;
} I3rItemOffsetPair;

typedef struct I3rItemPointerTable {
    void *m_unk00;
    void **m_unk04;
    unsigned int m_count;
} I3rItemPointerTable;

typedef struct I3rItemPointerList {
    void *m_unk00;
    void **m_unk04;
    void *m_unk08;
    unsigned char m_pad0C[2];
    unsigned char m_count;
} I3rItemPointerList;

typedef float I3dVector[4];
typedef float I3dMatrix[4][4];

typedef union I3rClipSphere {
    I3dVector m_vector;
    u_long128 m_quadword;
} I3rClipSphere;

typedef struct I3rRootInfo {
    I3rClipSphere m_clipSphere;
    I3dMatrix *m_unk10;
    I3dMatrix *m_unk14;
    const char **m_unk18;
    const unsigned short *m_unk1C;
    const char *const *m_unk20;
    int m_unk24;
    unsigned char m_pad28[4];
    unsigned short m_unk2C; /* Texture count. */
    unsigned short m_unk2E;
} I3rRootInfo;

typedef struct tag_I3rRoot_s {
    char m_idString[8];
    unsigned char m_pad08[8];
    I3rRootInfo *m_unk10;
    unsigned char m_pad14[3];
    unsigned char m_unk17;
    I3rItemData *m_unk18;
} I3rRoot;

typedef struct I3mNode {
    const char *m_name;
    unsigned short m_unk04;
    unsigned short m_unk06;
    const void *m_unk08;
} I3mNode;

typedef struct I3mRoot {
    unsigned char m_pad00[8];
    unsigned int m_version;
    unsigned char m_pad0C[8];
    unsigned short m_nodeCount;
    unsigned char m_pad16[2];
    float m_unk18; /* Length in frames. */
    I3mNode *m_nodes;
} I3mRoot;

typedef struct I3mTrack {
    unsigned char m_pad00[6];
    unsigned short m_unk06; /* Keyframe count. */
} I3mTrack;

typedef struct I3cNode {
    const char *m_name;
    unsigned char m_pad04[2];
    unsigned short m_unk06;
    unsigned char m_pad08[4];
} I3cNode;

typedef struct I3cRoot {
    unsigned char m_pad00[0x12];
    unsigned char m_unk12;
    unsigned char m_pad13;
    unsigned short m_nodeCount;
    unsigned short m_unk16; /* Group count. */
    I3cNode *m_nodes;
    const char **m_groupNames;
} I3cRoot;

typedef struct I3dClut {
    I3dTextureResource m_resource;
    unsigned int m_unk10;
    unsigned int m_unk14;
    unsigned char m_pad18[0x2C - sizeof(I3dTextureResource) - 2 * sizeof(unsigned int)];
    int m_unk2C;
    int m_unk30;
    int m_unk34;
} I3dClut;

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

typedef struct I3dPacketEntry {
    unsigned int m_sortKey;
    struct I3dPacketCommand *m_next;
    unsigned int m_unk08;
    unsigned int m_unk0C;
} I3dPacketEntry;

typedef struct I3dDmaBuffer {
    unsigned int m_unk00;
    unsigned int m_unk04;
    unsigned int m_unk08;
    unsigned int m_unk0C;
    unsigned int m_unk10;
} I3dDmaBuffer;

typedef struct I3dDmaBufferDesc {
    unsigned int m_unk00;
    unsigned short m_unk04;
    unsigned short m_unk06;
    unsigned char m_unk08;
} I3dDmaBufferDesc;

typedef struct I3dDmaBufferRef {
    const I3dDmaBufferDesc *m_unk00;
    int m_unk04;
} I3dDmaBufferRef;

typedef struct I3dPacketCursor {
    unsigned int m_unk00;
    unsigned long long *m_unk04;
    unsigned int m_unk08[4];
} I3dPacketCursor;

typedef struct I3dPacketContext {
    unsigned char m_pad00[0x12150];
    I3dPacketCursor m_unk12150;
} I3dPacketContext;

typedef struct I3dPacketCommand {
    unsigned int m_sortKey;
    struct I3dPacketCommand *m_next;
    unsigned int m_unk08;
    int (*m_callback)(I3dPacketContext *, struct I3dPacketCommand *);
} I3dPacketCommand;

typedef struct I3dPacketBucket {
    unsigned int m_unk00;
    I3dPacketCommand *m_head;
    unsigned int m_unk08;
    I3dPacketCommand *m_tail;
} I3dPacketBucket;

typedef struct I3dPacketExtendedEntry {
    I3dPacketCommand m_command;
    unsigned char m_pad10[8];
    unsigned int m_unk18;
    unsigned int m_unk1C;
} I3dPacketExtendedEntry;

typedef struct I3dPacketDmaCall {
    I3dPacketCommand m_command;
    unsigned int m_unk10;
    const void *m_unk14;
    unsigned long long *m_unk18;
    unsigned int m_pad1C;
} I3dPacketDmaCall;

typedef struct I3dPacketDmaPair {
    I3dPacketCommand m_command;
    unsigned int m_unk10;
    unsigned int m_unk14;
    const void *m_unk18;
    unsigned long long *m_unk1C;
} I3dPacketDmaPair;

typedef struct I3dPacketCall {
    I3dPacketCommand m_command;
    struct I3dPacketState *m_unk10;
    unsigned char m_pad14[0xC];
} I3dPacketCall;

typedef struct I3dPacketPrint {
    I3dPacketCommand m_command;
    const char *m_format;
} I3dPacketPrint;

typedef struct I3dPacketCallback {
    I3dPacketCommand m_command;
    int (*m_unk10)(int, int);
    int m_unk14;
    int m_unk18;
} I3dPacketCallback;

typedef struct I3dPacketState {
    unsigned int m_unk00;
    I3dPacketCommand *m_unk04;
    unsigned int m_unk08;
    I3dPacketCommand *m_tail;
    I3dDraw *m_unk10;
    int m_unk14;
    int m_unk18;
    int m_unk1C;
    I3dPacketEntry *m_unk20;
    unsigned int m_unk24;
    unsigned int m_unk28;
} I3dPacketState;

typedef struct I3dRenderData {
    u_long128 m_unk00;
    unsigned int m_unk10;
    void *m_unk14;
    unsigned int m_unk18;
    void *m_unk1C;
    unsigned int m_unk20;
    void *m_unk24;
    unsigned int m_unk28;
    void *m_unk2C;
    unsigned int m_unk30;
    void *m_unk34;
    I3dDraw *m_unk38;
} I3dRenderData;

typedef struct I3dRenderList {
    int m_unk00;
    int m_unk04;
    int m_unk08;
    void *m_unk0C;
    int m_unk10;
} I3dRenderList;

typedef struct I3dRenderNode {
    unsigned int m_unk0;
    struct I3dRenderNode *m_next;
    struct I3dRenderNode *m_prev;
    I3dPacketState *m_unk0C;
    unsigned long long **m_unk10;
    unsigned int *m_unk14;
    unsigned char m_pad18[0x10];
    unsigned int m_unk28;
} I3dRenderNode;

typedef struct I3dRenderNodeParams {
    float m_unk00;
    const unsigned int *m_unk04;
    unsigned int m_unk08;
    unsigned int m_unk0C;
    unsigned int m_unk10;
    unsigned int m_unk14;
} I3dRenderNodeParams;

typedef struct I3dRenderStageEntry {
    unsigned long long m_unk0;
    unsigned long long m_unk8;
} I3dRenderStageEntry;

typedef struct I3dViewState {
    unsigned char m_pad00[0xE0];
    I3dMatrix m_unkE0;
    unsigned char m_pad120[0x100];
    I3dMatrix m_unk220;
    unsigned char m_pad260[0x40];
    I3dMatrix m_unk2A0;
    unsigned char m_pad2E0[0xC0];
    I3dMatrix m_unk3A0;
    unsigned char m_pad3E0[0x18];
    unsigned int m_unk3F8;
} I3dViewState;

typedef struct I3dLightState I3dLightState;
typedef struct I3dFogState {
    I3dVector m_unk00 ALIGNED(16);
    float m_unk10;
    float m_unk14;
    float m_unk18;
    float m_unk1C;
} I3dFogState;

/* Render-stage prefix used by the packet wrappers. */
typedef struct tag_I3dRenderStage_s {
    unsigned char m_pad00[0xC];
    I3dPacketCommand *m_tail;
    unsigned int m_unk10;
    unsigned char m_pad14[0x800];
    I3dDraw *m_draw;
    I3dPacketState *m_unk818;
    I3dPacketState *m_unk81C;
    unsigned char m_pad820[4];
    I3dRenderNode *m_unk824;
    I3dRenderNode *m_unk828;
    I3dLightState *m_unk82C;
    I3dFogState *m_unk830;
    I3dViewState *m_unk834;
    I3dRenderStageEntry m_unk838[0x62];
} I3dRenderStage;

/* The low 24 bits of a word, as the library extracts them (shifts). */
#define I3D_U24(x) (((unsigned int)(x) << 8) >> 8)

#endif
