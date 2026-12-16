#include "floodgate.h"
#include <stdint.h>
#include <string.h>

// rlgl is part of the bundled Raylib library. Mirrored meshes reverse winding.
void rlDisableBackfaceCulling(void);
void rlEnableBackfaceCulling(void);

typedef enum
{
    SCOUT,
    CREST,
    TAIL,
    THIGH,
    GREAVE,
    BOOT,
    ARM,
    PAULDRON,
    ARC,
    RAIDER,
    SHIN,
    BOLT,
    FLIER,
    GUARDIAN,
    CLAW,
    ROAD0,
    ROAD1,
    ROAD2,
    BOX,
    CELL,
    POST,
    FERN,
    SKIFF,
    GYRO,
    DRIVE,
    MESH_COUNT
} ModelId;
static Mesh cast[MESH_COUNT];
static Texture2D marsh, lock;
static RenderTexture2D actors, canvas;
static Material paint;
static int origin, scale, rotation, effect, shadow;
static float cam, bump;
static unsigned char *font;
#ifdef PLATFORM_WEB
#define VERT "#version 100\n"
#define FRAG "#version 100\nprecision highp float;\n"
#else
#define VERT "#version 330\n#define attribute in\n#define varying out\n"
#define FRAG "#version 330\n#define varying in\nout vec4 pixel;\n#define gl_FragColor pixel\n"
#endif
static const char *vertex =
    VERT "attribute vec3 vertexPosition,vertexNormal; attribute vec4 vertexColor;"
         "uniform vec3 origin, scale; uniform vec2 rot;"
         "varying vec3 rgb, normal, local, world;"
         "void main(){"
         "mat2 r=mat2(rot.x,rot.y,-rot.y,rot.x);vec3 q=vertexPosition;"
         "local=q;q.xy=r*q.xy;q=q*scale+origin;world=q;"
         "normal=vec3(r*vertexNormal.xy,vertexNormal.z)*sign(scale);rgb=vertexColor.rgb;"
         "gl_Position=vec4(q.x/256.-1.,(q.y+.18*q.z-82.)/144.,(q.y*.18-q.z)/256.,1.);}";
static const char *fragment =
    FRAG "varying vec3 rgb,normal,local,world;uniform vec3 effect;uniform vec2 shadow;"
         "float grain(vec2 p){vec3 v=fract(p.xyx*vec3(.1031,.103,.0973));"
         "v+=dot(v,v.yzx+33.33);return fract((v.x+v.y)*v.z);}"
         "void main(){vec3 n=normalize(normal);float key=dot(n,vec3(-.44,.78,.44));"
         "float wear=grain(floor(local.xy+local.z*.23));float dirt=grain(floor(local.xy*.27));"
         "float light=.54+floor(max(0.,key)*5.)*.155;"
         "light+=effect.x*((wear-.5)*.49+(dirt-.5)*.25);"
         "vec3 col=rgb*light*vec3(1.09,1.,.88)+vec3(.01,.025,.028);"
         "col+=vec3(.42,.34,.19)*smoothstep(.76,1.,dot(n,vec3(.64,.74,-.2)));"
         "if(rgb.b>.9&&rgb.g>.8 || rgb.r>.94 && rgb.g<.8)col=max(col,rgb*.96);"
         "col*=effect.y;"
         "if(world.z<19.&&abs(world.y)<3.){float d=length(vec2((world.x-shadow.x)*.5,world.z));"
         "col*=1.-.6*(1.-smoothstep(5.,13.,d))*shadow.y;}"
         "gl_FragColor=vec4(mix(col,vec3(1.,.96,.79),effect.z),1.);}";

// Blender export: uint16 vertex and index counts followed by 12-byte
// vertices (signed sixteenth-pixel XYZ, signed normals, RGB) and uint16 indices.
static void loadCast(void)
{
    int size = 0;
    unsigned char *data = LoadFileData("assets/cast.bin", &size);
    int pos = 0;
    for (int k = 0; k < MESH_COUNT; k++)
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
    loadCast();
    int bytes = 0;
    font = LoadFileData("assets/font.bin", &bytes);
    if (bytes != 128 * 7)
        TraceLog(LOG_FATAL, "Missing arcade font");
    marsh = LoadTexture("assets/marsh.png");
    lock = LoadTexture("assets/lock.png");
    actors = LoadRenderTexture(WIDTH, HEIGHT);
    canvas = LoadRenderTexture(WIDTH, HEIGHT);
    paint = LoadMaterialDefault();
    paint.shader = LoadShaderFromMemory(vertex, fragment);
    origin = GetShaderLocation(paint.shader, "origin");
    scale = GetShaderLocation(paint.shader, "scale");
    rotation = GetShaderLocation(paint.shader, "rot");
    effect = GetShaderLocation(paint.shader, "effect");
    shadow = GetShaderLocation(paint.shader, "shadow");
}
void unloadScene(void)
{
    for (int i = 0; i < MESH_COUNT; i++)
        UnloadMesh(cast[i]);
    UnloadMaterial(paint);
    UnloadFileData(font);
    UnloadTexture(marsh);
    UnloadTexture(lock);
    UnloadRenderTexture(actors);
    UnloadRenderTexture(canvas);
}
static void model(ModelId id, float x, float y, float z, float sx, float sy, float angle, float wear,
                  float brightness, bool hit)
{
    if (x - cam < -85 || x - cam > 597)
        return;
    Vector3 pos = {roundf(x - cam), y + bump, z}, ratio = {sx, sy, 1}, light = {wear, brightness, hit};
    Vector2 r = {cosf(angle), sinf(angle)};
    SetShaderValue(paint.shader, origin, &pos, SHADER_UNIFORM_VEC3);
    SetShaderValue(paint.shader, scale, &ratio, SHADER_UNIFORM_VEC3);
    SetShaderValue(paint.shader, rotation, &r, SHADER_UNIFORM_VEC2);
    SetShaderValue(paint.shader, effect, &light, SHADER_UNIFORM_VEC3);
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
    float t = game.time;
    for (int s = -1; s <= 1; s += 2)
    {
        float step = p.y > 0 ? s * .77f : p.walk ? a.stride * s : s * .64f, foot = step * 14;
        float rise = p.y > 0 ? (s > 0 ? 8 : 4) : p.walk ? fmaxf(0, cosf(t * 16) * s) * 8 : 0;
        float knee = foot * .48f + 5 + rise * .6f + (p.duck ? 5 : 0),
              bend = (a.hip + rise + 3) * .5f + step * 4;
        float z = 5 - s * 3, light = s > 0 ? .76f : 1;
        linkJoint(p, THIGH, 0, a.hip, knee, bend, z, light);
        linkJoint(p, GREAVE, knee, bend, foot, rise + 3, z, light);
        limb(p, BOOT, foot, rise, z, step < 0 ? -.18f : 0, light, 1);
    }
    float lean = (p.walk ? 2 : 0) - a.kick * 1.7f - p.aim * 2;
    limb(p, SCOUT, 0, a.hip, 7, -lean * .065f, 1, 1);
    limb(p, TAIL, lean - 2, a.hip + 16, 4, .09f * sinf(t * 16) + (p.walk ? -.1f : .28f), 1, 1);
    limb(p, CREST, lean + 4, a.hip + 16, 8, p.aim * .48f - .07f, 1, 1);
    for (int s = -1; s <= 1; s += 2)
    {
        float reach = s == 1 ? 5 : 18;
        float handX = repairing ? 17 + 2 * sinf(21 * t) : a.x + reach * a.dx + 4 * a.dy;
        float handY = repairing ? 22 + s * 3 * cosf(21 * t) : a.y + reach * a.dy - 4 * a.dx;
        float shoulder = lean + 1 - s * 4, elbow = (shoulder + handX) * .5f - 3 * s,
              low = fminf(a.hip + 7, handY - 2);
        int z = s == 1 ? 16 : 6;
        linkJoint(p, ARM, shoulder, a.hip + 11, elbow, low, z, 1);
        linkJoint(p, ARM, elbow, low, handX, handY, z + 1, 1);
    }
    limb(p, PAULDRON, lean - 3, a.hip + 11, 17, -.23f, 1, 1);
    if (!repairing)
        limb(p, ARC, a.x, a.y, 18, p.aim, 1 + a.kick * .35f, 1);
}
static void enemy(Enemy e)
{
    float t = game.time, x = e.x;
    bool hit = e.flash > 0;
    if (e.hp <= 0)
    {
        if (e.fall > 0)
            model(RAIDER, x, 5, 1, e.dir, .56f, -1.37f * (1 - e.fall * 2), .4f, .74f, false);
    }
    else if (e.type == DRONE)
        model(FLIER, x, e.y + sinf(t * 3) * 3, 0, 1, 1, sinf(t * 4) * .15f, .42f, 1.13f, hit);
    else if (e.type == WARDEN)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            model(CLAW, x + 17 * s, 36, -8, s, 1, .03f * sinf(t * 6), .5f, 1.13f, hit);
            model(CLAW, x + 9 * s, 34, 11, s, .95f, -.06f * sinf(t * 6), .5f, 1.13f, hit);
        }
        model(GUARDIAN, x, 46 + sinf(t * 4) * 2, 0, 1, 1, 0, .44f, 1.13f, hit);
    }
    else
    {
        float pace = e.walk ? sinf(t * 16) : 0, bounce = e.walk ? fabsf(pace) * 2 : sinf(t * 4) * .68f;
        for (int s = -1; s <= 1; s += 2)
            model(SHIN, x + e.dir * s * 4, (15 + fmaxf(0, s * pace * 4)) * .95f, 3 + s * 4, e.dir * .95f,
                  .95f, s * (.16f + pace * .72f), .22f, s < 0 ? .7f : 1.13f, hit);
        model(RAIDER, x, bounce, 3, e.dir * .95f, .95f, 0, .22f, 1.13f, hit);
        model(BOLT, x + e.dir * (e.recoil > 0 ? -4 : -1), (22 + bounce) * .95f, 12, e.dir * .95f, .95f, 0,
              .22f, 1.13f, hit);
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

static void terrain(void)
{
    int dx = roundf(cam * .072f);
    DrawTexture(marsh, -dx, -64, WHITE);
    float fade = limit((cam - 720) / 410, 0, 1);
    if (fade > 0)
        DrawTexture(lock, 75 - dx, -66, Fade(WHITE, fade));
    DrawRectangle(0, 0, WIDTH, HEIGHT, (Color){28, 50, 38, 38});
    for (int i = 0; i < 6; i++)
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
        DrawRectangle(fmodf(i * 127 + sinf(game.time + i) * 4 - cam * .4f + 2048, 520),
                      fmodf(i * 67 + game.time * (6 + i % 9), 220), i % 3 ? 1 : 2, 1,
                      (Color){255, 236, 146, 188});
    beginModels();
    for (int i = (int)cam / 96; i < cam / 96 + 6; i++)
        model(ROAD0 + i % 3, i * 96 + 48, 0, 0, 1, 1, 0, 1.15f, .88f, false);
    for (int i = 0; i < 26; i++)
    {
        float x = i * 93 + cam * .18f;
        if (i % 4 == 0)
            model(POST, x + 23, 4, -42, 1, .85f + .3f * cosf(i), 0, 1, .68f, false);
        model(FERN, x - 11, 4, -30, 1 + i % 3 * .42f, .56f + i % 5 * .21f, 0, .7f, .74f, false);
        model(FERN, x + 20, 4, -24, -1, .49f + i % 4 * .25f, 0, .7f, .84f, false);
    }
    endModels();
}

void label(const char *text, int x, int y, int size, Color color, bool center)
{
    if (center)
        x -= ((int)strlen(text) * 6 - 1) * size / 2;
    for (; *text; text++, x += 6 * size)
    {
        static const unsigned char percent[] = {25, 26, 2, 4, 8, 11, 19};
        const unsigned char *glyph = *text == '%' ? percent : font + (*text & 127) * 7;
        for (int border = 1; border >= 0; border--)
            for (int row = 0; row < 7; row++)
            {
                Color shade = border ? INK : color;
                if (!border && size > 1 && row > 3 && color.g == 187)
                    shade = (Color){255, 132, 32, 255};
                for (int col = 0; col < 5; col++)
                {
                    if (!(glyph[row] & (16 >> col)))
                        continue;
                    int first = col;
                    while (col < 4 && (glyph[row] & (8 >> col)))
                        col++;
                    DrawRectangle(x + first * size - border, y + row * size - border,
                                  (col - first + 1) * size + 2 * border + (size > 1),
                                  size + 3 * border + (size > 1), shade);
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
static void trail(int x, int y)
{
    int size = 24 + sinf(game.time * 74) * 6;
    DrawTriangle((Vector2){x, y - 6}, (Vector2){x - size * 2, y + 7}, (Vector2){x, y + 6},
                 Fade(SKYBLUE, .8f));
    DrawTriangle((Vector2){x, y - 4}, (Vector2){x - size, y + 4}, (Vector2){x, y + 4}, CREAM);
}
static void orbit(void)
{
    DrawRectangleGradientV(0, 0, 512, 288, (Color){5, 12, 29, 255}, (Color){42, 61, 97, 255});
    for (int i = 0; i < 200; i++)
    {
        int x = fmodf(4096 + i * 197 - game.scene * (13 + i % 36), 512);
        DrawRectangle(x, i * 131 % 288, i % 6 == 0 ? 2 : 1, 1,
                      Fade(CREAM, .63f + .34f * sinf(i + game.time * 3)));
    }
    DrawCircle(132, 843, 657, (Color){56, 108, 140, 255});
    DrawCircle(132, 843, 651, MINT);
    DrawCircle(132, 843, 648, (Color){51, 139, 145, 255});
    DrawCircle(132, 843, 638, (Color){20, 66, 85, 255});
}
static void castStory(void)
{
    float t = game.scene;
    if (game.mode == INTRO)
    {
        float u = limit(t / 3, 0, 1), x = cam + 50 + 292 * u, y = 133 * (1 - u * u) + 4;
        ship(x, y, -.17f - .16f * sinf(u * PI), t < 3 ? 3 : 0);
        if (t > 2.65f)
        {
            float flight = limit((t - 2.65f) / 1.55f, 0, 1);
            Pilot p = game.hero;
            p.x = cam + 312 - 191 * flight;
            p.y = 43 * (1 - flight) + 80 * sinf(flight * PI);
            p.duck = t > 4.15f && t < 5;
            morby(p, true);
        }
        if (t >= 3)
            for (int i = 0; i < 3; i++)
            {
                float arc = limit((t - 3) / 1.35f, 0, 1), leave = limit((t - 5.8f - .18f * i) / 2.4f, 0, 1);
                float px = cam + 342 + (i - 1) * 70 * arc - 495 * leave * leave;
                float py = 24 - 9 * arc + 89 * sinf(arc * PI) + leave * (91 + 25 * i);
                part(i, px, py, 29, 1, arc < 1 ? arc * PI * 2 : 0);
                float descend = limit((t - 4) / 1.8f, 0, 1);
                model(FLIER, px, py + 23 + 210 * (1 - descend), 32, 1, 1, 0, .4f, 1, false);
            }
    }
    else if (game.mode == LAUNCH)
    {
        if (t < 2.6f)
            ship(1988 + fmaxf(0, t - 1) * 130, t * t * 34, .12f * t, 3);
        else
            ship(cam - 58 + (t - 2.6f) * 225, 95 + 15 * (t - 2.6f), .14f, 3);
    }
    else
    {
        int count = game.mode == POWERED ? 3 : game.mode == REPAIR ? (int)t : 0;
        ship(1988, 3, -.17f * (1 - count / 3.f), count);
        Pilot p = game.hero;
        if (game.mode == REPAIR)
        {
            float u = t - count;
            p.x = 1934;
            p.duck = true;
            part(count, 1950 + (13 + 24 * count) * u, 25 + 23 * sinf(u * PI), 30, .8f, u * PI * 2);
        }
        morby(p, true);
    }
}
static void drawCast(void)
{
    if (game.mode == INTRO || (game.mode >= WRECK && game.mode <= LAUNCH))
    {
        castStory();
        return;
    }
    if (game.mode == ESCAPED)
        return;
    ship(1988, 3, -.17f, 0);
    for (int i = 0; i < CRATES; i++)
        if (game.crates[i].hp)
            model(BOX, game.crates[i].x, 0, 2, 1, 1, 0, .72f, 1.13f, false);
    for (int i = 0; i < 3; i++)
    {
        Part c = game.parts[i];
        if (c.dropped && !c.taken)
            part(i, c.x, c.y + sinf(game.time * 5) * 3, 9, 1, .16f * sinf(game.time * 3));
    }
    for (int i = 0; i < FOES; i++)
        enemy(game.foes[i]);
    if (game.hero.shield <= 0 || (int)(game.time * 14) % 3)
        morby(game.hero, false);
}
static void effects(void)
{
    float t = game.scene;
    if (game.mode == INTRO)
    {
        float u = limit(t / 3, 0, 1);
        smoke(cam + 12 + 292 * u, 133 * (1 - u * u) + 39, 1);
        if (t >= 3 && t < 3.19f)
            DrawRectangle(0, 0, 512, 288, Fade(CREAM, 1 - (t - 3) / .19f));
    }
    else if (game.mode == LAUNCH)
    {
        if (t < 2.6f)
            trail(1988 - cam - 46 + fmaxf(0, t - 1) * 130, 203 - t * t * 34 + 6 * t);
        else
            trail(-104 + (t - 2.6f) * 225, 115 - 15 * (t - 2.6f));
    }
    else if (game.mode != POWERED && game.mode != ESCAPED && cam > 1410)
        smoke(1963, 37, game.mode == REPAIR ? 1 - t / 3 : 1);
    if (game.mode == PLAY || game.mode == PRACTICE)
    {
        for (int i = 0; i < 3; i++)
        {
            Part c = game.parts[i];
            if (c.dropped && !c.taken)
                label(partNames[i], c.x - cam, 196 - c.y, 1, MINT, true);
        }
        for (int i = 0; i < FOES; i++)
        {
            Enemy e = game.foes[i];
            if (e.hp <= 0 || e.type == WARDEN || e.x < cam - 15 || e.x > cam + 527)
                continue;
            if (e.part)
                label("PART", e.x - cam, 160 - e.y, 1, MINT, true);
            if (e.fire < .38f)
                label("!", e.x - cam, 166 - e.y, 1, AMBER, true);
        }
        for (int i = 0; i < SHOTS; i++)
        {
            Shot s = game.shots[i];
            if (!s.live)
                continue;
            int x = s.x - cam, y = 226 - s.y - bump;
            if (s.kind == HOT)
            {
                DrawCircle(x, y, 7, Fade(ORANGE, .5f));
                DrawCircle(x, y, 5, MAROON);
                DrawCircle(x, y, 4, ORANGE);
                DrawCircle(x, y, 2, CREAM);
            }
            else if (s.kind == BOMB)
            {
                DrawCircle(x, y, 5, INK);
                DrawCircle(x, y, 4, BROWN);
                DrawRectangle(x - 1, y - 4, 2, 2, AMBER);
            }
            else
                for (int j = 12; j >= 0; j--)
                    if (j * .003f <= s.age)
                        DrawRectangle(x - s.vx * j * .003f, y + s.vy * j * .003f, 3, 2, j < 6 ? WHITE : MINT);
        }
        if (game.hero.recoil > .024f)
        {
            Pose a = pose(game.hero);
            Vector2 start = {a.tipX - cam, 226 - a.tipY - bump},
                    end = {start.x + 16 * game.hero.dir * a.dx * a.kick, start.y - 16 * a.dy * a.kick};
            DrawCircleV(start, 11 * a.kick, Fade(MINT, .5f));
            DrawLineEx(start, end, 7 * a.kick, MINT);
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
    cam = roundf(game.cam);
    bump = settings.screenShake ? roundf(game.shake * sinf(game.time * 132)) : 0;
    if (game.mode == INTRO)
        cam = 1250 + fminf(3, game.scene) * 100;
    if (game.mode >= WRECK && game.mode <= LAUNCH)
        cam = 1680;
    Vector2 shade = {game.hero.x - cam, 1 - game.hero.y / 110};
    SetShaderValue(paint.shader, shadow, &shade, SHADER_UNIFORM_VEC2);
    BeginTextureMode(actors);
    ClearBackground(BLANK);
    beginModels();
    drawCast();
    endModels();
    EndTextureMode();
    BeginTextureMode(canvas);
    ClearBackground(INK);
    if (game.mode == ESCAPED || (game.mode == LAUNCH && game.scene >= 2.6f))
        orbit();
    else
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
    drawUI();
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(canvas.texture, src, (Rectangle){0, 0, GetScreenWidth(), GetScreenHeight()}, (Vector2){0},
                   0, WHITE);
    EndDrawing();
}
