// Optional HUD overlay linked outside the original game sections.
#include "emy/emy.h"
#include "game/gamman.h"
#include "game/gamtrg.h"
#include "spr/sprtexture.h"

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
    const EmyMain *controller;
    int oid;
    unsigned short hp;
};

enum { EnemySlots = sizeof(D_007B2140.m_emy) / sizeof(D_007B2140.m_emy[0]) };
static EnemyHpSample s_enemies[EnemySlots] __attribute__((section(".ror_hp.data")));
static int s_target __attribute__((section(".ror_hp.data"))) = -1;

static HP_BAR_CODE bool sampleEnemies(bool visible, unsigned short &hp, unsigned short &maxHp)
{
    int lastHit = -1;
    for (int i = 0; i < EnemySlots; ++i) {
        const EmyMain *enemy = visible ? D_007B2140.m_emy[i] : 0;
        if (!enemy || !enemy->m_unk08 || !enemy->m_objStat) {
            s_enemies[i].controller = 0;
            if (s_target == i) {
                s_target = -1;
            }
            continue;
        }

        // The controller owns max LP for both character stat types.
        const ObjStat *stat = static_cast<const ObjStat *>(enemy->m_objStat);
        unsigned short current = stat->m_lp;
        unsigned short maximum = static_cast<unsigned short>(enemy->m_unk1D8);
        EnemyHpSample &previous = s_enemies[i];
        bool sameEnemy = previous.controller == enemy && previous.oid == stat->getOID();
        if (sameEnemy && current && maximum && current < previous.hp) {
            lastHit = i;
        }
        if (s_target == i && (!sameEnemy || !current || !maximum)) {
            s_target = -1;
        }
        previous.controller = enemy;
        previous.oid = stat->getOID();
        previous.hp = current;
    }

    if (lastHit >= 0) {
        s_target = lastHit;
    }
    if (s_target < 0) {
        return false;
    }
    hp = s_enemies[s_target].hp;
    maxHp = static_cast<unsigned short>(s_enemies[s_target].controller->m_unk1D8);
    return true;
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
    int fill = (width - 2) * (hp < maxHp ? hp : maxHp) * 16 / maxHp;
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
    bool visible = stage && hud->m_open && player && player->m_unqStat &&
                   player->m_unqStat->m_maxLp && !D_007812C0.chkSysFlg(0x400);
    unsigned short enemyHp, enemyMaxHp;
    bool showEnemy = sampleEnemies(visible, enemyHp, enemyMaxHp);
    if (visible) {
        void *packet = func_00223298(stage, 0.0f);
        if (packet) {
            packet = func_0021B550(packet, 0x42, 0x44);
            packet = drawBar(packet, 24, 400, 100, player->m_lp, player->m_unqStat->m_maxLp);
            if (showEnemy) {
                packet = drawBar(packet, 184, 30, 144, enemyHp, enemyMaxHp);
            }
            func_002232F0(stage, packet);
        }
    }
    __real_S2dMes__vfunc_06(hud, stage);
}
