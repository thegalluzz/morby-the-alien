#include "models.h"
#include "combat.h"
#include "sluice.h"
#include <stdint.h>
#include <string.h>

Mesh cast[MESH_COUNT];
static Texture2D scenery[STAGES], lock;
static RenderTexture2D actors, guide;
static void prepareGuide(void);
static Material paint;
static int origin, scale, rotation, effect, shadow;
static float cam, bump;
static const ModelId equipment[] = {ARC, CHAINGUN, COIL, LANCE, BLUNDERBUSS, AUGER, BURNER, ROCKET_TUBE, FIELD_KIT};
static const char *vertex =
    VERT "attribute vec3 vertexPosition,vertexNormal; attribute vec4 vertexColor;"
         "uniform vec3 origin, scale; uniform vec2 rot;"
         "varying vec3 rgb, normal, local, world;"
         "void main(){"
         "mat2 r=mat2(rot.x,rot.y,-rot.y,rot.x);vec3 q=vertexPosition;"
         "local=q;q.xy=r*q.xy;q=q*scale+origin;world=q;"
         "normal=vec3(r*vertexNormal.xy,vertexNormal.z)*sign(scale);rgb=vertexColor.rgb;"
         "gl_Position=vec4(q.x/256.-1.,(q.y+.18*q.z-82.)/144.,(q.y*.18-q.z)/256.,1.);}";
static const char *fragment = FRAG
    "varying vec3 rgb,normal,local,world;uniform vec4 effect;uniform vec2 shadow;"
    "float grain(vec2 p){vec3 v=fract(p.xyx*vec3(.1031,.103,.0973));"
    "v+=dot(v,v.yzx+33.33);return fract((v.x+v.y)*v.z);}"
    "void main(){if(world.y<effect.w)discard;vec3 n=normalize(normal);float key=dot(n,vec3(-.44,.78,.44));"
    "float wear=grain(floor(local.xy+local.z*.23));float dirt=grain(floor(local.xy*.27));"
    "float light=.54+floor(max(0.,key)*5.)*.155;"
    "light+=effect.x*((wear-.5)*.49+(dirt-.5)*.25);"
    "vec3 col=rgb*light*vec3(1.09,1.,.88)+vec3(.01,.025,.028);"
    "col+=vec3(.42,.34,.19)*smoothstep(.76,1.,dot(n,vec3(.64,.74,-.2)));"
    "if(rgb.b>.9&&rgb.g>.8 || rgb.r>.94 && rgb.g<.8)col=max(col,rgb*.96);"
    "col*=effect.y;"
    "if(world.z<19.&&abs(world.y)<3.){float d=length(vec2((world.x-shadow.x)*.5,world.z));"
    "col*=1.-.6*(1.-smoothstep(5.,13.,d))*shadow.y;}"
    "gl_FragColor=vec4(col+vec3(.48,.38,.26)*effect.z,1.);}";

// Blender export: uint16 vertex and index counts followed by 12-byte
// vertices (signed sixteenth-pixel XYZ, signed normals, RGB) and uint16 indices.
static void loadCast(const char *file, int first, int end)
{
    int size = 0;
    unsigned char *data = LoadFileData(file, &size);
    int pos = 0;
    for (int k = first; k < end; k++)
    {
        if (pos + 4 > size)
            TraceLog(LOG_FATAL, "Truncated cast header");
        uint16_t counts[2];
        memcpy(counts, data + pos, 4);
        pos += 4;
        int n = counts[0], indices = counts[1];
        if (pos + n * 12 + indices * 2 > size)
            TraceLog(LOG_FATAL, "Truncated cast geometry");
        Mesh m = {.vertexCount = n, .triangleCount = indices / 3};
        m.vertices = MemAlloc(n * 3 * sizeof(float));
        m.normals = MemAlloc(n * 3 * sizeof(float));
        m.texcoords = MemAlloc(n * 2 * sizeof(float));
        m.colors = MemAlloc(n * 4);
        m.indices = MemAlloc(indices * 2);
        for (int i = 0; i < n; i++, pos += 12)
        {
            int16_t xyz[3];
            memcpy(xyz, data + pos, 6);
            for (int j = 0; j < 3; j++)
            {
                m.vertices[3 * i + j] = xyz[j] / 16.f;
                m.normals[3 * i + j] = (int8_t)data[pos + 6 + j] / 127.f;
                m.colors[4 * i + j] = data[pos + 9 + j];
            }
            m.colors[4 * i + 3] = 255;
        }
        memcpy(m.indices, data + pos, indices * 2);
        pos += indices * 2;
        UploadMesh(&m, false);
        cast[k] = m;
    }
    UnloadFileData(data);
}
void loadScene(void)
{
    loadCast("assets/cast.bin", SCOUT, GATOR);
    loadCast("assets/campaign.bin", GATOR, PRISON);
    loadCast("assets/starbase.bin", PRISON, COCKPIT);
    loadCast("assets/cinema.bin", COCKPIT, CHAINGUN);
    loadCast("assets/arsenal.bin", CHAINGUN, CATWALK);
    loadCast("assets/sluice.bin", CATWALK, BALCONY);
    loadCast("assets/levels.bin", BALCONY, MESH_COUNT);
    loadUI();
    const char *files[] = {"assets/marsh.png", "assets/starbase.png", "assets/boneyard.png",
                           "assets/inferno.png"};
    for (int i = 0; i < STAGES; i++)
        scenery[i] = LoadTexture(files[i]);
    loadCinema();
    lock = LoadTexture("assets/lock.png");
    actors = LoadRenderTexture(WIDTH, HEIGHT);
    loadScreen();
    paint = LoadMaterialDefault();
    paint.shader = LoadShaderFromMemory(vertex, fragment);
    origin = GetShaderLocation(paint.shader, "origin");
    scale = GetShaderLocation(paint.shader, "scale");
    rotation = GetShaderLocation(paint.shader, "rot");
    effect = GetShaderLocation(paint.shader, "effect");
    shadow = GetShaderLocation(paint.shader, "shadow");
    prepareGuide();
}
void unloadScene(void)
{
    for (int i = 0; i < MESH_COUNT; i++)
        UnloadMesh(cast[i]);
    UnloadMaterial(paint);
    unloadUI();
    for (int i = 0; i < STAGES; i++)
        UnloadTexture(scenery[i]);
    unloadCinema();
    UnloadTexture(lock);
    UnloadRenderTexture(actors);
    UnloadRenderTexture(guide);
    unloadScreen();
}
static void model(ModelId id, float x, float y, float z, float sx, float sy, float angle, float wear,
                  float brightness, bool hit)
{
    int margin = id == AQUEDUCT || id == HANGAR ? 480 : id == CITADEL ? 250 : id == CRANE ? 140 : 85;
    if (x - cam < -margin || x - cam > WIDTH + margin)
        return;
    float depth = id == HANGAR || id == CITADEL ? .33f : 1;
    Vector3 pos = {roundf(x - cam), y + bump, z}, ratio = {sx, sy, depth};
    Vector4 light = {wear, brightness, hit, id == SANDJAW || id == TALON ? bump : -256};
    Vector2 r = {cosf(angle), sinf(angle)};
    SetShaderValue(paint.shader, origin, &pos, SHADER_UNIFORM_VEC3);
    SetShaderValue(paint.shader, scale, &ratio, SHADER_UNIFORM_VEC3);
    SetShaderValue(paint.shader, rotation, &r, SHADER_UNIFORM_VEC2);
    SetShaderValue(paint.shader, effect, &light, SHADER_UNIFORM_VEC4);
    DrawMesh(cast[id], paint, (Matrix){.m0 = 1, .m5 = 1, .m10 = 1, .m15 = 1});
}
static void limb(Pilot p, ModelId id, float u, float v, float z, float a, float light, float length)
{
    model(id, p.x + p.dir * u, p.y + v, z, p.dir, length, a, .29f, light * 1.13f, p.flash > 0);
}
static void linkJoint(Pilot p, ModelId id, float u, float v, float x, float y, float z, float light)
{
    limb(p, id, u, v, z, atan2f(x - u, v - y), light, hypotf(x - u, y - v) / 10);
}
static void morby(Pilot p, bool repairing)
{
    Pose a = pose(p);
    if (p.slide > 0)
    {
        a.x -= 4;
        a.y += 2;
    }
    float t = game.time;
    bool rig = game.gear == RIG && !repairing;
    if (rig)
        limb(p, WALKER, 0, 0, 2, .024f * a.stride, 1, p.duck ? .75f : 1);
    for (int s = -1; !rig && s <= 1; s += 2)
    {
        float step = !grounded(p) ? s * .77f : p.walk ? a.stride * s : s * .64f, foot = step * 14;
        float rise = !grounded(p) ? (s > 0 ? 8 : 4) : p.walk ? fmaxf(0, cosf(t * 16) * s) * 8 : 0;
        float knee = foot * .48f + 5 + rise * .6f + (p.duck ? 5 : 0),
              bend = (a.hip + rise + 3) * .5f + step * 4;
        float z = 5 - s * 3, light = s > 0 ? .76f : 1;
        if (p.slide > 0)
        {
            step = 0;
            foot = s < 0 ? 26 : -5;
            knee = s < 0 ? 12 : 7;
            bend = s < 0 ? 5 : 12;
        }
        linkJoint(p, THIGH, 0, a.hip, knee, bend, z, light);
        linkJoint(p, GREAVE, knee, bend, foot, rise + 3, z, light);
        limb(p, BOOT, foot, rise, z, step < 0 ? -.18f : 0, light, 1);
    }
    float lean = (p.walk ? 2 : 0) - a.kick * 1.7f - p.aim * 2;
    if (p.duck)
        lean += 5;
    if (p.slide > 0)
        lean = -12;
    // Tuck the crest below incoming fire while keeping the muzzle on target.
    bool bulky = game.gear == LAUNCHER || game.gear == FLAMER || rig;
    float neck = a.hip + (!p.duck ? 16 : bulky || p.slide > 0 ? 9 : 6);
    float shoulderY = a.hip + (p.duck ? 5 : 11);
    limb(p, SCOUT, 0, a.hip, 7, -lean * (p.duck ? .1f : .065f), 1, p.duck ? .69f : 1);
    limb(p, TAIL, lean - 2, neck, 4, .09f * sinf(t * 16) + (p.walk ? -.1f : p.duck ? -.14f : .28f), 1, 1);
    limb(p, CREST, lean + 4, neck, 8, p.aim * .48f - .07f, 1, p.duck ? .91f : 1);
    for (int s = -1; s <= 1; s += 2)
    {
        float reach = s == 1 ? 5 : 18;
        float handX = repairing ? 17 + 2 * sinf(21 * t) : a.x + reach * a.dx + 4 * a.dy;
        float handY = repairing ? 22 + s * 3 * cosf(21 * t) : a.y + reach * a.dy - 4 * a.dx;
        float shoulder = lean + 1 - s * 4, elbow = (shoulder + handX) * .5f - 3 * s,
              low = fminf(a.hip + 7, handY - 2);
        int z = s == 1 ? 16 : 6;
        if (s == 1 && p.throwing > 0)
        {
            float u = p.throwing / .34f;
            handX = p.underhand ? 17 - 21 * u : 12 + 11 * sinf(PI * u);
            handY = a.hip - 2 + (p.underhand ? -6 * sinf(PI * u) : 19 * u);
            elbow = shoulder + 10 * sinf(PI * u);
            low = a.hip + (p.underhand ? 1 : 19 * u);
            z = 24;
        }
        else if (s == 1 && p.slash > 0)
        {
            float u = p.slash / .17f;
            float sweep = (u - .5f) * (p.combo == 1 ? 1 : p.combo == 2 ? -1 : 0);
            handX = 9 + (p.combo == 3 ? 15 : 10) * sinf(PI * u);
            handY = a.hip + 3 + 22 * sweep;
            elbow = shoulder + 7;
            low = a.hip + 1;
            limb(p, BLADE, handX, handY, 26, sweep * 1.8f, 1.25f, 1);
            z = 24;
        }
        linkJoint(p, ARM, shoulder, shoulderY, elbow, low, z, 1);
        linkJoint(p, ARM, elbow, low, handX, handY, z + 1, 1);
    }
    limb(p, PAULDRON, lean - 3, shoulderY, 17, -.23f, 1, 1);
    if (!repairing && p.slash <= 0)
        limb(p, equipment[game.gear], a.x, a.y, 18, p.aim, 1 + a.kick * .35f, 1);
}
static ModelId uniform(EnemyKind kind)
{
    if (kind == SAPPER)
        return BLAST_SUIT;
    return kind == MARINE ? TROOPER : kind == RIFLEMAN || kind == LOOKOUT ? SNIPER : kind == IMMORTAL ? ELITE : RAIDER;
}

static void drawDredger(Enemy e, float rise, float z)
{
    bool hit = e.flash > 0;
    float angle = e.cycle % 3 == 1 ? -barrelAngle(&e) : 0;
    model(DREDGER_HULL, e.x, rise, z, 1, 1, 0, .5f, 1.21f, hit);
    model(RAM, e.x - 24 + e.recoil * 31, 32 + rise, z + 20, 1, 1, angle, .38f, 1.17f, hit);
    model(IMPELLER, e.x + 10, 38 + rise, z + 23, .86f, .86f, -game.time * 6, .2f, e.open > 0 ? 1.9f : 1, hit);
}

static void enemy(Enemy e)
{
    float t = game.time, x = e.x;
    bool hit = e.flash > 0;
    if (x < cam - 85 || x > cam + 597)
        return;
    if (e.type == LOOKOUT && e.tactic != WINDOW)
        model(PERCH, x, 0, -13, 1, 1, 0, .61f, .98f, false);
    if (doorway(e.tactic) && e.open > 0)
        return;
    if (e.hp <= 0)
    {
        if (e.fall > 0)
        {
            float rise = fmaxf(0, e.fall - .49f);
            model(beast(e.type) ? (e.type == SNAPPER ? GATOR : SANDJAW) : uniform(e.type),
                  x, e.y + 5 + 32 * sinf(rise * 13.66f), 1, e.dir, .56f + rise,
                  -1.37f * (1 - e.fall * 2) + 22 * rise, .4f, .74f, false);
        }
    }
    else if (e.type == PIN)
        model(SHEAR_PIN, x, center(e), 4, 1, 1, 0, .42f, 1.24f + .2f * sinf(t * 11), hit);
    else if (e.type == CARGO)
        model(DEMO_PACK, x, e.y, 3, 1, 1, .05f * sinf(3 * t), .4f, 1.31f, hit);
    else if (e.type == CARRIER)
        model(DROPSHIP, x, e.y, 0, 1, 1, .025f * sinf(t * 6), .38f, 1.26f, hit);
    else if (e.type == DREDGER)
        drawDredger(e, sinf(t * 22), 0);
    else if (e.type == NEST)
        model(PILLBOX, x, 0, 0, -e.dir, 1 - .5f * fmaxf(0, e.recoil), 0, .66f, 1.18f, hit);
    else if (e.tactic == OUTFALL)
    {
        model(MINE, x, e.y, 0, 1.36f, 1.25f, 0, .41f, .87f, hit);
        model(IMPELLER, x, e.y + 10, 14, .61f, .61f, t * 10, .1f, 1.48f, hit);
    }
    else if (e.type == ROLLER)
        model(MINE, x, e.y, 0, 1, 1, 0, .36f, e.fire < .6f ? 1.55f : e.fire > 1 ? .78f : 1.18f, hit);
    else if (e.type == LASER)
        model(WINCH, x, e.y, 0, 1, 1, 0, .38f, e.fire < .72f ? 1.38f : 1, hit);
    else if (e.type == JETPACK)
    {
        bool diving = e.fire <= 0;
        float bank = diving ? -.55f : -.09f;
        model(JET_SUIT, x - e.dir * (diving ? 11 : 2), e.y - (diving ? 18 : 20), 0,
              e.dir * .82f, .82f, bank, .3f, 1.25f, hit);
        for (int s = -1; s <= 1; s += 2)
            model(SHIN, x + e.dir * (s * 4 - 7), e.y - 7, s * 4, e.dir * .76f, .72f,
                  bank - .44f + s * .32f, .22f, 1.1f, hit);
        model(BOLT, x, e.y - 2, 14, e.dir * .85f, .8f, diving ? 0 : -.36f, .24f, 1.25f, hit);
    }
    else if (flying(e.type))
        model(e.type == WASP ? HORNET : FLIER, x, e.y + sinf(t * 3) * 3, 0, 1, 1, sinf(t * 4) * .15f, .42f,
              1.13f, hit);
    else if (beast(e.type))
    {
        float run = sinf(t * 24), y = 13 + e.y + fabsf(run) * 2;
        if (e.fire > 0 && e.fire < .39f)
            y -= 4;
        if (buried(e))
            y -= 22;
        for (int s = -1; s <= 1; s += 2)
            model(TALON, x + 10 * s, y - 1, 8, e.dir, 1, s * .55f * run, .22f, 1, hit);
        model(e.type == SNAPPER ? GATOR : SANDJAW, x, y, 0, e.dir, 1,
              e.y ? .24f * cosf(e.fire * 4.62f) : .03f * run, .35f, 1.19f, hit);
    }
    else if (e.type == SENTINEL)
    {
        model(SENTINEL_BODY, x, e.y + 34, 0, e.dir, 1, .035f * sinf(6 * t), .32f, 1.24f, hit);
        model(CANNON, x + e.dir * 27, e.y + 30, 21, -e.dir * .65f, .7f,
              atan2f(e.y - game.hero.y, fabsf(x - game.hero.x)), .32f, 1.2f, hit);
    }
    else if (e.tactic == MOTORCADE)
    {
        model(GUN_TRUCK, x - 9, 0, 0, 1, 1, 0, .61f, 1.28f, hit);
        model(HOWITZER, x, 20, -3, e.dir, .75f - fmaxf(0, e.recoil), 0, .42f, 1.18f, hit);
    }
    else if (e.type == MORTAR)
        model(HOWITZER, x, 0, 1, e.dir, 1 - fmaxf(0, e.recoil), 0, .42f, 1.18f, hit);
    else if (e.type == CRAWLER)
    {
        for (int s = -1; s <= 1; s += 2)
            model(SERVO, x + 5 * s, 16, 4, s, 1, .25f * s * sinf(23 * t), .3f, 1, hit);
        model(WATCHER, x, 18 + sinf(23 * t), 2, 1, 1, e.fire < 0 ? t * 12 : 0, .27f, 1.16f, hit);
    }
    else if (e.type == RELAY)
    {
        model(GANTRY, x, e.y + 1, 0, 1, .56f, 0, .62f, .81f, hit);
        model(DRIVE, x, e.y + 26, 17, 1.4f, 1.4f, t * .63f, .2f, 1.4f, hit);
    }
    else if (e.type == WARDEN)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            model(CLAW, x + 17 * s, 36, -8, s, 1, .03f * sinf(t * 6), .5f, 1.13f, hit);
            model(CLAW, x + 9 * s, 34, 11, s, .95f, -.06f * sinf(t * 6), .5f, 1.13f, hit);
        }
        model(GUARDIAN, x, 46 + sinf(t * 4) * 2, 0, 1, 1, 0, .44f, 1.13f, hit);
    }
    else if (e.type == JAILOR)
    {
        float lift = nextAttack(e) == STOMP ? 17 * sinf(PI * limit(e.fire, 0, 1)) : 0;
        for (int s = -1; s <= 1; s += 2)
        {
            model(SHIN, x + 15 * s, 25, -2, s * 2.15f, 1.7f, .17f * s, .48f, 1.08f, hit);
            model(FIST, x + 36 * s, 39 + lift, 18, s, 1, .12f + sinf(t * 5) * .09f - lift * .041f, .39f, 1.1f,
                  hit);
        }
        model(MECH, x, 47 + sinf(t * 4) * 2 + lift * .3f, 0, 1, 1, 0, .42f, 1.1f, hit);
    }
    else if (e.type == KING)
    {
        model(TANK, x, 1, 0, 1, 1, 0, .58f, 1.22f, hit);
        model(SNIPER, x + 1, 36, -4, -1.2f, 1.2f, -.05f, .32f, 1.12f, hit);
        bool high = nextAttack(e) == ARTILLERY || nextAttack(e) == CARPET || game.follow.left;
        model(CANNON, x - 17 + fmaxf(e.recoil, 0) * 45, 53, 24, 1, 1, high ? -.38f : .16f, .34f,
              1.2f, hit);
    }
    else if (e.type == OVERLORD)
    {
        float y = e.y + 35 + 2 * sinf(t * 5);
        for (int s = -1; s <= 1; s += 2)
        {
            model(SHIN, x + 9 * s, y - 15, 0, -1.5f, 1.4f, .22f * s, .24f, 1, hit);
            if (e.phase)
                model(WING, x + s * 12, y + 6, -10, s, 1, .24f * sinf(t * 5), .34f, 1.23f, hit);
            model(FIST, x + s * 21, y + 6, 10, s * .65f, .7f, -.48f + e.recoil, .3f, 1.14f, hit);
        }
        model(VARK, x, y, 0, 1.42f, 1.35f, .04f * sinf(t * 2), .24f, 1.3f, hit);
    }
    else
    {
        float pace = e.tactic == VAULT && e.cycle ? 1 : e.walk ? sinf(t * 16) : 0;
        float bounce = e.y + (e.walk ? fabsf(pace) * 2 : sinf(t * 4) * .68f);
        float pitch = e.tactic == WINDOW ?
                      atan2f(game.hero.y - e.y, fmaxf(1, fabsf(game.hero.x - x))) : 0;
        float height = kneeling(e) ? .56f : .95f;
        for (int s = -1; s <= 1; s += 2)
            model(SHIN, x + e.dir * s * 4, e.y + (15 + fmaxf(0, s * pace * 4)) * height, 3 + s * 4, e.dir * .95f,
                  height, s * (.16f + pace * .72f), .22f, s < 0 ? .7f : 1.13f, hit);
        model(uniform(e.type), x, bounce, 3, e.dir * .95f, height, 0, .22f, 1.13f, hit);
        if (e.type == SAPPER)
            model(CHARGE_WHEEL, x + e.dir * 15, 11, 16, .83f, .83f, -e.dir * t * 5, .28f,
                  e.fire < .55f ? 1.6f : .78f, hit);
        else
            model(BOLT, x + e.dir * (e.recoil > 0 ? -4 : -1), bounce + 22 * height, 12,
                  e.dir * (e.type == RIFLEMAN ? 1.5f : .95f), .95f, pitch, .22f, 1.13f, hit);
    }
}
static void beginModels(void)
{
    BeginMode3D(
        (Camera3D){.position = {0, 0, 10}, .up = {0, 1, 0}, .fovy = 288, .projection = CAMERA_ORTHOGRAPHIC});
    rlDisableBackfaceCulling();
}
static void endModels(void)
{
    rlEnableBackfaceCulling();
    EndMode3D();
}

// Bake the three poses once before the campaign equips a weapon.
static void prepareGuide(void)
{
    guide = LoadRenderTexture(WIDTH, HEIGHT);
    BeginTextureMode(guide);
    ClearBackground(BLANK);
    beginModels();
    morby((Pilot){.x = 52, .dir = 1, .duck = true}, false);
    morby((Pilot){.x = 218, .dir = 1, .duck = true, .slide = .2f}, false);
    morby((Pilot){.x = 368, .dir = 1, .duck = true, .onDeck = true, .aim = -.87f}, false);
    endModels();
    EndTextureMode();
}

void drawMoveGuide(void)
{
    DrawTextureRec(guide.texture, (Rectangle){0, 0, WIDTH, -HEIGHT}, (Vector2){0, 11}, WHITE);
    DrawRectangle(23 + (int)(GetTime() * 78) % 46, 203, 15, 2, ORANGE);
    DrawRectangle(343, 237, 39, 3, AMBER);
    DrawRectangle(392, 248, 4, 4, MINT);
}

// Pass the actual machinery from the cutscenes as the camera travels down
// the stage. These sit behind the pavement and cannot obscure enemies.
static void landmarks(void)
{
    float t = game.time;
    if (game.stage == FLOODGATE)
    {
        float x = 170 + .45f * 7550 + .55f * cam;
        model(AQUEDUCT, x, 105, -112, .85f, .85f, 0, .57f, .76f, false);
        for (int s = -1; s <= 1; s += 2)
            model(IMPELLER, x + 149 * s, 132, -78, .85f, .85f, s * t * 2.45f, .41f, .88f, false);
    }
    if (game.stage == STARBASE)
        for (int i = 0; i < 2; i++)
        {
            float x = 150 + .58f * (2450 + i * 6520) + .42f * cam;
            model(HANGAR, x, 92, -117, .87f, .87f, 0, .64f, .67f, false);
        }
    if (game.stage == BONEYARD)
        for (int i = 0; i < 4; i++)
        {
            float x = 216 + .49f * (1480 + 3980 * i) + .51f * cam, s = i % 2 ? -1 : 1;
            float lift = .85f + .13f * sinf(1.75f * t);
            model(CRANE, x, 68, -96, .89f * s, .89f, 0, .63f, .84f, false);
            model(GRAB, x - 109 * s, 209 - lift * 110, -98, .83f, lift, 0, .44f, .85f, false);
        }
    if (game.stage == INFERNO)
        for (int i = 0; i < 2; i++)
        {
            float x = 150 + .36f * (4380 + 10180 * i) + .64f * cam;
            model(CITADEL, x, 57, -120, .97f, .97f, 0, .52f, .82f, false);
        }
}

// Lift the slats in front of the recess, then let the outlined squad step
// forward. Re-use the same bay for successive waves at the bridge.
static void galleries(void)
{
    Crossing c = game.crossing;
    for (int i = 0; i < mission()->count; i++)
    {
        Spawn s = mission()->wave[i];
        if (!doorway(s.tactic) || s.x < cam - 52 || s.x > cam + WIDTH + 52)
            continue;
        bool duplicate = false;
        for (int j = 0; j < i; j++)
        {
            Spawn prev = mission()->wave[j];
            if (prev.x == s.x && prev.drop == s.drop && doorway(prev.tactic))
                duplicate = true;
        }
        if (duplicate)
            continue;
        float open = ENTRY_TIME - game.foes[i].open;
        if (s.wave)
        {
            open = 0;
            for (int j = i; j < mission()->count; j++)
            {
                Spawn next = mission()->wave[j];
                if (next.x == s.x && next.drop == s.drop && next.wave == c.wave)
                    open = c.elapsed;
            }
        }
        int x = s.x, y = s.drop;
        int frame = game.stage == FLOODGATE ? GALLERY : CELL_WINDOW + game.stage - STARBASE;
        model(frame, x, y + 7, -39, 1, 1, 0, .58f, .96f, false);
        if (open < ENTRY_TIME)
        {
            float u = limit((open - .26f) / (ENTRY_TIME - .26f), 0, 1);
            u = u * u * (3 - 2 * u);
            for (int j = 0; j < 3; j++)
                model(SLAT, x, y + 8 + 17 * j + (51 - 17 * j) * u, -43 - j, 1, 1, 0, .45f, .96f, false);
        }
    }
}

// Machinery rises behind the road or lowers from a hoist while the
// shutters are opening. Only deployed targets move to the outlined cast.
static float arrival(void)
{
    float t = limit(game.crossing.elapsed / ENTRY_TIME, 0, 1);
    return t * t * (3 - 2 * t);
}

static void unfoldDefenses(void)
{
    Crossing c = game.crossing;
    if (!c.wave || c.elapsed >= ENTRY_TIME)
        return;
    float u = arrival();
    for (int i = 0; i < mission()->count; i++)
    {
        Spawn s = mission()->wave[i];
        if (s.wave != c.wave)
            continue;
        if (s.type == DREDGER)
            drawDredger(game.foes[i], -83 * (1 - u), -50 * (1 - u));
        else if (s.type == SENTINEL)
            model(SENTINEL_BODY, s.x - 45, 34 + 240 * (1 - u), 0, -1, 1, 0, .32f, 1.24f, false);
        else if (s.type == LASER)
            model(WINCH, s.x, 123 + 144 * (1 - u), 0, 1, 1, 0, .38f, 1, false);
        else if (s.type == RELAY)
            model(DRIVE, s.x, s.drop + 26, 17, u * 1.4f, u * 1.4f, u * PI, .2f, 1.4f, false);
        else if (s.type == NEST)
            model(PILLBOX, s.x, -54 * (1 - u), -33 * (1 - u), 1, 1, 0, .66f, 1.1f, false);
        else if (s.type == CARGO)
            model(DEMO_PACK, s.x, s.drop + 172 * (1 - u), 3, 1, 1, 0, .4f, 1.2f, false);
        else if (s.type == PIN)
            model(SHEAR_PIN, s.x + 26 * (1 - u), center(game.foes[i]), 4, u, 1, 0, .42f, .9f, false);
    }
}

static void pumpWorks(void)
{
    // The intake buildings turn more slowly than the playable galleries.
    static const int houses[] = {615, 2020, 2660, 3060, 4340, 4900, 5440, 6070,
                                 6510, 8370, 9000, 9860, 10440, 11310, 12000, 12740};
    for (int i = 0; i < (int)(sizeof(houses) / sizeof(*houses)); i++)
    {
        float x = 227 + .69f * houses[i] + .31f * cam;
        if (x < cam - 80 || x > cam + WIDTH + 80)
            continue;
        int side = i % 2 ? -1 : 1;
        model(PUMP_HOUSE, x, 14, -69, side, 1, 0, .66f, .74f, false);
        model(IMPELLER, x - 18 * side, 88, -61, 1.21f, 1.21f, side * game.time * 2, .4f, .93f, false);
    }
}

static void structures(void)
{
    if (!trainingDeck() && (game.mode == PRACTICE || (game.mode == PAUSE && game.beforePause == PRACTICE)))
        return;
    galleries();
    unfoldDefenses();
    for (int i = 0; i < GATE_COUNT; i++)
    {
        int x = route()->gates[i].x;
        if (x < cam - 42 || x > cam + WIDTH + 42)
            continue;
        float u = i < game.crossing.gate ? 1 : i > game.crossing.gate ? 0 : game.crossing.lift / LIFT_TIME;
        model(LIFT, x, 2, -13, 1, 1, 0, .54f, 1.08f, false);
        model(SHUTTER_GATE, x, 158 * u * u * (3 - 2 * u), -18, 1, 1, 0, .43f, 1.09f, false);
    }
    for (int i = 0; i < route()->count; i++)
    {
        Walkway w = route()->spans[i];
        if (w.left > cam + WIDTH + 16 || w.right < cam - 16)
            continue;
        float half = spanWidth(i) * (w.right - w.left) / 2.f, mid = w.right - half;
        if (half < .5f)
            continue;
        float height = deckHeight(w, game.time);
        for (int s = -1; s <= 1; s += 2)
        {
            float x = mid + s * half * .5f;
            if (game.stage == BONEYARD && w.travel)
                model(GRAB, x, height + 99, -32, .44f * s, .88f, 0, .4f, 1, false);
            else if (w.travel)
            {
                model(LIFT_ROD, x, 4, -19, s, (height - 6) / 50, 0, .28f, 1.1f, false);
                model(LIFT_BASE, x, 4, -16, s, 1, 0, .53f, 1, false);
            }
            else if (w.kind == SOLID_SPAN)
                model(TRESTLE, x, 3, -19, s, height / 54, 0, .55f, .79f, false);
            int deck = game.stage == FLOODGATE ? CATWALK : BALCONY + game.stage - STARBASE;
            bool cracking = game.collapse[i] > 0;
            model(deck, x, height, 0, half / 96, 1, cracking ? .035f * sinf(60 * game.time) : 0,
                  .31f, 1.06f, cracking && (int)(game.time * 12) % 2);
        }
    }
}

static bool overWater(int tile)
{
    return (tile >= 52 && tile < 68) || (tile >= 74 && tile < 86);
}

static void tailwater(int left)
{
    // Draw the water through the open truss. Use world coordinates so
    // the highlights flow uninterrupted from one road tile to the next.
    for (int x = left; x < left + 96; x += 3)
    {
        int u = x - cam;
        float wave = x * .06f + game.time * 4;
        int v = 247 + 3 * sinf(wave) + 2 * cosf(wave * 2.4f) - bump;
        DrawRectangle(u, v, 3, 60, (Color){24, 67, 75, 255});
        DrawRectangle(u, v, 3, 9 + 3 * cosf(wave), (Color){44, 111, 118, 255});
        DrawRectangle(u, v, 3, 2, (Color){134, 194, 179, 255});
        for (int j = 0; j < 5; j++)
        {
            float glint = sinf(wave * (2 + j * .41f) + 23 * j);
            if (glint > 0)
                DrawRectangle(u, 256 + j * 7 + glint * 2 - bump, 3, 2,
                              Fade(j ? SKYBLUE : CREAM, glint * .52f));
        }
    }
}

static void industrial(void)
{
    int dx = roundf(128 * cam / (mission()->exitX - 438));
    DrawTexture(scenery[FLOODGATE], -dx, -64, WHITE);
    float fade = limit((cam - 4800) / 1600, 0, 1);
    if (fade > 0)
        DrawTexture(lock, 75 - dx, -66, Fade(WHITE, fade));
    DrawRectangle(0, 0, WIDTH, HEIGHT, (Color){28, 50, 38, 38});
    for (int i = (int)(cam * .48f) / 331; i < (int)(cam * .48f) / 331 + 4; i++)
    {
        int x = roundf(i * 331 - cam * .48f) - 62;
        if (x > 512 || x < -340)
            continue;
        for (int j = 0; j < 3; j++)
            for (int k = 0; k <= 331; k++)
            {
                int h = (65 - j * 14) * 4 * k * (331 - k) / (331 * 331) - 34 + j * 9;
                if (h >= 0)
                    DrawRectangle(x + k, h, 1, (!j && k % 19 == 0) ? 6 : 2, (Color){25, 37, 31, 227});
            }
    }
    for (int i = 0; i < 78; i++)
        DrawRectangle(fmodf(i * 127 + sinf(game.time + i) * 4 - cam * .4f + 10400, 520),
                      fmodf(i * 67 + game.time * (6 + i % 9), 220), i % 3 ? 1 : 2, 1,
                      (Color){255, 236, 146, 188});
    int first = (int)cam / 96;
    for (int i = first; i <= first + 6; i++)
        if (overWater(i))
            tailwater(i * 96);
    beginModels();
    landmarks();
    pumpWorks();
    structures();
    for (int i = first; i <= first + 6; i++)
        model(overWater(i) ? TRUSS : ROAD0 + i % 3, i * 96 + 48, 0, 0, 1, 1, 0, 1.15f, .88f, false);
    for (int i = (int)(cam * .82f) / 93; i < (int)(cam * .82f) / 93 + 8; i++)
    {
        float x = i * 93 + cam * .18f;
        if (overWater((int)x / 96))
            continue;
        if (i % 4 == 0 && ((cam > 920 && cam < 1420) || cam > 13070))
            model(POST, x + 23, 4, -42, 1, .85f + .3f * cosf(i), 0, 1, .68f, false);
        model(FERN, x - 11, 4, -30, 1 + i % 3 * .42f, .56f + i % 5 * .21f, 0, .7f, .74f, false);
        model(FERN, x + 20, 4, -24, -1, .49f + i % 4 * .25f, 0, .7f, .84f, false);
    }
    endModels();
}

static void machinerySignals(void)
{
    // Opening the spillway sends runoff down the face of the dam.
    // It sits behind the outlined cast, including the actual surge.
    for (int i = 0; i < GATE_COUNT; i++)
    {
        int x = route()->gates[i].x - cam;
        if (x < -50 || x > 562)
            continue;
        bool clear = game.crossing.gate > i;
        bool lifting = game.crossing.gate == i && game.crossing.lift > 0;
        float leak = game.crossing.gate == i ? game.crossing.spill : 0;
        bool warning = leak > 0 && leak < 1.1f;
        if (warning)
        {
            int floor = FLOOR_Y - bump;
            label("SURGE", x - 5, floor - 66, 1, SKYBLUE, true);
            for (int j = 0; j < 5; j++)
                label("<", x - 62 - j * 20 + (int)(leak * 83) % 20, floor - 12, 1, SKYBLUE, true);
            for (int j = 0; j < 18; j++)
            {
                float phase = fmodf(j * .31f + 2.4f * game.time, 1);
                DrawCircle(x - 25 - phase * 34, floor - 4 - (21 + 9 * sinf(j)) * sinf(PI * phase),
                           1 + phase * 2, j % 3 ? SKYBLUE : WHITE);
            }
        }
        for (int s = -1; s <= 1; s += 2)
        {
            Color lamp = clear || lifting ? MINT : warning ? SKYBLUE : RED;
            int lampX = x + s * 26, lampY = 51 - bump;
            DrawCircle(lampX, lampY, 8, Fade(lamp, .24f + .11f * sinf(game.time * 14)));
            DrawCircle(lampX, lampY, 4, lamp);
            DrawCircle(lampX, lampY - 1, 2, CREAM);
            if (game.stage != FLOODGATE || (!clear && !lifting))
                continue;
            for (int j = 0; j < 11; j++)
            {
                int u = x + s * (18 + j);
                float phase = fmodf(j * 11 + game.time * (82 + j * 7), 36);
                DrawRectangle(u, 77, 1, 150, Fade(DARKBLUE, .52f));
                for (int k = 0; k < 4; k++)
                    DrawRectangle(u, 77 + phase + 33 * k, 1, 14, Fade(j % 3 ? SKYBLUE : WHITE, .55f));
                DrawCircle(u + s * phase * .36f, 224 - 5 * sinf(phase * PI / 36), 3, Fade(SKYBLUE, .53f));
            }
        }
    }
    for (int i = 0; i < mission()->count; i++)
    {
        Spawn s = mission()->wave[i];
        int x = s.x - cam;
        if (x < -44 || x > 556)
            continue;
        bool lowering = s.wave && s.wave == game.crossing.wave && game.crossing.elapsed < ENTRY_TIME;
        if (s.type == CARGO && (game.foes[i].hp > 0 || lowering))
        {
            int end = FLOOR_Y - s.drop - 14 - bump;
            if (lowering)
                end -= 172 * (1 - arrival());
            if (end <= 0)
                continue;
            for (int side = -1; side <= 1; side += 2)
            {
                DrawRectangle(x + side * 13, 0, 3, end, INK);
                DrawRectangle(x + side * 13 + 1, 0, 1, end, GRAY);
            }
        }
        if (!doorway(s.tactic) || (s.wave && game.crossing.wave != s.wave))
            continue;
        float u = s.wave ? game.crossing.elapsed : ENTRY_TIME - game.foes[i].open;
        if (u <= 0 || u >= ENTRY_TIME)
            continue;
        int y = FLOOR_Y - s.drop - 57 - bump;
        DrawRectangle(x - 10, y, 20, 3, (int)(u * 10) % 2 ? AMBER : RED);
        label("!", x, y + 13, 2, AMBER, true);
    }
}

static void terrain(void)
{
    Stage zone = game.stage;
    if (zone == FLOODGATE)
    {
        industrial();
        machinerySignals();
        return;
    }
    float t = game.time;
    bool station = zone == STARBASE, desert = zone == BONEYARD;
    int dx = roundf(275 * cam / (mission()->exitX - 438));
    DrawTexture(scenery[zone], -dx, station ? -87 : desert ? -29 : -79, WHITE);
    DrawRectangleGradientV(0, 0, WIDTH, 229, BLANK, Fade(station ? DARKBLUE : desert ? BROWN : MAROON, .45f));
    if (station && boss()->hp <= 0)
        DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(RED, .18f + .13f * sinf(t * 8)));
    if (desert)
        for (int i = 0; i < 5; i++)
        {
            int x = fmodf(5700 + i * 260 - cam * .35f, 1300) - 270;
            for (int j = 0; j < 260; j++)
            {
                int y = 42 * sinf(PI * j / 260) - 17;
                DrawRectangle(x + j, y, 1, 2, INK);
                if (j % 20 == 0)
                    DrawTriangle((Vector2){x + j, y + 1}, (Vector2){x + j + 10, y + 17},
                                 (Vector2){x + j + 15, y + 1}, j % 40 ? MAROON : DARKGREEN);
            }
        }
    for (int i = 0; i < 76; i++)
    {
        float speed = 16 + i % 25;
        int x = fmodf(i * 113 - cam * .48f + (desert ? -speed * 3 : speed * .4f) * t, 550);
        if (x < 0)
            x += 550;
        int y = fmodf(i * 73 + speed * t, 222);
        DrawRectangle(x, station ? y : 222 - y, desert ? 7 : 2, 1,
                      Fade(station  ? MINT
                           : desert ? CREAM
                                    : ORANGE,
                           .68f));
    }
    beginModels();
    landmarks();
    structures();
    int road = station ? DECK : desert ? DUNES : BASALT;
    for (int i = (int)cam / 96; i < cam / 96 + 6; i++)
        model(road, i * 96 + 48, 0, 0, 1, 1, 0, .92f, 1, false);
    for (int i = (int)(cam * .74f) / 167; i < cam * .74f / 167 + 4; i++)
    {
        float x = i * 167 + cam * .26f;
        model(road + 1, x + 33, 6, -42, i % 2 ? -1 : 1, .5f + .18f * (i % 4), 0, .73f, .78f, false);
        if (station)
            model(GANTRY, x + 83, 5, -45, 1, .28f, 0, .5f, .66f, false);
    }
    endModels();
    machinerySignals();
    for (int i = 0; i < route()->count; i++)
    {
        Walkway w = route()->spans[i];
        if (w.right < cam || w.left > cam + WIDTH)
            continue;
        int y = FLOOR_Y - deckHeight(w, game.time) - bump;
        if (desert && w.travel)
            for (int j = 1; j <= 3; j += 2)
            {
                int x = w.left + (w.right - w.left) * j / 4 - cam;
                DrawRectangle(x, 0, 3, y, INK);
                DrawRectangle(x + 1, 0, 1, y, GRAY);
            }
        if (w.kind == FRAGILE && spanWidth(i))
        {
            int x = (w.left + w.right) / 2 - cam;
            label(game.collapse[i] ? "JUMP!" : "!", x, y + 5, 1, game.collapse[i] ? CREAM : AMBER, true);
        }
        if (w.kind == RETRACTING)
            label(">>", w.right - cam - 12, y + 4, 1, AMBER, true);
    }
    const Gate *gate = nextGate();
    if (gate && gate->battle == MAGMA && game.crossing.wave && !game.crossing.lift)
    {
        float rise = lavaHeight();
        for (int x = 0; x < GATE_FRAME; x += 4)
        {
            int y = FLOOR_Y + 4 - rise - 3 * sinf(x * .1f + 8 * t) - bump;
            int heat = 2 + sinf(x * .17f + 6 * t) + sinf(x * .06f - 9 * t);
            DrawRectangle(x, y, 4, 18 + rise, (Color){97, 27, 38, 255});
            DrawRectangle(x, y, 4, 10 + heat * 2, (Color){195, 43, 21, 255});
            DrawRectangle(x, y, 4, 4 + heat, ORANGE);
            DrawRectangle(x, y, 4, 2, heat > 2 ? CREAM : AMBER);
            for (int j = 0; j < 3; j++)
            {
                float glow = sinf(x * .085f + 13 * j + t * (4 + j));
                if (glow > .2f)
                    DrawRectangle(x, y + 10 + j * 7 + 4 * glow, 4, 2, Fade(ORANGE, glow * .85f));
            }
            if (rise && !(x % 28))
            {
                float age = fmodf(t * 2 + x * .37f, 1);
                DrawCircle(x - age * 10, y - age * 26, 2 - age, Fade(AMBER, 1 - age));
            }
        }
    }
}

static void part(int id, float x, float y, float z, float size, float angle)
{
    const ModelId shape[] = {CELL, GYRO, DRIVE};
    model(shape[id], x, y, z, size, size, angle, .18f, 1.3f, false);
}
static void ship(float x, float y, float angle, int installed)
{
    model(SKIFF, x, y, 0, 1, 1, angle, .45f, installed == 3 ? 1.12f : .77f, false);
    for (int i = 0; i < installed; i++)
    {
        float u = -25 + i * 24;
        part(i, x + u * cosf(angle) - 24 * sinf(angle), y + 24 * cosf(angle) + u * sinf(angle), 26, .75f,
             angle);
    }
}
static void smoke(float x, float y, float strength)
{
    for (int i = 0; i < 23; i++)
    {
        float u = fmodf(game.time * .83f + i * .133f, 1);
        float px = x - cam - u * 36 + sinf(i * 371) * u * 13, py = 226 - y - 78 * u - bump;
        DrawCircle(px, py, 3 + u * 12, Fade(u < .16f ? ORANGE : INK, (1 - u) * .74f * strength));
    }
}
static void repairShip(void)
{
    float t = game.scene;
    float x = mission()->exitX;
    int count = game.mode == POWERED ? 3 : game.mode == REPAIR ? (int)t : 0;
    ship(x, 3, -.17f * (1 - count / 3.f), count);
    Pilot p = game.hero;
    if (game.mode == REPAIR)
    {
        float u = t - count;
        p.x = x - 54;
        p.duck = true;
        part(count, x - 38 + (13 + 24 * count) * u, 25 + 23 * sinf(u * PI), 30, .8f, u * PI * 2);
    }
    morby(p, true);
}
static void drawCast(void)
{
    if (game.mode >= WRECK && game.mode <= POWERED)
    {
        repairShip();
        return;
    }
    if (game.stage == FLOODGATE)
        ship(mission()->exitX, 3, -.17f, 0);
    else
        model(game.stage == STARBASE   ? POD
              : game.stage == BONEYARD ? SMUGGLER
                                       : ROYAL,
              mission()->exitX, 24 + 2 * sinf(game.time * 4), -4, 1.25f, 1.25f, 0, .4f, 1.26f, false);
    for (int i = 0; i < CRATES; i++)
    {
        Crate c = game.crates[i];
        if (c.hp)
            model(BOX, c.x, c.y, 2, 1, 1, 0, .72f, 1.13f, false);
        else if (c.gear && !c.taken)
        {
            float height = c.y + 16 + sinf(game.time * 6) * 2;
            if (c.gear == RIG)
                model(WALKER, c.x, 0, 1, 1, 1, 0, .51f, 1.3f, false);
            else
                model(equipment[c.gear], c.x - (c.gear == KIT ? 0 : 11), height, 7,
                      1, 1, .07f, .25f, 1.45f, false);
        }
    }
    for (int i = 0; i < SHOTS; i++)
    {
        Shot s = game.shots[i];
        if (s.live && (s.kind == BOMB || s.kind == ROLL_BOMB))
            model(FRAG_GRENADE, s.x, s.y - 4, 24, 1, 1, -s.age * 14, .2f, 1.45f, false);
        if (s.live && s.kind == CHARGE)
            model(CHARGE_WHEEL, s.x, s.y, 20, 1, 1, -s.vx * s.age / 9, .23f, 1.3f, false);
        if (s.live && s.kind == FALLING_PACK)
            model(DEMO_PACK, s.x, s.y, 3, 1, 1, -.58f * s.age, .4f, 1.56f, false);
    }
    for (int i = 0; i < 3; i++)
    {
        Part c = game.parts[i];
        if (c.dropped && !c.taken)
            part(i, c.x, c.y + sinf(game.time * 5) * 3, 9, 1, .16f * sinf(game.time * 3));
    }
    for (int i = 0; i < mission()->count; i++)
        enemy(game.foes[i]);
    if (game.hero.shield <= 0 || (int)(game.time * 14) % 3)
        morby(game.hero, false);
}

static void bossSignals(Enemy e)
{
    int x = e.x - cam, y = FLOOR_Y - center(e) - bump;
    FollowUp f = game.follow;
    if (f.left && f.attack == CARPET)
    {
        for (int j = 0; j < f.left; j++)
        {
            int mark = f.target - cam - 68 * j;
            DrawRectangle(mark - 31, 222, 62, 3, Fade(AMBER, .85f - j * .2f));
            label("<", mark, 210, 1, AMBER, true);
        }
    }
    if (f.left && f.attack == AFTERSHOCK && f.delay < .78f)
    {
        label("HIGH BEAM", limit(x, 58, 462), y - 70, 1, AMBER, true);
        for (int j = x - 30; j > 0; j -= 11)
            DrawRectangle(j, FLOOR_Y - 33, 7, 2, Fade(RED, .86f));
    }
    if (e.open > 0)
    {
        int r = 9 + 2 * sinf(27 * game.time);
        DrawCircle(x, y, r + 4, Fade(ORANGE, .48f));
        DrawCircle(x, y, r, INK);
        DrawCircle(x, y, r - 2, ORANGE);
        DrawCircle(x, y, 4, CREAM);
        return;
    }
    if (e.fire > .85f)
        return;
    Attack attack = nextAttack(e);
    static const char *names[] = {"SLAM", "BURST", "HIGH BEAM", "CHARGE", "MORTARS", "CROSSFIRE", "SKY STRIKE",
                                  "SLAM + BEAM", "LASER SWEEP", "MORTAR RUN", "SKY + BURST"};
    int tx = limit(x, 58, 462);
    label(names[attack], tx, y - 70, 1, AMBER, true);
    DrawRectangle(tx - 26, y - 57, 52, 4, INK);
    DrawRectangle(tx - 25, y - 56, 50 * (1 - e.fire / .85f), 2, ORANGE);
    if (attack == STOMP || attack == SIGHT || attack == AFTERSHOCK)
    {
        int line = FLOOR_Y - (attack == SIGHT ? 33 : 10);
        for (int j = x - 30; j > 0; j -= 11)
            DrawRectangle(j, line, 7, 2, Fade(RED, .86f));
    }
    if (attack == SWEEP)
    {
        for (int j = 0; j < x - 35; j += 12)
        {
            DrawRectangle(j, FLOOR_Y - SWEEP_TOP, 7, 2, RED);
            DrawRectangle(j, FLOOR_Y - SWEEP_BOTTOM, 7, 2, RED);
        }
        label("DUCK", 256, 150, 1, AMBER, true);
    }
    if (attack == RUSH)
        for (int j = 0; j < 5; j++)
            label("<", x - 61 - 26 * j - (int)(game.time * 88) % 26, 206, 1, AMBER, true);
}

static void warning(Enemy e)
{
    int x = e.x - cam;
    if (e.type >= WARDEN)
    {
        bossSignals(e);
        return;
    }
    if (e.type == SENTINEL)
    {
        int y = FLOOR_Y - e.y - 28 - bump;
        if (e.open > 0)
            DrawCircle(x, y - 3, 7 + sinf(game.time * 24), AMBER);
        if (e.fire < .85f)
        {
            bool high = e.cycle % 4 == 2;
            const char *move = e.cycle % 2 ? (e.hp <= enemyHP(SENTINEL) / 2 ? "MOVE!" : "BURST")
                                          : high ? "CROUCH" : "JUMP";
            label(move, x, y - 48, 1, AMBER, true);
            if (!(e.cycle % 2))
                for (int j = x - 42; j > 0; j -= 11)
                    DrawRectangle(j, FLOOR_Y - (high ? 33 : 10), 7, 2, RED);
        }
        return;
    }
    if (e.type == PIN)
    {
        int y = FLOOR_Y - center(e) - bump;
        int gap = 23 + 3 * sinf(game.time * 10);
        for (int s = -1; s <= 1; s += 2)
        {
            label(s < 0 ? ">" : "<", x + s * gap, y - 5, 1, AMBER, true);
            DrawRectangle(x + s * 20 - 1, y - 19, 2, 8, AMBER);
        }
        DrawRectangle(x - 15, y - 25, 30, 5, INK);
        DrawRectangle(x - 14, y - 24, 28 * e.hp / enemyHP(PIN), 3, AMBER);
        return;
    }
    if (e.type == CARGO)
    {
        int y = FLOOR_Y - center(e) - bump;
        DrawCircle(x - 14, y - 8, 3, (int)(game.time * 7) % 2 ? RED : CREAM);
        return;
    }
    if (e.type == CARRIER)
    {
        int y = FLOOR_Y - e.y - bump;
        for (int s = -1; s <= 1; s += 2)
        {
            int rotor = x + 38 * s;
            for (int j = 0; j < 3; j++)
                DrawEllipse(rotor, y - 33 - j, 31 * fabsf(sinf(43 * game.time + j)), 1.4f, Fade(CREAM, .56f));
            for (int j = 0; j < 5; j++)
                DrawRectangle(rotor + j * 5 - 9, y + 18 + (int)(game.time * 130 + j * 37) % 30,
                              2, 9, Fade(WHITE, .4f));
        }
        DrawRectangle(x - 25, y + 21, 50, 5, INK);
        DrawRectangle(x - 24, y + 22, 48 * e.hp / enemyHP(CARRIER), 3, AMBER);
        return;
    }
    if (e.type == DREDGER)
    {
        smoke(e.x + 31, 78, .45f);
        if (e.open > 0)
        {
            DrawCircle(x + 10, 184 - bump, 11, Fade(ORANGE, .62f));
            DrawCircle(x + 10, 184 - bump, 5 + 2 * sinf(game.time * 32), CREAM);
        }
        if (e.fire < .85f)
        {
            int pattern = e.cycle % 3;
            label(pattern == 0 ? "SURGE" : pattern == 1 ? "BURST" : "HIGH BEAM", x - 14, 130, 1, AMBER, true);
            if (pattern == 1)
            {
                for (int s = -1; s <= 1; s++)
                {
                    float a = barrelAngle(&e) + s * .38f;
                    for (int j = 40; j < WIDTH; j += 12)
                        DrawRectangle(x - 24 - j * cosf(a), 190 - j * sinf(a) - bump, 4, 2, ORANGE);
                }
            }
            else
                for (int j = 0; j < x - 55; j += 12)
                    DrawRectangle(j, pattern ? 192 : 212, 7, 2, pattern ? RED : SKYBLUE);
        }
        return;
    }
    if (doorway(e.tactic) && e.open > 0)
        return;
    if (e.tactic == WINDOW && e.fire < .62f)
    {
        float dx = game.hero.x - e.x, dy = game.hero.y - e.y;
        for (int j = 1; j < 12; j++)
            DrawRectangle(x + dx * j / 12, 203 - e.y - bump - dy * j / 12,
                          3, 2, e.fire < .15f ? CREAM : ORANGE);
    }
    if (e.type == MARINE && e.y > 0)
    {
        if (e.tactic == REAR_DROP && e.y < FLOOR_Y)
            label("!", x, 72, 2, AMBER, true);
        int end = FLOOR_Y - e.y - 36 - bump;
        int start = e.tactic == FAST_ROPE ? 90 : 0;
        if (end > start)
        {
            DrawRectangle(x + 6, start, 3, end - start, INK);
            DrawRectangle(x + 7, start, 1, end - start, GRAY);
            DrawRectangle(x + 5, end - 5, 5, 5, AMBER);
        }
        return;
    }
    if (e.type == JETPACK)
    {
        int u = x - e.dir * 17, v = FLOOR_Y - e.y + 8 - bump;
        bool diving = e.fire <= 0;
        for (int i = 0; i < 5; i++)
            DrawCircle(u - e.dir * i * (diving ? 6 : 1), v + i * (diving ? 2 : 4),
                       6 - i + sinf(game.time * 80 + i), i < 2 ? CREAM : SKYBLUE);
        if (!diving && e.fire < .9f)
        {
            for (int j = 0; j < 5; j++)
                label(e.dir < 0 ? "<" : ">", x + e.dir * (46 + j * 27 + (int)(game.time * 85) % 27),
                      FLOOR_Y - 43, 1, AMBER, true);
            DrawLine(x, v, x + e.dir * 60, FLOOR_Y - 39, Fade(ORANGE, .85f));
        }
        return;
    }
    if (kneeling(e) && e.fire < 1.05f)
        for (int j = 1; j <= 13; j++)
            DrawRectangle(x + e.dir * (20 + 12 * j), FLOOR_Y - 12, 6, 2, e.fire < .22f ? CREAM : ORANGE);
    if (e.type == LASER && e.fire < .72f)
    {
        int y = FLOOR_Y - e.y + 8;
        if (e.fire > 0)
            for (int j = y; j < 221; j += 8)
                DrawRectangle(x - 1, j, 2, 4, RED);
        else
        {
            DrawRectangle(x - 8, y, 16, 226 - y, Fade(RED, .41f));
            DrawRectangle(x - 4, y, 8, 226 - y, ORANGE);
            DrawRectangle(x - 2, y, 4, 226 - y, CREAM);
            DrawCircle(x, 224, 8 + 4 * sinf(80 * game.time), Fade(AMBER, .78f));
        }
        DrawRectangle(x - 13, 223, 26, 3, RED);
    }
    if ((e.type == RIFLEMAN || e.type == NEST) && e.fire < .76f)
        DrawRectangle(e.dir < 0 ? 0 : x, FLOOR_Y - (e.type == NEST ? 33 : 31), e.dir < 0 ? x : WIDTH - x,
                      e.fire < .18f ? 2 : 1, Fade(RED, .78f));
    if (e.tactic == OUTFALL && e.fire < .85f)
        label("SURGE", x, 178, 1, SKYBLUE, true);
    if (e.type == ROLLER && e.fire < .85f)
        for (int j = 1; j <= 4; j++)
            label(e.dir < 0 ? "<" : ">", x + e.dir * (j * 18 + (int)(game.time * 66) % 18), 211, 1, AMBER, true);
    if (e.fire > 0 && e.fire < .42f && e.type != RELAY)
        label("!", x, 166 - e.y, 1, AMBER, true);
}

// Paint the outline of the entire stream first, so neighboring pulses blend
// into a single flame. Heat rises from the longer strip of burning ground.
static void jetFlame(Shot s, int layer)
{
    bool low = s.kind == FIRE_LINE;
    for (int j = 0; j < 9; j++)
    {
        float trail = j * (low ? .025f : .012f);
        if (trail > s.age)
            break;
        float u = (s.age - trail) / (low ? .66f : .31f);
        float flicker = sinf(game.time * 35 + 17 * u + 2.3f * j);
        int x = s.x - cam - s.vx * trail;
        int y = FLOOR_Y - s.y - bump + s.vy * trail;
        float r = low ? 7 : 4 + 7 * u + 2 * flicker;
        y -= low ? 1 : u * (4 + 4 * flicker);
        Color color = layer == 0 ? (Color){196, 44, 14, 255} : layer == 1 ? ORANGE : u > .64f ? AMBER : CREAM;
        float radius = r * (1 - .28f * layer);
        DrawCircle(x, y, radius, color);
        float h = (low ? 20 : r * 1.4f) * (1 + flicker * .45f) * (1 - .31f * layer);
        DrawTriangle((Vector2){x - radius, y}, (Vector2){x + radius, y},
                     (Vector2){x + flicker * 7, y - h}, color);
        if (!layer && flicker > .48f)
            DrawRectangle(x + 6, y - h - 3, 2, 2, AMBER);
    }
}

static void ordnance(Shot s)
{
    int x = s.x - cam, y = FLOOR_Y - s.y - bump;
    if (s.kind == SHELL)
    {
        int mark = x + s.vx * (1 - s.age);
        DrawRectangle(mark - 34, 222, 68, 3, Fade(RED, .7f));
        label("!", mark, 210, 1, CREAM, true);
    }
    if (s.kind == COLUMN)
    {
        if (s.age < 1)
        {
            for (int i = -1; i <= 1; i += 2)
                DrawRectangle(x + i * 25, 0, 1, 225, RED);
            DrawRectangle(x - 25, 222, 51, 4, ORANGE);
            label("MOVE", x, 145, 1, AMBER, true);
        }
        else
        {
            DrawRectangle(x - 26, 0, 52, 225, Fade(RED, .66f));
            DrawRectangle(x - 16, 0, 32, 225, ORANGE);
            DrawRectangle(x - 9, 0, 18, 225, CREAM);
        }
    }
    else if (s.kind == SWEEP_BEAM)
    {
        DrawRectangle(0, y - 10, x, 20, Fade(RED, .26f));
        DrawRectangle(0, y - 4, x, 9, RED);
        DrawRectangle(0, y - 2, x, 5, ORANGE);
        DrawRectangle(0, y - 1, x, 2, WHITE);
        for (int j = 0; j < x; j += 23)
            DrawRectangle(j, y + sinf(game.time * 48 + j) * 7, 9, 1, AMBER);
        DrawCircle(x, y, 13, MAROON);
        DrawCircle(x, y, 10, ORANGE);
        DrawCircle(x, y, 6, CREAM);
    }
    else if (s.kind == BOMB || s.kind == ROLL_BOMB)
    {
        // Trace the previous positions of the spinning fuse analytically.
        for (int i = 1; i < 10 && i * .021f < s.age; i++)
        {
            float t = i * .021f;
            int sx = x - t * s.vx, sy = s.kind == ROLL_BOMB ? y : y + t * (s.vy + 230 * t);
            DrawCircle(sx, sy, 2 + i * .35f, Fade(INK, .59f - i * .06f));
            if (i % 2 == 0)
                DrawRectangle(sx, sy, 2, 2, AMBER);
        }
        int fx = x + 7 * sinf(14 * s.age), fy = y - 7 * cosf(14 * s.age);
        DrawCircle(fx, fy, 4, Fade(ORANGE, .62f));
        DrawCircle(fx, fy, 2, CREAM);
    }
    else if (s.kind == ROCKET || s.kind == SEEKER)
    {
        bool guided = s.kind == SEEKER;
        float size = guided ? .65f : 1;
        float k = size / hypotf(s.vx, s.vy);
        Vector2 nose = {x, y}, tail = {x - s.vx * k * 15, y + s.vy * k * 15};
        Vector2 plume = {x - s.vx * k * 30, y + s.vy * k * 30};
        for (int j = 3; j < 8 && s.age > j * .018f; j++)
            DrawCircle(x - s.vx * j * .019f, y + s.vy * j * .019f - j, (j + 1) * size,
                       Fade(GRAY, .72f - j * .09f));
        DrawLineEx(tail, plume, 6 * size, guided ? SKYBLUE : ORANGE);
        DrawLineEx(tail, plume, 3 * size, CREAM);
        DrawLineEx(nose, tail, 9 * size, INK);
        DrawLineEx(nose, tail, 5 * size, LIGHTGRAY);
        DrawLineEx((Vector2){tail.x + s.vy * k * 5, tail.y + s.vx * k * 5},
                   (Vector2){tail.x - s.vy * k * 5, tail.y - s.vx * k * 5}, 4 * size, DARKGRAY);
        DrawCircleV(nose, 4 * size, guided ? MINT : RED);
        DrawCircleV(tail, 4 * size, AMBER);
        if (guided && s.target >= 0)
        {
            Enemy e = game.foes[s.target];
            DrawCircleLines(e.x - cam, FLOOR_Y - center(e) - bump, 15, MINT);
        }
    }
    else if (s.kind == CHARGE)
    {
        DrawCircle(x, y, 4, (int)(s.age * 13) % 2 ? CREAM : RED);
        DrawCircleLines(x, y, 10, ORANGE);
        DrawRectangle(x + (s.vx < 0 ? 9 : -25), y + 6, 16, 2, AMBER);
    }
    else if (s.kind == FALLING_PACK)
        DrawRectangle(x - 21, 221, 42, 3, AMBER);
    else if (s.kind == SURGE)
    {
        // A curling, foaming front. The trailing spray is harmless.
        int dir = s.vx < 0 ? 1 : -1;
        for (int j = -11; j < 68; j++)
        {
            float u = fmaxf(0, j / 68.f);
            int h = 4 + 19 * (1 - u) + 2 * sinf(j * .31f + 32 * s.age);
            int px = x + j * dir, py = 225 - h - bump;
            DrawRectangle(px, py, 1, h, (Color){24, 93, 154, 255});
            DrawRectangle(px, py, 1, h * .61f, SKYBLUE);
            DrawRectangle(px, py, 1, 3, WHITE);
            if (j % 4 == 0)
            {
                DrawCircle(px, py, 3, Fade(WHITE, .83f));
                DrawRectangle(px + dir * 4, py - 7 - 5 * sinf(j + s.age * 27), 2, 3, WHITE);
            }
        }
        DrawCircle(x - dir * 11, 205 - bump, 6, CREAM);
    }
    else if (s.kind == SHOCK)
    {
        for (int j = 0; j < 6; j++)
        {
            int u = x - (s.vx < 0 ? -1 : 1) * 5 * j;
            int h = 21 - j * 3 + 2 * sinf(s.age * 84 + j);
            DrawRectangle(u - 3, 225 - h, 6, h, RED);
            DrawRectangle(u - 2, 227 - h, 4, h - 2, j < 2 ? CREAM : ORANGE);
        }
    }
    else if (s.kind == BEAM)
    {
        int left = s.vx < 0 ? x : x - 22;
        DrawRectangle(left - 2, y - 3, 26, 7, MAROON);
        DrawRectangle(left, y - 2, 22, 5, RED);
        DrawRectangle(left, y - 1, 22, 2, CREAM);
    }
    else if (hostile(s.kind))
    {
        DrawCircle(x, y, 7, Fade(ORANGE, .5f));
        DrawCircle(x, y, 5, MAROON);
        DrawCircle(x, y, 4, ORANGE);
        DrawCircle(x, y, 2, CREAM);
    }
    else
    {
        Color glow = s.kind == ARC_ROUND ? SKYBLUE : s.kind == SLUG ? PINK :
                     s.kind == PULSE ? MINT : s.kind == PELLET ? ORANGE : AMBER;
        float tail = fminf(s.age, s.kind == PELLET ? .014f : s.kind == SLUG ? .085f : .036f);
        Vector2 start = {x - s.vx * tail, y + s.vy * tail}, end = {x, y};
        DrawLineEx(start, end, s.kind == SLUG ? 6 : 3, glow);
        DrawLineEx(start, end, s.kind == SLUG ? 2 : 1, WHITE);
        if (s.kind == ARC_ROUND)
            DrawCircleLines(x, y, 6, MINT);
    }
}

static void weaponEffects(void)
{
    Pilot p = game.hero;
    if (game.hint == GRENADE_HINT && game.bombs && p.dir > 0 && !p.y)
    {
        float height = 36;
        float time = (155 + sqrtf(155 * 155 + 920 * height)) / 460;
        float reach = grenadeRange();
        for (int i = 1; i < 15; i++)
        {
            float f = i / 15.f, t = f * time;
            int x = p.x - cam + 12 + f * (p.duck ? 218 : reach - 12);
            int y = p.duck ? FLOOR_Y - 7 : FLOOR_Y - height - 155 * t + 230 * t * t;
            DrawCircle(x, y, 2, INK);
            DrawCircle(x, y, 1, i == (int)(game.time * 19) % 15 ? WHITE : AMBER);
        }
    }
    for (int i = 0; i < 3; i++)
    {
        Arc a = game.arcs[i];
        if (a.life <= 0)
            continue;
        Vector2 last = {a.a.x - cam, FLOOR_Y - a.a.y};
        for (int j = 1; j <= 12; j++)
        {
            Vector2 to = {a.a.x - cam + (a.b.x - a.a.x) * j / 12,
                          FLOOR_Y - a.a.y - (a.b.y - a.a.y) * j / 12};
            if (j != 12)
                to.y += 7 * sinf(j * 38.7f + (int)(game.time * 28));
            DrawLineEx(last, to, 4, BLUE);
            DrawLineEx(last, to, 2, MINT);
            last = to;
        }
    }
    if (game.blastTime > 0)
    {
        float u = 1 - game.blastTime / .31f, r = 106 * sqrtf(u);
        Vector2 pos = {game.blastX - cam, FLOOR_Y - game.blastY};
        DrawRing(pos, r * (.77f + u * .22f), r, 0, 360, 28, Fade(AMBER, (1 - u) * .78f));
        if (u < .32f)
            DrawCircleV(pos, r, Fade(CREAM, 1 - u * 3));
    }
    if (p.slide > 0)
    {
        int x = p.x - cam;
        for (int j = 0; j < 5; j++)
        {
            int u = x - p.dir * (10 + (int)(game.time * 190 + j * 13) % 38);
            DrawRectangle(u, FLOOR_Y - j * 2, 8, 1, j % 2 ? AMBER : CREAM);
        }
    }
    if (p.slash > 0)
    {
        Vector2 pos = {p.x - cam, FLOOR_Y - p.y - (p.duck ? 12 : 23)};
        float sweep = (p.slash / .17f - .5f) * (p.combo == 1 ? -72 : 72);
        float a = (p.dir < 0 ? 180 : 0) + p.dir * sweep;
        if (p.combo == 3)
            DrawLineEx(pos, (Vector2){pos.x + p.dir * 43, pos.y - 2}, 4, Fade(CREAM, p.slash * 6));
        else
        {
            DrawRing(pos, 27, 38, a - 42, a + 42, 12, Fade(MINT, p.slash * 4));
            DrawRing(pos, 36, 39, a - 42, a + 42, 12, WHITE);
        }
    }
}
static void effects(void)
{
    float t = game.scene;
    float lava = lavaHeight();
    if (lava > 0)
        for (int x = 0; x < GATE_FRAME; x += 4)
        {
            int y = FLOOR_Y + 4 - lava - 3 * sinf(x * .1f + 8 * game.time) - bump;
            DrawRectangle(x, y, 4, lava + 1, Fade(ORANGE, .32f));
            DrawRectangle(x, y, 4, 2, Fade(AMBER, .6f));
        }
    if (game.stage == FLOODGATE && game.mode != POWERED && cam > mission()->exitX - 570)
        smoke(mission()->exitX - 25, 37, game.mode == REPAIR ? 1 - t / 3 : 1);
    if (game.mode == PLAY || game.mode == PRACTICE)
    {
        if (game.stage == INFERNO)
            for (int i = 0; i < VENTS; i++)
            {
                int x = ventX(i) - cam;
                if (x < -24 || x > 536)
                    continue;
                float phase = ventTime(i);
                DrawRectangle(x - 18, 224, 36, 6, INK);
                for (int j = -3; j <= 3; j++)
                    DrawRectangle(x + 5 * j - 1, 225, 3, 4, phase > 2 ? AMBER : MAROON);
                if (phase > 2)
                    for (int j = 0; j < 20; j++)
                    {
                        float u = fmodf(t * 2.7f + j * .173f, 1);
                        int height = phase < 3 ? 14 : 49;
                        DrawCircle(x + 13 * sinf(j * 31), 224 - height * u,
                                   (phase < 3 ? 2 : 7) * (1 - u * .68f),
                                   Fade(j % 2 ? ORANGE : CREAM, 1 - u * .65f));
                    }
                if (phase > 2 && phase < 3)
                    label("!", x, 171, 2, AMBER, true);
            }
        if (game.stage == STARBASE && game.relays < 2 && boss()->x - cam < 565)
            DrawCircleLines(boss()->x - cam, 181, 64, MINT);
        for (int i = 0; i < CRATES; i++)
        {
            Crate c = game.crates[i];
            if (!c.gear || c.taken || c.x < cam - 28 || c.x > cam + 540)
                continue;
            if (c.hp)
                label(c.gear == KIT ? "+" : "W", c.x - cam, 205 - c.y, 2, c.gear == KIT ? MINT : AMBER, true);
            else
            {
                int y = c.gear == RIG ? 151 : 179;
                if (c.gear != KIT || fabsf(game.hero.x - c.x) > 46)
                    label(gearNames[c.gear], limit(c.x - cam, 51, 461), y - c.y, 1, c.gear == KIT ? MINT : AMBER, true);
                DrawEllipse(c.x - cam, 225 - c.y, 22, 3, Fade(MINT, .33f + .18f * sinf(8 * t)));
            }
        }
        for (int i = 0; i < 3; i++)
        {
            Part c = game.parts[i];
            if (c.dropped && !c.taken)
                // Leave room for the grenade button at the right edge.
                label(partNames[i], c.x - cam, touch && c.x - cam > 418 && c.y < 60 ? 130 : 196 - c.y, 1, MINT, true);
        }
        for (int i = 0; i < mission()->count; i++)
        {
            Enemy e = game.foes[i];
            if (e.hp <= 0 || e.x < cam - 15 || e.x > cam + 527 || (doorway(e.tactic) && e.open > 0))
                continue;
            warning(e);
            if ((e.part && e.type != WARDEN && e.type != DREDGER) || e.type == RELAY)
                label(e.part ? "PART" : "RELAY", e.x - cam, 151 - e.y, 1, MINT, true);
            if (buried(e))
            {
                for (int j = 0; j < 21; j++)
                {
                    float u = fmodf(game.time * 2 + j * .37f, 1);
                    DrawCircle(e.x - cam + 18 * sinf(j * 23) - e.dir * 25 * u, 224 - 9 * sinf(PI * u),
                               4 - u * 3, Fade(j % 2 ? BROWN : AMBER, 1 - u));
                }
            }
        }
        weaponEffects();
        for (int layer = 0; layer < 3; layer++)
            for (int i = 0; i < SHOTS; i++)
                if (game.shots[i].live && (game.shots[i].kind == FLAME || game.shots[i].kind == FIRE_LINE))
                    jetFlame(game.shots[i], layer);
        for (int i = 0; i < SHOTS; i++)
            if (game.shots[i].live && game.shots[i].kind != FLAME && game.shots[i].kind != FIRE_LINE)
                ordnance(game.shots[i]);
        if (game.hero.recoil > .024f)
        {
            Pose a = pose(game.hero);
            Vector2 start = {a.tipX - cam, 226 - a.tipY - bump},
                    end = {start.x + 16 * game.hero.dir * a.dx * a.kick, start.y - 16 * a.dy * a.kick};
            Color flash = game.gear == STANDARD ? MINT : game.gear == ARC_GUN ? SKYBLUE :
                          game.gear == RAIL ? PINK : AMBER;
            float radius = game.gear == SCATTER || game.gear == RIG ? 16 : 11;
            DrawCircleV(start, radius * a.kick, Fade(flash, .5f));
            DrawLineEx(start, end, radius * .65f * a.kick, flash);
            DrawLineEx(start, end, 4 * a.kick, WHITE);
        }
    }
    for (int i = 0; i < PARTICLES; i++)
    {
        Particle f = game.particles[i];
        if (f.age >= f.life)
            continue;
        int x = f.x - cam, y = 223 - f.y - bump;
        if (y > 233)
            continue;
        float u = f.age / f.life;
        if (f.kind == FIRE)
        {
            float r = 3 + sinf(u * PI) * 9;
            DrawCircle(x, y, r, u > .55f ? Fade(INK, .7f) : u > .3f ? BROWN : ORANGE);
            if (u < .5f)
                DrawCircle(x, y, r * .68f, u < .28f ? CREAM : AMBER);
        }
        else
            DrawRectangle(x, y, 3, 2, f.kind == CHIP ? DARKBROWN : u < .4f ? CREAM : ORANGE);
    }
}
void drawScene(void)
{
    if (game.mode == BRIEFING || game.mode == INTRO || game.mode == LAUNCH || game.mode == CLEARED ||
        game.mode == ESCAPED)
    {
        drawMovie();
        return;
    }
    cam = roundf(game.cam);
    bump = settings.screenShake ? roundf(game.shake * sinf(game.time * 132)) : 0;
    if (game.mode >= WRECK && game.mode <= POWERED)
        cam = mission()->exitX - 308;
    Vector2 shade = {game.hero.x - cam, fmaxf(0, 1 - game.hero.y / 110)};
    SetShaderValue(paint.shader, shadow, &shade, SHADER_UNIFORM_VEC2);
    BeginTextureMode(actors);
    ClearBackground(BLANK);
    beginModels();
    drawCast();
    endModels();
    EndTextureMode();
    beginPicture(INK);
    terrain();
    Rectangle src = {0, 0, WIDTH, -HEIGHT};
    // One-pixel silhouette around the transparent cast layer.
    for (int s = -1; s <= 1; s += 2)
    {
        DrawTextureRec(actors.texture, src, (Vector2){s, 0}, INK);
        DrawTextureRec(actors.texture, src, (Vector2){0, s}, INK);
    }
    DrawTextureRec(actors.texture, src, (Vector2){0}, WHITE);
    effects();
    // Show the actual barrel direction, including any aim correction.
    Pilot p = game.hero;
    if (touch && (game.mode == PLAY || game.mode == PRACTICE) && p.slide <= 0 &&
        p.slash <= 0 && p.throwing <= 0 && (p.aim || p.fire > 0 || p.walk))
    {
        Pose a = pose(p);
        Vector2 at = {roundf(a.tipX - cam + 23 * p.dir * a.dx), roundf(FLOOR_Y - a.tipY - bump - 23 * a.dy)};
        DrawRing(at, 2, 6, 0, 360, 20, Fade(INK, .85f));
        DrawRing(at, 3, 5, 0, 360, 20, MINT);
    }
    endPicture(false, 0, HEIGHT);
}
