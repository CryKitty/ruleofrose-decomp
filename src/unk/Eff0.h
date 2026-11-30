// unk/Eff0.h: shared base class Eff0 (size 0x24, vtable at +0x20) and common
// effect vector/matrix/render-param types for the 42 Eff* subclasses.
//
// Evidence:
// - Vtable _vt$4Eff0 (0x002E3250, 12 slots at +0x20): dtor, init (vfunc_02),
//   term (vfunc_03), exec (vfunc_04), liveExec (vfunc_05, pure), render,
//   renderPreMain, renderMain (pure), createPacketEntry, setVisible (vfunc_10),
//   liveActivateExec, updateZDepth.
// - Layout recovered from unk/Eff0.cpp (func_0016A914, _$_4Eff0, vfunc_02..10,
//   render, renderPreMain, createPacketEntry), unk/EffLight2.h, and layouts.py.
// - Kept without C++ virtuals here so subclasses can inherit Eff0 safely while
//   their vtables live in asm/data/vtbl/.
#ifndef UNK_EFF0_H
#define UNK_EFF0_H

struct EffVec2 {
    float x, y;
};

struct EffVec3 {
    float x, y, z;
};

struct EffVec4 {
    float x, y, z, w;
};

struct EffVec4A8 {
    float x, y, z, w;
} __attribute__((aligned(8)));

struct EffMat4 {
    float m[4][4];
} __attribute__((aligned(8)));

struct EffRenderParam {
    int m_unk00;                        // +0x00
    int m_unk04;                        // +0x04
    int m_unk08;                        // +0x08
};

struct Eff0Arg {
    int m_kind;                         // +0x00
    int m_unk04;                        // +0x04
    int m_delay;                        // +0x08
    void *m_parent;                     // +0x0C
};

struct Eff0 {
    unsigned short m_flags;             // +0x00
    unsigned short m_pad02;             // +0x02
    int m_timer;                        // +0x04
    int m_unk08;                        // +0x08
    int m_unk0C;                        // +0x0C
    float m_zDepth;                     // +0x10
    void *m_parent;                     // +0x14
    int m_kind;                         // +0x18
    int m_delay;                        // +0x1C
    void *m_vtbl;                       // +0x20
}; // size 0x24

struct EffBloodSpray1Particle {
    EffVec3 m_pos;                      // +0x00
    float m_unk0C;                      // +0x0C
    EffVec3 m_vel;                      // +0x10
    float m_unk1C;                      // +0x1C
    short m_alpha;                      // +0x20
    short m_fade;                       // +0x22
    unsigned short m_fadeAcc;           // +0x24
    unsigned short m_pad26;             // +0x26
    float m_speed;                      // +0x28
    float m_grav;                       // +0x2C
    float m_rot;                        // +0x30
    float m_drot;                       // +0x34
    unsigned char m_pad38[0x08];        // +0x38
}; // size 0x40

struct EffBloodSpray1 : public Eff0 {
    int m_timer24;                      // +0x24
    unsigned char m_pad28[0x08];        // +0x28
    EffVec3 m_origin;                   // +0x30
    unsigned char m_pad3C[0x04];        // +0x3C
    EffBloodSpray1Particle m_particles[9]; // +0x40
};

struct EffBloodSpray2Particle {
    EffVec3 m_pos;                      // +0x00
    float m_unk0C;                      // +0x0C
    EffVec3 m_vel;                      // +0x10
    float m_unk1C;                      // +0x1C
    float m_speed;                      // +0x20
    float m_grav;                       // +0x24
    float m_rot;                        // +0x28
    float m_drot;                       // +0x2C
    unsigned short m_unk30;             // +0x30
    short m_age;                        // +0x32
    short m_alpha;                      // +0x34
    short m_fade;                       // +0x36
    unsigned short m_fadeAcc;           // +0x38
    unsigned char m_pad3A[0x16];        // +0x3A
}; // size 0x50

struct EffBloodSpray2 : public Eff0 {
    unsigned int m_unk24;               // +0x24
    unsigned int m_unk28;               // +0x28
    int m_unk2C;                        // +0x2C
    int m_unk30;                        // +0x30
    int m_unk34;                        // +0x34
    float m_unk38;                      // +0x38
    unsigned char m_pad3C[0x04];        // +0x3C
    EffBloodSpray2Particle m_particles[17]; // +0x40
};

struct EffBloodSpray2Arg : public Eff0Arg {
    int m_unk10;                        // +0x10
    int m_unk14;                        // +0x14
    float m_unk18;                      // +0x18
    unsigned int m_unk1C;               // +0x1C
};

struct EffBloodStay1Arg : public Eff0Arg {
    EffVec3 m_origin;                   // +0x10
    EffVec3 m_normal;                   // +0x1C
    float m_radius;                     // +0x28
    int m_unk2C;                        // +0x2C
};

struct EffBloodStay1 : public Eff0 {
    EffVec4 m_points[4];                // +0x24
    int m_count;                        // +0x64
    unsigned char m_pad68[0x08];        // +0x68
    float m_matrix[3][4];               // +0x70
    EffVec4 m_origin;                   // +0xA0
    float m_radius;                     // +0xB0
    int m_age;                          // +0xB4
    float m_alpha;                      // +0xB8
    int m_unkBC;                        // +0xBC
};

struct EffBloodStay3PrimArg : public Eff0Arg {
    int m_unk10;                        // +0x10
    int m_unk14;                        // +0x14
    const EffVec3 *m_pos;               // +0x18
    float m_unk1C;                      // +0x1C
    float m_unk20;                      // +0x20
};

struct EffBloodStay3Prim : public Eff0 {
    int m_unk24;                        // +0x24
    int m_unk28;                        // +0x28
    unsigned char m_pad2C[4];          // +0x2C
    EffVec4 m_pos;                      // +0x30
    float m_unk40;                      // +0x40
    float m_unk44;                      // +0x44
    int m_age;                          // +0x48
};

struct EffResource {
    unsigned char m_pad00[0x2C];        // +0x00
    int m_refCount;                     // +0x2C
    int m_packetWords[8];               // +0x30
    int m_unk50;                        // +0x50
    int m_unk54;                        // +0x54
    int m_unk58;                        // +0x58
};

typedef char Eff0_size_check[sizeof(Eff0) == 0x24 ? 1 : -1];

#endif
