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
#define ROPE(x, n) {x, MARINE, 0, 132, FAST_ROPE, n}
#define AIRLIFT(x, n) {x, CARRIER, 0, 158, REGULAR, n}, ROPE(x + 38, n), ROPE(x - 38, n)

static const Spawn forest[] = {
    {345, GUARD}, {570, GUARD}, PORT(739, 104), {860, GUARD}, FORT(1330),

    // The first shutter teaches the two approaches: storm the roof or
    // shoot diagonally through the grating. The cell falls to the road.
    {1960, GUARD, 0, 0, DOOR, 1}, {1860, GUARD, 0, 0, DOOR, 1},
    {1696, GUARD, 0, 54, VAULT, 1},
    {1642, GUARD, 0, 0, DOOR, 2}, {1942, LOOKOUT, 1, 104, WINDOW, 2},
    {1850, MARINE, 0, 230, REGULAR, 2},

    LEAP(2344, 54), {2468, GUARD}, {2590, GUARD}, PORT(2550, 104),
    FORT(2920), PACK(2974), FLANK(3090), {3220, GUARD},
    {3760, ROLLER}, {4100, SNAPPER}, PORT(4320, 54), LEAP(4580, 54),

    // Shoot the two orange pins, then take the high road over the runoff.
    LOCKS(4900, 3), {4750, MARINE, 0, 0, DOOR, 3}, {4772, GUARD, 0, 104, VAULT, 3},
    {5170, SNAPPER}, {5480, ROLLER, .tactic = OUTFALL}, {5560, DRONE},
    LEAP(5710, 104), {5910, GUARD}, FLANK(5980), {6150, ROLLER, .tactic = OUTFALL},
    {6320, SNAPPER}, {6510, DRONE}, PORT(6420, 104), {6860, JETPACK},

    // Aqueduct: a firing gallery, a fast-rope team and a two-sided push.
    {7740, SAPPER, 0, 0, DOOR, 4}, {7696, LOOKOUT, 0, 104, WINDOW, 4},
    {7794, MARINE, 0, 240, REGULAR, 4}, {7452, GUARD, 0, 0, DOOR, 4},
    AIRLIFT(7622, 5),
    {7452, GUARD, 0, 0, DOOR, 6}, {7740, GUARD, 0, 0, DOOR, 6},
    {7696, GUARD, 0, 104, VAULT, 6}, {7794, MARINE, 0, 240, REGULAR, 6},
    {7520, LOOKOUT, 0, 54, WINDOW, 6},
    {8120, GUARD}, FLANK(8190), TWIN(8320), LEAP(8432, 54), PATROL(8590), PACK(8652), PORT(8630, 104),

    // The Dredger carries the gyro. Give the player a clean run with
    // the flamethrower before the gunners start shooting across the road.
    {9180, DREDGER, 2, 0, REGULAR, 7},
    {9500, SNAPPER}, {9610, SNAPPER}, {9780, GUARD}, LEAP(9768, 54),
    FLANK(10080), {10180, RIFLEMAN}, PORT(10446, 104), {10390, MARINE, 0, 260},
    {10510, SAPPER}, {10620, JETPACK},
    LOW(10960), PORT(10912, 54), {11130, DRONE}, FLANK(11200), LEAP(11400, 104),

    // Drop the pack on the bunker to take out the bottom pin with it.
    // Breaking either pin triggers the flanking squad.
    LOCKS(12000, 8), {11816, LOOKOUT, 0, 104, WINDOW, 8},
    {11838, NEST, 0, 0, REGULAR, 8}, {11888, CARGO, 0, 83, REGULAR, 8},
    {11614, MARINE, 0, 0, DOOR, 9}, {11850, SAPPER, 0, 0, DOOR, 9},
    {11902, GUARD, 0, 104, VAULT, 9}, {11770, MARINE, 0, 240, REGULAR, 9},
    FORT(12280), PACK(12334), {12510, MORTAR}, PORT(12510, 104),
    FLANK(12660), PATROL(12750), STRAFER(12960), {13030, SNAPPER}, TWIN(13140),
    {13750, WARDEN, 3}
};

#define BAY(x, kind, n) {x, kind, 0, 0, DOOR, n}
#define BALCONY(x, y, n) {x, LOOKOUT, 0, y, WINDOW, n}
#define DROP(x, n) {x, MARINE, 0, 235, REGULAR, n}
#define DEFENSE(x, kind, n) {x, kind, .wave = n}
#define HOIST(x, n) {x, CARGO, 0, 91, REGULAR, n}
#define TRUCK(x, n) {x, MORTAR, 0, 0, MOTORCADE, n}
static const Spawn station[] = {
    {353, MARINE}, {491, CRAWLER}, PORT(702, 104),
    {1150, LASER}, {1460, CRAWLER},
    LEAP(1790, 54), {1880, MARINE}, STRAFER(1980), PORT(2050, 104),
    // Break out of the cell block and knock out the first shield feed.
    BAY(2420, MARINE, 1), BALCONY(2220, 54, 1), DROP(2330, 1),
    DEFENSE(2350, NEST, 2), DEFENSE(2480, RELAY, 2), DROP(2140, 2),
    {2790, LASER}, FLANK(2850), {3060, SAPPER}, PORT(3110, 104), {3160, CRAWLER},
    RAPPEL(3510), PORT(3730, 104), {3820, RIFLEMAN}, {4020, CRAWLER},
    DEFENSE(4380, LASER, 3), BAY(4650, MARINE, 3), DEFENSE(4710, LASER, 3), DROP(4560, 3),
    {5020, ROLLER}, PORT(5210, 104), LOW(5360), LEAP(5520, 54),

    // Tight groups give the Arc Emitter a path through an entire squad.
    FLANK(5800), {5920, MARINE}, {6000, MARINE},
    BAY(6100, MARINE, 4), DROP(6360, 4), BALCONY(6410, 104, 4),
    DROP(6130, 5), BAY(6320, SAPPER, 5), BAY(6420, MARINE, 5), BALCONY(6410, 104, 5),
    AIRLIFT(6250, 6),
    {6610, CRAWLER}, {6700, CRAWLER}, {6790, DRONE}, PORT(6840, 104),
    {7210, ROLLER}, FLANK(7320), {7480, LASER}, {7620, MARINE},
    PORT(7930, 104), {8170, JETPACK}, {8280, MARINE}, LEAP(8490, 104),
    DEFENSE(8770, NEST, 7), HOIST(8800, 7), BALCONY(8910, 104, 7), DROP(8980, 7),
    DEFENSE(8910, LASER, 8), {9020, RELAY, 0, 104, REGULAR, 8}, BAY(8700, MARINE, 8), DROP(8780, 8),
    FLANK(9290), {9370, MARINE}, {9500, CRAWLER}, {9600, CRAWLER},
    {9910, LASER}, {10090, LASER}, {10270, MARINE}, LEAP(10170, 104),
    RAPPEL(10650), PORT(10850, 104), FLANK(10940), DETAIL(11060),
    {11420, ROLLER}, PORT(11540, 54), LOW(11630), {11790, CRAWLER},
    BAY(12310, MARINE, 9), BALCONY(12100, 54, 9), DROP(12390, 9),
    DEFENSE(12405, SENTINEL, 10), {12650, CRAWLER},
    {12920, LASER}, RAPPEL(13080), PORT(13310, 104), {13370, RIFLEMAN},
    FLANK(13620), {13770, CRAWLER}, {13920, SAPPER}, PORT(13990, 104), {14070, LASER},
    STRAFER(14130),
    {14700, JAILOR}
};

static const Spawn market[] = {
    {474, BURROWER}, PORT(650, 104), {810, BURROWER},
    PORT(1140, 54), {1440, BURROWER}, TWIN(1590), LEAP(1690, 104),
    BALCONY(1920, 54, 1), BAY(2160, GUARD, 1),
    BAY(1850, SAPPER, 2), BALCONY(2130, 104, 2), DROP(2020, 2), {2340, BURROWER},
    PORT(2640, 54), FLANK(2760), {2880, GUARD}, LOW(2950), {3070, SAPPER},
    {3490, BURROWER}, {3640, RIFLEMAN}, STRAFER(3800), PORT(3900, 104),

    // Line up the bunkers and their gun crews for a single piercing shot.
    FORT(4460), {4620, MORTAR}, FLANK(4750), PATROL(4860), LEAP(5040, 54),
    DEFENSE(5230, NEST, 3), HOIST(5280, 3), LOCKS(5410, 3), BALCONY(5030, 54, 3),
    PORT(5600, 54), {5730, SNAPPER}, LOW(5820), {5870, MARINE, 0, 238},
    {6100, ROLLER}, FLANK(6250), {6340, BURROWER}, {6470, BURROWER},
    TWIN(6830), {6940, RIFLEMAN}, {7160, JETPACK}, LEAP(7230, 54),
    PORT(7590, 54), {7710, MORTAR}, {7910, BURROWER}, STRAFER(8020),
    DROP(8330, 4), BALCONY(8520, 104, 4), BAY(8580, MARINE, 4),
    BAY(8270, SAPPER, 5), BAY(8490, GUARD, 5), BALCONY(8580, 104, 5),
    AIRLIFT(8415, 6), ROPE(8415, 6),
    FLANK(8960), {9100, BURROWER}, {9210, BURROWER}, TWIN(9370), PORT(9490, 54),

    // Steal the rig under the crane and punch through the scrapyard convoy.
    PATROL(9830), FORT(10090), PORT(10190, 104), {10260, MORTAR}, FLANK(10370), DETAIL(10470),
    {10760, ROLLER}, TRUCK(11140, 7), BALCONY(11240, 104, 7),
    TRUCK(11210, 8), BAY(10950, GUARD, 8), DROP(11100, 8), BAY(11280, MARINE, 8),
    TRUCK(11110, 9), TRUCK(11240, 9), HOIST(11190, 9), BAY(10950, MARINE, 9),
    {11610, BURROWER}, {11780, JETPACK}, {11980, RIFLEMAN}, LEAP(12080, 104),
    {12320, ROLLER}, STRAFER(12430), PORT(12510, 104), {12690, SNAPPER},
    FLANK(12940), RAPPEL(13060), TWIN(13360), LOW(13470),
    BAY(13830, MARINE, 10), BALCONY(14080, 104, 10), TRUCK(14015, 10), DROP(13910, 10),
    DEFENSE(14050, NEST, 11), HOIST(14113, 11), LOCKS(14230, 11), {14380, BURROWER},
    FLANK(14520), PORT(14680, 104), TWIN(14830), {14960, SNAPPER},
    {15600, KING}
};

static const Spawn fortress[] = {
    {360, IMMORTAL}, {565, WASP}, PORT(720, 104),
    {1310, IMMORTAL}, {1460, JETPACK}, LEAP(1540, 54), {1650, CRAWLER},
    FLANK(1930), {2150, LASER}, BAY(2450, IMMORTAL, 1), BALCONY(2580, 104, 1), DROP(2310, 1),
    DROP(2300, 2), BAY(2520, SAPPER, 2), BAY(2620, MARINE, 2),
    {2880, WASP}, {3030, IMMORTAL}, PORT(3300, 54), {3370, MARINE, 0, 250},
    RAPPEL(3650), {3810, RIFLEMAN}, FLANK(3890), {4100, CRAWLER},

    // A close-range rush at the first scatter cannon, then mixed squads.
    {4570, BURROWER}, {4675, BURROWER}, {4760, CRAWLER}, PORT(4740, 104),
    DETAIL(5000), {5290, IMMORTAL}, STRAFER(5410),
    BAY(5720, MARINE, 3), BALCONY(6010, 104, 3), DROP(5840, 3),
    DEFENSE(5960, NEST, 4), HOIST(6010, 4), LOCKS(6120, 4),
    {6460, LASER}, {6660, IMMORTAL}, {6810, SAPPER}, PORT(6790, 54), LEAP(7020, 54),
    FLANK(7110), {7260, MARINE}, PORT(7360, 104), {7510, MARINE}, {7670, ROLLER},
    {8020, JETPACK}, {8170, RIFLEMAN}, LEAP(8250, 104), {8410, CRAWLER}, STRAFER(8540),
    FLANK(8610), BALCONY(9000, 104, 5), BAY(9240, MARINE, 5), DROP(9170, 5),
    BAY(8980, MARINE, 6), DROP(9160, 6), BAY(9280, MARINE, 6),
    PORT(9620, 54), {9780, BURROWER}, {9930, LASER},
    FLANK(10240), DETAIL(10310), PORT(10420, 54), {10510, ROLLER}, {10670, WASP},
    FLANK(10980), {11110, RIFLEMAN}, {11270, IMMORTAL}, TWIN(11550), LEAP(11440, 54),
    {11880, SNAPPER}, {11980, BURROWER}, {12130, WASP},
    DEFENSE(12400, LASER, 7), BAY(12670, MARINE, 7), DEFENSE(12740, LASER, 7),
    DROP(12410, 8), BAY(12590, MARINE, 8), BALCONY(12710, 104, 8),
    AIRLIFT(12560, 9), ROPE(12560, 9),
    {12980, IMMORTAL}, FLANK(13120), RAPPEL(13250), STRAFER(13430), {13540, CRAWLER},
    {13740, MARINE, 0, 275}, {13910, LASER}, {14020, RIFLEMAN}, PORT(14110, 104), {14170, ROLLER},
    BALCONY(14770, 104, 10), BAY(14830, MARINE, 10), BAY(14520, IMMORTAL, 10),
    DROP(14510, 11), BAY(14720, SAPPER, 11), DROP(14810, 11), BAY(14830, IMMORTAL, 11),
    DEFENSE(14710, NEST, 12), HOIST(14770, 12), LOCKS(14900, 12), {15000, WASP},
    FLANK(15200), {15320, SAPPER}, {15470, JETPACK}, {15640, IMMORTAL},
    {16220, OVERLORD}
};

#define WAVE(a) (int)(sizeof(a) / sizeof((a)[0])), a
const Mission missions[STAGES] = {
    [FLOODGATE] = {"FLOODGATE", "WARDEN", "RECOVER ALL THREE PARTS",
                   "REPAIR YOUR SHIP BEFORE THE GATE CLOSES", "SHIP", 255, 13920, 176,
                   {{258}, {735}, {502, KIT, 54}, {1570, KIT}, {2178}, {2660}, {2820, VULCAN, 54},
                    {3420, KIT}, {3920}, {4460}, {5040, KIT}, {5660, KIT, 104}, {6030},
                    {6384, VULCAN, 104}, {7090, KIT}, {7200, VULCAN}, {7960, KIT}, {8510}, {8830, KIT},
                    {9126, VULCAN, 104},
                    {9350, FLAMER}, {9980, KIT}, {10640}, {10900}, {11226, KIT, 54}, {11510},
                    {12070, VULCAN}, {12590}, {13380, KIT}}, WAVE(forest)},
    [STARBASE] = {"STARBASE", "THE JAILOR", "DESTROY BOTH COOLANT RELAYS",
                  "ESCAPE TO THE POD BEFORE MELTDOWN", "POD", 270, 15450, 182,
                  {{240}, {870, KIT}, {1560, VULCAN}, {2150, KIT}, {2630}, {3310, KIT}, {4190, KIT},
                   {4860, KIT}, {5680, ARC_GUN}, {6390, KIT}, {6950}, {7780, KIT}, {8470}, {9210, ARC_GUN},
                   {9750, KIT}, {10350, LAUNCHER}, {11250}, {11960, KIT}, {12700, ARC_GUN}, {13610, KIT},
                   {14320, KIT}, {616, VULCAN, 104}, {3060, ARC_GUN, 104}, {6350, KIT, 104},
                   {8470, LAUNCHER, 104}, {10900, KIT, 104}, {12285, ARC_GUN, 104}}, WAVE(station)},
    [BONEYARD] = {"THE BONEYARD", "SCRAP KING", "TAKE THE SCRAP KING'S FLIGHT LOG",
                  "STEAL A FREIGHTER AND FOLLOW THE COORDINATES", "SHIP", 285, 15790, 201,
                  {{251}, {892, KIT}, {1650}, {2420, KIT}, {3250, VULCAN}, {4130, RAIL}, {5080},
                   {5420}, {5900}, {6620, KIT}, {7280, ARC_GUN}, {8060, KIT}, {8860},
                   {9560, KIT}, {9640, RIG}, {11510, KIT}, {12100, KIT}, {12880, ARC_GUN},
                   {13570, KIT}, {13700, RAIL}, {14550}, {15210, KIT}, {725, VULCAN, 104},
                   {3900, KIT, 104}, {5770, RAIL, 104}, {7770, KIT, 104}, {11020, KIT, 54},
                   {13240, RAIL, 104}}, WAVE(market)},
    [INFERNO] = {"INFERNO", "OVERLORD VARK", "BRING DOWN OVERLORD VARK",
                  "JUMP THE FIRE VENTS AND STEAL HIS STARSHIP", "SHIP", 300, 16420, 225,
                  {{240, VULCAN}, {820, KIT}, {1820, KIT}, {2670, ARC_GUN}, {3430, KIT}, {4330, SCATTER},
                   {5590, KIT}, {6180, ARC_GUN}, {6920, KIT}, {7870, KIT}, {8570, RAIL}, {9400, KIT},
                   {10070, LAUNCHER}, {10920, KIT}, {11690, FLAMER}, {12250, KIT}, {13060, ARC_GUN},
                   {13760, KIT}, {14350, RAIL}, {15120, KIT}, {15840, KIT}, {640, KIT, 104},
                   {3860, LAUNCHER, 104}, {5410, KIT, 104}, {8220, KIT, 104}, {9810, RAIL, 104},
                   {13440, KIT, 104}, {15540, LAUNCHER, 104}, {4280, KIT}, {8800, KIT}, {13020, KIT}}, WAVE(fortress)}
};

Attack nextAttack(Enemy e)
{
    if (e.type == WARDEN && e.phase)
    {
        static const Attack lastStand[] = {CROSS_FIRE, AFTERSHOCK, RUSH, SIGHT, BARRAGE, STOMP};
        return lastStand[e.cycle % 6];
    }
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

// Gather all valid prompts so a learned move can't hide a second lesson.
static unsigned opportunities(void)
{
    Pilot p = game.hero;
    unsigned available = 0;
    const Gate *gate = nextGate();
    if ((gate && gate->battle == MAGMA && game.crossing.wave) || transportWave())
        return 0;
    if (game.gear == FLAMER && game.ammo >= 2 && !p.y)
        available |= HINT_BIT(FLAME_HINT);
    if (game.gear == LAUNCHER && game.ammo >= 3)
        available |= HINT_BIT(ROCKET_HINT);
    if (p.onDeck)
    {
        available |= HINT_BIT(DROP_HINT);
        for (int i = 0; i < mission()->count; i++)
        {
            Enemy e = game.foes[i];
            float d = (e.x - p.x) * p.dir;
            if (e.hp > 0 && !buried(e) && !barricaded(e.x) && center(e) < p.y && d >= 0 && d < 192)
                available |= HINT_BIT(PLUNGE_HINT);
        }
    }
    if (!p.y && !game.crossing.wave)
        for (int i = 0; i < route()->count; i++)
        {
            Walkway w = route()->spans[i];
            if (w.left > p.x + 88)
                break;
            if (p.x < w.right - 60 && w.kind == SOLID_SPAN && !w.travel && w.y == 54)
                available |= HINT_BIT(CATWALK_HINT);
        }
    if (game.stage == FLOODGATE)
    {
        if (p.x < 140 && game.time > 2)
            available |= HINT_BIT(RUN_HINT);
        if (p.x > 140 && p.x < game.crates[0].x && game.crates[0].hp && p.fire <= 0)
            available |= HINT_BIT(FIRE_HINT);
        // A jump clears about 0.8 seconds of fire. Wait for the rounds to
        // approach so an immediate jump clears both, even if the gunner died.
        if (!p.y)
            for (int i = 0; i < SHOTS; i++)
            {
                Shot s = game.shots[i];
                if (!s.live || s.vx >= 0 || s.x <= p.x)
                    continue;
                float d = s.x - p.x;
                if (s.kind == BEAM && s.y > 19 && s.y < 45 && d < 330)
                    available |= HINT_BIT(DUCK_HINT);
                if (s.kind == HOT && !s.vy && s.y < 19 && d < (p.walk ? 215 : 134))
                    available |= HINT_BIT(LOW_HINT);
                if (s.kind == CHARGE)
                    available |= HINT_BIT(CHARGE_HINT);
                if (s.kind == SURGE && d < (p.walk ? 190 : 113))
                    available |= HINT_BIT(SURGE_HINT);
                if (s.kind == SHOCK && d < (p.walk ? 250 : 155))
                    available |= HINT_BIT(JUMP_HINT);
            }
        if (boss()->hp > 0 && boss()->open > 0)
            available |= HINT_BIT(CORE_HINT);
    }
    if (game.stage == INFERNO && !p.y)
        for (int i = 0; i < VENTS; i++)
            if (ventX(i) - p.x < 90 && ventX(i) > p.x && ventTime(i) >= 2)
                available |= HINT_BIT(VENT_HINT);
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy e = game.foes[i];
        float d = e.x - p.x;
        if (e.hp <= 0 || d < 0 || d > 330 || buried(e) || barricaded(e.x))
            continue;
        if (e.tactic == WINDOW && !game.crossing.wave && p.y < e.y)
            available |= HINT_BIT(WINDOW_HINT);
        if (e.type == CARGO && p.y < 60)
            available |= HINT_BIT(CARGO_HINT);
        if (e.type == NEST && e.home >= 2000 && game.bombs && !p.y && d < 215 && p.throwing <= 0)
            available |= HINT_BIT(ROLL_HINT);
        if (game.stage == FLOODGATE)
        {
            if (e.type == JETPACK && !p.y)
                available |= HINT_BIT(DIVE_HINT);
            if (e.type == SAPPER && !p.y)
                available |= HINT_BIT(CHARGE_HINT);
            if (e.type == NEST && !p.y && ((e.home < 2000 && e.cycle < 5) || e.fire < .76f))
                available |= HINT_BIT(DUCK_HINT);
            else if (e.type == NEST && p.throwing <= 0 && !p.duck)
                available |= HINT_BIT(GRENADE_HINT);
            if (e.type == ROLLER && e.tactic != OUTFALL && !p.y && !p.duck && p.walk && e.fire < .21f && d < 254)
                available |= HINT_BIT(JUMP_HINT);
            if (e.type == DRONE)
                available |= HINT_BIT(AIM_HINT);
            if (e.type == RIFLEMAN && !p.y)
                available |= HINT_BIT(DUCK_HINT);
        }
        if (game.stage == STARBASE && e.type == LASER)
            available |= HINT_BIT(LASER_HINT);
        if (game.stage == BONEYARD && e.type == LOOKOUT && e.tactic != WINDOW)
            available |= HINT_BIT(SCOPE_HINT);
    }
    return available;
}

void fieldHints(void)
{
    unsigned possible = opportunities();
    if (game.hero.walk && game.hero.dir > 0)
        game.learned |= HINT_BIT(RUN_HINT);
    if (game.hero.duck && game.hero.slide <= 0)
    {
        unsigned duck = possible & (HINT_BIT(DUCK_HINT) | HINT_BIT(DIVE_HINT));
        game.learned |= duck;
        game.dismissed |= duck;
    }

    // Dismiss only for this opportunity. If a player misses the prompt
    // it can return at the next encounter, even in Auto mode.
    game.dismissed &= possible;
    if (game.hint && game.hintTime <= 0)
        game.dismissed |= possible & HINT_BIT(game.hint);
    unsigned ready = possible & ~game.dismissed;
    if (settings.hints == HINTS_AUTO)
        ready &= ~game.learned;
    if (settings.hints == HINTS_OFF || game.notice > 0 || (game.pickupTime > 0 && game.pickup != KIT))
        ready = 0;

    // Keep the readable six-second window unless the move stops applying
    // or an incoming attack needs an immediate response.
    static const Hint priority[] = {
        LOW_HINT, SURGE_HINT, JUMP_HINT, VENT_HINT, DUCK_HINT, DIVE_HINT, CHARGE_HINT,
        NO_HINT, // Prefer the current prompt over any lower-priority suggestion.
        CORE_HINT, RUN_HINT, FIRE_HINT, GRENADE_HINT, ROLL_HINT, PLUNGE_HINT, FLAME_HINT, ROCKET_HINT, WINDOW_HINT,
        CARGO_HINT, LASER_HINT, SCOPE_HINT, AIM_HINT, DROP_HINT, CATWALK_HINT};
    Hint next = NO_HINT;
    for (size_t i = 0; ready && i < sizeof(priority) / sizeof(*priority); i++)
    {
        Hint candidate = priority[i] == NO_HINT ? game.hint : priority[i];
        if (ready & HINT_BIT(candidate))
        {
            next = candidate;
            break;
        }
    }
    if (next != game.hint)
    {
        game.hint = next;
        game.hintTime = next ? 6 : 0;
        if (next)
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
