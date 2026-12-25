#include "sluice.h"
#include "combat.h"

// The jump peaks at 68. A running jump reaches a 54-high span after 92
// units, with enough slack to start well before the painted lip.
const Walkway walkways[] = {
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
const int walkwayCount = sizeof(walkways) / sizeof(*walkways);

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
    if (game.stage != FLOODGATE || game.mode != PLAY || !from || from < to)
        return 0;
    for (int i = 0; i < walkwayCount; i++)
    {
        Walkway w = walkways[i];
        if (x < w.left - 4)
            break;
        if (x > w.right + 4)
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

const Gate gates[GATE_COUNT] = {
    [INTAKE]     = {2050, 1, 2, 1, "INTAKE"},
    [SPILLWAY]   = {4900, 3, 3, 0, "SPILLWAY"},
    [VIADUCT]    = {7860, 4, 6, 0, "BRIDGE"},
    [PUMP_ROOM]  = {9270, 7, 7, 2, "DREDGER"},
    [OUTER_WALL] = {12000, 8, 9, 0, "LAST LOCK"}
};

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
    bool assault = c->gate == SPILLWAY || c->gate == OUTER_WALL;
    float right = g->x - (assault && !c->lift ? 91 : 40);
    const Enemy *machine = dredger();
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
    if (game.crossing.gate == VIADUCT && wave == gates[VIADUCT].lastWave)
        game.crossing.spill = 1.67f;
    cue(SIREN);
}

static void deploy(int wave, bool ropes)
{
    for (int i = 0; i < mission()->count; i++)
    {
        Spawn s = mission()->wave[i];
        if (s.wave != wave || (s.tactic == FAST_ROPE) != ropes)
            continue;
        Enemy *e = &game.foes[i];
        e->hp = enemyHP(e->type);
        if (e->type == DREDGER)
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
        deploy(c->wave, false);

    // Work from this squad's authored slots. Stragglers from a free-scroll
    // section (including one behind the camera) cannot hold a shutter closed.
    bool alive = false;
    for (int i = 0; i < mission()->count; i++)
        if (mission()->wave[i].wave == c->wave && game.foes[i].hp > 0)
            alive = true;
    if (c->gate == SPILLWAY || c->gate == OUTER_WALL)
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
    // Two seconds to knock it out before the marines commit to the ropes.
    float t = game.crossing.elapsed - ENTRY_TIME;
    e->x = e->home + 158 * powf(fmaxf(0, 1 - t * 1.8f), 2);
    e->y = 149 + 3 * sinf(6 * t) + 52 * fmaxf(0, 1 - t * 2);
    if (t >= ROPE_TIME && !e->cycle)
    {
        e->cycle = 1;
        deploy(game.crossing.wave, true);
        cue(SERVO_DASH);
    }
    if (t > ROPE_TIME + .96f)
    {
        e->y += (t - ROPE_TIME - .96f) * 157;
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
    e->fire = 2.32f;
}
