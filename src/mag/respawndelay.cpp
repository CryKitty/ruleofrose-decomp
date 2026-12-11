// Optional cooldown for the enemy manager's scheduled groups.
#include "emy/emy.h"
#include "game/gamman.h"
#include "game/gamtrg.h"
#include "mag/magsystem.h"

#define RESPAWN_CODE __attribute__((section(".ror_respawn_delay.text")))
#define RESPAWN_DATA __attribute__((section(".ror_respawn_delay.data")))

enum {
    OtherRoomsToRespawn = 3,
    CooldownMinutes = 5,
    NtscFieldsPerSecond = 60,
    CooldownFields = CooldownMinutes * 60 * NtscFieldsPerSecond,
    RememberedRooms = 16,
    AreaMode = 2,
    PlayerControlSubMode = 1,
    GroupReady = 2,
    GroupActive = 3,
};

extern GamMan D_007812C0;
extern MagSystem D_006E9840;
extern EmyManager D_007B2140;

extern "C" {
void __real_func_001C526C(GamMan *);
int __real_func_00165074(EmyMain *, int, const float *, float);
void __real_func_00162AFC(EmyManager *, int, int);
int __real_func_001D68A0(GamMan *, void *);
}

enum { EnemySlots = sizeof(D_007B2140.m_emy) / sizeof(D_007B2140.m_emy[0]) };

struct Room {
    int chapter;
    int area;

    bool operator==(const Room &other) const
    {
        return chapter == other.chapter && area == other.area;
    }
};

struct EnemySlot {
    int oid;
    int model;
    unsigned short uid;
    unsigned short group;
};

struct Roster {
    EnemySlot slots[EnemySlots];
};

struct Clear {
    bool valid;
    Room room;
    unsigned int clearedAt;
    int otherCount;
    Room otherRooms[OtherRoomsToRespawn];
    Roster roster;
};

enum LifeSeen { Pending, Alive, Killed };

struct Visit {
    bool valid;
    bool counted;
    bool hasRoster;
    bool bypass;
    bool recorded;
    Room room;
    Roster roster;
    unsigned char life[EnemySlots];
};

static Clear clears[RememberedRooms] RESPAWN_DATA = {};
static Visit visit RESPAWN_DATA = {};
static unsigned int gameplayFields RESPAWN_DATA = 0;
static unsigned int lastTick RESPAWN_DATA = 0;

static RESPAWN_CODE void resetMemory()
{
    for (int i = 0; i < RememberedRooms; ++i) {
        clears[i].valid = false;
    }
    gameplayFields = lastTick = 0;
    visit.valid = false;
}

static RESPAWN_CODE void syncRoom(const GamMan &game)
{
    if (game.m_curStat != AreaMode || game.m_chapter < 0 || game.m_unk21F7C < 0) {
        visit.valid = false;
        return;
    }

    Room room = {game.m_chapter, game.m_unk21F7C};
    if (!visit.valid || !(visit.room == room)) {
        visit.valid = true;
        visit.room = room;
        visit.counted = visit.hasRoster = visit.bypass = visit.recorded = false;
        for (int i = 0; i < EnemySlots; ++i) {
            visit.life[i] = Pending;
        }
    }
}

static RESPAWN_CODE Clear *findClear()
{
    for (int i = 0; i < RememberedRooms; ++i) {
        Clear &clear = clears[i];
        if (clear.valid && clear.room == visit.room) {
            return &clear;
        }
    }
    return 0;
}

static RESPAWN_CODE void expireClears()
{
    for (int i = 0; i < RememberedRooms; ++i) {
        Clear &clear = clears[i];
        if (clear.valid && gameplayFields - clear.clearedAt >= CooldownFields) {
            clear.valid = false;
        }
    }
}

static RESPAWN_CODE void countArrival()
{
    for (int i = 0; i < RememberedRooms; ++i) {
        Clear &clear = clears[i];
        if (!clear.valid || clear.room == visit.room) {
            continue;
        }
        int seen = 0;
        while (seen < clear.otherCount && !(clear.otherRooms[seen] == visit.room)) {
            ++seen;
        }
        if (seen == clear.otherCount) {
            clear.otherRooms[clear.otherCount++] = visit.room;
            if (clear.otherCount == OtherRoomsToRespawn) {
                clear.valid = false;
            }
        }
    }
    visit.counted = true;
}

static RESPAWN_CODE bool readRoster(Roster &roster, bool requireDormant)
{
    bool populated = false;
    for (int i = 0; i < EnemySlots; ++i) {
        const EmyMain *enemy = D_007B2140.m_emy[i];
        EnemySlot &slot = roster.slots[i];
        if (!enemy) {
            slot.group = 0;
            continue;
        }
        const ObjStat *stat = static_cast<const ObjStat *>(enemy->m_objStat);
        if (!stat || enemy->m_unk1C8 <= 0 || enemy->m_unk1C8 >= 8 ||
            (requireDormant && enemy->m_unk1CC == GroupActive)) {
            return false;
        }
        slot.oid = enemy->m_id;
        slot.model = stat->m_chrID;
        slot.uid = stat->m_uid;
        slot.group = enemy->m_unk1C8;
        populated = true;
    }
    return populated;
}

static RESPAWN_CODE bool sameRoster(const Roster &a, const Roster &b)
{
    for (int i = 0; i < EnemySlots; ++i) {
        const EnemySlot &x = a.slots[i];
        const EnemySlot &y = b.slots[i];
        if (x.group != y.group ||
            (x.group && (x.oid != y.oid || x.model != y.model || x.uid != y.uid))) {
            return false;
        }
    }
    return true;
}

static RESPAWN_CODE void rememberClear()
{
    for (int i = 0; i < RememberedRooms; ++i) {
        Clear &clear = clears[i];
        if (!clear.valid) {
            clear.valid = true;
            clear.room = visit.room;
            clear.clearedAt = gameplayFields;
            clear.otherCount = 0;
            clear.roster = visit.roster;
            visit.recorded = true;
            return;
        }
    }
}

static RESPAWN_CODE void observePopulation()
{
    Roster current = {};
    // Require a group roster from the first playable tick. An empty room,
    // disappearing controller or ungrouped actor makes the visit ineligible.
    if (!readRoster(current, false)) {
        visit.bypass = true;
        return;
    }
    if (!visit.hasRoster) {
        visit.roster = current;
        visit.hasRoster = true;
    } else if (!sameRoster(visit.roster, current)) {
        visit.bypass = true;
        return;
    }

    bool allKilled = true;
    for (int i = 0; i < EnemySlots; ++i) {
        const EmyMain *enemy = D_007B2140.m_emy[i];
        if (!enemy) {
            continue;
        }
        if (enemy->m_unk1CC == GroupActive) {
            const ObjStat *stat = static_cast<const ObjStat *>(enemy->m_objStat);
            if (stat->m_lp) {
                visit.life[i] = Alive;
            } else if (visit.life[i] == Alive) {
                visit.life[i] = Killed;
            }
        }
        allKilled = allKilled && visit.life[i] == Killed;
    }
    if (allKilled && !findClear()) {
        rememberClear();
    }
}

// This cross-object tick runs before the scheduled enemy updates. Count time
// only when the stock scene is accepting gameplay input.
extern "C" RESPAWN_CODE void __wrap_func_001C526C(GamMan *game)
{
    __real_func_001C526C(game);
    if (game != &D_007812C0) {
        return;
    }
    if (game->m_vcount < lastTick) {
        resetMemory();
    }
    lastTick = game->m_vcount;
    syncRoom(*game);
    const MagScene &scene = D_006E9840.m_scene;
    const unsigned int subMode = *reinterpret_cast<const unsigned int *>(&scene.m_sub_mode.m_cur);
    if (!visit.valid || !scene.m_pc.m_actor || subMode != PlayerControlSubMode ||
        scene.m_unk2BE5C || !game->chkSysFlg(4) || game->chkSysFlg(0x400) ||
        game->chkSysFlg2(0x800)) {
        return;
    }
    gameplayFields += MagSystem::m_v_rate;
    expireClears();
    if (!visit.counted) {
        countArrival();
    }
    if (!visit.bypass && !visit.recorded) {
        observePopulation();
    }
}

// Use the call signature from EmyManager::func_001629C0. Only hold the
// pending-to-active transition. Registrations and the group's other states
// still run, including stock death handling and script-visible object setup.
extern "C" RESPAWN_CODE int __wrap_func_00165074(
    EmyMain *enemy, int mode, const float *position, float angle)
{
    syncRoom(D_007812C0);
    if (visit.valid && !visit.bypass && !visit.recorded && enemy->m_unk1CC == GroupReady) {
        Clear *clear = findClear();
        if (clear) {
            Roster current = {};
            if (readRoster(current, true) && sameRoster(clear->roster, current)) {
                return 0;
            }
            visit.bypass = true;
            clear->valid = false;
        }
    }
    return __real_func_00165074(enemy, mode, position, angle);
}

// An explicit group enable from the sequence VM takes precedence.
extern "C" RESPAWN_CODE void __wrap_func_00162AFC(EmyManager *manager, int group, int enabled)
{
    if (manager == &D_007B2140 && enabled) {
        syncRoom(D_007812C0);
        if (visit.valid) {
            visit.bypass = true;
            Clear *clear = findClear();
            if (clear) {
                clear->valid = false;
            }
        }
    }
    __real_func_00162AFC(manager, group, enabled);
}

extern "C" RESPAWN_CODE int __wrap_func_001D68A0(GamMan *game, void *save)
{
    if (game == &D_007812C0) {
        resetMemory();
    }
    return __real_func_001D68A0(game, save);
}
