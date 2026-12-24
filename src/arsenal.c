#include "combat.h"

const char *gearNames[] = {"PULSE", "VULCAN", "ARC EMITTER", "RAILGUN", "SCATTER CANNON", "SALVAGE RIG", "FIELD KIT"};
static const int rounds[] = {0, 150, 35, 12, 20, 120};

static void breakCrate(Crate *box)
{
    box->hp = 0;
    blast(box->x, 13, false);
    cueAt(BREAK, box->x);
    game.score += 100;
}

void collectGear(void)
{
    for (int i = 0; i < CRATES; i++)
    {
        Crate *c = &game.crates[i];
        if (c->hp || c->taken || !c->gear || fabsf(game.hero.x - c->x) > 24 || game.hero.y > 32)
            continue;
        if (c->gear == KIT)
        {
            if (game.hero.hp == ARMOR && game.bombs == GRENADES)
                continue;
            int repair = boss()->home - c->x < 480 ? 2 : 1;
            game.hero.hp = (int)fminf(ARMOR, game.hero.hp + repair);
            if (game.bombs < GRENADES)
                game.bombs++;
            cue(CHIME);
        }
        else
        {
            game.gear = c->gear;
            game.ammo = rounds[c->gear];
            game.plating = c->gear == RIG ? 2 : 0;
            game.hero.fire = 0;
            cue(ARM_UP);
        }
        c->taken = true;
        game.pickup = c->gear;
        game.pickupTime = c->gear == KIT ? .9f : 2.4f;
    }
}

// A tap still clears a barricade if the player has run right up to it.
// Outside this short range the standard throw travels about half a screen.
float grenadeRange(void)
{
    Pilot p = game.hero;
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy *e = &game.foes[i];
        float distance = (e->x - p.x) * p.dir;
        if (e->type == NEST && e->hp > 0 && distance > 0 && distance < 303)
            return distance + 36;
    }
    return 222;
}

static void grenade(Input in)
{
    Pilot *p = &game.hero;
    if (p->throwing > 0)
        return;
    if (game.bombs == 0)
    {
        cue(SHUTTER);
        if (game.notice <= 0)
            tell("OUT OF GRENADES");
        return;
    }
    if (in.lob)
        p->dir = in.lobX + game.cam < p->x ? -1 : 1;
    bool fired;
    if (in.duck && !in.lob)
        fired = p->y > 0 ? shoot(p->x, p->y + 6, 0, -126, BOMB)
                         : shoot(p->x + 12 * p->dir, 7, p->dir * 248, 0, ROLL_BOMB);
    else
    {
        float reach = in.lob ? limit(fabsf(in.lobX + game.cam - p->x), 48, 340) : grenadeRange();
        float height = p->y + (p->duck ? 25 : 36);
        float speed = 155, flight = (speed + sqrtf(speed * speed + 920 * height)) / 460;
        fired = shoot(p->x + 12 * p->dir, height, p->dir * (reach - 12) / flight, speed, BOMB);
    }
    if (!fired)
        return;
    p->underhand = in.duck && !in.lob;
    p->throwing = .34f;
    game.bombs--;
    cue(THROW);
}

static void aim(Input in)
{
    Pilot *p = &game.hero;
    float y = p->y + (p->duck ? 15 : 26);
    bool down = p->y > 0 && in.duck;
    if (in.mouse)
    {
        float dx = in.cursor.x + game.cam - p->x;
        p->dir = dx < 0 ? -1 : 1;
        p->aim = limit(atan2f(FLOOR_Y - in.cursor.y - y, fmaxf(1, fabsf(dx) - 6)),
                       p->y > 0 ? -1.55f : -.32f, 1.56f);
        return;
    }
    bool drag = in.aimX || in.aimY;
    p->aim = (in.up || down) ? (down ? -1 : 1) * (in.dir ? .785f : PI / 2) : 0;
    if (drag)
    {
        if (fabsf(in.aimX) > fmaxf(5, .45f * fabsf(in.aimY)))
            p->dir = in.aimX < 0 ? -1 : 1;
        p->aim = fmaxf(p->y > 0 ? -PI / 2 : -.32f, atan2f(in.aimY, fabsf(in.aimX)));
    }
    // Forgive imprecise diagonals. A horizontal shot never tracks overhead
    // enemies or dips into a gun nest's low vent.
    float nearest = 320, target = p->aim;
    for (int i = 0; i < CRATES; i++)
    {
        float d = (game.crates[i].x - p->x) * p->dir;
        if (!p->aim && game.crates[i].hp && d > 0)
            nearest = fminf(nearest, d);
    }
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy *e = &game.foes[i];
        float d = (e->x - p->x) * p->dir;
        if (e->hp <= 0 || buried(*e) || d <= 0 || d >= nearest)
            continue;
        float angle = atan2f(center(*e) - y, fmaxf(1, d - 7));
        if (p->aim == 0 && (elevated(e->type) || e->type == NEST || e->type == ROLLER || p->duck))
            continue;
        bool high = elevated(e->type) || (e->type == MARINE && e->y > 0) ||
                    (e->type == OVERLORD && e->phase == 1);
        bool lift = !down && high && angle > 0 && (in.up || (drag && in.aimY > fabsf(in.aimX)));
        if (lift || fabsf(angle - p->aim) < (drag ? .25f : in.up || down ? .59f : .14f))
        {
            nearest = d;
            target = angle;
        }
    }
    p->aim = target;
}

static bool melee(Pilot *p)
{
    bool kick = p->slide > 0;
    if (kick && p->kicked)
        return false;
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy *e = &game.foes[i];
        float dx = (e->x - p->x) * p->dir;
        if (e->hp <= 0 || !infantry(e->type) || dx < -3 || dx > (kick ? 30 : 38) ||
            fabsf(center(*e) - p->y - (kick ? 8 : 22)) > 24)
            continue;
        if (kick)
        {
            p->kicked = true;
            strike(e, 4);
            if (e->hp > 0)
                p->slide = 0;
        }
        else
        {
            // Hold fire to chain a cut, backhand and thrust. A missed beat resets the chain.
            p->combo = p->comboTime > 0 ? p->combo % 3 + 1 : 1;
            p->comboTime = .55f;
            p->slash = .17f;
            p->fire = p->combo == 3 ? .32f : p->slash;
            strike(e, p->combo == 3 ? 5 : p->combo == 2 ? 2 : 3);
        }
        if (e->hp > 0 && e->type != LOOKOUT)
            e->x = limit(e->x + p->dir * (kick ? 40 : limit(34 - dx, 0, 16)), 20, mission()->exitX);
        cue(KNIFE);
        return true;
    }
    return false;
}

void armPilot(Input in, float dt)
{
    Pilot *p = &game.hero;
    p->throwing -= dt;
    p->slash -= dt;
    p->comboTime -= dt;
    if (p->slide > 0)
    {
        melee(p);
        return;
    }
    aim(in);
    if (in.bomb)
        grenade(in);
    if (!(in.fire || in.mouse) || p->fire > 0 || (game.gear != RIG && melee(p)))
        return;

    static const float delay[] = {.14f, .059f, .235f, .49f, .38f, .102f};
    static const float speed[] = {453, 545, 491, 885, 484, 609};
    static const ShotKind shot[] = {PULSE, AUTO_ROUND, ARC_ROUND, SLUG, PELLET, RIG_ROUND};
    static const Cue sound[] = {SHOT, SPIN, DISCHARGE, RAIL_SHOT, SCATTER_SHOT, CANNON_FIRE};
    Gear gun = game.gear;
    p->recoil = .09f;
    Pose a = pose(*p);
    int spread = gun == SCATTER ? 3 : 0;
    bool fired = false;
    for (int i = -spread; i <= spread; i++)
    {
        float angle = p->aim + i * .106f;
        if (gun == VULCAN)
            angle += (game.ammo % 3 - 1) * .046f;
        fired |= shoot(a.tipX, a.tipY, p->dir * speed[gun] * cosf(angle), speed[gun] * sinf(angle), shot[gun]);
    }
    if (!fired)
        return;
    p->fire = delay[gun];
    cue(sound[gun]);
    if (gun && --game.ammo == 0)
    {
        game.gear = STANDARD;
        game.plating = 0;
        cue(SHUTTER);
    }
}

static void detonate(Shot *s)
{
    s->live = false;
    game.blastTime = .31f;
    game.blastX = s->x;
    game.blastY = s->y;
    cueAt(GRENADE_BLAST, s->x);
    for (int j = 0; j < mission()->count; j++)
    {
        Enemy *e = &game.foes[j];
        if (e->hp <= 0 || hypotf(s->x - e->x, s->y - center(*e)) > 108)
            continue;
        strike(e, e->type >= WARDEN ? 7 : 10);
        if (e->fall > 0)
            e->fall = .72f;
    }
    for (int j = 0; j < CRATES; j++)
        if (game.crates[j].hp && fabsf(game.crates[j].x - s->x) < 80)
            breakCrate(&game.crates[j]);
    game.shake = 6;
    spray(s->x, s->y, 32, FIRE);
    spray(s->x, s->y, 28, SPARK);
    spray(s->x, s->y, 18, CHIP);
}

static void chain(Enemy *source)
{
    Enemy *path[4] = {source};
    for (int i = 0; i < 3; i++)
    {
        Enemy *next = NULL;
        float reach = 154;
        for (int j = 0; j < mission()->count; j++)
        {
            Enemy *e = &game.foes[j];
            if (e->hp <= 0 || buried(*e) || e->x > game.cam + WIDTH || e->x < game.cam ||
                e == path[0] || e == path[1] || e == path[2])
                continue;
            float d = hypotf(source->x - e->x, center(*source) - center(*e));
            if (d < reach)
            {
                next = e;
                reach = d;
            }
        }
        if (!next)
            break;
        game.arcs[i] = (Arc){{source->x, center(*source)}, {next->x, center(*next)}, .15f};
        strike(next, 2);
        path[i + 1] = source = next;
    }
}

static bool overlap(const Shot *s, float x, float y, float w, float h)
{
    // Include the segment from shoulder to muzzle on the very first step.
    float dx = s->x - x, dy = s->y - y;
    if (s->kind != BOMB && s->kind != ROLL_BOMB && s->age < .01f)
    {
        float speed = hypotf(s->vx, s->vy);
        float lead = limit((dx * s->vx + dy * s->vy) / speed, 0, 42) / speed;
        dx -= lead * s->vx;
        dy -= lead * s->vy;
    }
    return fabsf(dx) < w && fabsf(dy) < h;
}

static void friendlyShot(Shot *s, float dt)
{
    bool bomb = s->kind == BOMB || s->kind == ROLL_BOMB;
    bool pierce = s->kind == SLUG || s->kind == RIG_ROUND;
    if (bomb)
    {
        if (s->kind == BOMB)
            s->vy -= 460 * dt;
        if (s->y <= 1 || (s->kind == ROLL_BOMB && s->age >= .88f))
        {
            detonate(s);
            return;
        }
    }
    if (s->kind == PELLET && s->age > .39f)
    {
        s->live = false;
        return;
    }
    for (int j = 0; j < CRATES; j++)
    {
        Crate *b = &game.crates[j];
        if (!b->hp || !overlap(s, b->x, 13, 14, 15))
            continue;
        if (bomb)
        {
            detonate(s);
            return;
        }
        spray(s->x, s->y, 5, CHIP);
        if (pierce || --b->hp == 0)
            breakCrate(b);
        else
            cueAt(RICOCHET, b->x);
        if (!pierce)
        {
            s->live = false;
            return;
        }
    }
    for (int j = 0; j < mission()->count; j++)
    {
        Enemy *e = &game.foes[j];
        if (e->hp <= 0 || buried(*e) || e->x > game.cam + WIDTH || e->x < game.cam ||
            (s->pierced[j / 32] & (1u << (j % 32))))
            continue;
        bool big = e->type >= WARDEN && e->type != OVERLORD;
        float w = big ? 45 : beast(e->type) || e->type == NEST ? 22 : 14;
        float h = big ? 32 : e->type == ROLLER ? 10 : flying(e->type) || e->type == LASER || beast(e->type) ? 14 : 24;
        if (!overlap(s, e->x, center(*e), w, h))
            continue;
        if (bomb)
        {
            detonate(s);
            return;
        }
        if (pierce)
        {
            s->pierced[j / 32] |= 1u << (j % 32);
            strike(e, s->kind == RIG_ROUND ? 3 : 8);
            continue;
        }
        s->live = false;
        if (e->type == NEST && s->vx > 0 && s->y > 17)
        {
            spray(s->x, s->y, 7, SPARK);
            cueAt(RICOCHET, s->x);
        }
        else
        {
            strike(e, (s->kind == ARC_ROUND || s->kind == PELLET) ? 2 : 1);
            if (s->kind == ARC_ROUND)
                chain(e);
        }
        return;
    }
}

void projectiles(float dt)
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
        if (!hostile(s->kind))
            friendlyShot(s, dt);
        else if (s->kind == COLUMN)
        {
            if (s->age >= 1 && s->age - dt < 1)
                cueAt(CANNON_FIRE, s->x);
            if (s->age >= 1 && fabsf(s->x - p.x) < 26)
                hurt();
            if (s->age >= 1.48f)
                s->live = false;
        }
        else if (s->kind == SHELL)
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
        else if (fabsf(s->x - p.x) < (s->kind == SHOCK ? 18 : 10) &&
                 s->y + (s->kind == SHOCK ? 10 : 0) > p.y && s->y < p.y + (p.duck ? 19 : 45))
        {
            hurt();
            s->live = false;
        }
        if (s->y <= 0 || s->y > 260 || s->x < game.cam - 65 || s->x > game.cam + 575)
            s->live = false;
    }
}
