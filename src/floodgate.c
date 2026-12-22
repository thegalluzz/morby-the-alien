#include "floodgate.h"

Game game;
const char *partNames[3] = {"POWER CELL", "GUIDANCE GYRO", "DRIVE CORE"};

static void tell(const char *msg)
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

static void resetStage(Stage stage, int score, Mode mode)
{
    game = (Game){.hero = {.x = 112, .dir = 1, .hp = 6},
                  .stage = stage,
                  .score = score,
                  .entryScore = score,
                  .remaining = missions[stage].seconds,
                  .bombs = 5};
    const Mission *m = mission();
    if (mode == PRACTICE)
        game.crates[0] = (Crate){350, 3};
    else
    {
        static const int hp[] = {[GUARD] = 4,    [DRONE] = 3,    [SNAPPER] = 3, [MORTAR] = 6,
                                 [MARINE] = 5,   [CRAWLER] = 4,  [RELAY] = 9,   [RIFLEMAN] = 4,
                                 [BURROWER] = 3, [IMMORTAL] = 7, [WASP] = 4};
        for (int i = 0; i < CRATES && m->crates[i]; i++)
        {
            bool supply = stage == INFERNO ? (i == 2 || i == 5 || i == 8 || i == 12) : i % 5 == 4;
            game.crates[i] = (Crate){m->crates[i], 3, supply};
        }
        for (int i = 0; i < m->count; i++)
        {
            Spawn spawn = m->wave[i];
            int x = spawn.x;
            EnemyKind type = spawn.type;
            game.foes[i] = (Enemy){.type = type,
                                   .x = x,
                                   .home = x,
                                   .y = flying(type) ? 91 : 0,
                                   .dir = -1,
                                   .part = spawn.part,
                                   .hp = type >= WARDEN ? m->bossHP : hp[type],
                                   .fire = type == RIFLEMAN   ? .85f
                                           : type == MORTAR   ? .44f
                                           : type == MARINE   ? .54f
                                           : type == BURROWER ? 1.29f
                                                              : .62f + (x % 13) * .043f};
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

float objective(void)
{
    for (int i = 0; i < 3; i++)
        if (game.parts[i].dropped && !game.parts[i].taken)
            return game.parts[i].x;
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
    a.dx = cosf(p.aim);
    a.dy = sinf(p.aim);
    a.x = 5 + a.dy * 7 - a.kick * 3;
    a.y = a.hip + 2 - a.kick * a.dy * 3;
    a.tipX = p.x + p.dir * (a.x + 31 * a.dx);
    a.tipY = p.y + a.y + 31 * a.dy + 18 * .18f;
    return a;
}
static void spray(float x, float y, int count, ParticleKind kind)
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
static void blast(float x, float y, bool big)
{
    game.shake = big ? 6 : 3;
    spray(x, y, big ? 27 : 12, FIRE);
    spray(x, y, 16, SPARK);
    spray(x, y, 10, CHIP);
    cueAt(big ? IMPACT : BOOM, x);
}
static void shoot(float x, float y, float vx, float vy, ShotKind kind)
{
    for (int i = 0; i < SHOTS; i++)
        if (!game.shots[i].live)
        {
            game.shots[i] = (Shot){x, y, vx, vy, 0, kind, true};
            return;
        }
}
static float center(Enemy e)
{
    if (flying(e.type))
        return e.y;
    if (beast(e.type))
        return e.y + 13;
    if (e.type == CRAWLER || e.type == MORTAR)
        return e.y + 17;
    if (e.type == OVERLORD)
        return e.y + 34;
    return e.y + (e.type >= WARDEN ? 46 : 23);
}
static void resupply(void)
{
    game.hero.hp = (int)fminf(6, game.hero.hp + 2);
    game.bombs++;
    cue(CHIME);
}
static void breakCrate(Crate *box)
{
    box->hp = 0;
    blast(box->x, 13, false);
    cueAt(BREAK, box->x);
    game.score += 100;
    if (box->supply)
    {
        resupply();
        tell("FIELD KIT   ARMOR AND BOMB");
    }
}
static void strike(Enemy *e, int amount)
{
    if (e->hp <= 0)
        return;
    if (e->type == JAILOR && game.relays < 2)
    {
        cueAt(RICOCHET, e->x);
        tell("SHIELD ACTIVE   DESTROY BOTH RELAYS");
        return;
    }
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
    game.score += chief ? 5000 : flying(e->type) ? 450 : 300;
    if (e->type == GUARD || e->type == MARINE || e->type == RIFLEMAN || e->type == IMMORTAL || beast(e->type))
    {
        e->fall = .49f;
        spray(e->x, y, 15, CHIP);
        cueAt(BREAK, e->x);
    }
    else
        blast(e->x, y, chief);
    if (e->part)
        game.parts[e->part - 1] = (Part){e->x, y, 74, true, false};
    if (e->type == RELAY)
    {
        cueAt(RELAY_DOWN, e->x);
        resupply();
        tell(++game.relays == 2 ? "COOLANT OFFLINE   JAILOR EXPOSED" : "ONE RELAY LEFT");
    }
    if (chief)
    {
        for (int i = 0; i < SHOTS; i++)
            if (hostile(game.shots[i].kind))
                game.shots[i].live = false;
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
static void hurt(void)
{
    Pilot *p = &game.hero;
    if (p->shield > 0)
        return;
    p->shield = 1.38f;
    p->flash = .15f;
    game.shake = 4;
    spray(p->x, p->y + 23, 11, SPARK);
    cue(HURT);
    if (--p->hp <= 0)
        enter(LOST);
}
static void moveHero(Input in, float dt)
{
    Pilot *p = &game.hero;
    p->duck = in.duck && p->y == 0;
    p->flash -= dt;
    p->shield -= dt;
    p->fire -= dt;
    p->recoil -= dt;
    p->jump = in.jump ? .12f : p->jump - dt;
    if (in.dir)
        p->dir = in.dir;
    p->walk = in.dir && !p->duck;
    if (p->jump > 0 && p->y == 0)
    {
        p->vy = 272;
        p->jump = 0;
        p->duck = false;
        cue(JUMP);
    }
    p->vy -= 537 * dt;
    p->y = fmaxf(0, p->y + p->vy * dt);
    if (!p->y)
    {
        if (p->vy < -100)
            cue(LAND);
        else if (p->walk && (int)(game.time * 16 / PI) != (int)((game.time - dt) * 16 / PI))
            cue(FOOT);
        p->vy = 0;
    }
    p->x = limit(p->x + in.dir * (p->duck ? 43 : 125) * dt, 20, mission()->exitX + 27);
    if (boss()->hp > 0)
        p->x = fminf(p->x, boss()->x - 54);
    for (int i = 0; i < CRATES; i++)
    {
        Crate b = game.crates[i];
        if (b.hp && p->y < 25 && fabsf(p->x - b.x) < 21)
            p->x = b.x + (p->x < b.x ? -21 : 21);
    }
    float y = p->y + (p->duck ? 15 : 26);
    p->aim = in.up ? (in.dir ? .78f : 1.41f) : 0;
    if (in.mouse)
    {
        float dist = in.cursor.x + game.cam - p->x;
        p->dir = dist < 0 ? -1 : 1;
        p->aim = limit(atan2f(FLOOR_Y - in.cursor.y - y, fmaxf(1, fabsf(dist) - 6)),
                       p->y > 0 ? -1.35f : -.32f, 1.52f);
    }
    else if (!in.up && !p->duck)
    {
        float nearest = 320;
        for (int i = 0; i < CRATES; i++)
        {
            float d = (game.crates[i].x - p->x) * p->dir;
            if (game.crates[i].hp && d > 0)
                nearest = fminf(nearest, d);
        }
        for (int i = 0; i < FOES; i++)
        {
            Enemy e = game.foes[i];
            float d = (e.x - p->x) * p->dir;
            if (e.hp > 0 && !buried(e) && d > 0 && d < nearest)
            {
                nearest = d;
                p->aim = e.type == GUARD ? 0 : limit(atan2f(center(e) - y, d), p->y > 0 ? 0 : -.24f, 1.34f);
            }
        }
    }
    if ((in.fire || in.mouse) && p->fire <= 0)
    {
        p->recoil = .09f;
        p->fire = .119f;
        Pose a = pose(*p);
        shoot(a.tipX, a.tipY, 453 * p->dir * a.dx, 453 * a.dy, PULSE);
        cue(SHOT);
    }
    if (in.bomb && game.bombs > 0 && game.mode == PLAY)
    {
        --game.bombs;
        shoot(p->x + 10 * p->dir, p->y + 23, p->dir * 203, 192, BOMB);
        cue(THROW);
    }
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

static void bossAttack(Enemy *e, float aim)
{
    int step = e->cycle++;
    switch (e->type)
    {
    case WARDEN:
        volley(e, aim, 147, step % 2 == 0);
        e->fire = e->hp < 22 ? .7f : .85f;
        break;
    case JAILOR:
        if (step % 4 == 3)
        {
            blast(e->x - 35, 9, false);
            shoot(e->x - 35, 8, -208, 0, HOT);
            e->fire = 1.65f;
        }
        else
        {
            volley(e, aim, 156, 0);
            e->fire = step % 4 == 2 ? 1.05f : .27f;
        }
        break;
    case KING:
        if (step % 3 == 0)
        {
            lob(e, game.hero.x);
            lob(e, game.hero.x - 74);
            lob(e, game.hero.x + 74);
            e->fire = 1.5f;
        }
        else
        {
            volley(e, aim, 164, 1);
            e->fire = .93f;
        }
        break;
    case OVERLORD:
        if (e->phase && step % 3 == 2)
            lob(e, game.hero.x);
        else
            volley(e, aim, 163 + e->phase * 10, step % 2 ? 0 : e->phase);
        e->fire = e->phase == 2 ? .59f : .82f;
        break;
    default:
        break;
    }
}

static void moveBoss(Enemy *e)
{
    float t = game.time;
    e->x = e->home + sinf(t * 1.7f) * 31;
    if (e->type == WARDEN && e->cycle % 4 == 3 && e->fire < .5f)
        e->x -= 65 * (1 - e->fire * 2);
    if (e->type == KING)
        e->x += 43 * sinf(t * 2.7f);
    if (e->type == OVERLORD)
    {
        int phase = (e->hp <= 60) + (e->hp <= 30);
        if (phase > e->phase)
        {
            e->phase = phase;
            e->fire = 1.35f;
            e->cycle = 0;
            blast(e->x, 38, true);
            cue(BOSS_CALL);
            tell(phase == 1 ? "VARK   WAR ARMOR" : "LAST STAND   WATCH THE VENTS");
        }
        e->y = phase == 1 ? 43 + 29 * sinf(3 * t) : 0;
        if (phase == 2)
            e->x -= 85 * powf(fmaxf(0, sinf(2.7f * t)), 4);
    }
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

static void enemies(float dt)
{
    Pilot p = game.hero;
    for (int i = 0; i < FOES; i++)
    {
        Enemy *e = &game.foes[i];
        if (e->hp <= 0)
        {
            e->fall -= dt;
            continue;
        }
        if (e->x > game.cam + 505 || e->x < game.cam - 35)
            continue;
        float dx = p.x - e->x;
        bool chief = e->type >= WARDEN;
        bool lunges = beast(e->type) || e->type == CRAWLER;
        if (!lunges || e->fire > 0)
            e->dir = dx > 0 ? 1 : -1;
        e->flash -= dt;
        e->fire -= dt;
        e->recoil -= dt;
        if (e->type == RIFLEMAN && e->fire < .76f && e->fire + dt >= .76f)
            cueAt(LOCK_ON, e->x);
        if (e->type == RELAY)
            continue;
        if (flying(e->type))
        {
            e->y = 92 + sinf(game.time * 3 + e->home) * (e->type == WASP ? 38 : 15);
            e->x = e->home + cosf(game.time * 1.6f) * 33;
        }
        else if (chief)
            moveBoss(e);
        else if (lunges)
            pounce(e, dt);
        else if (e->type != MORTAR && e->type != RIFLEMAN)
        {
            e->walk = fabsf(dx) > 153 && e->fire > .42f;
            if (e->walk)
                e->x += e->dir * 26 * dt;
            else if (e->fire > .6f)
                e->x += sinf(game.time * 3) * dt * 13;
            for (int j = 0; j < CRATES; j++)
            {
                Crate b = game.crates[j];
                if (b.hp && fabsf(e->x - b.x) < 22)
                    e->x = b.x + 22 * (e->x > b.x ? 1 : -1);
            }
        }
        if (!buried(*e) && fabsf(dx) < (chief ? 58 : 18) && fabsf(center(*e) - p.y - 21) < (chief ? 46 : 32))
            hurt();
        if (!lunges && e->fire <= 0 && fabsf(dx) < 410)
        {
            float a = atan2f(p.y + 23 - center(*e), fmaxf(1, fabsf(dx)));
            if (chief)
                bossAttack(e, a);
            else if (e->type == MORTAR)
            {
                lob(e, p.x);
                e->fire = 2.45f;
            }
            else
            {
                bool sniper = e->type == RIFLEMAN;
                bool burst = e->type == MARINE || e->type == WASP;
                volley(e, sniper ? 0 : a, sniper ? 316 : flying(e->type) ? 100 : 122, e->type == IMMORTAL);
                e->cycle++;
                e->fire = burst && e->cycle % 2 ? .23f : sniper ? 2.55f : flying(e->type) ? 2.15f : 1.87f;
            }
        }
    }
}

static bool overlap(Shot s, float x, float y, float w, float h)
{
    float lead = 0;
    if (s.kind == PULSE && s.age < .01f)
        lead = limit(((s.x - x) * s.vx + (s.y - y) * s.vy) / (453 * 453), 0, 39.0f / 453);
    return fabsf(s.x - lead * s.vx - x) < w && fabsf(s.y - lead * s.vy - y) < h;
}
static void projectiles(float dt)
{
    Pilot p = game.hero;
    for (int i = 0; i < SHOTS; i++)
    {
        Shot *s = &game.shots[i];
        if (!s->live)
            continue;
        s->age += dt;
        s->x += s->vx * dt;
        s->y += s->vy * dt;
        if (hostile(s->kind))
        {
            if (s->kind == SHELL)
            {
                s->vy -= 360 * dt;
                if (s->y <= 1)
                {
                    blast(s->x, 1, false);
                    if (fabsf(s->x - p.x) < 36 && p.y < 27)
                        hurt();
                    s->live = false;
                }
            }
            else if (fabsf(s->x - p.x) < 10 && s->y > p.y && s->y < p.y + (p.duck ? 19 : 45))
            {
                hurt();
                s->live = false;
            }
        }
        else
        {
            Enemy *hit = NULL;
            Crate *box = NULL;
            for (int j = 0; j < FOES; j++)
            {
                Enemy *e = &game.foes[j];
                bool large = e->type >= WARDEN && e->type != OVERLORD;
                if (e->hp > 0 && !buried(*e) && e->x <= game.cam + WIDTH &&
                    overlap(*s, e->x, center(*e),
                            large            ? 45
                            : beast(e->type) ? 22
                                             : 14,
                            flying(e->type) || beast(e->type) ? 14
                            : large                           ? 32
                                                              : 24))
                {
                    hit = e;
                    break;
                }
            }
            for (int j = 0; j < CRATES; j++)
            {
                Crate *b = &game.crates[j];
                if (b->hp && overlap(*s, b->x, 13, 14, 15))
                {
                    box = b;
                    break;
                }
            }
            if (s->kind == BOMB)
                s->vy -= 376 * dt;
            if (s->kind == BOMB && (hit || box || s->y <= 1))
            {
                blast(s->x, s->y, true);
                s->live = false;
                for (int j = 0; j < FOES; j++)
                {
                    Enemy *e = &game.foes[j];
                    if (hypotf(s->x - e->x, s->y - center(*e)) < 101)
                        strike(e, 10);
                }
                for (int j = 0; j < CRATES; j++)
                    if (game.crates[j].hp && fabsf(game.crates[j].x - s->x) < 80)
                        breakCrate(&game.crates[j]);
            }
            else if (hit)
            {
                strike(hit, 1);
                s->live = false;
            }
            else if (box)
            {
                s->live = false;
                spray(s->x, s->y, 6, CHIP);
                if (--box->hp == 0)
                    breakCrate(box);
                else
                    cueAt(RICOCHET, box->x);
            }
        }
        if (s->y <= 0 || s->y > 260 || s->x < game.cam - 65 || s->x > game.cam + 575)
            s->live = false;
    }
}
static void train(Input in, float dt)
{
    if (game.lesson < 2)
        in.mouse = in.fire = false;
    moveHero(in, dt);
    Pilot *p = &game.hero;
    p->x = limit(p->x, 40, game.lesson < 3 ? 255 : 455);
    projectiles(dt);
    bool done[] = {p->x >= 170, p->y > 32, !game.crates[0].hp, p->x >= 320 && p->y < 45};
    if (!done[game.lesson])
        return;
    game.lesson++;
    cue(BLIP);
    if (game.lesson == 3)
        game.parts[0] = (Part){350, 17, 0, true, false};
    if (game.lesson == 4)
    {
        game.parts[0].taken = true;
        p->walk = false;
        p->y = p->recoil = 0;
        enter(TRAINED);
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
    moveHero(in, dt);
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
    if (game.stage == STARBASE && boss()->hp <= 0 && (int)t != (int)(t - dt))
        blast(game.hero.x + GetRandomValue(-110, 200), GetRandomValue(65, 150), false);
    enemies(dt);
    projectiles(dt);
    if (game.mode == LOST)
        return;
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
            game.bombs++;
            game.score += 1000;
            if (game.hero.hp < 6)
                game.hero.hp++;
            tell(collected() == 3 ? "ALL PARTS FOUND   REACH THE SHIP" : partNames[i]);
            cue(CHIME);
        }
    }
    game.cam += (limit(game.hero.x - 155, 0, mission()->exitX - 438) - game.cam) * fminf(1, dt * 8);
    if (game.hero.x >= mission()->exitX - 48 && boss()->hp <= 0 &&
        (game.stage != FLOODGATE || collected() == 3))
    {
        game.score += (int)game.remaining * 100;
        game.hero = (Pilot){.x = mission()->exitX - 62, .dir = 1, .hp = game.hero.hp};
        enter(game.stage == FLOODGATE ? WRECK : LAUNCH);
    }
}
