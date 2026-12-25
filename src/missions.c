#include "combat.h"
#include "sluice.h"

// Each line is a short encounter. Leave a few strides on either side of the
// first example of a threat, then combine it with other enemies further on.
#define FORT(x) {x, NEST}, {x + 45, CREW}, {x + 83, CREW}
#define PATROL(x) {x, GUARD}, {x + 61, GUARD}, {x + 128, GUARD}
#define DETAIL(x) {x, MARINE}, {x + 56, MARINE}, {x + 109, MARINE}
#define RAPPEL(x) {x, MARINE, 0, 226}, {x + 54, MARINE, 0, 250}, {x + 108, MARINE, 0, 274}
#define LOW(x) {x, MARINE, .tactic = LOW_BURST}
#define STRAFER(x) {x, DRONE, .tactic = STRAFE}
#define TWIN(x) {x, MORTAR, .tactic = TWIN_MORTAR}
#define FLANK(x) {x, MARINE, .drop = FLOOR_Y, .tactic = REAR_DROP}

// Wave zero is free scrolling. Numbered squads enter through the marked
// shutters or descend from the carrier once Morby reaches that lock.
#define PORT(x, y) {x, LOOKOUT, 0, y, WINDOW}
#define LEAP(x, y) {x, GUARD, 0, y, VAULT}
#define PACK(x) {x, CARGO, .drop = 93}
#define LOCKS(x, wave) {x - 52, PIN, 0, 0, REGULAR, wave}, {x - 52, PIN, 0, 104, REGULAR, wave}

static const Spawn forest[] = {
    {345, GUARD}, {570, GUARD}, PORT(739, 104), {860, GUARD}, FORT(1330),

    // The first shutter teaches the two approaches: storm the roof or
    // shoot diagonally through the grating. The cell falls to the road.
    {1960, GUARD, 0, 0, DOOR, 1}, {1860, GUARD, 0, 0, DOOR, 1},
    {1696, GUARD, 0, 54, VAULT, 1},
    {1642, GUARD, 0, 0, DOOR, 2}, {1942, LOOKOUT, 1, 104, WINDOW, 2},

    LEAP(2344, 54), {2468, GUARD}, {2590, GUARD}, PORT(2550, 104),
    FORT(2920), PACK(2974), {3220, GUARD},
    {3760, ROLLER}, {4100, SNAPPER}, PORT(4320, 54),

    // Shoot the two orange pins, then take the high road over the runoff.
    LOCKS(4900, 3), {4750, GUARD, 0, 0, DOOR, 3}, {4772, GUARD, 0, 104, VAULT, 3},
    {5170, SNAPPER}, {5480, ROLLER, .tactic = OUTFALL}, {5560, DRONE},
    LEAP(5710, 104), {5910, GUARD}, {6150, ROLLER, .tactic = OUTFALL},
    {6320, SNAPPER}, {6510, DRONE}, {6860, JETPACK},

    // Aqueduct: a firing gallery, a fast-rope team and a two-sided push.
    {7740, SAPPER, 0, 0, DOOR, 4}, {7696, LOOKOUT, 0, 104, WINDOW, 4},
    {7794, MARINE, 0, 240, REGULAR, 4},
    {7622, CARRIER, 0, 158, REGULAR, 5},
    {7584, MARINE, 0, 132, FAST_ROPE, 5}, {7660, MARINE, 0, 132, FAST_ROPE, 5},
    {7452, GUARD, 0, 0, DOOR, 6}, {7740, GUARD, 0, 0, DOOR, 6},
    {7696, GUARD, 0, 104, VAULT, 6}, {7794, MARINE, 0, 240, REGULAR, 6},
    {8120, GUARD}, {8320, MORTAR}, LEAP(8432, 54), PATROL(8590), PACK(8652),

    // The Dredger carries the gyro. Give the player a clean run with
    // the flamethrower before the gunners start shooting across the road.
    {9180, DREDGER, 2, 0, REGULAR, 7},
    {9500, SNAPPER}, {9610, SNAPPER}, {9780, GUARD}, LEAP(9768, 54),
    {10180, RIFLEMAN}, PORT(10446, 104), {10510, SAPPER},
    LOW(10960), {11130, DRONE}, LEAP(11400, 104),

    // Drop the pack on the bunker to take out the bottom pin with it.
    // Breaking either pin triggers the flanking squad.
    LOCKS(12000, 8), {11816, LOOKOUT, 0, 104, WINDOW, 8},
    {11838, NEST, 0, 0, REGULAR, 8}, {11888, CARGO, 0, 83, REGULAR, 8},
    {11614, GUARD, 0, 0, DOOR, 9}, {11850, SAPPER, 0, 0, DOOR, 9},
    FORT(12280), PACK(12334), {12510, MORTAR}, PORT(12510, 104),
    PATROL(12750), STRAFER(12960), {13030, SNAPPER}, TWIN(13140),
    {13750, WARDEN, 3}
};

static const Spawn station[] = {
    {353, MARINE}, {491, CRAWLER}, {702, MARINE},
    {1150, LASER}, {1460, CRAWLER},
    DETAIL(1780), STRAFER(1980),
    FORT(2340), {2480, RELAY},
    {2790, LASER}, {3060, SAPPER}, {3160, CRAWLER},
    RAPPEL(3510), {3820, RIFLEMAN}, {4020, CRAWLER},
    {4380, LASER}, {4530, DRONE}, {4680, LASER},
    {5020, ROLLER}, {5210, MARINE}, LOW(5360),

    // Tight groups give the Arc Emitter a path through an entire squad.
    DETAIL(5990), {6125, DRONE}, DETAIL(6310),
    {6610, CRAWLER}, {6700, CRAWLER}, {6790, DRONE},
    {7210, ROLLER}, {7480, LASER}, {7620, MARINE},
    {7930, RIFLEMAN}, {8170, JETPACK}, {8280, MARINE},
    FORT(8710), {8910, LASER}, {9020, RELAY},
    FLANK(9290), {9370, MARINE}, {9500, CRAWLER}, {9600, CRAWLER},
    {9910, LASER}, {10090, LASER}, {10270, MARINE},
    RAPPEL(10650), STRAFER(10850), DETAIL(11060),
    {11420, ROLLER}, LOW(11630), {11790, CRAWLER},
    FORT(12170), {12440, DRONE}, {12550, CRAWLER},
    {12920, LASER}, RAPPEL(13080), {13370, RIFLEMAN},
    {13770, CRAWLER}, {13920, SAPPER}, {14070, LASER},
    {14700, JAILOR}
};

static const Spawn market[] = {
    {474, BURROWER}, {650, GUARD}, {810, BURROWER},
    {1140, LOOKOUT}, {1440, BURROWER}, TWIN(1590),
    {1920, RIFLEMAN}, {2160, GUARD}, {2300, BURROWER},
    {2640, LOOKOUT}, {2880, GUARD}, LOW(2950), {3070, SAPPER},
    {3490, BURROWER}, {3640, RIFLEMAN}, STRAFER(3800),

    // Line up the bunkers and their gun crews for a single piercing shot.
    FORT(4460), {4620, MORTAR}, PATROL(4860),
    FORT(5230), {5600, LOOKOUT}, {5730, SNAPPER}, LOW(5820),
    {6100, ROLLER}, {6340, BURROWER}, {6470, BURROWER},
    TWIN(6830), {6940, RIFLEMAN}, {7160, JETPACK},
    {7590, LOOKOUT}, {7710, MORTAR}, {7910, BURROWER},
    FLANK(8160), RAPPEL(8330), {8520, RIFLEMAN}, {8720, LOOKOUT},
    {9100, BURROWER}, {9210, BURROWER}, TWIN(9370),

    // Steal the rig under the crane and punch through the scrapyard convoy.
    PATROL(9830), FORT(10090), {10260, MORTAR}, DETAIL(10470),
    {10760, ROLLER}, {10880, SAPPER}, TWIN(11020), PATROL(11240),
    {11610, BURROWER}, {11780, JETPACK}, {11980, RIFLEMAN},
    {12320, ROLLER}, STRAFER(12430), {12510, LOOKOUT}, {12690, SNAPPER},
    RAPPEL(13060), TWIN(13360), LOW(13470),
    FORT(13950), {14080, MORTAR}, {14380, BURROWER},
    {14680, LOOKOUT}, TWIN(14830), {14960, SNAPPER},
    {15600, KING}
};

static const Spawn fortress[] = {
    {360, IMMORTAL}, {565, WASP}, {759, MARINE},
    {1310, IMMORTAL}, {1460, JETPACK}, {1650, CRAWLER},
    {2150, LASER}, LOW(2330), {2460, ROLLER},
    {2880, WASP}, {3030, IMMORTAL}, {3230, LOOKOUT},
    RAPPEL(3650), {3810, RIFLEMAN}, {4100, CRAWLER},

    // A close-range rush at the first scatter cannon, then mixed squads.
    {4570, BURROWER}, {4675, BURROWER}, {4760, CRAWLER},
    DETAIL(5000), {5290, IMMORTAL}, STRAFER(5410),
    FORT(5830), {6010, LOOKOUT},
    {6460, LASER}, {6660, IMMORTAL}, {6810, SAPPER},
    DETAIL(7240), {7370, WASP}, {7670, ROLLER},
    {8020, JETPACK}, {8170, RIFLEMAN}, {8410, CRAWLER},
    FORT(8880), TWIN(9050), {9230, WASP},
    {9620, LOOKOUT}, {9780, BURROWER}, {9930, LASER},
    FLANK(10240), DETAIL(10310), {10510, ROLLER}, {10670, WASP},
    {11110, RIFLEMAN}, {11270, IMMORTAL}, TWIN(11550),
    {11880, SNAPPER}, {11980, BURROWER}, {12130, WASP},
    FORT(12500), {12690, LASER}, {12900, IMMORTAL},
    RAPPEL(13250), STRAFER(13430), {13540, CRAWLER},
    {13910, LASER}, {14020, RIFLEMAN}, {14170, ROLLER},
    FORT(14610), TWIN(14770), {14990, WASP},
    {15320, SAPPER}, {15470, JETPACK}, {15640, IMMORTAL},
    {16220, OVERLORD}
};

#define WAVE(a) (int)(sizeof(a) / sizeof((a)[0])), a
const Mission missions[STAGES] = {
    [FLOODGATE] = {"FLOODGATE", "WARDEN", "RECOVER ALL THREE PARTS",
                   "REPAIR YOUR SHIP BEFORE THE GATE CLOSES", "SHIP", 255, 13920, 160,
                   {{258}, {735}, {502, KIT, 54}, {1570, KIT}, {2178, KIT}, {2660}, {2820, VULCAN, 54},
                    {3420, KIT}, {3920, KIT}, {4460}, {5040, KIT}, {5660, KIT, 104}, {6030},
                    {6384, VULCAN, 104}, {7090, KIT}, {7200, VULCAN}, {7960, KIT}, {8510, KIT}, {8830, KIT},
                    {9126, VULCAN, 104},
                    {9350, FLAMER}, {9980, KIT}, {10640}, {10900}, {11226, KIT, 54}, {11510, KIT},
                    {12070, VULCAN}, {12590}, {13380, KIT}}, WAVE(forest)},
    [STARBASE] = {"STARBASE", "THE JAILOR", "DESTROY BOTH COOLANT RELAYS",
                  "ESCAPE TO THE POD BEFORE MELTDOWN", "POD", 270, 15450, 165,
                  {{240}, {870, KIT}, {1560, VULCAN}, {2150, KIT}, {2630}, {3310, KIT}, {4190, KIT},
                   {4860, KIT}, {5680, ARC_GUN}, {6390, KIT}, {6950}, {7780}, {8470, KIT}, {9210, ARC_GUN},
                   {9750, KIT}, {10350, LAUNCHER}, {11250}, {11960, KIT}, {12700, ARC_GUN}, {13610, KIT},
                   {14320, KIT}}, WAVE(station)},
    [BONEYARD] = {"THE BONEYARD", "SCRAP KING", "TAKE THE SCRAP KING'S FLIGHT LOG",
                  "STEAL A FREIGHTER AND FOLLOW THE COORDINATES", "SHIP", 285, 15790, 182,
                  {{251}, {892, KIT}, {1650}, {2420, KIT}, {3250, VULCAN}, {4130, RAIL}, {5080},
                   {5420}, {5900}, {6620, KIT}, {7280, ARC_GUN}, {8060, KIT}, {8860},
                   {9560, KIT}, {9640, RIG}, {11510, KIT}, {12100, KIT}, {12880, ARC_GUN},
                   {13570, KIT}, {13700, RAIL}, {14550}, {15210, KIT}}, WAVE(market)},
    [INFERNO] = {"INFERNO", "OVERLORD VARK", "BRING DOWN OVERLORD VARK",
                  "JUMP THE FIRE VENTS AND STEAL HIS STARSHIP", "SHIP", 300, 16420, 204,
                  {{240, VULCAN}, {820, KIT}, {1820, KIT}, {2670, ARC_GUN}, {3430, KIT}, {4330, SCATTER},
                   {5590, KIT}, {6180, ARC_GUN}, {6920, KIT}, {7870}, {8570, RAIL}, {9400, KIT},
                   {10070, LAUNCHER}, {10920, KIT}, {11690, FLAMER}, {12250, KIT}, {13060, ARC_GUN},
                   {13760, KIT}, {14350, RAIL}, {15120, KIT}, {15840, KIT}}, WAVE(fortress)}
};

Attack nextAttack(Enemy e)
{
    // The preview and the actual strike read the same sequence. Leave a
    // recovery after each heavy attack so the player can punish it.
    static const Attack attacks[][6] = {
        {STOMP, SIGHT, RUSH, AFTERSHOCK, BARRAGE, SIGHT},
        {SIGHT, ORBITAL, SWEEP, STOMP, RUSH, CROSS_FIRE},
        {ARTILLERY, SIGHT, CARPET, STOMP, BARRAGE, RUSH},
        {RUSH, BARRAGE, STOMP, RUSH, SIGHT, BARRAGE},
        {ARTILLERY, CROSS_FIRE, SIGHT, ARTILLERY, STOMP, CROSS_FIRE},
        {STORM, AFTERSHOCK, RUSH, ARTILLERY, STORM, SIGHT}
    };
    return attacks[e.type - WARDEN + e.phase][e.cycle % 6];
}

// Hints belong to live encounters, not a script that runs on a timer.
// Moving past the threat, killing it or using the move retires the prompt.
static Hint opportunity(void)
{
    Pilot p = game.hero;
    if (game.stage == FLOODGATE)
    {
        if (game.crossing.gate == VIADUCT && game.crossing.wave == gates[VIADUCT].firstWave + 1)
            return NO_HINT;
        if (p.x < 140 && game.time > 2)
            return RUN_HINT;
        if (p.x > 140 && p.x < game.crates[0].x && game.crates[0].hp && p.fire <= 0)
            return FIRE_HINT;
        if (p.x > 271 && p.x < 446 && !p.y)
            return CATWALK_HINT;
        if (p.onDeck && (game.hint == DROP_HINT || !(game.shown & (1u << DROP_HINT))))
            return DROP_HINT;
        if (p.onDeck && !p.duck && (game.hint == PLUNGE_HINT || !(game.shown & (1u << PLUNGE_HINT))))
            for (int i = 0; i < mission()->count; i++)
            {
                Enemy e = game.foes[i];
                float d = (e.x - p.x) * p.dir;
                if (e.hp > 0 && !buried(e) && center(e) < p.y && d >= 0 && d < 192)
                    return PLUNGE_HINT;
            }
        // A jump clears about 0.8 seconds of fire. Wait for the rounds to
        // approach so an immediate jump clears both, even if the gunner died.
        if (!p.y)
            for (int i = 0; i < SHOTS; i++)
            {
                Shot s = game.shots[i];
                if (!s.live || s.vx >= 0 || s.x <= p.x)
                    continue;
                float d = s.x - p.x;
                if (s.kind == HOT && !s.vy && s.y < 19 && d < (p.walk ? 215 : 134))
                    return LOW_HINT;
                if (s.kind == CHARGE && !p.duck)
                    return CHARGE_HINT;
                if (s.kind == SURGE && d < (p.walk ? 190 : 113))
                    return SURGE_HINT;
                if (s.kind == SHOCK && d < (p.walk ? 250 : 155) &&
                    (game.hint == JUMP_HINT || !(game.shown & (1u << JUMP_HINT))))
                    return JUMP_HINT;
            }
        if (boss()->hp > 0 && boss()->open > 0)
            return CORE_HINT;
    }
    if (game.stage == INFERNO && !p.y)
        for (int i = 0; i < VENTS; i++)
            if (ventX(i) - p.x < 90 && ventX(i) > p.x && ventTime(i) >= 2)
                return VENT_HINT;
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy e = game.foes[i];
        float d = e.x - p.x;
        if (e.hp <= 0 || d < 0 || d > 330 || buried(e))
            continue;
        if (game.stage == FLOODGATE)
        {
            if (e.tactic == WINDOW && !game.crossing.wave && p.y < e.y && p.aim < .18f)
                return WINDOW_HINT;
            if (e.type == CARGO && p.y < 60 && p.aim < .18f)
                return CARGO_HINT;
            if (e.type == JETPACK && !p.duck)
                return DIVE_HINT;
            if (e.type == SAPPER && !p.duck)
                return CHARGE_HINT;
            if (e.type == NEST && p.throwing <= 0 && !p.duck &&
                (game.hint == GRENADE_HINT || !(game.shown & (1u << GRENADE_HINT))))
                return GRENADE_HINT;
            if (e.type == ROLLER && e.tactic != OUTFALL && !p.y && !p.duck && p.walk && e.fire < .21f && d < 254)
                return JUMP_HINT;
            if (e.type == DRONE && p.aim < .18f)
                return AIM_HINT;
            if (e.type == RIFLEMAN && !p.duck)
                return DUCK_HINT;
        }
        if (game.stage == STARBASE && e.type == LASER && p.aim < .18f)
            return LASER_HINT;
        if (game.stage == BONEYARD && e.type == LOOKOUT && p.aim < .18f)
            return SCOPE_HINT;
    }
    return NO_HINT;
}

void fieldHints(void)
{
    Hint next = opportunity();
    if (game.hint != next || game.hintTime <= 0)
        game.hint = NO_HINT;
    if (next && !(game.shown & (1u << next)) && game.notice <= 0 &&
        (game.pickupTime <= 0 || game.pickup == KIT))
    {
        game.shown |= 1u << next;
        game.hint = next;
        game.hintTime = next == GRENADE_HINT ? 5 : 3.4f;
        cue(BLIP);
    }
}

int ventX(int index)
{
    static const int vents[VENTS] = {1060, 1960, 2800, 3910, 4870, 5690, 6300, 7060, 8700, 10210, 11400,
                                     12800, 13860, 14890, 16035};
    return vents[index];
}

float ventTime(int index)
{
    if (index == VENTS - 1 && (boss()->hp <= 0 || boss()->phase < 2))
        return 0;
    return fmodf(game.time + 1.37f * index, 3.6f);
}
