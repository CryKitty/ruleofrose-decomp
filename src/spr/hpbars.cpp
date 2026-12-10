// Optional HUD overlay linked outside the original game sections.
#include "emy/emy.h"
#include "game/gamman.h"
#include "game/gamtrg.h"
#include "mag/magsystem.h"
#include "spr/sprtexture.h"

extern MagSystem D_006E9840;
extern EmyManager D_007B2140;

extern "C" {
void __real_S2dMes__vfunc_06(S2dMes *, tag_I3dRenderStage_s *);
void *func_00223298(void *, float);
int func_002232F0(void *, void *);
void *func_0021B550(void *, int, unsigned long long);
void *func_0021C140(void *, unsigned long long, unsigned long long, unsigned long long);
unsigned long long func_0021C940(int, int, int);
unsigned long long func_0021C8C8(int, int, int, int, float);
}

#define HP_BAR_CODE __attribute__((section(".ror_hp.text")))

struct EnemyHpSample {
    unsigned short hp;
    unsigned short maxHp;
};

enum { EnemySlots = sizeof(D_007B2140.m_emy) / sizeof(D_007B2140.m_emy[0]) };

static HP_BAR_CODE int sampleEnemies(EnemyHpSample *samples)
{
    int count = 0;
    for (int i = 0; i < EnemySlots; ++i) {
        const EmyMain *enemy = D_007B2140.m_emy[i];
        if (!enemy || !enemy->m_unk08 || !enemy->m_objStat) {
            continue;
        }

        const ObjStat *stat = static_cast<const ObjStat *>(enemy->m_objStat);
        if (stat->m_lp) {
            // The controller owns max LP for both character stat types.
            samples[count].hp = stat->m_lp;
            samples[count].maxHp = static_cast<unsigned short>(enemy->m_unk1D8);
            ++count;
        }
    }
    return count;
}

static HP_BAR_CODE void *drawBar(void *packet, int x, int y, int width, int hp, int maxHp)
{
    // Use the UI's 512-by-448 canvas and the fader's screen-space depth.
    const int left = 0x7000 + x * 16;
    const int top = 0x7200 + y * 16;
    const int depth = 0x80000;
    const int height = 5 * 16;
    unsigned long long corner = func_0021C940(left, top, depth);
    unsigned long long end = func_0021C940(left + width * 16, top + height, depth);
    // The message UI uses black backing and neutral 0x80 sprite tint.
    packet = func_0021C140(packet, corner, end, func_0021C8C8(0, 0, 0, 0x80, 1.0f));
    int fill = maxHp ? (width - 2) * (hp < maxHp ? hp : maxHp) * 16 / maxHp : 0;
    if (fill > 0) {
        corner = func_0021C940(left + 16, top + 16, depth);
        end = func_0021C940(left + 16 + fill, top + height - 16, depth);
        packet = func_0021C140(packet, corner, end, func_0021C8C8(0x80, 0x80, 0x80, 0x80, 1.0f));
    }
    return packet;
}

extern "C" HP_BAR_CODE void __wrap_S2dMes__vfunc_06(S2dMes *hud, tag_I3dRenderStage_s *stage)
{
    const ACHRstat *player = D_007812C0.getPCPtr();
    const MagSystem &system = D_006E9840;
    const MagScene &scene = system.m_scene;
    const MagLifePC &pc = scene.m_pc;
    // Submode 1 dispatches pad input to the player in MagScene::func_001327DC.
    const unsigned int playerControlSubMode = 1;
    const unsigned int subMode = *reinterpret_cast<const unsigned int *>(&scene.m_sub_mode.m_cur);
    // GamMan's menu admission check also requires 0x4 and rejects flag2 0x800.
    const bool playable = stage && hud->m_open && player && player->m_unqStat &&
                          player->m_unqStat->m_maxLp && pc.m_actor &&
                          subMode == playerControlSubMode &&
                          !scene.m_unk2BE5C && D_007812C0.chkSysFlg(4) &&
                          !D_007812C0.chkSysFlg(0x400) && !D_007812C0.chkSysFlg2(0x800);
    EnemyHpSample enemies[EnemySlots];
    const int enemyCount = playable ? sampleEnemies(enemies) : 0;
    if (enemyCount) {
        void *packet = func_00223298(stage, 0.0f);
        if (packet) {
            packet = func_0021B550(packet, 0x42, 0x44);
            packet = drawBar(packet, 24, 400, 100, player->m_lp, player->m_unqStat->m_maxLp);
            for (int i = 0; i < enemyCount; ++i) {
                packet = drawBar(packet, 184, 30 + i * 5, 144, enemies[i].hp, enemies[i].maxHp);
            }
            func_002232F0(stage, packet);
        }
    }
    __real_S2dMes__vfunc_06(hud, stage);
}
