// snd/sndman.h: low-level sound driver state (name inferred from the module).
// func_0017F0D0 initializes the master volumes at +0x1B04/+0x1B08.
// D_007B2580 occupies 0x1B40 bytes before D_007B40C0.
#ifndef SND_SNDMAN_H
#define SND_SNDMAN_H
#include "ror.h"
#include "snd/rxmpeg.h"
struct SndMan {
    int m_unk00;
    unsigned char m_unk04[0x20];
    unsigned int m_unk24[2];
    int m_vabHandles[0x41];
    unsigned char m_unk130[0x19C4];
    int m_unk1AF4, m_unk1AF8;
    int m_unk1AFC, m_unk1B00;
    int m_masterLeft, m_masterRight;
    int m_unk1B0C, m_unk1B10;
    unsigned char m_unk1B14[0x2C];
};
STATIC_ASSERT(sizeof(SndMan) == 0x1B40, SndMan_size);
struct SndSlot {
    int m_unk00;
    int m_unk04;
    int m_unk08;
    int m_unk0C;
    int m_unk10;
    int m_unk14;
    union {
        unsigned char m_unk18[0x6C];
        SndMpegCue m_mpeg;
    };
};
STATIC_ASSERT(sizeof(SndSlot) == 0x84, SndSlot_size);
extern "C" SndSlot *func_0017F584(SndMan *, int);
extern "C" int func_0017F9AC(SndMan *, int);
extern "C" void func_0017FA90(SndMan *, int);
extern "C" SndSlot *func_0017FB5C(SndMan *);

#endif
