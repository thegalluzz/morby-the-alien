#include "sluice.h"
#include "combat.h"

// The jump peaks at 68. A running jump reaches a 54-high span after 92
// units, with enough slack to start well before the painted lip.
static const Walkway walkways[] = {
    {358, 582, 54}, {610, 802, 104}, {828, 988, 54},
    {1640, 1816, 54}, {1848, 2016, 104},
    {2230, 2390, 54}, {2430, 2654, 104}, {2710, 2918, 54}, {2934, 3126, 104},
    {3210, 3402, 54},

    {4032, 4192, 54}, {4256, 4448, 54},
    {4512, 4672, 54}, {4704, 4848, 104},
    {5104, 5280, 54}, {5336, 5544, 48, 42}, {5576, 5752, 104},
    {5792, 5984, 54}, {6040, 6216, 48, 42}, {6256, 6480, 104},

    {7030, 7190, 54}, {7432, 7608, 54}, {7640, 7816, 104},
    {8056, 8216, 48, 42}, {8280, 8472, 54}, {8504, 8696, 104},
    {8864, 9040, 54}, {9080, 9176, 104},

    {9440, 9616, 54}, {9664, 9840, 54},
    {10184, 10344, 48, 42}, {10368, 10560, 104},
    {10840, 11032, 54}, {11088, 11280, 54}, {11320, 11496, 104},
    {11592, 11736, 54}, {11760, 11920, 104},
    {12176, 12352, 54}, {12384, 12576, 104}, {12616, 12808, 54}, {12856, 13032, 54}
};

// Each block is a continuous run of jumps. Breaks lead back to the road
// for a pickup, a new approach to a gate, or the final boss arena.
#define JACK(x) {x, x + 172, 48, 42}
#define BREAKAWAY(x, y) {x, x + 160, y, 0, FRAGILE}
#define SLIDER(x) {x, x + 172, 54, 0, RETRACTING}
static const Walkway prison[] = {
    {324, 517, 54}, {548, 754, 104}, {799, 992, 54}, JACK(1174), {1380, 1536, 104},
    {1700, 1900, 54}, {1936, 2118, 104}, {2150, 2320, 54}, {2350, 2504, 104},
    {2770, 2950, 54}, {2990, 3180, 104}, {3390, 3590, 54}, {3620, 3830, 104},
    {3960, 4120, 54}, {4180, 4350, 54}, JACK(4396), {4600, 4760, 104},
    {4920, 5100, 54}, {5150, 5350, 104}, {5430, 5620, 54}, {5830, 6020, 54},
    JACK(6060), {6270, 6450, 104}, {6488, 6670, 54}, {6710, 6900, 104},
    {7160, 7330, 54}, {7370, 7570, 104}, {7660, 7840, 54}, {7880, 8070, 104},
    JACK(8200), {8410, 8590, 104}, {8650, 8830, 54}, {8860, 9050, 104},
    {9270, 9480, 54}, {9510, 9720, 104}, JACK(9900), {10120, 10320, 104},
    {10500, 10730, 54}, {10770, 10970, 104}, {11020, 11270, 54},
    {11400, 11610, 54}, {11650, 11860, 104}, {12020, 12210, 54}, {12250, 12440, 104},
    {12800, 13005, 54}, JACK(13040), {13250, 13470, 104}, {13700, 13890, 54},
    {13930, 14100, 104}, {14800, 14990, 54}, {15020, 15180, 104}, {15220, 15370, 54}
};
static const Walkway wrecks[] = {
    {335, 539, 54}, {578, 775, 104}, BREAKAWAY(812, 54), {1010, 1190, 54},
    JACK(1350), {1560, 1770, 104}, {1820, 2010, 54}, {2040, 2210, 104},
    {2480, 2680, 54}, BREAKAWAY(2710, 104), {2910, 3090, 54}, {3380, 3550, 54},
    JACK(3590), {3800, 4010, 104}, {4250, 4450, 54}, {4490, 4690, 104},
    BREAKAWAY(4730, 54), {4940, 5140, 54}, {5180, 5370, 104}, {5480, 5660, 54},
    {5700, 5880, 104}, {6020, 6210, 54}, JACK(6250), {6460, 6610, 104},
    {6700, 6910, 54}, BREAKAWAY(6950, 104), {7140, 7300, 54}, {7440, 7630, 54},
    {7660, 7850, 104}, {7890, 8040, 54}, {8210, 8390, 54}, {8430, 8630, 104},
    JACK(8740), {8950, 9140, 104}, BREAKAWAY(9180, 54), {9390, 9560, 54},
    {9800, 10010, 54}, {10050, 10270, 104}, {10420, 10640, 54}, JACK(10680),
    {10900, 11090, 54}, {11120, 11310, 104}, BREAKAWAY(11560, 54), {11760, 11940, 54},
    {11980, 12180, 104}, {12250, 12410, 54}, {12440, 12640, 104}, JACK(12900),
    {13110, 13320, 104}, BREAKAWAY(13360, 54), {13750, 13940, 54}, {13970, 14190, 104},
    {14310, 14520, 54}, {14560, 14730, 104}, {14770, 14960, 54}
};
static const Walkway battlements[] = {
    {332, 542, 54}, {580, 774, 104}, {812, 1000, 54}, SLIDER(1030), {1240, 1420, 104},
    {1480, 1690, 54}, {1830, 2020, 54}, {2060, 2250, 104}, {2290, 2470, 54},
    {2500, 2660, 104}, {2770, 2960, 54}, BREAKAWAY(3000, 104), {3200, 3400, 54},
    JACK(3580), {3790, 3990, 104}, SLIDER(4030), {4420, 4610, 54}, {4650, 4840, 104},
    BREAKAWAY(4880, 54), {5090, 5290, 54}, {5330, 5530, 104}, {5680, 5870, 54},
    {5900, 6080, 104}, SLIDER(6260), {6470, 6670, 104}, {6700, 6860, 54},
    {6970, 7160, 54}, {7200, 7400, 104}, BREAKAWAY(7430, 54), JACK(7640),
    {7910, 8120, 54}, {8160, 8350, 104}, SLIDER(8430), {8660, 8850, 54},
    {8880, 9080, 104}, {9120, 9310, 54}, {9480, 9670, 54}, {9710, 9910, 104},
    BREAKAWAY(10100, 54), {10300, 10490, 54}, {10530, 10710, 104}, SLIDER(10930),
    {11140, 11320, 104}, {11360, 11550, 54}, {11800, 12000, 54}, {12040, 12210, 104},
    {12370, 12560, 54}, {12590, 12780, 104}, JACK(12820), {13120, 13320, 54},
    {13360, 13560, 104}, BREAKAWAY(13600, 54), SLIDER(13810), {14020, 14210, 104},
    {14440, 14630, 54}, {14660, 14850, 104}, BREAKAWAY(14890, 54),
    {15210, 15400, 54}, {15440, 15640, 104}
};

#define SPANS(a) a, sizeof(a) / sizeof(*a)
const Route routes[STAGES] = {
    [FLOODGATE] = {SPANS(walkways), {
        {2050, 1, 2, 1, "INTAKE"}, {4900, 3, 3, 0, "SPILLWAY", SLUICE},
        {7860, 4, 6, 0, "BRIDGE"}, {9270, 7, 7, 2, "DREDGER"}, {12000, 8, 9, 0, "LAST LOCK", SLUICE}}},
    [STARBASE] = {SPANS(prison), {
        {2550, 1, 2, 0, "CELL BLOCK", COOLANT}, {4800, 3, 3, 0, "LASER GRID", EMITTERS},
        {6500, 4, 6, 0, "CARGO LIFT"}, {9100, 7, 8, 0, "REACTOR", COOLANT},
        {12500, 9, 10, 0, "SENTINEL", SECURITY}}},
    [BONEYARD] = {SPANS(wrecks), {
        {2250, 1, 2, 0, "WRECK ROW"}, {5410, 3, 3, 0, "CRUSHER", SIEGE},
        {8670, 4, 6, 0, "BREAKERS"}, {11360, 7, 9, 0, "CONVOY", CONVOY},
        {14230, 10, 11, 0, "FOUNDRY", SIEGE}}},
    [INFERNO] = {SPANS(battlements), {
        {2700, 1, 2, 0, "RAMPART"}, {6120, 3, 4, 0, "BASTION", SIEGE},
        {9360, 5, 6, 0, "CALDERA", MAGMA}, {12810, 7, 9, 0, "ARSENAL", EMITTERS},
        {14900, 10, 12, 0, "CITADEL", SIEGE}}}
};

float spanWidth(int i)
{
    Walkway w = route()->spans[i];
    if (w.kind == FRAGILE)
        return game.collapse[i] > 1.15f ? 0 : 1;
    if (w.kind == RETRACTING)
        return limit(1.45f + 1.7f * cosf(game.time * 1.47f + w.left), 0, 1);
    return 1;
}

// The caldera floods in short pulses. A jump clears one crest; a
// balcony is safe for the entire fight. The siren precedes the rise.
float lavaHeight(void)
{
    const Gate *g = nextGate();
    Crossing c = game.crossing;
    if (!g || g->battle != MAGMA || !c.wave || c.lift)
        return 0;
    float phase = fmodf(c.elapsed, 3.8f);
    return 26 * limit(1.7f - 3.7f * fabsf(phase - 3.1f), 0, 1);
}

void updateSpans(float dt)
{
    Pilot p = game.hero;
    const Gate *g = nextGate();
    if (g && g->battle == MAGMA && game.crossing.wave && !game.crossing.lift)
    {
        float phase = fmodf(game.crossing.elapsed, 3.8f);
        if (phase >= 1.6f && phase - dt < 1.6f)
            cue(VENT);
        if (p.y < lavaHeight())
            hurt();
    }
    if (game.stage != INFERNO && game.stage != BONEYARD)
        return;
    for (int i = 0; i < route()->count; i++)
    {
        Walkway w = route()->spans[i];
        if (w.kind != FRAGILE)
            continue;
        float *age = &game.collapse[i];
        if (!*age)
        {
            if (!p.onDeck || p.x < w.left - 4 || p.x > w.right + 4)
                continue;
            cueAt(BREAK, p.x);
        }
        *age += dt;
        if (*age > 1.15f && *age - dt <= 1.15f)
        {
            for (int x = w.left; x < w.right; x += 24)
                spray(x, w.y, 4, CHIP);
            cueAt(IMPACT, w.left);
        }
        if (*age > 4.5f)
            *age = 0;
    }
}

float deckHeight(Walkway w, float time)
{
    if (!w.travel)
        return w.y;
    // The jack dwells at each end of its stroke so a running player has
    // time to board from the road or step off towards the next roof.
    float stroke = cosf(time * 1.68f + w.left % 7);
    return w.y + w.travel * limit(.5f - .69f * stroke, 0, 1);
}

float landingHeight(float x, float from, float to, float dt)
{
    if ((game.mode != PLAY && !trainingDeck()) || !from || from < to)
        return 0;
    for (int i = 0; i < route()->count; i++)
    {
        Walkway w = route()->spans[i];
        if (x < w.left - 4)
            break;
        if (x > w.right + 4)
            continue;
        float width = spanWidth(i);
        if (!width || x < w.right - width * (w.right - w.left) - 4)
            continue;
        float before = deckHeight(w, game.time - dt);
        float now = deckHeight(w, game.time);
        // Compare both ends of a step in the lift's frame. When riding
        // down, carry Morby even if the lift descends faster than gravity.
        if (game.hero.onDeck || (from >= before && to <= now))
            return now;
    }
    return 0;
}

const Enemy *dredger(void)
{
    if (game.stage == FLOODGATE && game.crossing.gate == PUMP_ROOM)
        for (int i = 0; i < mission()->count; i++)
            if (game.foes[i].type == DREDGER && game.foes[i].hp > 0)
                return &game.foes[i];
    return NULL;
}

int pinsLeft(void)
{
    int n = 0;
    for (int i = 0; i < mission()->count; i++)
        n += game.foes[i].type == PIN && game.foes[i].hp > 0;
    return n;
}

void limitCrossing(Pilot *p)
{
    const Gate *g = nextGate();
    if (!g)
        return;
    const Crossing *c = &game.crossing;
    // Keep room for the muzzle even if the player runs up against a pin.
    float right = g->x - (!c->lift && g->battle != SQUAD ? 91 : 40);
    const Enemy *machine = dredger();
    if (g->battle == SECURITY && c->wave == g->lastWave && !c->lift)
    {
        // Keep the landing lane clear when the Sentinel drops from above.
        float approach = limit(c->elapsed / ENTRY_TIME, 0, 1);
        right -= 140 * approach;
    }
    if (machine)
    {
        // The hull blocks the road. Clear the cab to get directly above
        // the engine and drop explosives through the upper grating.
        float clearance = limit((p->y - 44) / 58, 0, 1);
        right = fminf(right, machine->x - 61 + clearance * 115);
    }
    p->x = limit(p->x, c->wave ? g->x - GATE_FRAME + 20 : 20, right);
}

static void callWave(int wave)
{
    game.crossing.wave = wave;
    game.crossing.elapsed = 0;
    game.crossing.ropes = 0;
    for (int i = 0; i < mission()->count; i++)
        if (mission()->wave[i].wave == wave && mission()->wave[i].tactic == FAST_ROPE)
            game.crossing.ropes++;
    if (game.stage == FLOODGATE && wave == route()->gates[VIADUCT].lastWave)
        game.crossing.spill = 1.67f;
    cue(SIREN);
}

// Slot zero is the initial wave. Each subsequent slot releases one
// marine in mission order, even if an earlier drop has already died.
static void deploy(int wave, int slot)
{
    int rope = 0;
    for (int i = 0; i < mission()->count; i++)
    {
        Spawn s = mission()->wave[i];
        if (s.wave != wave)
            continue;
        int release = s.tactic == FAST_ROPE ? ++rope : 0;
        if (release != slot)
            continue;
        Enemy *e = &game.foes[i];
        e->hp = enemyHP(e->type);
        if (e->tactic == MOTORCADE)
            cueAt(ENGINE, e->x);
        if (e->type == DREDGER || e->type == SENTINEL)
        {
            cueAt(ENGINE, e->x);
            game.shake = 3;
            spray(e->x - 37, 4, 8, CHIP);
            spray(e->x + 37, 4, 8, CHIP);
        }
        else if (e->type == CARRIER)
            cueAt(FLYBY, e->x);
        else if (doorway(e->tactic))
        {
            cueAt(SHUTTER, e->x);
            spray(e->x, e->y + 3, 5, CHIP);
            // Give someone standing on a door time to get clear or slash.
            e->rush = .76f;
        }
    }
}

void updateCrossing(float dt)
{
    Crossing *c = &game.crossing;
    const Gate *g = nextGate();
    c->go = fmaxf(0, c->go - dt);
    if (!g)
        return;
    if (c->lift > 0)
    {
        c->lift += dt;
        if (c->lift >= LIFT_TIME)
        {
            *c = (Crossing){.gate = c->gate + 1, .go = 1.65f};
            cue(CHIRP);
        }
        return;
    }
    if (!c->wave)
    {
        if (game.hero.x < g->x - GATE_FRAME + 155)
            return;
        callWave(g->firstWave);
    }
    float previous = c->elapsed;
    c->elapsed += dt;
    if (c->spill > 0)
    {
        c->spill -= dt;
        if (c->spill <= 0)
        {
            shoot(g->x - 38, 12, -191, 0, SURGE);
            cueAt(RAPIDS, g->x);
            c->spill = 3.75f;
        }
    }
    if (c->elapsed < ENTRY_TIME)
        return;
    if (previous < ENTRY_TIME)
        deploy(c->wave, 0);

    // Work from this squad's authored slots. Stragglers from a free-scroll
    // section (including one behind the camera) cannot hold a shutter closed.
    bool alive = false;
    for (int i = 0; i < mission()->count; i++)
        if (mission()->wave[i].wave == c->wave && game.foes[i].hp > 0)
            alive = true;
    if (g->battle == SLUICE)
    {
        int pins = pinsLeft();
        if (pins == 1 && !c->spill)
        {
            // Breaking one seal starts the leak. A fast double kill
            // releases the shutter before the water can reach the road.
            c->spill = 1.12f;
            cueAt(LOCK_ON, g->x);
            if (c->wave < g->lastWave)
                callWave(c->wave + 1);
        }
        if (pins)
            return;
    }
    else if (alive)
        return;
    else if (c->wave < g->lastWave)
    {
        callWave(c->wave + 1);
        return;
    }
    if (g->part && !game.parts[g->part - 1].taken)
        return;
    c->spill = 0;
    c->lift = dt;
    cueAt(RELAY_DOWN, g->x);
    cueAt(SHUTTER, g->x);
    spray(g->x - 20, 6, 12, SPARK);
}

void moveCarrier(Enemy *e)
{
    float t = game.crossing.elapsed - ENTRY_TIME;
    e->x = e->home + 158 * powf(fmaxf(0, 1 - t * 1.8f), 2);
    e->y = 149 + 3 * sinf(6 * t) + 52 * fmaxf(0, 1 - t * 2);
    int ropes = game.crossing.ropes;
    if (e->cycle < ropes && t >= ROPE_TIME + e->cycle * ROPE_INTERVAL)
    {
        e->cycle++;
        deploy(game.crossing.wave, e->cycle);
        cue(SERVO_DASH);
    }
    float departure = ROPE_TIME + (ropes - 1) * ROPE_INTERVAL + .68f;
    if (t > departure)
    {
        e->y += (t - departure) * 157;
        if (e->y > FLOOR_Y + 32)
            e->hp = 0;
    }
}

float barrelAngle(const Enemy *e)
{
    return atan2f(game.hero.y - 15, e->x - 24 - game.hero.x);
}

void moveDredger(Enemy *e, float dt)
{
    // Roll the pump forward during discharge, then recoil into the lock.
    e->open -= dt;
    e->x = e->home - 96 * (.5f - .5f * cosf((game.crossing.elapsed - ENTRY_TIME) * 1.48f));
    if (e->fire <= .85f && e->fire + dt > .85f)
        cueAt(LOCK_ON, e->x);
    if (e->fire > 0)
        return;
    float x = e->x - 52;
    switch (e->cycle % 3)
    {
    case 0:
        shoot(x, 12, -182, 0, SURGE);
        cueAt(RAPIDS, x);
        break;
    case 1:
        for (int i = -1; i <= 1; i++)
        {
            float angle = barrelAngle(e) + i * .38f;
            shoot(e->x - 24 - 36 * cosf(angle), 36 + 36 * sinf(angle),
                  -152 * cosf(angle), 152 * sinf(angle), HOT);
        }
        cueAt(CANNON_FIRE, x);
        break;
    case 2:
        for (int i = 0; i < 3; i++)
            shoot(x + i * 36, 34, -231, 0, BEAM);
        cueAt(CANNON_FIRE, x);
        break;
    }
    e->cycle++;
    e->recoil = .22f;
    e->open = 1.02f;
    bool hot = e->hp <= DREDGER_HP / 2;
    if (hot && e->cycle % 3 == 2)
    {
        // A rolling mine follows the fan across the road. It can be
        // shot back into the hull, jumped or avoided from either deck.
        shoot(x, 9, -160, 0, CHARGE);
        cueAt(SHUTTER, x);
    }
    e->fire = hot ? 1.86f : 2.32f;
    if (hot && !e->phase)
    {
        e->phase = 1;
        tell("DREDGER   PUMPS IN OVERDRIVE");
        cue(BOSS_CALL);
    }
}
