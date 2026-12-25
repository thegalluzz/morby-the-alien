#include "combat.h"
#include "sluice.h"

Game game;
static Game arena;
static bool arenaSaved;
const char *partNames[3] = {"POWER CELL", "GUIDANCE GYRO", "DRIVE CORE"};

void tell(const char *msg)
{
    game.message = msg;
    game.notice = 1.7f;
}

void enter(Mode mode)
{
    game.mode = mode;
    game.scene = 0;
    if (mode == PLAY)
        tell(mission()->order);
    if (mode == POWERED || mode == TRAINED)
        cue(CHIME);
    if (mode == REPAIR)
        cue(WELD);
    if (mode == PRACTICE)
        cue(BLIP);
}

void finishMovie(void)
{
    if (game.mode == INTRO)
        resetGame(game.deployAfterIntro ? PLAY : BRIEFING);
    else
        enter(game.stage == INFERNO ? ESCAPED : CLEARED);
}

int enemyHP(EnemyKind type)
{
    static const int hp[] = {[GUARD] = 4,    [DRONE] = 3,    [SNAPPER] = 4, [MORTAR] = 7,
                             [MARINE] = 5,   [CRAWLER] = 5,  [RELAY] = 9,   [RIFLEMAN] = 6,
                             [BURROWER] = 4, [IMMORTAL] = 7, [WASP] = 4,    [NEST] = 6,
                             [CREW] = 3,     [ROLLER] = 6,   [LASER] = 4,   [LOOKOUT] = 4,
                             [JETPACK] = 5,  [SAPPER] = 6,   [PIN] = 7,     [CARGO] = 1,
                             [CARRIER] = 18, [DREDGER] = DREDGER_HP, [SENTINEL] = 95};
    return type >= WARDEN ? mission()->bossHP : hp[type];
}

static void resetStage(Stage stage, int score, Mode mode)
{
    arenaSaved = false;
    // Keep demonstrated moves through deployment, mission changes and retries.
    bool deploy = mode == INTRO && (game.mode == PRACTICE || game.mode == TRAINED);
    bool resume = mode == PLAY && (game.mode == INTRO || game.mode == LOST || game.mode == CLEARED);
    game = (Game){.hero = {.x = 112, .dir = 1, .hp = ARMOR},
                  .learned = deploy || resume ? game.learned : 0,
                  .stage = stage,
                  .score = score,
                  .entryScore = score,
                  .remaining = missions[stage].seconds,
                  .bombs = 3};
    const Mission *m = mission();
    if (m->count > FOES || route()->count > MAX_SPANS)
        TraceLog(LOG_FATAL, "Mission exceeds available actors or spans");
    if (mode != PRACTICE)
    {
        for (int i = 0; i < CRATES && m->crates[i].x; i++)
        {
            Cache c = m->crates[i];
            game.crates[i] = (Crate){c.x, 3, c.gear, .y = c.y};
        }
        for (int i = 0; i < m->count; i++)
        {
            Spawn spawn = m->wave[i];
            int x = spawn.x;
            EnemyKind type = spawn.type;
            game.foes[i] = (Enemy){.type = type,
                                   .tactic = spawn.tactic,
                                   .x = x,
                                   .home = x,
                                   .y = flying(type) ? 91 : type == LASER ? 123 :
                                        type == LOOKOUT && !spawn.drop ? 68 : spawn.drop,
                                   .dir = -1,
                                   .part = spawn.part,
                                   .hp = spawn.wave ? 0 : enemyHP(type),
                                   .open = doorway(spawn.tactic) && !spawn.wave ? ENTRY_TIME : 0,
                                   .fire = stage == FLOODGATE && i == 0 ? 5
                                           : type == DREDGER || type == SENTINEL ? 1.65f
                                           : spawn.tactic == WINDOW ? 1.28f
                                           : spawn.tactic == VAULT ? .72f
                                           : spawn.tactic == OUTFALL ? 1.17f
                                           : spawn.tactic == DOOR ? 1.04f + .06f * (x % 7)
                                           : type == NEST ? (stage == FLOODGATE && x < 2000 ? .82f : 2.45f)
                                           : type == DRONE && stage == FLOODGATE && x < 6000 ? 2.1f
                                           : type == CREW ? 4.1f
                                           : type == ROLLER ? .98f
                                           : type == LASER ? 1.65f
                                           : type == RIFLEMAN ? .78f
                                           : spawn.tactic == TWIN_MORTAR ? .34f
                                           : type == MORTAR ? .44f
                                           : spawn.tactic == REAR_DROP ? .31f
                                           : spawn.tactic == LOW_BURST ? 1.03f
                                           : spawn.tactic == STRAFE ? .52f
                                           : type == SAPPER ? .64f
                                           : type == JETPACK ? 1.08f
                                           : type == MARINE ? .66f
                                           : type >= WARDEN ? 1.95f
                                           : .85f + (x % 13) * .043f};
        }
    }
    enter(mode);
}
void resetGame(Mode mode) { resetStage(FLOODGATE, 0, mode); }
void beginIntro(bool deploy)
{
    resetGame(INTRO);
    game.deployAfterIntro = deploy;
    game.waitingForAudio = !settings.muted && settings.volume > 0;
}
void startStage(Stage stage, int score) { resetStage(stage, score, PLAY); }

bool canRetryBoss(void) { return game.mode == LOST && arenaSaved; }

void retryBoss(void)
{
    if (canRetryBoss())
    {
        arena.learned |= game.learned;
        game = arena;
        cue(BLIP);
    }
}

float objective(void)
{
    for (int i = 0; i < 3; i++)
        if (game.parts[i].dropped && !game.parts[i].taken)
            return game.parts[i].x;
    if (game.stage == FLOODGATE && !game.parts[0].taken)
        return route()->gates[INTAKE].x;
    if (game.stage == FLOODGATE && !game.parts[1].taken)
        return route()->gates[PUMP_ROOM].x;
    if (game.stage == STARBASE && game.relays < 2)
        return route()->gates[game.relays ? 3 : 0].x;
    for (int i = 0; i < mission()->count; i++)
        if (game.foes[i].hp > 0 && (game.foes[i].part || game.foes[i].type == RELAY))
            return game.foes[i].x;
    return boss()->hp > 0 ? boss()->x : mission()->exitX;
}

// Animation and projectile origins share the same side-view projection.
Pose pose(Pilot p)
{
    Pose a = {0};
    a.stride = p.walk ? sinf(game.time * 16) : 0;
    a.kick = fmaxf(p.recoil, 0) / .09f;
    a.hip = p.duck ? 10 : 21 + (p.walk ? fabsf(a.stride) * 2 - 2 : sinf(game.time * 4) * .5f);
    if (p.slide > 0)
        a.hip = 6;
    a.dx = cosf(p.aim);
    a.dy = sinf(p.aim);
    a.x = 5 + a.dy * 7 - a.kick * 3;
    a.y = a.hip + 2 - a.kick * a.dy * 3;
    bool longGun = game.gear == RIG || game.gear == FLAMER || game.gear == LAUNCHER;
    float length = game.gear == RAIL ? 38 : longGun ? 34 : 31;
    a.tipX = p.x + p.dir * (a.x + length * a.dx);
    a.tipY = p.y + a.y + length * a.dy + 18 * .18f;
    return a;
}
void spray(float x, float y, int count, ParticleKind kind)
{
    for (int i = 0; i < count; i++)
    {
        float a = GetRandomValue(0, 628) * .01f, v = GetRandomValue(25, 145);
        Particle *f = &game.particles[game.nextParticle++ % PARTICLES];
        *f = (Particle){
            x, y,   v * cosf(a), v * sinf(a) + 55, GetRandomValue(20, 58) * .01f * (kind == FIRE ? 1.5f : 1),
            0, kind};
    }
}
void blast(float x, float y, bool big)
{
    game.shake = big ? 6 : 3;
    spray(x, y, big ? 27 : 12, FIRE);
    spray(x, y, 16, SPARK);
    spray(x, y, 10, CHIP);
    cueAt(big ? IMPACT : BOOM, x);
}
Shot *shoot(float x, float y, float vx, float vy, ShotKind kind)
{
    for (int i = 0; i < SHOTS; i++)
        if (!game.shots[i].live)
        {
            game.shots[i] = (Shot){x, y, vx, vy, 0, kind, true, -1};
            return &game.shots[i];
        }
    return NULL;
}
float center(Enemy e)
{
    if (kneeling(e))
        return e.y + 12;
    if (flying(e.type) || e.type == LASER || e.type == CARGO || e.type == CARRIER)
        return e.y;
    if (e.type == DREDGER || e.type == SENTINEL)
        return e.y + 34;
    if (e.type == ROLLER)
        return e.y + 10;
    if (beast(e.type))
        return e.y + 13;
    if (e.type == CRAWLER || e.type == MORTAR)
        return e.y + 17;
    if (e.type == OVERLORD)
        return e.y + 34;
    return e.y + (e.type >= WARDEN ? 46 : 23);
}
void strike(Enemy *e, int amount)
{
    if (e->hp <= 0)
        return;
    if (e->type == JAILOR && game.relays < 2)
    {
        cueAt(RICOCHET, e->x);
        tell("SHIELD ACTIVE   DESTROY BOTH RELAYS");
        return;
    }
    if ((e->type >= WARDEN || e->type == DREDGER || e->type == SENTINEL) && e->open > 0)
        amount += (amount + 1) / 2;
    e->hp -= amount;
    e->flash = .042f;
    float y = center(*e);
    spray(e->x, y, 4, SPARK);
    if (e->hp > 0)
    {
        cueAt(HIT, e->x);
        return;
    }
    bool chief = e->type >= WARDEN;
    game.score += chief ? 5000 : e->type == DREDGER || e->type == SENTINEL ? 2000 : e->type == CARRIER ? 900 :
                  flying(e->type) ? 450 : 300;
    if (e->type == CARGO)
    {
        shoot(e->x, e->y, 0, -256, FALLING_PACK);
        cueAt(BREAK, e->x);
    }
    else if (infantry(e->type) || beast(e->type))
    {
        e->fall = .49f;
        spray(e->x, y, 15, CHIP);
        cueAt(BREAK, e->x);
    }
    else
        blast(e->x, y, chief || e->type == DREDGER || e->type == CARRIER);
    if (e->type == DREDGER || e->type == CARRIER || e->type == SENTINEL)
    {
        blast(e->x - 30, y - 10, false);
        blast(e->x + 29, y + 9, false);
        if (e->type == CARRIER && !e->cycle)
            tell("TRANSPORT DOWN   DROP CANCELLED");
        else if (e->type == CARRIER && e->cycle < game.crossing.ropes)
            tell("TRANSPORT DOWN   DROP CUT SHORT");
    }
    if (e->part)
        game.parts[e->part - 1] = (Part){e->x, y, 74, true, false};
    if (e->type == RELAY)
    {
        cueAt(RELAY_DOWN, e->x);
        tell(++game.relays == 2 ? "COOLANT OFFLINE   JAILOR EXPOSED" : "ONE RELAY LEFT");
    }
    if (chief)
    {
        // Cancel only attacks still waiting to fire. Live shots finish normally.
        game.follow.left = 0;
        static const char *messages[] = {"WARDEN DOWN", "MELTDOWN   RUN TO THE POD",
                                         "FLIGHT LOG SECURED   TAKE THE FREIGHTER",
                                         "BOUNTY CONFIRMED   TAKE THE SHIP"};
        tell(messages[game.stage]);
        if (game.stage == STARBASE)
        {
            game.remaining = 15;
            cue(SIREN);
        }
    }
}
void hurt(void)
{
    Pilot *p = &game.hero;
    if (game.mode == PRACTICE || p->shield > 0)
        return;
    p->shield = .95f;
    p->flash = .15f;
    game.shake = 4;
    spray(p->x, p->y + 23, 11, SPARK);
    cue(HURT);
    if (game.plating > 0)
        game.plating--;
    else if (--p->hp <= 0)
        enter(LOST);
}
static void moveHero(Input in, float dt)
{
    Pilot *p = &game.hero;
    p->slide -= dt;
    p->slideCooldown -= dt;
    p->ledgeTime -= dt;
    if (p->onDeck && in.duck && in.jump)
    {
        game.learned |= HINT_BIT(DROP_HINT);
        // Start just below the grate so the descending collision skips it.
        p->onDeck = in.jump = false;
        p->ledgeTime = p->jump = 0;
        p->y -= 1;
        p->vy = -86;
    }
    if (in.duck && in.jump && !p->y && game.gear != RIG && (game.mode == PLAY || game.lesson == LEARN_SLIDE))
    {
        in.jump = false;
        if (p->slideCooldown <= 0)
        {
            if (in.dir)
                p->dir = in.dir;
            p->slide = .32f;
            p->slideCooldown = 1.15f;
            p->kicked = false;
            p->aim = p->jump = p->slash = p->recoil = 0;
            spray(p->x, 3, 5, CHIP);
            cue(SERVO_DASH);
        }
    }
    bool sliding = p->slide > 0;
    p->duck = (in.duck || sliding) && grounded(*p);
    p->flash -= dt;
    p->shield -= dt;
    p->fire -= dt;
    p->recoil -= dt;
    p->jump = in.jump && !sliding ? .12f : p->jump - dt;
    if (in.dir && !sliding)
        p->dir = in.dir;
    p->walk = in.dir && !p->duck;
    if (p->jump > 0 && (grounded(*p) || p->ledgeTime > 0))
    {
        if (game.hint == JUMP_HINT || game.hint == LOW_HINT || game.hint == VENT_HINT || game.hint == SURGE_HINT)
            game.learned |= HINT_BIT(game.hint);
        p->vy = 272;
        p->jump = p->ledgeTime = 0;
        p->onDeck = false;
        p->duck = false;
        cue(JUMP);
    }
    float speed = sliding ? p->dir * 246 : in.dir * (p->duck ? 43 : 125);
    p->x = limit(p->x + speed * dt, 20, mission()->exitX + 27);
    if (boss()->hp > 0)
        p->x = fminf(p->x, boss()->x - 54);
    if (game.mode == PLAY)
        limitCrossing(p);
    p->vy -= 537 * dt;
    float y = p->y + p->vy * dt;
    float floor = landingHeight(p->x, p->y, y, dt);
    if (p->onDeck && !floor)
    {
        p->ledgeTime = .075f;
        p->duck = false;
    }
    p->onDeck = floor > 0;
    if (p->onDeck)
        game.learned |= HINT_BIT(CATWALK_HINT);
    p->y = floor > 0 ? floor : fmaxf(0, y);
    if (grounded(*p))
    {
        if (p->vy < -100)
            cue(LAND);
        else if (p->walk && (int)(game.time * 16 / PI) != (int)((game.time - dt) * 16 / PI))
            cue(FOOT);
        p->vy = 0;
    }
    for (int i = 0; i < CRATES; i++)
    {
        Crate b = game.crates[i];
        if (b.hp && !b.y && p->y < 25 && fabsf(p->x - b.x) < 21)
            p->x = b.x + (p->x < b.x ? -21 : 21);
    }
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy *e = &game.foes[i];
        if (e->type == NEST && e->hp > 0 && p->y < 43 && fabsf(p->x - e->x) < 27)
            p->x = e->x + (p->x < e->x ? -27 : 27);
    }
    armPilot(in, dt);
}
static void lob(Enemy *e, float target)
{
    float y = center(*e) + 15;
    // Land at the marked X after one second under shell gravity.
    shoot(e->x, y, target - e->x, 180 - y, SHELL);
    e->recoil = .22f;
    cueAt(CANNON_FIRE, e->x);
}

static void volley(Enemy *e, float angle, float speed, int spread)
{
    float x = e->x + e->dir * (e->type >= WARDEN ? 20 : 14);
    for (int j = -spread; j <= spread; j++)
    {
        float a = angle + .32f * j;
        shoot(x, center(*e), e->dir * speed * cosf(a), speed * sinf(a), HOT);
    }
    e->recoil = .11f;
    bool plasma = flying(e->type) || e->type == IMMORTAL || e->type == JAILOR;
    cueAt(plasma ? ZAP : e->type >= WARDEN ? CANNON_FIRE : RIFLE, e->x);
}

static void highBeam(Enemy *e)
{
    for (int i = 0; i < 4; i++)
        shoot(e->x - 28 + i * 36, 33, -265, 0, BEAM);
    cueAt(ZAP, e->x);
}

// Each follow-up has a fixed target and timing. Store it with the fight so
// pause, checkpoint restore and phase changes don't leave a second attack armed.
static void followUp(Enemy *e, float dt)
{
    FollowUp *f = &game.follow;
    if (!f->left)
        return;
    f->delay -= dt;
    if (f->delay > 0)
        return;
    f->left--;
    if (f->attack == AFTERSHOCK)
        highBeam(e);
    else if (f->attack == CARPET)
    {
        lob(e, f->target);
        f->target -= 68;
        f->delay += .34f;
    }
    else if (f->attack == STORM)
        volley(e, atan2f(23 - center(*e), fmaxf(1, e->x - f->target)), 190, 1);
    if (!f->left)
        e->open = .8f;
}

static void bossAttack(Enemy *e, float aim)
{
    Attack attack = nextAttack(*e);
    e->cycle++;
    bool fast = e->hp < mission()->bossHP / 3;
    e->fire = fast ? 1.65f : 2.12f;
    // Commit to the new sequence between attacks, never during a warning.
    if (fast && e->type == WARDEN && !e->phase)
    {
        e->phase = 1;
        e->cycle = 0;
        cue(BOSS_CALL);
    }
    if (fast && (e->type == WARDEN || e->type == OVERLORD))
        e->fire -= .16f;
    switch (attack)
    {
    case AFTERSHOCK:
    case STOMP:
        blast(e->x - 32, 9, false);
        shoot(e->x - 36, 10, -213, 0, SHOCK);
        if (attack == AFTERSHOCK)
        {
            game.follow = (FollowUp){attack, 1.12f, 0, 1};
            e->fire += .95f;
        }
        else
            e->open = 1.05f;
        break;
    case SIGHT:
        highBeam(e);
        break;
    case SWEEP:
        shoot(e->x - 12, SWEEP_TOP, 0, 0, SWEEP_BEAM);
        cueAt(ZAP, e->x);
        game.follow = (FollowUp){attack, SWEEP_TIME, 0, 1};
        e->fire += 1.15f;
        break;
    case RUSH:
        e->rush = 1;
        e->fire += .5f;
        cueAt(SERVO_DASH, e->x);
        break;
    case ARTILLERY:
        lob(e, game.hero.x);
        lob(e, game.hero.x - 78);
        lob(e, game.hero.x + 78);
        e->open = .95f;
        break;
    case CARPET:
        lob(e, game.hero.x + 68);
        game.follow = (FollowUp){attack, .34f, game.hero.x, 3};
        e->fire += .95f;
        break;
    case BARRAGE:
        volley(e, aim, 163 + e->phase * 10, 1);
        break;
    case CROSS_FIRE:
        volley(e, aim, 171, 0);
        lob(e, game.hero.x + 83);
        break;
    case STORM:
    case ORBITAL:
        if (attack == STORM)
        {
            // The column pins the original position while Vark fires a fan across it.
            game.follow = (FollowUp){attack, .58f, game.hero.x, 1};
            e->fire += .65f;
        }
        shoot(game.hero.x, 1, 0, 0, COLUMN);
        cueAt(TRACTOR, game.hero.x);
        break;
    }
}

static void moveBoss(Enemy *e, float dt)
{
    float t = game.time;
    e->open -= dt;
    e->x = e->home + sinf(t * 1.7f) * (e->type == KING ? 34 : 18);
    if (e->type == JAILOR)
        e->x -= 34 + 32 * sinf(2.1f * t);
    if (e->rush > 0)
    {
        e->rush = fmaxf(0, e->rush - dt);
        e->x -= 142 * sinf(e->rush * PI);
        if (e->rush == 0)
            e->open = .86f;
    }
    if (e->type == OVERLORD)
    {
        int third = mission()->bossHP / 3;
        int phase = (e->hp <= 2 * third) + (e->hp <= third);
        if (phase > e->phase)
        {
            e->phase = phase;
            e->fire = 1.35f;
            e->cycle = 0;
            e->rush = e->open = 0;
            game.follow.left = 0;
            blast(e->x, 38, true);
            cue(BOSS_CALL);
            tell(phase == 1 ? "VARK AIRBORNE   AIM HIGH" : "LAST STAND   WATCH THE VENTS");
        }
        e->y = phase == 1 ? 48 + 28 * sinf(2.1f * t) : 0;
    }
    followUp(e, dt);
    if (e->fire <= .85f && e->fire + dt > .85f)
        cueAt(LOCK_ON, e->x);
}

static void pounce(Enemy *e, float dt)
{
    bool robot = e->type == CRAWLER;
    if (e->fire > .39f)
        e->x += e->dir * dt * (e->type == BURROWER ? 94 : 55);
    if (e->fire <= 0)
    {
        if (e->fire + dt > 0)
            cueAt(robot ? SERVO_DASH : BARK, e->x);
        float u = limit(-e->fire / .68f, 0, 1);
        e->x += e->dir * dt * (robot ? 319 : 239);
        e->y = robot ? 0 : sinf(PI * u) * 46;
        if (u == 1)
        {
            e->y = 0;
            e->fire = 1.22f;
        }
    }
    e->x = limit(e->x, 20, mission()->exitX);
}

static void dive(Enemy *e, Pilot p, float dt)
{
    // The flight lane is fixed once the jets ignite. Duck or clear the pass.
    if (e->fire > 0)
    {
        e->y = fminf(101 + 5 * sinf(6 * game.time), e->y + 155 * dt);
        if (e->fire < .76f && e->fire + dt >= .76f)
            cueAt(LOCK_ON, e->x);
        return;
    }
    if (e->fire + dt > 0)
        cueAt(SERVO_DASH, e->x);
    e->x += e->dir * 292 * dt;
    e->y = fmaxf(39, e->y - 215 * dt);
    if (fabsf(p.x - e->x) < 19 && p.y < e->y + 13 && p.y + (p.duck ? 19 : 45) > e->y - 13)
        hurt();
    if (e->fire < -1.12f)
        e->fire = 1.65f;
}

// The hangar guard changes firing floors on each pass. Lock its height
// before the warning, and expose the reactor after landing.
static void sentinel(Enemy *e, float dt)
{
    e->open -= dt;
    e->x = e->home - 45 * (1 + sinf((game.crossing.elapsed - ENTRY_TIME) * 1.65f));
    float u = limit((e->fire - .9f) / .86f, 0, 1);
    e->y = !e->cycle ? 0 : 81 * (e->cycle % 2 ? 1 - u : u);
    if (e->fire < .85f && e->fire + dt >= .85f)
        cueAt(LOCK_ON, e->x);
    if (e->fire > 0)
        return;
    if (e->cycle % 2)
    {
        volley(e, atan2f(game.hero.y + 21 - center(*e), fabsf(game.hero.x - e->x)), 174, 1);
        if (e->hp <= enemyHP(SENTINEL) / 2)
        {
            shoot(game.hero.x, 1, 0, 0, COLUMN);
            cueAt(TRACTOR, e->x);
        }
    }
    else if (e->cycle % 4)
        highBeam(e);
    else
    {
        shoot(e->x - 28, 10, -208, 0, SHOCK);
        cueAt(IMPACT, e->x);
    }
    if (!e->y)
        e->open = .92f;
    e->fire = e->hp < 40 ? 1.95f : 2.4f;
    e->cycle++;
}

static void enemies(float dt)
{
    Pilot p = game.hero;
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy *e = &game.foes[i];
        if (e->hp <= 0)
        {
            e->fall -= dt;
            if (e->fall > 0)
                e->y = fmaxf(0, e->y - dt * 310);
            continue;
        }
        // A hovering enemy can swing off the right edge and back again.
        if ((e->x > game.cam + WIDTH && e->home > game.cam + WIDTH) ||
            e->x < game.cam - (e->tactic == REAR_DROP ? 0 : 35) ||
            barricaded(e->home))
            continue;
        float dx = p.x - e->x;
        bool chief = e->type >= WARDEN;
        bool lunges = beast(e->type) || e->type == CRAWLER;
        if ((!lunges && e->type != JETPACK) || e->fire > 0)
            e->dir = dx > 0 ? 1 : -1;
        e->flash -= dt;
        if (e->type == PIN || e->type == CARGO)
            continue;
        if (e->type == CARRIER)
        {
            moveCarrier(e);
            continue;
        }
        if (doorway(e->tactic))
        {
            if (e->open > 0)
            {
                e->open -= dt;
                if (e->open <= 0)
                    cueAt(SHUTTER, e->x);
                continue;
            }
            e->rush -= dt;
        }
        if (e->type == MARINE && e->y > 0)
        {
            bool rear = e->tactic == REAR_DROP;
            if (rear && e->y >= FLOOR_Y)
            {
                if (dx < 16)
                    continue;
                cueAt(SERVO_DASH, e->x);
            }
            float speed = rear ? 300 : e->tactic == FAST_ROPE ? 220 : 155;
            e->y = fmaxf(0, e->y - speed * dt);
            if (e->y == 0)
            {
                spray(e->x, 3, 5, CHIP);
                if (e->tactic == FAST_ROPE || rear)
                    e->rush = .48f;
            }
            continue;
        }
        e->fire -= dt;
        e->recoil = fmaxf(0, e->recoil - dt);
        if (e->type == DREDGER)
        {
            moveDredger(e, dt);
            continue;
        }
        if (e->type == SENTINEL)
        {
            sentinel(e, dt);
            continue;
        }
        if (e->tactic == MOTORCADE)
        {
            float t = game.crossing.elapsed - ENTRY_TIME;
            e->x = e->home + 122 * fmaxf(0, 1 - t * 1.55f) + 52 * sinf(1.9f * t);
            if (t < .67f)
                continue;
        }
        if (e->tactic == FAST_ROPE || e->tactic == REAR_DROP)
            e->rush -= dt;
        if (e->type == JETPACK)
        {
            dive(e, p, dt);
            continue;
        }
        if (e->type == LASER)
        {
            if (e->fire < .72f && e->fire + dt >= .72f)
                cueAt(LOCK_ON, e->x);
            if (e->fire <= 0)
            {
                if (e->fire + dt > 0)
                    cueAt(ZAP, e->x);
                if (fabsf(dx) < 14)
                    hurt();
                if (e->fire < -.88f)
                    e->fire = 1.65f;
            }
            continue;
        }
        if (e->type == RIFLEMAN && e->fire < .76f && e->fire + dt >= .76f)
            cueAt(LOCK_ON, e->x);
        if (e->type == RELAY)
            continue;
        if (e->tactic == VAULT && e->y > 0)
        {
            // Commit to the landing point instead of steering in midair.
            if (e->fire <= 0)
            {
                if (!e->cycle)
                {
                    e->cycle = e->dir;
                    cueAt(JUMP, e->x);
                }
                float height = mission()->wave[i].drop;
                float u = limit(-e->fire / .72f, 0, 1);
                e->y = height * (1 - u * u) + 60 * u * (1 - u);
                e->x = e->home + e->cycle * 101 * u;
                if (u == 1)
                {
                    e->cycle = 0;
                    e->fire = .78f;
                    e->tactic = REGULAR;
                    spray(e->x, 1, 5, CHIP);
                }
            }
            continue;
        }
        if (e->tactic == STRAFE)
        {
            float velocity = e->cycle % 3 || e->fire < .6f ? -147 : 93;
            e->x = limit(e->x + dt * velocity, e->home - 202, e->home);
            e->y = 81 + 21 * sinf(game.time * 3 + e->home);
        }
        else if (flying(e->type))
        {
            e->y = 92 + sinf(game.time * 3 + e->home) * (e->type == WASP ? 38 : 15);
            e->x = e->home + cosf(game.time * 1.6f) * 33;
        }
        else if (chief)
            moveBoss(e, dt);
        else if (e->type == ROLLER)
            e->y = e->fire > 1.05f ? 10 : 0;
        else if (lunges)
            pounce(e, dt);
        else if (e->type == GUARD || e->type == MARINE || e->type == IMMORTAL)
        {
            e->walk = fabsf(dx) > 153 && e->fire > .42f && !kneeling(*e);
            if (e->walk)
                e->x += e->dir * 26 * dt;
            else if (e->fire > .6f)
                e->x += sinf(game.time * 3) * dt * 13;
            for (int j = 0; j < CRATES; j++)
            {
                Crate b = game.crates[j];
                if (b.hp && !b.y && fabsf(e->x - b.x) < 22)
                    e->x = b.x + 22 * (e->x > b.x ? 1 : -1);
            }
            if (mission()->wave[i].wave)
            {
                const Gate *g = nextGate();
                if (g && game.crossing.wave)
                    e->x = limit(e->x, g->x - GATE_FRAME + 38, g->x - 50);
            }
        }
        // After jumping a wave it must be safe to run over the spent emitter.
        if (e->type != ROLLER && (chief || e->rush <= 0) && !buried(*e) && fabsf(p.x - e->x) < (chief ? 58 : 18) &&
            fabsf(center(*e) - p.y - 21) < (chief ? 40 : 32))
            hurt();
        if (!lunges && e->fire <= 0 && fabsf(dx) < 410)
        {
            float a = atan2f(p.y + 23 - center(*e), fmaxf(1, fabsf(dx)));
            if (e->type == NEST)
            {
                shoot(e->x + 20 * e->dir, 33, e->dir * 239, 0, BEAM);
                e->recoil = .1f;
                bool trainingBurst = game.stage == FLOODGATE && e->home < 2000;
                e->fire = ++e->cycle % 5 ? .155f : trainingBurst ? 2.6f : 1.65f;
                cueAt(RIFLE, e->x);
            }
            else if (e->type == ROLLER)
            {
                if (fabsf(dx) < 19 && p.y < 20)
                    hurt();
                bool flush = e->tactic == OUTFALL;
                shoot(e->x + 19 * e->dir, 10, e->dir * 193, 0, flush ? SURGE : SHOCK);
                e->fire = 3.5f; // A running player can clear the screen before the next wave.
                cueAt(flush ? RAPIDS : SERVO_DASH, e->x);
            }
            else if (chief)
                bossAttack(e, a);
            else if (e->type == SAPPER)
            {
                shoot(e->x + 17 * e->dir, 9, e->dir * 174, 0, CHARGE);
                cueAt(SHUTTER, e->x);
                e->recoil = .22f;
                e->fire = 2.5f;
            }
            else if (e->type == MORTAR)
            {
                lob(e, p.x + (p.walk ? p.dir * 110 : 0));
                e->fire = e->tactic == TWIN_MORTAR && ++e->cycle % 2 ? .46f : 2.45f;
            }
            else if (e->tactic == LOW_BURST)
            {
                volley(e, 0, 204, 0);
                e->fire = ++e->cycle % 2 ? .21f : 1.98f;
            }
            else
            {
                bool sniper = e->type == RIFLEMAN;
                bool burst = e->type == MARINE || e->type == WASP;
                if (sniper)
                {
                    shoot(e->x + 19 * e->dir, 31, e->dir * 348, 0, BEAM);
                    cueAt(RIFLE, e->x);
                }
                else
                {
                    if (e->type == LOOKOUT || flying(e->type))
                        a = atan2f(p.y + 21 - center(*e), fmaxf(1, fabsf(dx) - (p.walk ? 65 : 0)));
                    volley(e, a, e->type == LOOKOUT ? 236 : flying(e->type) ? 136 : 138, e->type == IMMORTAL);
                }
                e->cycle++;
                e->fire = e->tactic == STRAFE && e->cycle % 3 ? .29f :
                          burst && e->cycle % 2 ? .23f : sniper ? 2.55f : flying(e->type) ? 2.15f : 1.87f;
            }
        }
    }
}

// Only put the current target on the range. A stray round from the previous
// lesson must never complete the next one.
static void nextLesson(void)
{
    if (game.lesson == LEARN_COLLECT)
    {
        enter(TRAINED);
        return;
    }
    game.lesson++;
    game.lessonTime = 0;
    game.hero.dir = 1;
    game.hero.jump = 0;
    game.crates[0] = (Crate){0};
    game.foes[0] = (Enemy){0};
    for (int i = 0; i < SHOTS; i++)
        game.shots[i].live = false;
    // Keep the range targets at their original lesson hit counts.
    switch (game.lesson)
    {
    case LEARN_JUMP: game.crates[0] = (Crate){261, 3}; break;
    case LEARN_DUCK:
    case LEARN_BOMB:
        game.foes[0] = (Enemy){.type = NEST, .x = 436, .dir = -1, .hp = 5,
                              .fire = game.lesson == LEARN_DUCK ? .45f : 10};
        break;
    case LEARN_FIRE: game.crates[0] = (Crate){436, 3}; break;
    case LEARN_AIM:
        game.foes[0] = (Enemy){.type = DRONE, .x = 415, .y = 88, .dir = -1, .hp = 2, .fire = 10};
        break;
    case LEARN_SLIDE:
        game.foes[0] = (Enemy){.type = GUARD, .x = 343, .dir = -1, .hp = 3, .fire = 10};
        break;
    case LEARN_COLLECT: game.parts[0] = (Part){461, 17, 0, true, false}; break;
    default: break;
    }
}

static void train(Input in, float dt)
{
    Lesson n = game.lesson;
    game.lessonTime += dt;
    Pilot *p = &game.hero;
    Enemy *target = &game.foes[0];
    target->flash -= dt;
    if (game.success > 0)
    {
        // Finish the slide or drop while the confirmation is visible.
        moveHero((Input){.duck = n == LEARN_DUCK && in.duck}, dt);
        projectiles(dt);
        target->fall -= dt;
        if (game.lessonTime >= 2 - SUCCESS_TIME)
            game.success -= dt;
        if (game.success <= 0)
            nextLesson();
        return;
    }

    // Keep the range in one screen and practice one input at a time.
    if (n != LEARN_MOVE && n != LEARN_JUMP && n != LEARN_COLLECT)
        in.dir = 0;
    if (n != LEARN_FIRE && n != LEARN_AIM)
        in.fire = in.mouse = false;
    else if (!in.mouse && !in.aimX)
        p->dir = 1;
    if (n != LEARN_BOMB)
        in.bomb = false;
    else
    {
        p->dir = 1;
        game.bombs = GRENADES; // Unlimited retries for a missed throw.
    }
    in.duck &= n == LEARN_DUCK || n == LEARN_SLIDE || n == LEARN_DROP;
    in.jump &= n == LEARN_JUMP || n == LEARN_CLIMB || (in.duck && (n == LEARN_SLIDE || n == LEARN_DROP));
    if (n == LEARN_DUCK && (target->fire -= dt) <= 0)
    {
        shoot(target->x - 24, 33, -176, 0, HOT);
        cueAt(RIFLE, target->x);
        target->fire = 1.15f;
    }
    moveHero(in, dt);
    p->x = limit(p->x, n == LEARN_MOVE ? 40 : n == LEARN_COLLECT ? 355 : 170, n == LEARN_JUMP ? 286 : 480);
    projectiles(dt);

    bool done = false;
    switch (n)
    {
    case LEARN_MOVE: done = p->x >= 170; break;
    case LEARN_JUMP: done = p->x >= 282 && !p->y; break;
    case LEARN_DUCK:
        for (int i = 0; i < SHOTS; i++)
        {
            Shot s = game.shots[i];
            if (s.live && s.kind == HOT && s.x < p->x - 12 && p->duck)
                done = true;
        }
        break;
    case LEARN_FIRE: done = !game.crates[0].hp; break;
    case LEARN_AIM:
    case LEARN_BOMB: done = target->hp <= 0; break;
    case LEARN_SLIDE: done = p->kicked; break;
    case LEARN_CLIMB: done = p->onDeck; break;
    case LEARN_DROP: done = !p->y; break;
    case LEARN_COLLECT:
        done = fabsf(p->x - game.parts[0].x) < 32;
        game.parts[0].taken = done;
        break;
    default: break;
    }
    if (done)
    {
        static const Hint practiced[LESSON_COUNT] = {
            [LEARN_MOVE] = RUN_HINT, [LEARN_DUCK] = DUCK_HINT, [LEARN_FIRE] = FIRE_HINT,
            [LEARN_AIM] = AIM_HINT, [LEARN_BOMB] = GRENADE_HINT, [LEARN_CLIMB] = CATWALK_HINT,
            [LEARN_DROP] = DROP_HINT};
        if (practiced[n])
            game.learned |= HINT_BIT(practiced[n]);
        target->fire = 10;
        game.success = SUCCESS_TIME;
        cue(CHIRP);
    }
}

void tick(Input in, float dt)
{
    if (game.waitingForAudio)
    {
        game.time += dt;
        return;
    }
    if (game.mode == PAUSE || game.mode == LOST || game.mode == ESCAPED || game.mode == CLEARED)
        return;
    game.scene += dt;
    game.time += dt;
    game.shake = fmaxf(0, game.shake - 25 * dt);
    game.notice -= dt;
    game.pickupTime -= dt;
    game.blastTime -= dt;
    game.hintTime -= dt;
    for (int i = 0; i < 3; i++)
        game.arcs[i].life -= dt;
    for (int i = 0; i < PARTICLES; i++)
    {
        Particle *f = &game.particles[i];
        if (f->age >= f->life)
            continue;
        f->x += f->vx * dt;
        f->y += f->vy * dt;
        f->age += dt;
        if (f->kind == FIRE)
        {
            f->vx *= .93f;
            f->vy = f->vy * .93f + 1;
        }
        else
            f->vy -= 306 * dt;
    }
    float t = game.scene;
    switch (game.mode)
    {
    case INTRO:
    case LAUNCH:
        updateMovie(dt);
        return;
    case PRACTICE:
        train(in, dt);
        return;
    case REPAIR:
        if ((int)(t * 10) != (int)((t - dt) * 10))
            spray(mission()->exitX - 29 + 26 * (int)t, 25, 5, SPARK);
        if (t < 3 && (int)t != (int)(t - dt))
            cue(WELD);
        if (t >= 3)
            enter(POWERED);
        return;
    case PLAY:
        break;
    default:
        return;
    }
    game.remaining -= dt;
    if (game.remaining <= 0)
    {
        game.remaining = 0;
        enter(LOST);
        return;
    }
    updateCrossing(dt);
    moveHero(in, dt);
    updateSpans(dt);
    if (game.stage == INFERNO)
        for (int i = 0; i < VENTS; i++)
        {
            float phase = ventTime(i), x = ventX(i);
            if (x > game.cam - 24 && x < game.cam + WIDTH + 24)
            {
                if (phase >= 2 && phase - dt < 2)
                    cueAt(LOCK_ON, x);
                if (phase >= 3 && phase - dt < 3)
                    cueAt(VENT, x);
            }
            if (phase >= 3 && fabsf(game.hero.x - x) < 18 && game.hero.y < 45)
                hurt();
        }
    if (game.stage == STARBASE && boss()->hp <= 0)
    {
        if ((int)t != (int)(t - dt))
            blast(game.hero.x + GetRandomValue(-110, 200), GetRandomValue(65, 150), false);
        // A breach is marked a second before it erupts. Keep moving to
        // outrun it, or use the upper decks to escape the debris below.
        if ((int)(game.remaining / 2) != (int)((game.remaining + dt) / 2))
        {
            shoot(game.hero.x + 42, 1, 0, 0, COLUMN);
            shoot(game.hero.x + 195, 205, 0, -25, SHELL);
            cue(LOCK_ON);
        }
    }
    enemies(dt);
    projectiles(dt);
    if (game.mode == LOST)
        return;
    collectGear();
    fieldHints();
    for (int i = 0; i < 3; i++)
    {
        Part *c = &game.parts[i];
        if (!c->dropped || c->taken)
            continue;
        c->vy -= 324 * dt;
        c->y = fmaxf(16, c->y + c->vy * dt);
        if (fabsf(c->x - game.hero.x) < 32 && fabsf(c->y - game.hero.y - 21) < 48)
        {
            c->taken = true;
            game.score += 1000;
            tell(collected() == 3 ? "ALL PARTS FOUND   REACH THE SHIP" : partNames[i]);
            cue(CHIME);
        }
    }
    float target = limit(game.hero.x - 155, 0, mission()->exitX - 438);
    if (game.crossing.wave)
        target = nextGate()->x - GATE_FRAME;
    float pan = (target - game.cam) * fminf(1, dt * 8);
    // Ease back into the chase after a battle at the right edge.
    game.cam += game.crossing.go > 0 ? limit(pan, -260 * dt, 280 * dt) : pan;
    // Keep the first approach, just before the last supply crate. Replaying a
    // fight restores the same clock, score, ammo and pickups on every attempt.
    if (!arenaSaved && boss()->home - game.cam < WIDTH + 70 && boss()->hp == mission()->bossHP &&
        (game.stage != FLOODGATE || collected() == 2) && (game.stage != STARBASE || game.relays == 2))
    {
        arena = game;
        arenaSaved = true;
    }
    if (game.hero.x >= mission()->exitX - 48 && boss()->hp <= 0 &&
        (game.stage != FLOODGATE || collected() == 3))
    {
        game.gear = STANDARD;
        game.score += (int)game.remaining * 100;
        game.hero = (Pilot){.x = mission()->exitX - 62, .dir = 1, .hp = game.hero.hp};
        enter(game.stage == FLOODGATE ? WRECK : LAUNCH);
    }
}
