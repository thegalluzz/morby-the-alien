#include "combat.h"
#include "sluice.h"

const char *gearNames[] = {"PULSE", "VULCAN", "ARC EMITTER", "RAILGUN", "SCATTER CANNON", "SALVAGE RIG",
                           "FLAMETHROWER", "ROCKET LAUNCHER", "FIELD KIT"};
static const struct
{
    int rounds;
    float delay, speed;
    ShotKind shot;
    Cue sound;
} weapons[KIT] = {
    [STANDARD] = {0, .14f, 453, PULSE, SHOT},
    [VULCAN] = {150, .059f, 545, AUTO_ROUND, SPIN},
    [ARC_GUN] = {35, .235f, 491, ARC_ROUND, DISCHARGE},
    [RAIL] = {12, .49f, 885, SLUG, RAIL_SHOT},
    [SCATTER] = {20, .38f, 484, PELLET, SCATTER_SHOT},
    [RIG] = {120, .102f, 609, RIG_ROUND, CANNON_FIRE},
    [FLAMER] = {54, .08f, 370, FLAME, VENT},
    [LAUNCHER] = {9, .56f, 335, ROCKET, CANNON_FIRE}
};

static void breakCrate(Crate *box)
{
    box->hp = 0;
    blast(box->x, box->y + 13, false);
    cueAt(BREAK, box->x);
    game.score += 100;
}

void collectGear(void)
{
    for (int i = 0; i < CRATES; i++)
    {
        Crate *c = &game.crates[i];
        if (c->hp || c->taken || !c->gear || fabsf(game.hero.x - c->x) > 24 || fabsf(game.hero.y - c->y) > 32)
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
            game.ammo = weapons[c->gear].rounds;
            game.plating = c->gear == RIG ? 2 : 0;
            game.hero.fire = 0;
            cue(ARM_UP);
        }
        c->taken = true;
        game.pickup = c->gear;
        // Make room for the alternate-fire lesson while there's still ammo.
        game.pickupTime = c->gear == KIT || c->gear == FLAMER || c->gear == LAUNCHER ? .9f : 2.4f;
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
    if (game.mode == PLAY)
    {
        if (!p->underhand)
            game.learned |= HINT_BIT(GRENADE_HINT);
        else if (!p->y)
            game.learned |= HINT_BIT(ROLL_HINT);
    }
    p->throwing = .34f;
    game.bombs--;
    cue(THROW);
}

// A rappelling squad can be waiting above the screen in the same X range.
static bool inView(Enemy e)
{
    return e.x >= game.cam && e.x <= game.cam + WIDTH && center(e) <= FLOOR_Y &&
           !barricaded(e.x) && !(doorway(e.tactic) && e.open > 0);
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
    // Touch can lift a level shot toward a nearby flyer. Leave steep shots,
    // low vents and guided salvos to deliberate input.
    float nearest = 320, target = p->aim;
    for (int i = 0; i < CRATES; i++)
    {
        float d = (game.crates[i].x - p->x) * p->dir;
        if (!p->aim && game.crates[i].hp && d > 0 && fabsf(p->y - game.crates[i].y) < 28)
            nearest = fminf(nearest, d);
    }
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy *e = &game.foes[i];
        float d = (e->x - p->x) * p->dir;
        // Just above a gunner (or directly under one), pressing straight
        // down or up should work even if the muzzle is past their centre.
        bool vertical = (down || in.up || (drag && in.aimY > fabsf(in.aimX))) &&
                        d > -4 && d <= 0 && fabsf(center(*e) - y) > 31;
        if (e->hp <= 0 || (d <= 0 && !vertical) || d >= nearest || buried(*e) || !inView(*e))
            continue;
        float angle = atan2f(center(*e) - y, fmaxf(1, d - 7));
        bool above = elevated(e->type) || (e->y > 0 && (e->type == PIN || e->type == RELAY ||
                     e->type == SENTINEL || e->tactic == VAULT));
        bool high = above || (e->type == MARINE && e->y > 0) || (e->type == OVERLORD && e->phase == 1);
        bool help = in.touchAssist && high && !p->duck && angle > 0;
        if (p->aim == 0 && ((above && !help) || e->type == NEST || e->type == ROLLER || kneeling(*e) || p->duck))
            continue;
        bool lift = !down && high && angle > 0 && (in.up || (drag && in.aimY > fabsf(in.aimX)));
        bool lower = down && p->onDeck && !drag && angle < -.1f;
        float tolerance = drag ? .25f : in.up || down ? .59f : .14f;
        if (help && (game.gear != LAUNCHER || angle <= .5f))
            tolerance = fmaxf(tolerance, .43f);
        if (lift || lower || fabsf(angle - p->aim) < tolerance)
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
        if (e->hp <= 0 || !infantry(e->type) || buried(*e) || dx < -3 || dx > (kick ? 30 : 38) ||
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
        {
            e->x = limit(e->x + p->dir * (kick ? 40 : limit(34 - dx, 0, 16)), 20, mission()->exitX);
            if (game.crossing.wave && mission()->wave[i].wave)
                e->x = limit(e->x, nextGate()->x - GATE_FRAME + 25, nextGate()->x - 37);
        }
        cue(KNIFE);
        return true;
    }
    return false;
}

// Lock once, at launch. A salvo can split between three visible targets but
// cannot pick up reinforcements, turn around or track a burrower underground.
static bool salvo(Pilot *p, Pose a)
{
    int slots = 0;
    for (int i = 0; i < SHOTS && slots < 3; i++)
        slots += !game.shots[i].live;
    if (slots < 3)
        return false;
    bool locked[FOES] = {false};
    for (int i = -1; i <= 1; i++)
    {
        float angle = 1.0f + i * .38f;
        Shot *s = shoot(a.tipX, a.tipY, p->dir * 310 * cosf(angle), 310 * sinf(angle), SEEKER);
        float best = 2000;
        for (int j = 0; j < mission()->count; j++)
        {
            Enemy e = game.foes[j];
            if (e.hp <= 0 || buried(e) || !inView(e) || (e.x - p->x) * p->dir < 0)
                continue;
            float cost = fabsf(e.x - p->x) + (locked[j] ? 700 : 0) - (elevated(e.type) ? 120 : 0);
            if (cost < best)
            {
                best = cost;
                s->target = j;
            }
        }
        if (s->target >= 0)
            locked[s->target] = true;
    }
    return true;
}

static void guide(Shot *s, float dt)
{
    if (s->target < 0 || s->age < .055f)
        return;
    Enemy e = game.foes[s->target];
    float dx = e.x - s->x, dy = center(e) - s->y;
    if (e.hp <= 0 || buried(e) || !inView(e) || dx * s->vx < 0)
    {
        s->target = -1;
        return;
    }
    float side = s->vx < 0 ? -1 : 1;
    float angle = atan2f(s->vy, fabsf(s->vx));
    angle += limit(atan2f(dy, fabsf(dx)) - angle, -10 * dt, 10 * dt);
    s->vx = side * 310 * cosf(angle);
    s->vy = 310 * sinf(angle);
}

void armPilot(Input in, float dt)
{
    Pilot *p = &game.hero;
    p->throwing -= dt;
    p->slash -= dt;
    p->comboTime -= dt;
    p->hiss -= dt;
    if (p->slide > 0)
    {
        melee(p);
        return;
    }
    aim(in);
    if (in.bomb)
        grenade(in);
    Gear gun = game.gear;
    bool ground = gun == FLAMER && p->duck && !p->y && game.ammo >= 2;
    if (ground)
        p->aim = -.21f;
    if (!(in.fire || in.mouse) || p->fire > 0 || (gun != RIG && melee(p)))
        return;

    bool guided = gun == LAUNCHER && game.ammo >= 3 &&
                  (in.up || in.aimY > fabsf(in.aimX) || p->aim > .5f);
    p->recoil = gun == FLAMER ? .036f : .09f;
    Pose a = pose(*p);
    bool fired = false;
    if (guided)
        fired = salvo(p, a);
    else if (ground)
        fired = shoot(a.tipX, 7, p->dir * 235, 0, FIRE_LINE);
    else
    {
        int spread = gun == SCATTER ? 3 : 0;
        float speed = weapons[gun].speed;
        for (int i = -spread; i <= spread; i++)
        {
            float angle = p->aim + i * .106f;
            if (gun == VULCAN)
                angle += (game.ammo % 3 - 1) * .046f;
            if (shoot(a.tipX, a.tipY, p->dir * speed * cosf(angle), speed * sinf(angle), weapons[gun].shot))
                fired = true;
        }
    }
    if (!fired)
        return;
    if (game.mode == PLAY)
    {
        game.learned |= HINT_BIT(FIRE_HINT);
        if (p->aim < -.1f && p->y > 0)
            game.learned |= HINT_BIT(PLUNGE_HINT);
        if (p->aim > .18f)
            game.learned |= HINT_BIT(AIM_HINT);
        if (ground)
            game.learned |= HINT_BIT(FLAME_HINT);
        if (guided)
            game.learned |= HINT_BIT(ROCKET_HINT);
    }
    p->fire = guided ? .85f : ground ? .145f : weapons[gun].delay;
    if (gun != FLAMER || p->hiss <= 0)
    {
        cue(weapons[gun].sound);
        if (gun == FLAMER)
            p->hiss = .42f;
    }
    if (gun)
        game.ammo -= guided ? 3 : ground ? 2 : 1;
    if (gun && game.ammo == 0)
    {
        game.gear = STANDARD;
        game.plating = 0;
        cue(SHUTTER);
    }
}

static void detonate(Shot *s, Enemy *direct)
{
    bool grenade = s->kind == BOMB || s->kind == ROLL_BOMB || s->kind == FALLING_PACK;
    float radius = grenade ? 108 : s->kind == CHARGE ? 78 : s->kind == ROCKET ? 63 : 36;
    int damage = grenade ? 10 : s->kind == CHARGE ? 4 : s->kind == ROCKET ? 6 : 3;
    int bossDamage = grenade ? 7 : s->kind == ROCKET ? 5 : 2;
    // Keep this slot occupied until damage has been resolved. Cutting a
    // hoist in the blast creates a new projectile in the same pool.
    for (int j = 0; j < mission()->count; j++)
    {
        Enemy *e = &game.foes[j];
        if (e->hp <= 0 || !inView(*e) ||
            (e != direct && hypotf(s->x - e->x, s->y - center(*e)) > radius))
            continue;
        strike(e, e->type >= WARDEN ? bossDamage : damage);
        if (e->fall > 0)
            e->fall = .72f;
    }
    for (int j = 0; j < CRATES; j++)
        if (game.crates[j].hp && !barricaded(game.crates[j].x) &&
            hypotf(game.crates[j].x - s->x, game.crates[j].y + 13 - s->y) < fminf(80, radius))
            breakCrate(&game.crates[j]);
    s->live = false;
    if (!grenade)
    {
        blast(s->x, s->y, false);
        return;
    }
    game.blastTime = .31f;
    game.blastX = s->x;
    game.blastY = s->y;
    cueAt(GRENADE_BLAST, s->x);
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
            if (e->hp <= 0 || buried(*e) || !inView(*e) ||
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
    float dx = s->x - x, dy = s->y - y;
    if (s->kind == FIRE_LINE)
    {
        // The narrow strip of burning floor can catch someone stepping into it.
        // The per-target mask still limits each pulse to one hit.
        float trail = s->vx * fminf(.2f, s->age);
        dx -= limit(dx, fminf(0, trail), fmaxf(0, trail));
    }
    // Include the segment from shoulder to muzzle on the very first step.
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
    if (s->kind == FALLING_PACK)
    {
        if (s->y <= 12)
            detonate(s, NULL);
        return;
    }
    bool bomb = s->kind == BOMB || s->kind == ROLL_BOMB;
    bool explosive = bomb || s->kind == ROCKET || s->kind == SEEKER;
    bool flame = s->kind == FLAME || s->kind == FIRE_LINE;
    bool pierce = s->kind == SLUG || s->kind == RIG_ROUND;
    if (s->kind == BOMB)
        s->vy -= 460 * dt;
    if (explosive && (s->y <= 1 || (s->kind == ROLL_BOMB && s->age >= .88f)))
    {
        detonate(s, NULL);
        return;
    }
    if ((s->kind == PELLET && s->age > .39f) || (s->kind == FLAME && s->age > .31f) ||
        (s->kind == FIRE_LINE && s->age > .66f) || (s->kind == SEEKER && s->age > 1.55f))
    {
        s->live = false;
        return;
    }
    for (int j = 0; j < CRATES; j++)
    {
        Crate *b = &game.crates[j];
        if (!b->hp || !overlap(s, b->x, b->y + 13, 14, 15))
            continue;
        if (explosive)
        {
            detonate(s, NULL);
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
        if (e->hp <= 0 || buried(*e) || !inView(*e) ||
            (s->pierced[j / 32] & (1u << (j % 32))))
            continue;
        bool big = e->type >= WARDEN && e->type != OVERLORD;
        bool machine = e->type == DREDGER || e->type == SENTINEL;
        float w = e->type == CARRIER ? 52 : machine || e->tactic == MOTORCADE ? 40 : big ? 45 :
                  beast(e->type) || e->type == NEST || e->type == CARGO ? 22 : e->type == PIN ? 19 : 14;
        float h = e->type == CARRIER || e->type == PIN ? 18 : e->type == CARGO ? 15 :
                  big || machine ? 32 : kneeling(*e) ? 11 : e->type == ROLLER ? 10 :
                  flying(e->type) || e->type == LASER || beast(e->type) ? 14 : 24;
        if (!overlap(s, e->x, center(*e), w, h + (flame ? 6 : 0)))
            continue;
        if (e->type == LASER)
            game.learned |= HINT_BIT(LASER_HINT);
        if (e->type == LOOKOUT)
            game.learned |= HINT_BIT(e->tactic == WINDOW ? WINDOW_HINT : SCOPE_HINT);
        if (e->type == CARGO)
            game.learned |= HINT_BIT(CARGO_HINT);
        if (e->type >= WARDEN && e->open > 0)
            game.learned |= HINT_BIT(CORE_HINT);
        if (explosive)
        {
            detonate(s, e);
            return;
        }
        bool armor = e->type == NEST && s->vx > 0 && s->y > 17;
        if (pierce || (flame && !armor))
        {
            s->pierced[j / 32] |= 1u << (j % 32);
            strike(e, flame ? (s->kind == FIRE_LINE ? 2 : 1) : s->kind == RIG_ROUND ? 3 : 8);
            continue;
        }
        s->live = false;
        if (armor)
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
    if (barricaded(s->x))
    {
        if (explosive)
            detonate(s, NULL);
        else
        {
            spray(s->x, s->y, 3, SPARK);
            s->live = false;
        }
    }
}

static void rollingCharge(Shot *charge, Pilot p)
{
    // A low shot can turn a charge against the squad that launched it.
    for (int i = 0; i < SHOTS; i++)
    {
        Shot *s = &game.shots[i];
        if (!s->live || hostile(s->kind) || s->kind == FALLING_PACK || !overlap(s, charge->x, charge->y, 12, 10))
            continue;
        if (s->kind == BOMB || s->kind == ROLL_BOMB || s->kind == ROCKET || s->kind == SEEKER)
            detonate(s, NULL);
        else
            s->live = false;
        game.learned |= HINT_BIT(CHARGE_HINT);
        detonate(charge, NULL);
        return;
    }
    if (fabsf(charge->x - p.x) < 17 && p.y < 18)
    {
        hurt();
        charge->live = false;
        blast(charge->x, 9, false);
    }
}

static bool stoppedByCover(Shot *s)
{
    // Grates pass fire both ways. Plain timber boxes can absorb three
    // rounds; leave numbered supplies for the player to open.
    if (s->kind != HOT || s->y > 28)
        return false;
    for (int i = 0; i < CRATES; i++)
    {
        Crate *b = &game.crates[i];
        if (b->hp && !b->gear && !b->y && fabsf(s->x - b->x) < 14)
        {
            spray(s->x, s->y, 5, CHIP);
            if (!--b->hp)
                breakCrate(b);
            return true;
        }
    }
    return false;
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
        if (s->kind == SEEKER)
            guide(s, dt);
        s->x += s->vx * dt;
        s->y += s->vy * dt;
        if (!hostile(s->kind))
            friendlyShot(s, dt);
        else if (barricaded(s->x) || stoppedByCover(s))
            s->live = false;
        else if (s->kind == SURGE)
        {
            float d = (s->x - p.x) * (s->vx < 0 ? 1 : -1);
            if (d > -64 && d < 14 && p.y < 24)
            {
                hurt();
                s->live = false;
            }
        }
        else if (s->kind == CHARGE)
            rollingCharge(s, p);
        else if (s->kind == SWEEP_BEAM)
        {
            s->x = boss()->x - 12;
            s->y = SWEEP_TOP - (SWEEP_TOP - SWEEP_BOTTOM) * sinf(PI * s->age / SWEEP_TIME);
            if (p.x < s->x && p.y < s->y + 4 && p.y + (p.duck ? 19 : 45) > s->y - 4)
                hurt();
            if (s->age >= SWEEP_TIME)
                s->live = false;
        }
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
