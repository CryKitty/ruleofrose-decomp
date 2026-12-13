// Optional HUD overlay linked outside the original game sections.
#include "bed/bedpad.h"
#include "emy/emy.h"
#ifdef ROR_STORYBOOK_HUD
#include "game/gamflags.h"
#endif
#include "game/gamman.h"
#include "game/gamtrg.h"
#include "mag/magsystem.h"
#include "spr/sprtexture.h"
#ifdef ROR_STORYBOOK_HUD
#include "game/gamsnd.h"
#include "mag/maglifewindow.h"

extern GamTaskMan D_007A3D80;
#endif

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

#ifdef ROR_VITALITY
extern "C" int func_0011C520(MagLifePC *self);
#endif

#define HP_BAR_CODE __attribute__((section(".ror_hp.text")))

#ifdef ROR_DAMAGE_MULT
#include "bed/bedmemory.h"
extern BedMemory D_006E9800;

// G000.GRB_1 has six names at 0x29080 + i*0x200. The allocation can
// move independently of m_a5. Validate the entire group before writing.
struct MasterPower {
    float power;
    char reserved[0x28];
    char name[32];
    char tail[0x200 - 0x4C];
};

static HP_BAR_CODE bool patchMasterGroup(MasterPower *group)
{
    static const char names[6][16] = {
        "Master Umbrella", "Master Racket", "Master Syringe",
        "Master Sword", "Master Wrench", "Master Tuna"
    };
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 16; ++j) {
            if (group[i].name[j] != names[i][j])
                return false;
            if (!names[i][j])
                break;
        }
        float stock = i ? 15.0f : 1.0f;
        if (group[i].power != stock && group[i].power != stock * 3.0f)
            return false;
    }
    for (int k = 0; k < 6; ++k) {
        float stock = k ? 15.0f : 1.0f;
        if (group[k].power == stock)
            group[k].power = stock * 3.0f;
    }
    return true;
}

// Use heap-relative offsets, never retain a header across frees. Check the
// known file layout and last match immediately on reload. For embedded or
// relocated copies spread discovery across playable frames.
static HP_BAR_CODE void patchMasterWeapons(BedMemory &heap)
{
    static int cursor __attribute__((section(".ror_hp.data"))) = 0;
    static int cached __attribute__((section(".ror_hp.data"))) = -1;
    const int span = 5 * sizeof(MasterPower) + 32;
    // Keep looking for a second live copy at a lower cost after discovery.
    int budget = cached < 0 ? 0x20000 : 0x2000;
    int match = -1;
    for (BEDMEMHEADER *h = heap.m_buffer; h; h = h->m_next) {
        if (h->m_flag != 1 || h->m_chunk_size < span + 0x2C)
            continue;
        char *data = static_cast<char *>(h->m_ptr);
        int base = data - reinterpret_cast<char *>(heap.m_buffer);
        int last = h->m_chunk_size - span;
        int known = cached - base;
        if (known >= 0x2C && known <= last &&
            patchMasterGroup(reinterpret_cast<MasterPower *>(data + known - 0x2C)))
            match = cached;
        if (last >= 0x29080 && known != 0x29080 &&
            patchMasterGroup(reinterpret_cast<MasterPower *>(data + 0x29080 - 0x2C)))
            match = base + 0x29080;
        if (!budget || base + last < cursor)
            continue;
        // G000 names are 16-byte aligned. Leave room for the first power.
        int start = cursor > base ? cursor - base : 0x30;
        for (int off = start; off <= last; off += 16) {
            if (data[off] == 'M' && data[off + 1] == 'a' &&
                patchMasterGroup(reinterpret_cast<MasterPower *>(data + off - 0x2C))) {
                match = base + off;
            }
            budget -= 16;
            if (!budget) {
                cursor = base + off + 16;
                break;
            }
        }
    }
    cached = match;
    if (budget)
        cursor = 0;
}
#endif

#ifdef ROR_STORYBOOK_HUD
// Legacy artwork is only used by an unpatched ELF.
static const int PetalCount = 10;
static const int PetalPitch = 20;
static const int PetalMaxWidth = 18;
static const int PetalSliceCount = 8;
static const int PetalBaseline = 409;
static unsigned char PetalHeights[PetalCount] __attribute__((section(".ror_hp.data"))) = {
    30, 34, 37, 39, 40, 40, 39, 37, 34, 30
};
static unsigned char PetalRise[PetalCount] __attribute__((section(".ror_hp.data"))) = {
    0, 3, 6, 8, 9, 9, 8, 6, 3, 0
};
// Percentage of the maximum width, from base to tip.
static unsigned char PetalSliceWidths[PetalSliceCount] __attribute__((section(".ror_hp.data"))) = {
    45, 75, 95, 100, 95, 82, 60, 32
};
static const int PlayerX = 24;
static const int EnemyX = 184;
static const int EnemyY = 30;
static const int EnemyRowPitch = 5;
static const int EnemyBarWidth = 144;
static const int EnemyBarInset = 1;
static const int StrokeHeight = 2;
static const int UnderstrokeOffset = 1;
static const int ScreenLeft = 0x7000;
static const int ScreenTop = 0x7200;
static const int Subpixels = 16;
static const int HudDepth = 0x80000;
static const float HudQ = 1.0f;

static const unsigned int FullPetalRgb = 0x802836;
static const unsigned int EmptyPetalRgb = 0x321922;
static const unsigned int EnemyStrokeRgb = 0xA0363B;
static const unsigned int EnemyUnderstrokeRgb = 0x512028;
#endif

static const int HudAlpha = 0x80;
static const unsigned int RevealFullFields = 240;
static const unsigned int FadeFields = 60;
static const unsigned int NoField = ~0u;

static unsigned int lastL3Press __attribute__((section(".ror_hp.data"))) = NoField;
static bool previousL3Down __attribute__((section(".ror_hp.data"))) = false;
static unsigned int lastFullAlphaEnd __attribute__((section(".ror_hp.data"))) = NoField;
static int currentHudAlpha __attribute__((section(".ror_hp.data"))) = HudAlpha;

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

#ifdef ROR_STORYBOOK_HUD
static int currentNoteAlpha __attribute__((section(".ror_hp.data"))) = 0;
static unsigned int lastNoteFullEnd __attribute__((section(".ror_hp.data"))) = NoField;
static unsigned int idleSince __attribute__((section(".ror_hp.data"))) = NoField;
static float idleOrigin[3] __attribute__((section(".ror_hp.data"))) = {};
static const unsigned int IdleFields = 300;

static HP_BAR_CODE bool idleLongEnough(unsigned int field, const DogVector *pos)
{
    if (!pos) {
        idleSince = NoField;
        return false;
    }
    // Anchor the whole interval so slow movement accumulates past the tolerance.
    const float epsilon = 0.01f;
    const float dx = pos->m_x - idleOrigin[0];
    const float dy = pos->m_y - idleOrigin[1];
    const float dz = pos->m_z - idleOrigin[2];
    if (idleSince == NoField || dx * dx + dy * dy + dz * dz > epsilon * epsilon) {
        idleSince = field;
        idleOrigin[0] = pos->m_x;
        idleOrigin[1] = pos->m_y;
        idleOrigin[2] = pos->m_z;
    }
    return field - idleSince >= IdleFields;
}

static HP_BAR_CODE int elementAlpha(bool show, unsigned int field, unsigned int step,
                                    unsigned int &fullEnd)
{
    if (show) {
        fullEnd = field + step;
        return HudAlpha;
    }
    const unsigned int elapsed = field - fullEnd;
    if (fullEnd != NoField && elapsed < FadeFields)
        return HudAlpha * (FadeFields - elapsed) / FadeFields;
    fullEnd = NoField;
    return 0;
}

// Live ACHRstat layout. Keep the overlay independent of recovered member layout.
static HP_BAR_CODE unsigned short storyLp(const ACHRstat *player)
{
    return *reinterpret_cast<const unsigned short *>(reinterpret_cast<const char *>(player) + 0x126);
}

static HP_BAR_CODE unsigned short storyMaxLp(const ACHRstat *player)
{
    const unsigned short *stats = *reinterpret_cast<const unsigned short *const *>(
        reinterpret_cast<const char *>(player) + 0x404);
    return stats ? *stats : 0;
}

static const unsigned int CombatHoldFields = 240;
static unsigned int lastCombatActivity __attribute__((section(".ror_hp.data"))) = NoField;
static int previousPlayerLp __attribute__((section(".ror_hp.data"))) = -1;
static int previousEnemyLp __attribute__((section(".ror_hp.data"))) = 0;
// Read by the external telemetry logger even when gameplay is gated off.
static volatile unsigned int wrapCallCount __attribute__((section(".ror_hp.data"))) = 0;

static HP_BAR_CODE bool combatActive(unsigned int field, const ACHRstat *player,
                                     const EnemyHpSample *enemies, int count)
{
    if (player) {
        int total = 0;
        for (int i = 0; i < count; ++i)
            total += enemies[i].hp;
        // A disappearing enemy also bridges a temporary sampler dropout.
        if (storyLp(player) < previousPlayerLp || total < previousEnemyLp)
            lastCombatActivity = field;
        previousPlayerLp = storyLp(player);
        previousEnemyLp = total;
    } else {
        previousPlayerLp = -1;
        previousEnemyLp = 0;
    }
    if (lastCombatActivity != NoField && field - lastCombatActivity < CombatHoldFields)
        return true;
    lastCombatActivity = NoField;
    return false;
}

// The stock cache split (func_0021ED10) consumes every page from 0x158
// through 0x1ff, including CLUTs. Reserve the final eight 8-KiB pages.
enum { AtlasPage = 0x1F8, AtlasBlock = AtlasPage * 32 };
unsigned char rorHudAtlas[65536] __attribute__((section(".ror_hp.data"), aligned(16))) = { 0xFF };
// Fill every byte of the unpatched note with 0xFF.
#define HUD_FF4(...) __VA_ARGS__, __VA_ARGS__, __VA_ARGS__, __VA_ARGS__
#define HUD_FF16(...) HUD_FF4(HUD_FF4(__VA_ARGS__))
unsigned char rorHudAtlasB[65536] __attribute__((section(".ror_hp.data"), aligned(16))) = {
    HUD_FF16(HUD_FF16(HUD_FF16(HUD_FF16(0xFF))))
};
#undef HUD_FF16
#undef HUD_FF4
static bool atlasReserved __attribute__((section(".ror_hp.data"))) = false;

extern "C" {
int __real_func_0021ED10(I3dDraw *, int, unsigned int);
void *func_00218FA8(void *, unsigned long long, unsigned long long, unsigned long long, const void *, int);
void *func_0021C1A0(void *, unsigned long long, unsigned long long, unsigned long long,
                    unsigned long long, unsigned long long);
unsigned long long func_0021C928(int, int);
}

static HP_BAR_CODE bool atlasReady(const unsigned char *atlas)
{
    return atlas[0] == 'R' && atlas[1] == 'H' &&
           atlas[2] == 'A' && atlas[3] == '1';
}

extern "C" HP_BAR_CODE int __wrap_func_0021ED10(I3dDraw *draw, int start, unsigned int pages)
{
    atlasReserved = start == 0x158 && pages == 0xA8 &&
                    (atlasReady(rorHudAtlas) || atlasReady(rorHudAtlasB));
    if (atlasReserved) {
        pages = 0xA0; // Keep pool B at (pages >> 4) + 1 = 11 pages.
    }
    return __real_func_0021ED10(draw, start, pages);
}

static HP_BAR_CODE void *bindAtlas(void *packet, unsigned char (&atlas)[65536])
{
    // BITBLTBUF DBW=2, DPSM=0. The DMA REF points directly at the ELF data.
    packet = func_00218FA8(packet, (2ULL << 48) | ((unsigned long long)AtlasBlock << 32),
                           0, (128ULL << 32) | 128, atlas, sizeof(atlas) / 16);
    packet = func_0021B550(packet, 0x3F, 0); // TEXFLUSH
    // TEX0_1: 128 square, RGBA, MODULATE. Nearest sampling keeps tiles isolated.
    packet = func_0021B550(packet, 0x06, AtlasBlock | (2ULL << 14) | (7ULL << 26) |
                           (7ULL << 30) | (1ULL << 34));
    packet = func_0021B550(packet, 0x14, 1); // TEX1_1, fixed LOD 0
    return func_0021B550(packet, 0x08, 5); // CLAMP_1
}

struct LeafSlot {
    unsigned char x, y, w, h, u;
};

static LeafSlot slots[] __attribute__((section(".ror_hp.data"))) = {
    {50, 15, 17, 28, 0}, {65, 15, 17, 28, 19}, {80, 15, 21, 28, 38}, {100, 19, 20, 26, 61}
};

// Destination and source width are in 12.4 units so a partial hatch can
// end between texels. Other source coordinates are whole atlas pixels.
static HP_BAR_CODE void *sprite(void *packet, int x, int y, int w, int h,
                                int u, int v, int du, int sourceHeight, int alpha = currentHudAlpha)
{
    x += ScreenLeft;
    y += ScreenTop;
    return func_0021C1A0(packet, func_0021C940(x, y, HudDepth),
                         func_0021C940(x + w, y + h, HudDepth),
                         func_0021C928(u * 16, v * 16),
                         func_0021C928(u * 16 + du, (v + sourceHeight) * 16),
                         func_0021C8C8(104, 104, 104, alpha, HudQ));
}

// Atlas C shares B's DMA upload and TEX0. The paper ends at row 80.
// Each pen path is a sequence of xy pairs in a 7x9 cell, with spaces
// lifting the pen. Baseline 6 leaves two rows for tails.
struct Letter {
    char key;
    int advance;
    const char *path;
};

static Letter letters[] __attribute__((section(".ror_hp.data"))) = {
    {'A',6,"06203046 1434"}, {'B',6,"060030413343453606 0333"},
    {'C',6,"4130100105163645"}, {'D',6,"06002041453606"},
    {'E',6,"40100646 0333"}, {'F',5,"401006 0333"},
    {'G',6,"413010010516464323"}, {'H',6,"1006 4046 0343"},
    {'I',4,"0020 1016 0626"}, {'J',5,"0030352605"},
    {'K',6,"1006 400345"}, {'L',5,"100636"},
    {'M',7,"0600234056"}, {'N',6,"06004640"},
    {'O',6,"103041453616050210"}, {'P',6,"06003041423303"},
    {'Q',6,"103041453616050210 2457"}, {'R',6,"06003041423303 2346"},
    {'S',6,"4130100112233445361605"}, {'T',6,"0040 2016"},
    {'U',6,"000516364540"}, {'V',6,"002640"},
    {'W',7,"0016233650"}, {'X',6,"0046 4006"},
    {'Y',6,"002340 2326"}, {'Z',6,"00400646"},
    {'a',5,"3322120305163532 3536"}, {'b',5,"1006 041232352606"},
    {'c',5,"331203051636"}, {'d',5,"3036 331203051635"},
    {'e',5,"0434321203051636"}, {'f',4,"30201108 0323"},
    {'g',5,"331203051635 32372808"}, {'h',5,"1006 04122336"},
    {'i',3,"1216 10"}, {'j',3,"121708 10"},
    {'k',5,"1006 32041636"}, {'l',3,"100516"},
    {'m',7,"0206 04122326 24325356"}, {'n',5,"0206 04123336"},
    {'o',5,"122233352616050312"}, {'p',5,"0208 041233352606"},
    {'q',5,"331203051635 3238"}, {'r',4,"0206 041232"},
    {'s',5,"32120324352606"}, {'t',4,"111526 0323"},
    {'u',5,"0205163532 3536"}, {'v',5,"021632"},
    {'w',7,"0216233652"}, {'x',5,"0236 3206"},
    {'y',5,"021532 321808"}, {'z',5,"02320636"},
    {'0',6,"103041453616050210 1541"}, {'1',4,"021016 0626"},
    {'2',6,"01103041420646"}, {'3',6,"00402334453606"},
    {'4',6,"300444 3036"}, {'5',6,"4010033344352606"},
    {'6',6,"301003051636453303"}, {'7',6,"004016"},
    {'8',6,"1333424130100113051636453313"}, {'9',6,"43331301103041443616"},
    {'.',2,"06"}, {',',3,"1607"}, {'!',3,"1004 06"}, {'?',5,"011031322314 16"},
    {'-',4,"0323"}, {':',3,"12 16"}, {';',3,"12 1607"}, {39,2,"0001"},
    {'"',4,"0001 2021"}, {'(',4,"20020527"}, {')',4,"00222507"}, {'/',5,"3006"}
};
enum { LetterCount = sizeof(letters) / sizeof(letters[0]), InkRow = 82, Columns = 18 };
STATIC_ASSERT(InkRow + ((LetterCount + Columns - 1) / Columns) * 9 <= 128, note_ink_fit);

static HP_BAR_CODE void prepareInk()
{
    static bool ready __attribute__((section(".ror_hp.data"))) = false;
    if (ready) return;
    for (int b = InkRow * 128 * 4; b < 65536; ++b) rorHudAtlasB[b] = 0;
    for (int i = 0; i < LetterCount; ++i) {
        const char *p = letters[i].path;
        int origin = (InkRow + i / Columns * 9) * 128 + i % Columns * 7;
        int x = 0, y = 0;
        bool lift = true;
        while (*p) {
            if (*p == ' ') {
                lift = true;
                ++p;
                continue;
            }
            int u = *p++ - '0';
            int v = *p++ - '0';
            if (lift) {
                x = u;
                y = v;
                lift = false;
            }
            // Sample at eighths so even the longest stroke is continuous.
            for (int t = 0; t <= 8; ++t) {
                int a = (x * (8 - t) + u * t + 4) / 8;
                int b = (y * (8 - t) + v * t + 4) / 8;
                unsigned char *ink = &rorHudAtlasB[(origin + b * 128 + a) * 4];
                ink[0] = 99;
                ink[1] = 40;
                ink[2] = 29;
                ink[3] = 128 - (a * 7 + b * 3 + i) % 14;
            }
            x = u;
            y = v;
        }
    }
    ready = true;
}

// World IDs, not zero-based save slots. See docs/formats/ara.md (no W009).
// The title order and hints are editorial and need checking against the
// retail scripts. No chapter event bits have verified objective meanings.
struct NoteChapter {
    int world;
    const char *title;
    const char *hint;
    const char *nearby;
};

static NoteChapter chapters[] __attribute__((section(".ror_hp.data"))) = {
    {1, "The Little Princess", "Follow the boy.", 0},
    {2, "The Funeral", "Find the floral letter.", "Look where Brown points."},
    {3, "Sir Peter", "Look for Sir Peter.", "Look for a trail here."},
    {4, "The Red Rose", "Find the red rose.", "Look for a clue here."},
    {5, "The Bird of Happiness", "Look for the little bird.", "Search this room."},
    {6, "The Mermaid Princess", "Follow the mermaid's song.", "Look where Brown leads."},
    {7, "The Goat Sisters", "Look for the missing girls.", "Search this room."},
    {8, "The Rag Princess", "Find the rag doll.", "Look for a clue here."},
    {10, "The Stray Dog and the Lying Princess", "Find Wendy.", "Search this room."},
    {11, "Once Upon a Time", "Remember the promise.", 0},
    {12, "The Clover Field", "Look for a four-leaf clover.", 0},
    {13, "Epilogue", "Keep the promise.", 0},
    {0, "Rule of Rose", "Look for the next clue.", 0}
};

// DBGSTEP IDs are local to a world. Only add exact IDs verified in its
// scripts. A null hint on a known step retires an obsolete chapter hint
// when the next instruction is unknown. Never infer order from numeric IDs.
struct NoteStep {
    int world;
    int id;
    const char *hint;
};

static NoteStep steps[] __attribute__((section(".ror_hp.data"))) = {
    {0, 0, 0}
};

static HP_BAR_CODE const char *storyHint(const NoteChapter &chapter, const MagGameState *state)
{
    if (state) {
        for (const NoteStep *step = steps; step->world; ++step) {
            if (step->world == chapter.world && step->id == state->m_step)
                return step->hint ? step->hint : "Look for the next clue.";
        }
    }
    return chapter.hint;
}

// Resolve the milestone area from this chapter's live scent targets. A
// room revisit with no active search must not latch a previous objective.
static HP_BAR_CODE const char *objective(const NoteChapter &chapter, int area)
{
    const char *base = storyHint(chapter, D_007B205C);
    MagLifeBwnCtrl *ctrl = reinterpret_cast<MagLifeBwnCtrl *>(&D_006E9840.m_scene.m_unk2BD20);
    enum { Find = 4, FindEnd = 5 };
    if (!chapter.nearby || area < 0 || !ctrl->m_bwn || !ctrl->m_bwn->m_actor ||
        (ctrl->m_unk00 != Find && ctrl->m_unk00 != FindEnd))
        return base;

    const UtlFind &targets = ctrl->m_find;
    if (targets.m_num <= 0 || targets.m_num > 4) return base;
    // Same UID lookup as utlFindFirst, checking all candidates like
    // utlFindNearest so a distant first match cannot hide a local one.
    GamList<ObjStat *> *objects = D_007812C0.getVFchrListPtr();
    const char *hint = base;
    for (GamList<ObjStat *>::iterator it = objects->begin(); it != objects->end(); ++it) {
        ObjStat *obj = *it;
        for (int i = 0; i < targets.m_num; ++i) {
            if (targets.m_uid[i] > 0 && targets.m_uid[i] == obj->getUID() && obj->m_areaNo >= 0) {
                if (obj->m_areaNo == area) return chapter.nearby;
                hint = "Follow Brown.";
            }
        }
    }
    return hint;
}

static HP_BAR_CODE void *noteLine(void *packet, const char *line, int x, int y, bool title)
{
    int glyphs[40];
    int width = 0;
    int count = 0;
    while (*line && count < 40) {
        int i = 0;
        while (i < LetterCount && letters[i].key != *line) ++i;
        glyphs[count++] = i;
        width += i == LetterCount ? 3 : letters[i].advance;
        ++line;
    }
    int step = title ? 24 : Subpixels; // 10.5 and 7 screen units above the baseline
    if (width * step > 144 * Subpixels) step = 144 * Subpixels / width;
    x += (176 * Subpixels - width * step) / 2;
    for (int n = 0; n < count; ++n) {
        int i = glyphs[n];
        if (i == LetterCount) {
            x += 3 * step;
            continue;
        }
        int advance = letters[i].advance;
        packet = sprite(packet, x, y, advance * step, 9 * (title ? 24 : Subpixels),
                        i % Columns * 7, InkRow + i / Columns * 9,
                        advance * Subpixels, 9, currentNoteAlpha);
        x += advance * step;
    }
    return packet;
}

static HP_BAR_CODE void *drawNote(void *packet)
{
    const int x = (512 - 6 - 176) * Subpixels;
    const int y = 6 * Subpixels;
    prepareInk();
    packet = bindAtlas(packet, rorHudAtlasB);
    packet = sprite(packet, x, y, 176 * Subpixels, 111 * Subpixels,
                    0, 0, 128 * Subpixels, 81, currentNoteAlpha);
    const NoteChapter *chapter = chapters;
    while (chapter->world && chapter->world != D_007812C0.getChapter()) ++chapter;
    packet = noteLine(packet, chapter->title, x, y + 22 * Subpixels, true);
    return noteLine(packet, objective(*chapter, D_007812C0.m_unk21F7C), x, y + 47 * Subpixels, false);
}

static HP_BAR_CODE int scaled(int pixels)
{
    return (pixels * 180 * Subpixels + 64) / 128;
}

static HP_BAR_CODE void *drawRose(void *packet, int hp, int maxHp)
{
    const int x = 6 * Subpixels;
    const int y = (448 - 6) * Subpixels - scaled(55);
    packet = sprite(packet, x, y, scaled(128), scaled(55), 0, 0, 128 * 16, 55);
    // Keep the fractional quarter as an integer numerator until alpha scaling.
    const int quarters = hp * 4;
    for (int i = 0; i < 4; ++i) {
        const LeafSlot &s = slots[i];
        const int remaining = quarters - i * maxHp;
        const int alpha = remaining > 0 && remaining < maxHp
                        ? currentHudAlpha * remaining / maxHp : currentHudAlpha;
        packet = sprite(packet, x + scaled(s.x), y + scaled(s.y), scaled(s.w), scaled(s.h),
                        s.u, remaining > 0 ? 58 : 90, s.w * 16, s.h, alpha);
    }
    return packet;
}

static HP_BAR_CODE void *drawEnemySprites(void *packet, int row, int hp, int maxHp)
{
    const int x = EnemyX * Subpixels;
    const int y = (EnemyY + row * EnemyRowPitch) * Subpixels;
    const int height = EnemyRowPitch * Subpixels;
    const int cap = height * 14 / 18;
    const int inner = EnemyBarWidth * Subpixels - 2 * cap;
    packet = sprite(packet, x, y, cap, height, 83, 58, 14 * 16, 18);
    packet = sprite(packet, x + cap, y, inner, height, 83, 90, 14 * 16, 18);
    packet = sprite(packet, x + cap + inner, y, cap, height, 99, 58, 14 * 16, 18);
    if (hp > 0 && maxHp > 0) {
        const int amount = hp < maxHp ? hp : maxHp;
        const int inset = EnemyBarInset * Subpixels;
        packet = sprite(packet, x + cap, y + inset, inner * amount / maxHp, height - 2 * inset,
                        99, 90, 22 * 16 * amount / maxHp, 6);
    }
    return packet;
}

static HP_BAR_CODE void *drawCrayonQuad(void *packet, int x, int y, int width, int height,
                                      unsigned int rgb)
{
    const int left = ScreenLeft + x * Subpixels;
    const int top = ScreenTop + y * Subpixels;
    return func_0021C140(packet, func_0021C940(left, top, HudDepth),
                         func_0021C940(left + width, top + height * Subpixels, HudDepth),
                         func_0021C8C8(rgb >> 16, (rgb >> 8) & 0xFF, rgb & 0xFF, currentHudAlpha, HudQ));
}

static HP_BAR_CODE void *drawPetal(void *packet, int centerX, int baseY, int height,
                                  unsigned int rgb)
{
    int bottom = baseY;
    for (int i = 0; i < PetalSliceCount; ++i) {
        // Snap each boundary to a pixel so slices share edges and span the full height.
        const int top = baseY - ((i + 1) * height + PetalSliceCount / 2) / PetalSliceCount;
        const int width = PetalMaxWidth * Subpixels * PetalSliceWidths[i] / 100;
        const int left = centerX - (width + Subpixels) / (2 * Subpixels);
        packet = drawCrayonQuad(packet, left, top, width, bottom - top, rgb);
        bottom = top;
    }
    return packet;
}

static HP_BAR_CODE void *drawPetals(void *packet, int hp, int maxHp)
{
    const int clampedHp = hp < maxHp ? hp : maxHp;
    // Keep a petal filled while any LP remains in its tenth.
    const int filled = (clampedHp * PetalCount + maxHp - 1) / maxHp;
    for (int i = 0; i < PetalCount; ++i) {
        const int centerX = PlayerX + i * PetalPitch + PetalMaxWidth / 2;
        packet = drawPetal(packet, centerX, PetalBaseline - PetalRise[i], PetalHeights[i],
                           i < filled ? FullPetalRgb : EmptyPetalRgb);
    }
    return packet;
}

static HP_BAR_CODE void *drawEnemyStrokes(void *packet, int row, int hp, int maxHp)
{
    const int innerWidth = (EnemyBarWidth - 2 * EnemyBarInset) * Subpixels;
    const int fill = maxHp ? innerWidth * (hp < maxHp ? hp : maxHp) / maxHp : 0;
    if (fill > 0) {
        const int x = EnemyX + EnemyBarInset;
        const int y = EnemyY + row * EnemyRowPitch + EnemyBarInset;
        packet = drawCrayonQuad(packet, x, y + UnderstrokeOffset, fill, StrokeHeight, EnemyUnderstrokeRgb);
        packet = drawCrayonQuad(packet, x, y, fill, StrokeHeight, EnemyStrokeRgb);
    }
    return packet;
}
#else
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
    packet = func_0021C140(packet, corner, end, func_0021C8C8(0, 0, 0, currentHudAlpha, 1.0f));
    int fill = maxHp ? (width - 2) * (hp < maxHp ? hp : maxHp) * 16 / maxHp : 0;
    if (fill > 0) {
        corner = func_0021C940(left + 16, top + 16, depth);
        end = func_0021C940(left + 16 + fill, top + height - 16, depth);
        packet = func_0021C140(packet, corner, end, func_0021C8C8(0x80, 0x80, 0x80, currentHudAlpha, 1.0f));
    }
    return packet;
}
#endif

#ifdef ROR_STORYBOOK_HUD
// The stage's final overlay queue (also used by func_001AE040) is independent
// of the current texture node used by the normal message packet.
extern "C" void *func_002233E8(void *);
extern "C" int func_00223408(void *, void *);
static const unsigned int RecoveryFields = 60;
static unsigned int lastPrimaryPacket __attribute__((section(".ror_hp.data"))) = NoField;
static unsigned int lastHandledField __attribute__((section(".ror_hp.data"))) = NoField;

static HP_BAR_CODE bool storyOverlayVisible(MagScene &scene)
{
    // Use the same movie task check as sysnowloading.
    if (func_001E7D7C(&D_007A3D80, D_007812C0.m_movieTaskID))
        return true;

    // Match MagLifeManager::render. A retained menu may be off the draw
    // list or hidden. MagScene registers menus at 8002 and windows at 800C.
    for (MagLifePod *pod = scene.m_life_man.m_head; pod; pod = pod->next) {
        if (pod->flags == 0x8002 && pod->plife == scene.m_unk2BE5C &&
            pod->plife && !pod->plife->getHide())
            return true;
        if (pod->flags == 0x800C) {
            // Only positive window timers hold up player control in func_001327DC.
            for (int i = 0; i < 4; ++i) {
                MagLifeWindow *window = scene.m_window[i];
                if (window && window == pod->plife && window->m_unk80 > 0 && !window->getHide())
                    return true;
            }
        }
    }
    return false;
}

static HP_BAR_CODE void renderHud(tag_I3dRenderStage_s *stage, bool fallback)
#else
extern "C" HP_BAR_CODE void __wrap_S2dMes__vfunc_06(S2dMes *hud, tag_I3dRenderStage_s *stage)
#endif
{
    ACHRstat *player = D_007812C0.getPCPtr();
    MagSystem &system = D_006E9840;
    MagScene &scene = system.m_scene;
    MagLifePC &pc = scene.m_pc;
#ifdef ROR_STORYBOOK_HUD
    const bool playable = stage && player && storyMaxLp(player) && pc.m_actor &&
                          D_007812C0.chkSysFlg(4) && !D_007812C0.chkSysFlg(0x400) &&
                          !D_007812C0.chkSysFlg2(0x800) && !storyOverlayVisible(scene);
#else
    // Submode 1 dispatches pad input to the player in MagScene::func_001327DC.
    const unsigned int playerControlSubMode = 1;
    const unsigned int subMode = *reinterpret_cast<const unsigned int *>(&scene.m_sub_mode.m_cur);
    // GamMan's menu admission check also requires 0x4 and rejects flag2 0x800.
    const bool playable = stage && hud->m_open && player && player->m_unqStat &&
                          player->m_unqStat->m_maxLp && pc.m_actor &&
                          subMode == playerControlSubMode &&
                          !scene.m_unk2BE5C && D_007812C0.chkSysFlg(4) &&
                          !D_007812C0.chkSysFlg(0x400) && !D_007812C0.chkSysFlg2(0x800);
#endif
#ifdef ROR_VITALITY
    if (playable) {
        static int lastUid __attribute__((section(".ror_hp.state"))) = -1;
        static int lastMultPercent __attribute__((section(".ror_hp.state"))) = 100;
        const int uid = func_0011C520(&pc);
        const int curMax = player->m_unqStat->m_maxLp;
        if (uid != lastUid && curMax && lastMultPercent) {
            // Stock weapon damage, doubled to represent half points as integers.
            static const struct {
                int uid;
                int damageTwice;
            } weapons[] = {
                {0xA36, 2}, {0xA37, 6}, {0xA38, 9}, {0xA39, 14}, {0xA3A, 34},
                {0xA3C, 40}, {0xA40, 14}, {0xA41, 7}, {0xA43, 14}, {0xA44, 30},
            };
            int newMultPercent = 100;
            for (unsigned int i = 0; i < sizeof(weapons) / sizeof(weapons[0]); ++i) {
                if (weapons[i].uid == uid) {
                    newMultPercent += (weapons[i].damageTwice - 2) * 5 / 2;
                    break;
                }
            }

            // Undo the previous bonus from the current max so external changes carry over.
            int base = (curMax * 100 + lastMultPercent / 2) / lastMultPercent;
            // The double-health cheat only patches the stat template.
            // Enforce the doubled base on the live stat.
            if (base < 6000)
                base = 6000;
            const int newMax = (base * newMultPercent + 50) / 100;
            if (newMax != curMax) {
                const int delta = newMax - curMax;
                player->m_unqStat->m_maxLp = newMax;
                int lp = player->m_lp;
                if (delta > 0)
                    lp += delta;
                player->m_lp = lp > newMax ? newMax : lp;
            }
            lastUid = uid;
            lastMultPercent = newMultPercent;
        }
    }
#endif
#ifdef ROR_DAMAGE_MULT
    if (playable) {
        patchMasterWeapons(D_006E9800);
        GamUnq200 *defs = reinterpret_cast<GamUnqMan *>(D_007812C0.m_unq)->m_a5;
        // m_a5 points to the first entry's name, 0x160 bytes into its frame.
        char *entryBase = defs ? reinterpret_cast<char *>(defs) - 0x160 : 0;
        const int damageOffset = 0x134;
        // Only the stock pair needs patching. A patched or unknown pair is left alone.
        if (entryBase &&
            *reinterpret_cast<float *>(entryBase + 54 * sizeof(GamUnq200) + damageOffset) == 1.0f &&
            *reinterpret_cast<float *>(entryBase + 60 * sizeof(GamUnq200) + damageOffset) == 20.0f) {
            static const struct {
                int index;
                float stockDamage;
            } weapons[] = {
                {54, 1.0f}, {55, 3.0f}, {56, 4.5f}, {57, 7.0f}, {58, 17.0f},
                {60, 20.0f}, {64, 7.0f}, {65, 3.5f}, {67, 7.0f}, {68, 15.0f},
            };
            for (unsigned int i = 0; i < sizeof(weapons) / sizeof(weapons[0]); ++i) {
                char *entry = entryBase + weapons[i].index * sizeof(GamUnq200);
                *reinterpret_cast<float *>(entry + damageOffset) = weapons[i].stockDamage * 3.0f;
            }
        }
    }
#endif
    // m_v_rate is the number of fields per game frame.
    const unsigned int fieldsPerFrame = system.m_v_rate;
    const unsigned int fieldCount = static_cast<unsigned int>(system.m_frame) * fieldsPerFrame;
    const bool l3Down = (system.m_pad[0].m_press >> BEDPAD_BIT_L3) & 1;
    if (l3Down && !previousL3Down) {
        lastL3Press = fieldCount;
    }
    previousL3Down = l3Down;

    const bool revealFull = lastL3Press != NoField && fieldCount - lastL3Press < RevealFullFields;
    if (!revealFull) {
        lastL3Press = NoField;
    }

    EnemyHpSample enemies[EnemySlots];
    const int enemyCount = playable ? sampleEnemies(enemies) : 0;
#ifdef ROR_STORYBOOK_HUD
    const bool recentCombat = combatActive(fieldCount, playable ? player : 0, enemies, enemyCount);
    const bool combat = enemyCount || recentCombat;
    const bool idle = idleLongEnough(fieldCount, playable && !combat ? &pc.m_actor->m_unk40 : 0);
    currentHudAlpha = elementAlpha(combat || revealFull, fieldCount, fieldsPerFrame, lastFullAlphaEnd);
    currentNoteAlpha = elementAlpha(idle || revealFull, fieldCount, fieldsPerFrame, lastNoteFullEnd);
    // An intentionally hidden HUD also needs no second pass this field.
    if (!playable || (!currentHudAlpha && !currentNoteAlpha)) {
        lastHandledField = fieldCount;
        return;
    }
#else
    const bool fullAlpha = enemyCount || revealFull;
    if (fullAlpha) {
        // The fade starts at the end of the last fully visible frame.
        lastFullAlphaEnd = fieldCount + fieldsPerFrame;
    }
    const unsigned int fadeElapsed = fieldCount - lastFullAlphaEnd;
    const bool fading = lastFullAlphaEnd != NoField && fadeElapsed < FadeFields;
    if (!fullAlpha && !fading) {
        lastFullAlphaEnd = NoField;
    }
    currentHudAlpha = fullAlpha ? HudAlpha : fading ? HudAlpha * (FadeFields - fadeElapsed) / FadeFields : 0;

    if (playable && (fullAlpha || fading))
#endif
    {
#ifdef ROR_STORYBOOK_HUD
        if (lastHandledField == fieldCount)
            return;
        if (fallback && lastPrimaryPacket != NoField && fieldCount - lastPrimaryPacket <= RecoveryFields)
            return;
        void *packet = fallback ? func_002233E8(stage) : func_00223298(stage, 0.0f);
#else
        void *packet = func_00223298(stage, 0.0f);
#endif
        if (packet) {
            packet = func_0021B550(packet, 0x42, 0x44);
#ifdef ROR_STORYBOOK_HUD
            if (currentHudAlpha) {
                const int hp = storyLp(player);
                const int maxHp = storyMaxLp(player);
                if (atlasReserved && atlasReady(rorHudAtlas)) {
                    // Inherit the message stage TEST and ZBUF just like the flat sprites.
                    packet = bindAtlas(packet, rorHudAtlas);
                    packet = drawRose(packet, hp, maxHp);
                    for (int i = 0; i < enemyCount; ++i) {
                        packet = drawEnemySprites(packet, i, enemies[i].hp, enemies[i].maxHp);
                    }
                } else {
                    packet = drawPetals(packet, hp, maxHp);
                    for (int i = 0; i < enemyCount; ++i) {
                        packet = drawEnemyStrokes(packet, i, enemies[i].hp, enemies[i].maxHp);
                    }
                }
            }
            // Reuse the rose pages only after all atlas A sprites are queued.
            if (currentNoteAlpha && atlasReserved && atlasReady(rorHudAtlasB)) {
                packet = drawNote(packet);
            }
#else
            packet = drawBar(packet, 24, 400, 100, player->m_lp, player->m_unqStat->m_maxLp);
            for (int i = 0; i < enemyCount; ++i) {
                packet = drawBar(packet, 184, 30 + i * 5, 144, enemies[i].hp, enemies[i].maxHp);
            }
#endif
#ifdef ROR_STORYBOOK_HUD
            if (fallback) {
                func_00223408(stage, packet);
            } else {
                func_002232F0(stage, packet);
                lastPrimaryPacket = fieldCount;
            }
            lastHandledField = fieldCount;
#else
            func_002232F0(stage, packet);
#endif
        }
    }
#ifdef ROR_STORYBOOK_HUD
}

extern "C" HP_BAR_CODE void __wrap_S2dMes__vfunc_06(S2dMes *hud, tag_I3dRenderStage_s *stage)
{
    ++wrapCallCount;
    MagScene &scene = D_006E9840.m_scene;
    MagLifeManager &manager = scene.m_life_man;
    // Insert a render-only life between messages (800A) and windows (800C).
    // term() deletes it and init() clears the pods. Keep only the slot index,
    // never an object or stage pointer across a scene change.
    static int recoverySlot __attribute__((section(".ror_hp.data"))) = -1;
    static volatile unsigned int primaryCallCount __attribute__((section(".ror_hp.data"))) = 0;
    const int recoveryFlags = 0x800B;
    const bool registered = recoverySlot >= 0 && manager.m_life_buf[recoverySlot].plife &&
                            manager.m_life_buf[recoverySlot].flags == recoveryFlags;
    if (hud == &scene.m_s2dMes) {
        ++primaryCallCount;
        if (!registered && manager.m_head && manager.m_head->plife) {
            int slot = 0;
            while (slot < MAX_LIFE && manager.m_life_buf[slot].plife)
                ++slot;
            S2dMes *recovery = slot < MAX_LIFE ? new S2dMes : 0;
            if (recovery) {
                recovery->m_unk10 = 0;
                recoverySlot = manager.add(recovery, recoveryFlags);
                if (recoverySlot < 0)
                    delete recovery;
            }
        }
        if (stage && hud->m_open)
            renderHud(stage, false);
    } else if (registered && manager.m_life_buf[recoverySlot].plife == hud) {
        // This closed object has no message resources. Never run its RPK.
        const unsigned int field = static_cast<unsigned int>(D_006E9840.m_frame) * D_006E9840.m_v_rate;
        if (stage && lastHandledField != field)
            renderHud(stage, true);
        return;
    }
#endif
    __real_S2dMes__vfunc_06(hud, stage);
}
