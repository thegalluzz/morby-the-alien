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
        tell("RECOVER ALL THREE PARTS");
    if (mode == LAUNCH)
        cue(ENGINE);
    if (mode == POWERED || mode == ESCAPED)
        cue(CHIME);
}

void resetGame(Mode mode)
{
    game = (Game){.hero = {.x = 112, .dir = 1, .hp = 6}, .remaining = 90, .bombs = 5};
    if (mode == PRACTICE)
        game.crates[0] = (Crate){350, 3};
    else
    {
        const int crates[CRATES] = {258, 501, 685, 864, 1012, 1280, 1490, 1680};
        const int wave[FOES][3] = {{345, GUARD, 0},  {438, DRONE, 0},  {574, GUARD, 1},  {730, GUARD, 0},
                                   {808, DRONE, 0},  {959, GUARD, 0},  {1095, DRONE, 2}, {1180, GUARD, 0},
                                   {1335, GUARD, 0}, {1430, DRONE, 0}, {1600, GUARD, 0}, {1820, WARDEN, 3}};
        for (int i = 0; i < CRATES; i++)
            game.crates[i] = (Crate){crates[i], 3};
        for (int i = 0; i < FOES; i++)
        {
            int x = wave[i][0], type = wave[i][1];
            game.foes[i] = (Enemy){.type = type,
                                   .x = x,
                                   .home = x,
                                   .y = type == DRONE ? 91 : 0,
                                   .dir = -1,
                                   .part = wave[i][2],
                                   .hp = type == WARDEN  ? 54
                                         : type == DRONE ? 3
                                                         : 4,
                                   .fire = .9f + (x % 13) * .065f};
        }
    }
    enter(mode);
}

float objective(void)
{
    for (int i = 0; i < 3; i++)
        if (game.parts[i].dropped && !game.parts[i].taken)
            return game.parts[i].x;
    for (int i = 0; i < FOES; i++)
        if (game.foes[i].hp > 0 && game.foes[i].part)
            return game.foes[i].x;
    return 1980;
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
    cue(BOOM);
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
static float center(Enemy e) { return e.y + (e.type == DRONE ? 0 : e.type == WARDEN ? 46 : 23); }
static void strike(Enemy *e, int amount)
{
    if (e->hp <= 0)
        return;
    e->hp -= amount;
    e->flash = .067f;
    float y = center(*e);
    spray(e->x, y, 4, SPARK);
    if (e->hp > 0)
        return;
    game.score += e->type == WARDEN ? 5000 : e->type == DRONE ? 450 : 300;
    if (e->type == GUARD)
    {
        e->fall = .49f;
        spray(e->x, y, 15, CHIP);
        cue(HIT);
    }
    else
        blast(e->x, y, e->type == WARDEN);
    if (e->part)
        game.parts[e->part - 1] = (Part){e->x, y, 74, true, false};
    if (e->type == WARDEN)
    {
        for (int i = 0; i < SHOTS; i++)
            if (game.shots[i].kind == HOT)
                game.shots[i].live = false;
        tell("WARDEN DOWN");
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
    cue(HIT);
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
        p->vy = 0;
    p->x = limit(p->x + in.dir * (p->duck ? 43 : 125) * dt, 20, 2015);
    Enemy boss = game.foes[FOES - 1];
    if (boss.hp > 0)
        p->x = fminf(p->x, boss.x - 54);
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
            if (e.hp > 0 && d > 0 && d < nearest)
            {
                nearest = d;
                p->aim = e.type == GUARD ? 0 : limit(atan2f(center(e) - y, d), 0, 1.34f);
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
        cue(BLIP);
    }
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
        bool boss = e->type == WARDEN;
        e->dir = dx > 0 ? 1 : -1;
        e->flash -= dt;
        e->fire -= dt;
        e->recoil -= dt;
        if (e->type == DRONE)
        {
            e->y = 92 + sinf(game.time * 3 + e->home) * 15;
            e->x = e->home + cosf(game.time * 1.6f) * 33;
        }
        else if (!boss)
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
        else
        {
            e->x = e->home + sinf(game.time * 1.7f) * 31;
            if (e->cycle % 4 == 3 && e->fire < .5f)
                e->x -= 65 * (1 - e->fire * 2);
        }
        if (fabsf(dx) < (boss ? 58 : 15) && fabsf(center(*e) - p.y - 21) < (boss ? 46 : 32))
            hurt();
        if (e->fire <= 0 && fabsf(dx) < 410)
        {
            float speed = boss ? 147 : e->type == DRONE ? 100 : 122;
            float a = atan2f(p.y + 23 - center(*e), fmaxf(1, fabsf(dx)));
            int spread = boss && e->cycle % 2 == 0 ? 1 : 0;
            for (int j = -spread; j <= spread; j++)
            {
                float angle = a + .32f * j;
                shoot(e->x + e->dir * (boss ? 20 : 14), center(*e), e->dir * speed * cosf(angle),
                      speed * sinf(angle), HOT);
            }
            e->fire = boss ? .85f : e->type == DRONE ? 2.15f : 1.87f;
            e->cycle++;
            e->recoil = .11f;
            cue(ALARM);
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
        if (s->kind == HOT)
        {
            if (fabsf(s->x - p.x) < 10 && s->y > p.y && s->y < p.y + (p.duck ? 19 : 45))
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
                if (e->hp > 0 && overlap(*s, e->x, center(*e), e->type == WARDEN ? 45 : 13,
                                         e->type == DRONE    ? 13
                                         : e->type == WARDEN ? 32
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
                    if (fabsf(game.crates[j].x - s->x) < 80)
                        game.crates[j].hp = 0;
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
                {
                    blast(box->x, 13, false);
                    game.score += 100;
                }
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
    if (game.mode == PAUSE || game.mode == LOST || game.mode == ESCAPED)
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
        if (t >= 3 && t - dt < 3)
            blast(342, 20, true);
        if (t >= 11)
            resetGame(BRIEFING);
        return;
    case PRACTICE:
        train(in, dt);
        return;
    case REPAIR:
        if ((int)(t * 10) != (int)((t - dt) * 10))
            spray(1959 + 26 * (int)t, 25, 5, SPARK);
        if ((int)t != (int)(t - dt))
            cue(BLIP);
        if (t >= 3)
            enter(POWERED);
        return;
    case LAUNCH:
        if (t >= 5.6f)
            enter(ESCAPED);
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
    game.cam += (limit(game.hero.x - 155, 0, 1550) - game.cam) * fminf(1, dt * 8);
    if (game.hero.x >= 1940 && collected() == 3)
    {
        game.score += (int)game.remaining * 100;
        game.hero = (Pilot){.x = 1926, .dir = 1, .hp = game.hero.hp};
        enter(WRECK);
    }
}
