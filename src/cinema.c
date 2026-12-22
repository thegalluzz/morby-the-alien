#include "models.h"

// Frame the shots in the HUD's logical coordinates, with twice the pixel density.
enum
{
    ORBIT,
    PIT,
    CANOPY,
    CROWN,
    PLATES
};
static Texture2D plate[PLATES], bloom, noise;
static Shader grade, flame;
static int ageLocation;
static RenderTexture2D film;
static Material hull;
static int basis, light;
static const Camera2D frame = {.zoom = 2};
static Camera3D lens;
static float clockTime;
static const Color black = {5, 7, 14, 255};
static const Color ice = {63, 225, 255, 255};

// The cinematic lens looks down -Z at z=0. Raylib's default near plane (.01)
// puts the entire ship in a few depth bins hundreds of units out. Keep the
// perspective divide, but put the near plane halfway to the focal plane.
static const char *vertex = VERT "attribute vec3 vertexPosition,vertexNormal;attribute vec4 vertexColor;"
                                 "uniform mat4 mvp,basis;varying vec3 rgb,norm,p;varying float detail;"
                                 "void main(){rgb=vertexColor.rgb;p=vertexPosition;"
                                 "detail=smoothstep(1.5,6.,length(basis[0].xyz));"
                                 "norm=mat3(basis)*vertexNormal;gl_Position=mvp*vec4(p,1.);"
                                 "gl_Position.z=-(basis*vec4(p,1.)).z;}";
static const char *fragment =
    FRAG "varying vec3 rgb,norm,p;uniform vec3 light;varying float detail;"
         "float dust(vec3 v){v=fract(v*vec3(.1031,.103,.0973));"
         "v+=dot(v,v.yzx+33.33);return fract((v.x+v.y)*v.z);}"
         "void main(){vec3 n=normalize(norm);"
         "float k=dot(n,normalize(vec3(.63,.89,.28)));"
         "float rim=1.-abs(n.z);rim*=rim;"
         "float grit=dust(floor(p*4.))-.5;float wear=dust(floor(p*1.35))-.5;"
         "vec3 paint=rgb*(1.+(.05+.21*detail)*grit+(.08+.10*detail)*wear);"
         "vec3 c=paint*(vec3(.27,.4,.54)+vec3(1.13,.97,.74)*max(0.,k-.07));"
         "c+=vec3(.99,.75,.44)*smoothstep(.77,1.,k)*.32;"
         "c+=rim*(vec3(.13,.5,.74)+max(0.,k)*vec3(1.,.6,.19));"
         "c+=vec3(.34,.75,.96)*max(0.,-n.x-.52)*.58;"
         "if(rgb.r>.96 && rgb.g<.85 || rgb.g>.94 && rgb.b>.83)c=max(c,rgb*1.29);"
         "if(rgb.r>.99 && rgb.g>.91 && rgb.b<.59)c=vec3(1.,.98,.65);"
         "c*=light.x;c+=vec3(.84,.06,.02)*light.y*(.31+max(0.,n.x));"
         "c=mix(c,vec3(.13,.96,.93)*(.23+dot(c,vec3(.4,.6,.35)))"
         "*(.85+.17*sin(gl_FragCoord.y*2.)),light.z);"
         "gl_FragColor=vec4(c,1.);}";

#ifdef PLATFORM_WEB
#define SAMPLE ""
#else
#define SAMPLE "#define texture2D texture\n"
#endif
// Flatten alpha from blended layers before presenting the render texture.
static const char *finish = FRAG SAMPLE "varying vec2 fragTexCoord;uniform sampler2D texture0;"
                                        "void main(){vec2 uv=fragTexCoord;vec2 p=uv-.5;"
                                        "vec3 c=texture2D(texture0,uv).rgb;"
                                        "float vignette=smoothstep(.12,.48,dot(p,p));"
                                        "c*=1.-.33*vignette;"
                                        "gl_FragColor=vec4(c,1.);}";

// Advect a small tile of noise radially. The hot front cools into billowing smoke.
static const char *fireball =
    FRAG SAMPLE "varying vec2 fragTexCoord;uniform sampler2D texture0;uniform float age;"
                "float grain(vec2 uv){return texture2D(texture0,uv).r-.5;}"
                "void main(){vec2 p=fragTexCoord*2.-1.;float r=length(p);"
                "vec2 q=p*(.09+.05*r)+vec2(.11,age*.041);"
                "float a=grain(q);q+=a*.014;"
                "float n=a*.43+grain(q*2.15)*.29+grain(q*4.4)*.17+grain(q*8.9)*.11+grain(q*18.)*.07;"
                "float d=r+n*.84;float mask=1.-smoothstep(.65,.78,d);"
                "float hot=1.38-d*.92+.55*n-age*.87;"
                "hot=floor(hot*15.)/15.;"
                "vec3 c=mix(vec3(.065,.055,.085),vec3(.32,.23,.22),smoothstep(-.2,.16,hot));"
                "c=mix(c,vec3(.95,.12,.02),smoothstep(.12,.39,hot));"
                "c=mix(c,vec3(1.,.67,.04),smoothstep(.33,.56,hot));"
                "c=mix(c,vec3(1.,1.,.85),smoothstep(.51,.81,hot));"
                "gl_FragColor=vec4(c,mask*(1.-smoothstep(.97,1.8,age)));}";

void loadCinema(void)
{
    const char *paths[] = {"assets/orbit.png", "assets/pit.png", "assets/canopy.png", "assets/crown.png"};
    for (int i = 0; i < PLATES; i++)
        plate[i] = LoadTexture(paths[i]);
    Image img = GenImageGradientRadial(96, 96, 0, WHITE, Fade(WHITE, 0));
    bloom = LoadTextureFromImage(img);
    UnloadImage(img);
    img = GenImageWhiteNoise(128, 128, .5f);
    noise = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(noise, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(noise, TEXTURE_WRAP_REPEAT);
    grade = LoadShaderFromMemory(NULL, finish);
    flame = LoadShaderFromMemory(NULL, fireball);
    ageLocation = GetShaderLocation(flame, "age");
    film = LoadRenderTexture(WIDTH * 2, HEIGHT * 2);
    hull = LoadMaterialDefault();
    hull.shader = LoadShaderFromMemory(vertex, fragment);
    basis = GetShaderLocation(hull.shader, "basis");
    light = GetShaderLocation(hull.shader, "light");
}

void unloadCinema(void)
{
    for (int i = 0; i < PLATES; i++)
        UnloadTexture(plate[i]);
    UnloadTexture(bloom);
    UnloadTexture(noise);
    UnloadShader(grade);
    UnloadShader(flame);
    UnloadRenderTexture(film);
    UnloadMaterial(hull);
}

typedef struct
{
    float at;
    Cue sound;
    int x;
} Beat;
typedef struct
{
    float length;
    const Beat *beats;
} Reel;
static const Beat hunt[] = {
    {1.12f, FLYBY},       {4.14f, SONAR, 358},    {5.02f, BLIP, 358},  {8.5f, ALARM, 403},
    {9.17f, ALARM, 403},  {9.84f, LOCK_ON, 403}, {10.5f, ENGINE, 93}, {11.46f, ZAP, 63},
    {12.01f, ZAP, 72},    {12.56f, ZAP, 94},     {13.11f, ZAP, 142},  {13.41f, BOOM, 319},
    {13.6f, SHUTTER},     {14.1f, SIREN, 403},   {15.31f, WELD, 87},  {16, FLYBY},
    {17.26f, VENT, 265},  {18.36f, BREAK, 433},  {18.79f, BREAK, 79}, {19.6f, IMPACT},
    {20.13f, BREAK, 141}, {20.73f, SERVO_DASH},  {21.14f, SHUTTER, 271},
    {21.63f, SHUTTER, 324}, {22.12f, SHUTTER, 397}, {22.5f, SERVO_DASH, 138},
    {23.37f, CHIRP, 47},  {24.8f, WELD, 381},    {25.6f, SONAR, 371}, {-1}};
static const Beat capture[] = {
    {.01f, ENGINE, 151}, {2.82f, FLYBY}, {4.52f, BOSS_CALL}, {5.4f, SONAR},
    {6.5f, SHUTTER}, {6.6f, TRACTOR}, {10, ALARM}, {11, SERVO_DASH, 319},
    {11.6f, FOOT, 398}, {12, FOOT, 386}, {12.4f, FOOT, 374}, {12.8f, SHUTTER, 365}, {-1}};
static const Beat escape[] = {
    {.01f, ENGINE, 136}, {.45f, BOOM, 193}, {1.4f, BOOM, 361}, {2.25f, BOOM, 68},
    {2.89f, BOOM, 233}, {3.53f, BOOM, 398}, {3.76f, IMPACT}, {4.85f, BREAK, 163},
    {5.51f, FLYBY}, {7.35f, VENT, 111}, {9.19f, BOOM, 296}, {-1}};
static const Beat pursuit[] = {{.08f, BLIP, 372}, {.65f, SONAR, 372}, {3, ENGINE}, {4.14f, FLYBY},
                               {5.6f, BOSS_CALL}, {6.42f, VENT, 322}, {-1}};
static const Beat payday[] = {
    {.01f, IMPACT, 156}, {.66f, BOOM, 364}, {1.32f, BOOM, 267}, {1.87f, ENGINE},
    {2.64f, BOOM, 73}, {4.2f, FLYBY}, {6, SONAR, 375}, {6.7f, CHIME, 375},
    {9.6f, ENGINE}, {10.08f, FLYBY}, {-1}};

static Reel reel(void)
{
    static const Reel endings[] = {{13.5f, capture}, {11, escape}, {8, pursuit}, {12, payday}};
    if (game.mode == INTRO)
        return (Reel){28.5f, hunt};
    return endings[game.stage];
}

void updateMovie(float dt)
{
    Reel r = reel();
    for (const Beat *b = r.beats; b->at >= 0; b++)
        if (game.scene - dt < b->at && game.scene >= b->at)
            cueAt(b->sound, game.cam + (b->x ? b->x : WIDTH / 2));
    if (game.scene >= r.length)
        finishMovie();
}

static float unit(float n) { return limit(n, 0, 1); }
static float ease(float n)
{
    n = unit(n);
    return n * n * (3 - 2 * n);
}
static float shake(float power) { return settings.screenShake ? sinf(clockTime * 113) * power : 0; }
static void wash(Color tint, float alpha)
{
    if (alpha > 0)
        DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(tint, unit(alpha)));
}

static void backdrop(Texture2D tex, float zoom, float x, float y, Color tint)
{
    Rectangle src = {0, 0, tex.width, tex.height}, dst = {256 + x, 144 + y, WIDTH * zoom, HEIGHT * zoom};
    DrawTexturePro(tex, src, dst, (Vector2){256 * zoom, 144 * zoom}, 0, tint);
}

static void glow(float x, float y, float w, float h, Color color, float a)
{
    if (a <= 0 || w <= 0 || h <= 0)
        return;
    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexturePro(bloom, (Rectangle){0, 0, 96, 96}, (Rectangle){x - w / 2, y - h / 2, w, h}, (Vector2){0}, 0,
                   Fade(color, unit(a)));
    EndBlendMode();
}

// Tracks are specified at the focal plane, with independently banked models.
static void camera(float distance)
{
    lens = (Camera3D){.position = {0, 0, distance},
                      .up = {0, 1, 0},
                      .fovy = 2 * atanf(144 / distance) * RAD2DEG,
                      .projection = CAMERA_PERSPECTIVE};
}

static void beginCast(float exposure, float alarm, float hologram)
{
    EndMode2D();
    BeginMode3D(lens);
    rlDisableBackfaceCulling();
    Vector3 tint = {exposure, alarm, hologram};
    SetShaderValue(hull.shader, light, &tint, SHADER_UNIFORM_VEC3);
}
static void endCast(void)
{
    rlEnableBackfaceCulling();
    EndMode3D();
    BeginMode2D(frame);
}
static Matrix transform(float x, float y, float z, float size, float pitch, float yaw, float bank)
{
    float c = cosf(pitch), s = sinf(pitch), a = cosf(yaw), b = sinf(yaw), d = cosf(bank), e = sinf(bank);
    return (Matrix){c * a * size,
                    (c * b * e - s * d) * size,
                    (c * b * d + s * e) * size,
                    x - 256,
                    s * a * size,
                    (s * b * e + c * d) * size,
                    (s * b * d - c * e) * size,
                    144 - y,
                    -b * size,
                    a * e * size,
                    a * d * size,
                    z,
                    0,
                    0,
                    0,
                    1};
}
static void render(ModelId id, Matrix m)
{
    SetShaderValueMatrix(hull.shader, basis, m);
    DrawMesh(cast[id], hull, m);
}
static void piece(ModelId id, float x, float y, float z, float size, float pitch, float yaw, float bank)
{
    render(id, transform(x, y, z, size, pitch, yaw, bank));
}
static void leftFacing(ModelId id, float x, float y, float z, float size, float pitch)
{
    Matrix m = transform(x, y, z, size, pitch, -.21f, -.08f);
    m.m0 = -m.m0;
    m.m4 = -m.m4;
    m.m8 = -m.m8;
    render(id, m);
}
static Vector2 point(Matrix m, float x, float y, float z)
{
    Vector3 v = {m.m0 * x + m.m4 * y + m.m8 * z + m.m12, m.m1 * x + m.m5 * y + m.m9 * z + m.m13,
                 m.m2 * x + m.m6 * y + m.m10 * z + m.m14};
    return GetWorldToScreenEx(v, lens, WIDTH, HEIGHT);
}

static void craft(ModelId id, float x, float y, float size, float pitch, float yaw, float bank, float thrust)
{
    Matrix m = transform(x, y, 0, size, pitch, yaw, bank);
    int engines = id == POD ? 1 : 2;
    float aft = id == POD ? -23 : id == INTERCEPTOR ? -34 : id == SMUGGLER ? -44 : id == ROYAL ? -51 : -48;
    float offset = id == POD ? 0 : id == SMUGGLER ? 20 : id == ROYAL ? 13 : 9;
    for (int i = 0; i < engines && thrust > 0; i++)
    {
        float z = i ? offset : -offset;
        Vector2 a = point(m, aft, 1, z), b = point(m, aft - (38 + 5 * sinf(clockTime * 67)) * thrust, 1, z);
        Color tint = id == INTERCEPTOR ? RED : ice;
        glow(a.x, a.y, 74 * size, 52 * size, tint, .85f);
        for (int j = 0; j < 12; j++)
        {
            float f = j / 12.f;
            Vector2 v = {a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f};
            DrawLineEx(a, v, (1 - f) * size * 16, Fade(tint, .23f));
        }
        for (int j = 1; j <= 6; j++)
            DrawLineEx(a, (Vector2){a.x + (b.x - a.x) * j / 10, a.y + (b.y - a.y) * j / 10}, size * (7 - j),
                       Fade(CREAM, .66f));
    }
    beginCast(.97f, 0, 0);
    render(id, m);
    endCast();
}

static void plume(float x, float y, float width, float age, float angle)
{
    BeginShaderMode(flame);
    SetShaderValue(flame, ageLocation, &age, SHADER_UNIFORM_FLOAT);
    DrawTexturePro(noise, (Rectangle){0, 0, 128, 128}, (Rectangle){x, y, width, width},
                   (Vector2){width * .5f, width * .5f}, angle, WHITE);
    EndShaderMode();
}

static void detonate(float x, float y, float radius, float age)
{
    if (age < 0 || age > 1.8f)
        return;
    float u = unit(age), size = radius * sqrtf(u), fade = unit(1.8f - age);
    float width = radius * (.54f + 2.64f * sqrtf(u));
    plume(x, y - u * u * radius * .32f, width, age, x + y);
    for (int i = 0; i < 42; i++)
    {
        float angle = i * 2.4f, r = size * (.35f + .68f * fabsf(sinf(i * 13)));
        Vector2 a = {x + r * cosf(angle) * 2, y + r * sinf(angle) * 2 + u * u * radius * .4f};
        DrawLineEx(a, (Vector2){a.x + cosf(angle) * radius * .16f, a.y + sinf(angle) * radius * .16f},
                   .55f + i % 2, Fade(i % 3 ? CREAM : black, fade));
    }
    glow(x, y, radius * 4, radius * 4, ORANGE, .85f - age);
    glow(x, y, radius * 7, radius * .46f, CREAM, 1 - age * 2.3f);
}

static void fragments(float x, float y, float age, float size)
{
    for (int i = 0; i < 74; i++)
    {
        float a = i * 2.4f, r = (20 + i % 19 * 8) * age * size;
        float px = x + cosf(a) * r, py = y + sinf(a) * r + age * age * 25 * size;
        DrawRectanglePro((Rectangle){px, py, (2 + i % 7) * size, (1 + i % 4) * size}, (Vector2){0},
                         i + age * (i % 9) * 70, i % 4 ? black : ORANGE);
    }
}

static void sparks(float t, int count)
{
    for (int i = 0; i < count; i++)
    {
        float u = fmodf(i * .177f + t * (.4f + .021f * (i % 15)), 1);
        float x = fmodf(541 + i * 137 + 34 * sinf(5 * u + i), 540) - 14;
        DrawRectangle(x, 272 - u * 253, 1 + i % 2, 1 + i % 4, Fade(i % 3 ? ORANGE : CREAM, 1 - u));
    }
}

static void pilot(float x, float y, float size, float tilt, float alarm, bool armed)
{
    float k = size;
    float nod = .035f * sinf(clockTime * 3);
    beginCast(1.13f, alarm, 0);
    piece(SCOUT, x - 4 * k, y + 16 * k, 0, k, -.08f, -.21f, -.05f);
    piece(TAIL, x - 7 * k, y + 1 * k, 0, k, .07f * sinf(clockTime * 6), -.21f, 0);
    piece(ARM, x - 6 * k, y + 6 * k, 6 * k, k, .25f, -.12f, 0);
    piece(PAULDRON, x - 7 * k, y + 6 * k, 8 * k, k, -.15f, -.1f, 0);
    piece(ARM, x + 2 * k, y + 6 * k, -2 * k, k, 1.08f, -.2f, 0);
    Matrix head = transform(x, y + nod * k, 2 * k, k, tilt + nod, -.21f + .045f * sinf(clockTime * 2), -.09f);
    render(CREST, head);
    if (armed)
    {
        float raise = ease((clockTime - 24.2f) / 1.2f);
        piece(ARM, x - 4 * k, y + 11 * k, 8 * k, k, 1.3f, -.1f, 0);
        piece(ARC, x + 2 * k, y + (10 - 4 * raise) * k, 10 * k, k, -.59f + .83f * raise, -.14f, 0);
    }
    endCast();
    Vector2 eye = point(head, 7, 7, 7);
    glow(eye.x, eye.y, 9 * k, 4 * k, ORANGE, .55f + .17f * sinf(clockTime * 4));
    glow(eye.x, eye.y, 13 * k, .48f * k, CREAM, .45f);
}

static void reticle(int x, int y, int w, int h, Color c)
{
    for (int s = -1; s <= 1; s += 2)
        for (int r = -1; r <= 1; r += 2)
        {
            DrawRectangle(x + s * w - (s > 0 ? 9 : 0), y + r * h, 10, 1, c);
            DrawRectangle(x + s * w, y + r * h - (r > 0 ? 9 : 0), 1, 10, c);
        }
}

static void transmission(float t, bool paid)
{
    int x = 375, y = 137;
    DrawRectangle(x - 88, y - 92, 176, 184, (Color){5, 22, 25, 224});
    reticle(x, y, 88, 92, MINT);
    label(paid ? "CONTRACT   /   CLOSED" : "BOUNTY   /   PRIORITY 01", x, 55, 1, MINT, true);
    for (int j = -3; j <= 3; j++)
    {
        DrawLine(x - 72, y + j * 13 - 8, x + 72, y + j * 13 - 8, Fade(MINT, .16f));
        DrawLine(x + j * 18, y - 53, x + j * 18, y + 28, Fade(MINT, .16f));
    }
    beginCast(1.05f, 0, 1);
    piece(VARK, x, 136, -4, 1.88f, 0, .33f * sinf(1.45f * t), 0);
    endCast();
    int scan = 80 + fmodf(t * 76, 87);
    glow(x, scan, 166, 10, MINT, .44f);
    DrawRectangle(x - 73, scan, 146, 1, Fade(MINT, .47f));
    label("OVERLORD VARK", x, 172, 2, paid ? GRAY : CREAM, true);
    if (t > .55f)
    {
        DrawRectangle(x - 76, 194, 152, 24, Fade(black, .85f));
        label(paid ? "+ 1 000 000 CR" : "1 000 000 CR", x, 199, 1, AMBER, true);
        label(paid ? "PAYMENT RECEIVED" : "LAST SEEN / FLOODGATE", x, 211, 1, MINT, true);
    }
}

static void speedLines(float t, float angle)
{
    for (int i = 0; i < 42; i++)
    {
        float x = 612 - fmodf(i * 117 + t * (311 + i % 6 * 41), 612);
        float y = fmodf(i * 101, 300) + angle * (x - 256);
        DrawLineEx((Vector2){x, y}, (Vector2){x + 28 + i % 36, y + angle * (28 + i % 36)}, 1,
                   Fade(CREAM, .23f));
    }
}

static void chase(float t)
{
    float u = t / 3.2f;
    backdrop(plate[CANOPY], 1.45f, 89 - 180 * u, 25, WHITE);
    speedLines(t, -.06f);
    craft(INTERCEPTOR, 16 + 130 * u, 77 + 21 * u, .46f + .47f * u, .03f, -.29f, .42f + .18f * u, 1.45f);
    craft(INTERCEPTOR, -60 + 190 * u, 165 - 23 * u, .82f + .39f * u, -.10f, -.12f, -.41f, 1);
    float x = 333 + 19 * sinf(t * 3), y = 142 + 32 * sinf(t * 2.35f);
    craft(KESTREL, x, y, 1.8f - .42f * u, .06f * sinf(6 * t), .41f, .53f * cosf(t * 3), 1.25f);
    for (int i = 0; i < 4; i++)
    {
        float p = (t - .55f * i - .96f) * 3;
        if (p < 0 || p > 1.8f)
            continue;
        float sy = i % 2 ? 152 : 89, ex = 88 + (x - 155) * p, ey = sy + (y - sy + (3 - i) * 18) * p;
        DrawLineEx((Vector2){ex - 32, ey - 4}, (Vector2){ex, ey}, 4, RED);
        DrawLineEx((Vector2){ex - 32, ey - 4}, (Vector2){ex, ey}, 1.6f, CREAM);
        glow(ex, ey, 63, 29, RED, 1);
    }
    detonate(x - 60, y, 57, t - 2.91f);
}

static void descent(float t)
{
    float u = t / 3.6f;
    backdrop(plate[CANOPY], 1.65f, 155 - 310 * u, 82 - 166 * u, WHITE);
    speedLines(t, .43f);
    float x = 161 + 257 * u, y = 58 + 147 * u * u;
    for (int i = 15; i >= 0; i--)
    {
        float f = fmodf(i + t * 13, 16) / 16;
        float px = x - 22 - 235 * f, py = y - 16 - 110 * f + 8 * sinf(i * 13 + t * 7);
        plume(px, py, 42 + 72 * f, .47f + 1.29f * sqrtf(f), i * 57);
    }
    craft(KESTREL, x, y, 1.28f - .58f * u, -.25f - .55f * u, .25f, t * 2.95f, 0);
    glow(x - 37, y - 17, 105, 66, ORANGE, .78f);
    sparks(t, 35);
    for (int i = 0; i < 2; i++)
    {
        float s = unit((t - 2.3f - .4f * i) * 1.85f);
        if (s <= 0 || s >= 1)
            continue;
        beginCast(.48f, 0, 0);
        piece(FERN, 640 - 800 * s, 339, 110, 7 + 2 * i, .21f, 0, 0);
        endCast();
    }
}

static void wreck(float t)
{
    backdrop(scenery[FLOODGATE], 1.26f, -50 + t * 7, -24, (Color){167, 185, 173, 255});
    float x = 319 - 5 * t;
    DrawRectangleGradientV(0, 149, 512, 100, BLANK, black);
    for (int i = 0; i < 8; i++)
    {
        float f = fmodf(t * .45f + .125f * i, 1);
        plume(x - 48 - 56 * f + 12 * sinf(i * 124), 160 - 121 * f, 41 + 82 * f, 1.08f + .7f * f, i * 57);
    }
    beginCast(.93f, 0, 0);
    piece(SKIFF, x, 218, 0, 1.73f, -.18f, .18f, -.07f);
    for (int i = 0; i < 3; i++)
    {
        float p = unit((t - .49f * i - 1.54f) / 2.18f);
        float dx = x - 42 + i * 63 - 480 * p * p, dy = 186 - 92 * sinf(p * 1.6f) - 23 * i * p;
        const ModelId parts[] = {CELL, GYRO, DRIVE};
        piece(parts[i], dx, dy, 58, 1.1f, p * 4, 0, 0);
        piece(FLIER, dx, dy - 29 - 177 * (1 - ease((t - .4f * i) * 1.13f)), 60, 1.47f, .1f * sinf(t * 4),
              -.24f, 0);
    }
    for (int i = 0; i < 7; i++)
        piece(FERN, i * 78 - 10, 250, 86, 1.7f + i % 3, .12f * i, 0, 0);
    endCast();
    sparks(t, 79);
    detonate(x - 85, 168, 103, t);
    fragments(x - 85, 168, t, 1.42f);
    wash(CREAM, 1 - 2.3f * t);
}

static void opening(float t)
{
    if (t < 4)
    {
        float u = t / 4;
        backdrop(plate[ORBIT], 1.06f + .07f * u, -14 * u, 3, WHITE);
        glow(433 - 23 * u, 65, 161, 87, AMBER, .51f);
        camera(415 + 144 * u);
        craft(KESTREL, -76 + 481 * u, 190 - 78 * u, 2.1f - 1.64f * u, .17f, .68f - .6f * u, .55f - .74f * u,
              1.31f);
        label("FLOODGATE   /   LOW ORBIT", 29, 215, 1, CREAM, false);
    }
    else if (t < 8.5f)
    {
        float u = (t - 4) / 4.5f;
        backdrop(plate[PIT], 1.06f + .08f * u, 0, 0, WHITE);
        pilot(178 - 8 * u, 180 + 2 * sinf(t * 4), 7.3f + u, -.12f, 0, false);
        if (t > 4.14f)
            transmission(t - 4.14f, false);
    }
    else if (t < 10.5f || (t >= 13.6f && t < 16))
    {
        bool hit = t > 13;
        float u = hit ? t - 13.6f : t - 8.5f;
        float pulse = .35f + .42f * sinf(u * 9);
        float j = hit ? shake(7 * (1 - unit(u))) : 0;
        backdrop(plate[PIT], 1.46f, 23, j, WHITE);
        pilot(154 - u * 12, 232 + j, 13.8f + u * .88f, -.16f + .28f * ease(u * 2), pulse, false);
        DrawRectangle(335, 114, 138, 40, Fade(black, .81f));
        glow(412, 95, 223, 191, RED, .48f + pulse);
        reticle(404, 134, 69, 20, ORANGE);
        label(hit ? "ENGINE HIT" : "MISSILE", 404, 128, 2, CREAM, true);
        if (hit)
        {
            sparks(u, 57);
            wash(CREAM, 1 - u * 3);
        }
    }
    else if (t < 13.6f)
        chase(t - 10.5f);
    else if (t < 19.6f)
        descent(t - 16);
    else if (t < 24.3f)
        wreck(t - 19.6f);
    else
    {
        float u = t - 24.3f;
        backdrop(scenery[FLOODGATE], 1.44f, -49 + u * 7, -26, (Color){171, 202, 183, 255});
        DrawRectangleGradientV(0, 138, 512, 150, BLANK, black);
        pilot(160 + 7 * u, 161, 6.9f - .49f * u, -.25f + .26f * ease(u), 0, true);
        sparks(t, 55);
        if (u > 1.3f)
        {
            label("MISSION  01", 371, 86, 1, MINT, true);
            label("FLOODGATE", 371, 102, 3, AMBER, true);
            DrawRectangle(296, 131, 150 * ease(u - 1.3f), 1, CREAM);
        }
    }
}

static void tractor(float t)
{
    if (t < 2.8f)
    {
        backdrop(plate[CANOPY], 1.3f, -t * 22, -36 + 26 * t, WHITE);
        craft(KESTREL, 113 + 43 * t * t, 235 - 27 * t * t, 1.65f - .22f * t, .42f + .18f * t, .15f, .23f * t,
              1.3f);
    }
    else if (t < 5.4f)
    {
        float u = t - 2.8f;
        backdrop(plate[ORBIT], 1.11f, -8 * u, 0, WHITE);
        craft(KESTREL, 45 + 102 * u, 184 - 22 * u, 1.51f - .25f * u, .14f, .29f, .22f, 1);
        DrawRectangleGradientH(560 - 295 * ease(u - 1.42f) * 2, 0, 630, 288, BLANK, black);
        wash(black, ease((u - 1.75f) * 1.3f) * .84f);
    }
    else if (t < 10)
    {
        float u = t - 5.4f, pull = ease((u - 1.35f) / 3);
        float zoom = 1.65f - .65f * ease(u / 2.5f);
        backdrop(plate[CROWN], zoom, 0, -18 * (zoom - 1), WHITE);
        float y = 144 + 42 * zoom - 18 * (zoom - 1);
        if (u > 1.2f)
        {
            float on = ease((u - 1.2f) * 3);
            DrawTriangle((Vector2){256, y}, (Vector2){184, 289}, (Vector2){328, 289}, Fade(ice, on * .41f));
            for (int i = 0; i < 19; i++)
            {
                float v = fmodf(i * .39f + u * 1.1f, 1);
                DrawEllipseLines(256, y + 96 * (1 - v), 52 * (1 - v), 8 * (1 - v), Fade(MINT, .49f * v));
            }
            glow(256, y, 208, 69, ice, on);
        }
        if (pull < 1)
            craft(KESTREL, 208 + 48 * ease(u / 1.5f), 224 + (y - 224) * pull,
                  (.31f + .5f * (zoom - 1)) * (1 - pull), .22f + 1.9f * pull, .17f, 1.5f * pull, 1 - pull);
        glow(256, y, 461, 18, ice, unit(u - 1.2f));
        wash(black, 1 - u * 2);
    }
    else
    {
        float u = t - 10;
        backdrop(scenery[STARBASE], 1.36f, 60 - u * 25, -26, (Color){138, 172, 212, 255});
        beginCast(.84f, 0, 0);
        piece(SKIFF, 140 - 8 * u, 222, 0, 2.4f, -.04f, .33f, 0);
        for (int i = 0; i < 2; i++)
        {
            float x = 469 + 63 * i - 30 * u, y = 252 + 2 * sinf(9 * u + i);
            leftFacing(TROOPER, x, y, 44, 2.89f, .04f);
            leftFacing(BOLT, x - 8, y - 62, 76, 2.9f, -.11f);
        }
        piece(WATCHER, 281 - 17 * u, 101 + 11 * sinf(2 * u), 111, 1.45f, .13f, .24f, 0);
        endCast();
        glow(328, 65, 295, 122, RED, .36f + .22f * sinf(u * 6));
        wash(ice, 1 - u * 3);
    }
}

static void meltdown(float t)
{
    if (t < 2.25f)
    {
        backdrop(scenery[STARBASE], 1.36f, 67 - 60 * t, 0, WHITE);
        detonate(193, 175, 84, t - .45f);
        detonate(361, 137, 113, t - 1.4f);
        craft(POD, 99 + 105 * t * t, 185 - t * t * 22, 2.2f + .43f * t, .23f, -.41f, t * 2, 1.55f);
        sparks(t, 93);
        wash(RED, .13f + .08f * sinf(t * 13));
    }
    else if (t < 7.35f)
    {
        float u = t - 2.25f;
        backdrop(plate[CROWN], 1.19f - .19f * unit(u * .65f), 0, shake(unit(u - 1.12f) * 3), WHITE);
        wash(black, ease(u - 1.39f));
        for (int i = 0; i < 9; i++)
            detonate(68 + (i * 137) % 383, 77 + (i * 31) % 81, 51, u - i * .16f);
        if (u > 1.51f)
        {
            float r = u - 1.51f;
            fragments(256, 125, r, 1.63f);
            glow(256, 125, 920, 598, ORANGE, 2 - r * .72f);
            glow(256, 125, 1040, 52, CREAM, 2 - r);
            for (int i = 0; i < 4; i++)
                DrawEllipseLines(256, 125, 372 * r, 73 * r + i, Fade(CREAM, unit(1.7f - r)));
            detonate(256, 122, 202, r * .62f);
            wash(CREAM, 1 - 2.4f * r);
        }
        float s = .21f + .15f * u * u;
        craft(POD, 247 + 2 * u * u * u, 184 + u * 4, s, .2f - .19f * u, -.76f + u * .16f, 1.75f * u, 1.32f);
    }
    else
    {
        float u = t - 7.35f;
        backdrop(scenery[BONEYARD], 1.37f, 75 - 46 * u, 39 - 21 * u, WHITE);
        float x = 48 + 125 * u, y = 47 + 31 * u + 10 * u * u;
        if (u < 2)
        {
            speedLines(u, .46f);
            craft(POD, x, y, 1.23f - .42f * u, -.61f, -.27f, 4 * u, .61f);
            glow(x, y, 93, 76, ORANGE, .87f);
        }
        detonate(296, 149, 59, u - 1.84f);
        sparks(u, 33);
        wash(black, 1 - u * 2);
    }
}

static void logbook(float t)
{
    if (t < 3)
    {
        backdrop(scenery[BONEYARD], 1.3f, -17 * t, 24, WHITE);
        pilot(141, 185, 7 + t * .4f, -.18f, 0, false);
        DrawRectangle(265, 65, 215, 132, Fade(black, .91f));
        reticle(372, 131, 107, 66, MINT);
        label("SCRAP KING   /   FLIGHT LOG", 372, 81, 1, MINT, true);
        label("DESTINATION", 372, 105, 1, CREAM, true);
        if (t > .65f)
        {
            label("INFERNO", 372, 122, 3, AMBER, true);
            label("VARK   /   PRIVATE HANGAR", 372, 167, 1, CREAM, true);
        }
    }
    else if (t < 5.6f)
    {
        float u = t - 3;
        backdrop(scenery[BONEYARD], 1.29f, 62 - 46 * u, 16, WHITE);
        craft(SMUGGLER, 84 + 69 * u * u, 189 - 38 * u, 1.6f - .33f * u, .19f, .42f, .33f, 1.8f);
    }
    else
    {
        float u = t - 5.6f;
        backdrop(scenery[INFERNO], 1.24f + .16f * u, -56 * u, 25, WHITE);
        craft(SMUGGLER, 33 + 143 * u, 94 + 22 * u, 1.29f - .4f * u, -.17f, .83f, .34f, .83f);
        sparks(u, 92);
        wash(black, 1 - u * 3);
    }
}

static void victory(float t)
{
    if (t < 4.2f)
    {
        backdrop(scenery[INFERNO], 1.24f, 35 - t * 19, shake(3), WHITE);
        for (int i = 0; i < 9; i++)
            detonate(78 + (i * 143) % 377, 76 + i * 31 % 117, 84, t - .33f * i);
        fragments(370, 120, t, 1.6f);
        craft(ROYAL, 130 + 28 * t * t, 208 - 10 * t * t, 1.32f + .14f * t, .16f * t, -.31f, .31f * t, 1.54f);
        sparks(t, 115);
    }
    else if (t < 6)
    {
        float u = t - 4.2f;
        backdrop(plate[ORBIT], 1.18f, -15 * u, 0, (Color){255, 163, 124, 255});
        craft(ROYAL, 45 + 136 * u, 188 - 34 * u, 2.3f - .71f * u, .13f, .42f, .69f - .5f * u, 1.42f);
    }
    else if (t < 9.6f)
    {
        backdrop(plate[PIT], 1.17f, 21, 0, (Color){255, 193, 142, 255});
        pilot(170, 186, 7.8f, -.1f + .12f * ease(t - 7), 0, false);
        transmission(t - 6, true);
    }
    else
    {
        float u = t - 9.6f;
        backdrop(plate[ORBIT], 1.09f, -8 * u, 0, WHITE);
        craft(ROYAL, 98 + 201 * ease(u / 2) + 45 * u * u, 166 - 21 * u * u, 1.66f - .67f * u, .19f, .71f,
              .49f, 1.65f);
        glow(432, 62, 220, 74, CREAM, u - 1.05f);
    }
}

typedef struct
{
    float end;
    const char *speaker, *text;
} Line;
static const Line openingLines[] = {
    {4, "MORBY   /   BOUNTY HUNTER", "THREE MONTHS ON YOUR TRAIL, VARK. THERE YOU ARE."},
    {8.5f, "HUNTERS GUILD", "OVERLORD VARK. WANTED FOR THE KESTOS MASSACRE."},
    {10.5f, "FLIGHT COMPUTER", "TWO CONTACTS ON OUR SIX."},
    {13.6f, "VARK   /   INTERCEPTED", "BRING HIM DOWN."},
    {16, "MORBY", "THERE GOES THE ENGINE!"},
    {19.6f, "FLIGHT COMPUTER", "IMPACT IMMINENT."},
    {24.3f, "MORBY", "THOSE DRONES ARE STRIPPING MY SHIP!"},
    {29, "MORBY", "FIRST I GET MY SHIP BACK. THEN I GET VARK."}};
static const Line captureLines[] = {
    {2.8f, "MORBY", "COME ON. GET ME CLEAR."},
    {5.4f, "MORBY", "THINK I LOST THEM."},
    {7.7f, "FLIGHT COMPUTER", "MASS DETECTED   /   LUNAR CLASS"},
    {10, "VARK   /   OPEN CHANNEL", "WELCOME ABOARD, HUNTER."},
    {13.5f, "VARK   /   HANGAR SECURITY", "LOCK HIM UP. SELL HIS SHIP TO THE SCRAP KING."}};
static const Line escapeLines[] = {{2.25f, "STARBASE", "REACTOR BREACH   /   ALL HANDS ABANDON SHIP"},
                                   {7.35f, "", ""},
                                   {11, "MORBY", "THE BONEYARD. LET'S SEE WHAT THE SCRAP KING KNOWS."}};
static const Line logLines[] = {{3, "MORBY", "FINALLY. AN ADDRESS."},
                                {5.6f, "MORBY", "I OWE YOU A FREIGHTER."},
                                {8, "FLIGHT COMPUTER", "VARK LOCATED   /   INFERNO"}};
static const Line victoryLines[] = {{4.2f, "MORBY", "NICE SHIP, VARK."},
                                    {6, "HUNTERS GUILD", "TARGET CONFIRMED."},
                                    {9.6f, "HUNTERS GUILD", "CONTRACT CLOSED. RETURN THE VESSEL."},
                                    {12, "MORBY", "I'M KEEPING THE SHIP."}};

static void subtitles(void)
{
    const Line *lines[] = {captureLines, escapeLines, logLines, victoryLines};
    const Line *line = game.mode == INTRO ? openingLines : lines[game.stage];
    while (clockTime > line->end)
        line++;
    DrawRectangle(0, 0, 512, 32, black);
    DrawRectangle(0, 244, 512, 44, black);
    if (!line->speaker[0])
        return;
    DrawRectangle(24, 254, 2, 23, AMBER);
    for (int i = 0; i < 7; i++)
    {
        int h = 3 + fabsf(sinf(i * 17 + clockTime * 9)) * 14;
        DrawRectangle(35 + i * 3, 265 - h / 2, 2, h, MINT);
    }
    label(line->speaker, 68, 255, 1, AMBER, false);
    label(line->text, 68, 269, 1, CREAM, false);
}

void drawMovie(void)
{
    clockTime = game.scene;
    camera(635);
    BeginTextureMode(film);
    ClearBackground(black);
    BeginMode2D(frame);
    bool still = game.mode == CLEARED || game.mode == ESCAPED;
    if (game.waitingForAudio)
    {
        if (game.time >= .5f)
        {
            opening(1.9f);
            DrawRectangle(0, 0, WIDTH, 32, black);
            DrawRectangle(0, 244, WIDTH, 44, black);
        }
    }
    else if (game.mode == CLEARED)
    {
        backdrop(scenery[game.stage + 1], 1, 0, 0, WHITE);
        wash(black, .21f);
        pilot(81, 231, 4.82f, .01f, 0, true);
        beginCast(1.15f, 0, 0);
        if (game.stage == FLOODGATE)
        {
            piece(MECH, 421, 231, 0, 1.94f, 0, -.26f, 0);
            piece(FIST, 356, 230, 41, 1.95f, -.15f, -.16f, 0);
            piece(FIST, 471, 230, 41, 1.95f, .12f, -.16f, 0);
        }
        else if (game.stage == STARBASE)
        {
            leftFacing(SNIPER, 428, 259, -23, 1.68f, 0);
            piece(TANK, 406, 307, 0, 1.76f, 0, -.1f, 0);
            piece(CANNON, 363, 219, 44, 1.8f, .16f, -.1f, 0);
        }
        else
            piece(VARK, 425, 258, 0, 2.98f, 0, -.4f, 0);
        endCast();
    }
    else if (game.mode == ESCAPED)
    {
        backdrop(plate[ORBIT], 1, 0, 0, WHITE);
        craft(ROYAL, 313, 209, 1.35f, .2f, .45f, .34f, 1.73f);
    }
    else if (game.mode == INTRO)
        opening(clockTime);
    else if (game.stage == FLOODGATE)
        tractor(clockTime);
    else if (game.stage == STARBASE)
        meltdown(clockTime);
    else if (game.stage == BONEYARD)
        logbook(clockTime);
    else
        victory(clockTime);
    if (!still && !game.waitingForAudio)
    {
        DrawRectangleGradientV(0, 32, 512, 43, Fade(black, .46f), BLANK);
        DrawRectangleGradientV(0, 193, 512, 51, BLANK, Fade(black, .72f));
        wash(black, 1 - unit(clockTime * 2.7f) * unit((reel().length - clockTime) * 2.65f));
        subtitles();
    }
    drawUI();
    EndMode2D();
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    BeginShaderMode(grade);
    DrawTexturePro(film.texture, (Rectangle){0, 0, WIDTH * 2, -HEIGHT * 2},
                   (Rectangle){0, 0, GetScreenWidth(), GetScreenHeight()}, (Vector2){0}, 0, WHITE);
    EndShaderMode();
    EndDrawing();
}
