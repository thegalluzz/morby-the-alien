#include "models.h"

// One 768 x 288 strip per layer, in tools/skies.py order.
typedef enum
{
    DAWN,
    LAVA,
    VALLEY,
    FALLS,
    MESA,
    WRECKAGE,
    CALDERA
} Sky;
static Texture2D skies, bloom, noise, horizon;
static Shader grade, flame;
static int ageLocation, apertureLocation;
static RenderTexture2D film;
enum { PICTURE_TOP = 32, PICTURE_END = 244 };
static Material hull, steel;
static int basis, light, setBasis, power;
static const Camera2D frame = {.zoom = 1};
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
         "vec3 paint=rgb*(1.+(.05+.08*detail)*grit+(.08+.05*detail)*wear);"
         "float band=floor(max(0.,k)*6.)/6.;"
         "vec3 c=paint*(vec3(.26,.39,.53)+vec3(1.04,.93,.74)*band);"
         "c+=vec3(.99,.75,.44)*smoothstep(.77,1.,k)*.23;"
         "c+=rim*(vec3(.09,.4,.6)+max(0.,k)*vec3(.74,.52,.19));"
         "c+=vec3(.34,.75,.96)*max(0.,-n.x-.52)*.58;"
         "if(rgb.r>.96 && rgb.g<.85 || rgb.g>.94 && rgb.b>.83)c=max(c,rgb*1.29);"
         "if(rgb.r>.99 && rgb.g>.91 && rgb.b<.59)c=vec3(1.,.98,.65);"
         "c*=light.x;c+=vec3(.84,.06,.02)*light.y*(.31+max(0.,n.x));"
         "c=mix(c,vec3(.13,.96,.93)*(.23+dot(c,vec3(.4,.6,.35)))"
         "*(.85+.17*sin(gl_FragCoord.y*2.)),light.z);"
         "gl_FragColor=vec4(c,1.);}";

// Painted steel, with independent circuits for the amber windows, red
// navigation lights and the blue coils behind the blast doors.
static const char *steelFragment =
    FRAG "varying vec3 rgb,norm,p;uniform vec3 power;"
         "void main(){vec3 n=normalize(norm);"
         "float k=max(0.,dot(n,vec3(-.57,.76,.31)));"
         "float edge=abs(p.x);float under=max(0.,-n.y);"
         "float seam=min(abs(edge-59.),abs(edge-149.));"
         "float ao=.76+.24*smoothstep(0.,26.,seam);"
         "ao*=.7+.3*smoothstep(-36.,47.,p.z);"
         "vec3 c=rgb*(.48+1.23*k)*ao+vec3(.025,.065,.12)*under;"
         "c+=vec3(.06,.13,.16)*max(0.,-n.x)*(.5+under);"
         "c+=vec3(.19,.17,.14)*smoothstep(.69,.93,k);"
         "c+=vec3(.07,.08,.105)*smoothstep(8.,30.,p.y);"
         "c=mix(vec3(.019,.028,.067),c,power.x);"
         "c+=vec3(.01,.13,.18)*power.z*max(0.,1.-length(vec2(p.x,p.y+31.))*.016);"
         "if(rgb.r>.99){float on=smoothstep(abs(p.x)-4.,abs(p.x)+4.,power.y*236.-8.);"
         "c=mix(vec3(.05,.037,.06),rgb.g<.3?vec3(1.,.15,.07):vec3(1.,.76,.29),on);}"
         "if(rgb.b>.99)c=mix(vec3(.08,.27,.39),vec3(.55,1.,1.),power.z);"
         "gl_FragColor=vec4(c,1.);}";

#ifdef PLATFORM_WEB
#define SAMPLE ""
#else
#define SAMPLE "#define texture2D texture\n"
#endif
// Sample texel centers for the original pixel art. Inside the letterbox only,
// mix in a coarser (~240p) raster, 2x2 Bayer dithering and faint scanlines.
// Keep the native sample so thin wires and stars survive.
static const char *finish =
    FRAG SAMPLE "varying vec2 fragTexCoord;uniform sampler2D texture0;uniform vec4 aperture;"
                "void main(){vec2 uv=fragTexCoord;vec2 p=uv-.5;"
                "vec2 px=uv*aperture.xy;"
                "vec3 c=texture2D(texture0,(floor(px)+.5)/aperture.xy).rgb;"
                "float y=px.y-aperture.z;"
                "if(y>=0.&&y<aperture.w){"
                "vec2 pitch=aperture.xw/vec2(424.,176.);"
                "vec2 cell=vec2(px.x,y)/pitch;"
                "vec2 center=(floor(cell)+.5)*pitch+vec2(0.,aperture.z);"
                "c=mix(c,texture2D(texture0,center/aperture.xy).rgb,.52);"
                "vec2 q=mod(floor(cell),2.);"
                "float d=(2.*abs(q.x-q.y)+q.y+.5)*.25;"
                "c=mix(c,floor(c*31.+d)/31.,.4);"
                "c*=1.036-.16*abs(fract(cell.y)-.5);}"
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

// Low orbit: a stepped atmospheric rim and cloud bands on the night side.
// The sky scrolls separately from two star layers and the foreground models.
static Texture2D nightSide(void)
{
    static const Color sky[] = {{6, 9, 23, 255}, {9, 14, 33, 255}, {14, 21, 46, 255},
                                {20, 29, 59, 255}, {28, 38, 72, 255}, {38, 48, 85, 255}};
    Image img = GenImageColor(576, 320, black);
    for (int x = 0; x < img.width; x++)
    {
        float edge = 181 + .17f * x + .00093f * x * x;
        for (int y = 0; y < img.height; y++)
        {
            float d = y - edge;
            float hatch = (x + y) % 2 ? .14f : -.14f;
            float tone = (y + 60 - .17f * x + 17 * sinf(.019f * x)) / 54;
            Color c = sky[(int)limit(tone + hatch, 0, 5)];
            if (d > -12)
            {
                float band = d + 2.4f * sinf(x * .07f + y * .3f) + sinf(x * .27f);
                c = d < -6 ? (Color){32, 63, 107, 255}
                    : d < -3 ? (Color){35, 109, 166, 255}
                    : d < -1 ? (Color){65, 182, 208, 255}
                    : d < 1  ? (Color){177, 235, 224, 255}
                    : d < 5  ? (Color){58, 145, 174, 255}
                    : band < 11 ? (Color){33, 91, 131, 255}
                    : band < 21 ? (Color){23, 61, 99, 255}
                    : band < 37 ? (Color){17, 40, 74, 255}
                                : (Color){12, 24, 50, 255};
            }
            ImageDrawPixel(&img, x, y, c);
        }
    }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

void loadCinema(void)
{
    skies = LoadTexture("assets/skies.png");
    Image img = GenImageGradientRadial(96, 96, 0, WHITE, Fade(WHITE, 0));
    bloom = LoadTextureFromImage(img);
    UnloadImage(img);
    img = GenImageWhiteNoise(128, 128, .5f);
    noise = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(noise, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(noise, TEXTURE_WRAP_REPEAT);
    grade = LoadShaderFromMemory(NULL, finish);
    apertureLocation = GetShaderLocation(grade, "aperture");
    flame = LoadShaderFromMemory(NULL, fireball);
    ageLocation = GetShaderLocation(flame, "age");
    film = LoadRenderTexture(WIDTH, HEIGHT);
    SetTextureFilter(film.texture, TEXTURE_FILTER_BILINEAR);
    horizon = nightSide();
    hull = LoadMaterialDefault();
    hull.shader = LoadShaderFromMemory(vertex, fragment);
    basis = GetShaderLocation(hull.shader, "basis");
    light = GetShaderLocation(hull.shader, "light");
    steel = LoadMaterialDefault();
    steel.shader = LoadShaderFromMemory(vertex, steelFragment);
    setBasis = GetShaderLocation(steel.shader, "basis");
    power = GetShaderLocation(steel.shader, "power");
}

void unloadCinema(void)
{
    UnloadTexture(skies);
    UnloadTexture(bloom);
    UnloadTexture(noise);
    UnloadTexture(horizon);
    UnloadShader(grade);
    UnloadShader(flame);
    UnloadRenderTexture(film);
    UnloadMaterial(hull);
    UnloadMaterial(steel);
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
    {6.19f, SHUTTER}, {6.48f, SERVO_DASH, 210}, {6.97f, TRACTOR}, {9.8f, SHUTTER},
    {10, ALARM}, {11, SERVO_DASH, 319},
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

static void sky(Sky layer, float x, float y)
{
    Rectangle src = {roundf(limit(x, 0, skies.width - WIDTH)), layer * HEIGHT, WIDTH, HEIGHT};
    DrawTextureRec(skies, src, (Vector2){0, roundf(y)}, WHITE);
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

// Move a part in the set's coordinate system, then turn it around its local Z axis.
static Matrix local(Matrix m, float x, float y, float z, float turn)
{
    m.m12 += x * m.m0 + y * m.m4 + z * m.m8;
    m.m13 += x * m.m1 + y * m.m5 + z * m.m9;
    m.m14 += x * m.m2 + y * m.m6 + z * m.m10;
    Matrix t = m;
    float c = cosf(turn), s = sinf(turn);
    t.m0 = m.m0 * c + m.m4 * s;
    t.m1 = m.m1 * c + m.m5 * s;
    t.m2 = m.m2 * c + m.m6 * s;
    t.m4 = m.m4 * c - m.m0 * s;
    t.m5 = m.m5 * c - m.m1 * s;
    t.m6 = m.m6 * c - m.m2 * s;
    return t;
}

static void beginSet(float exposure, float windows, float beam)
{
    Vector3 lights = {exposure, windows, beam};
    EndMode2D();
    BeginMode3D(lens);
    SetShaderValue(steel.shader, power, &lights, SHADER_UNIFORM_VEC3);
}

static void setPiece(ModelId id, Matrix m)
{
    SetShaderValueMatrix(steel.shader, setBasis, m);
    DrawMesh(cast[id], steel, m);
}

static Matrix craft(ModelId id, float x, float y, float size, float pitch, float yaw, float bank, float thrust)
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
    return m;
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
    float opacity = ease(age * 5);
    for (int i = 0; i < 74; i++)
    {
        float a = i * 2.4f, r = (20 + i % 19 * 8) * age * size;
        float px = x + cosf(a) * r, py = y + sinf(a) * r + age * age * 25 * size;
        DrawRectanglePro((Rectangle){px, py, (2 + i % 7) * size, (1 + i % 4) * size}, (Vector2){0},
                         i + age * (i % 9) * 70, Fade(i % 4 ? black : ORANGE, opacity));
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
        piece(ARC, x + 2 * k, y + (10 - 4 * raise) * k, 10 * k, k, -.59f + .73f * raise, -.14f, 0);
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
    DrawRectangle(x - 92, y - 92, 184, 184, (Color){5, 22, 25, 224});
    reticle(x, y, 92, 92, MINT);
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

static void orbit(Sky layer, float travel, float rise)
{
    sky(layer, travel, rise);
    // The sun grazes the limb of the planet, which curves away to the left.
    float x = 553 - travel, y = 93 + rise;
    Color tint = layer == LAVA ? ORANGE : (Color){255, 202, 111, 255};
    glow(x, y, 169, 90, tint, .58f);
    glow(x, y, 191, 8, tint, .75f);
    glow(x, y, 39, 36, CREAM, .86f);
    DrawCircle(x, y, 5, CREAM);
}

static void cockpit(float t, bool royal, bool hit, float alarm, float jolt)
{
    if (hit)
        sky(VALLEY, t * 90, jolt - t * 12);
    else
        orbit(royal ? LAVA : DAWN, 74 + 11 * t, 3 * sinf(t));
    wash(black, .32f);
    Matrix cabin = transform(260 - 3 * t, 144 + jolt, -186, 1.27f + t * .009f, -.024f + .012f * t,
                             -.062f + .018f * t, .03f);
    beginSet(.83f, 2, royal ? 0 : .58f);
    setPiece(royal ? ROYAL_BRIDGE : COCKPIT, cabin);
    endCast();
    if (royal)
    {
        glow(54, 100, 158, 158, ORANGE, .22f);
        return;
    }
    for (int i = -1; i <= 1; i += 2)
    {
        Vector2 v = point(cabin, 237 * i, 73, 11);
        glow(v.x, v.y, 133, 90, RED, .2f + alarm);
    }
}

static void warning(float t, bool hit, float pulse)
{
    DrawRectangle(322, 85, 152, 100, Fade(black, .9f));
    reticle(398, 135, 76, 50, ORANGE);
    label(hit ? "ENGINE HIT" : "LOCK ON", 398, 98, 2, CREAM, true);
    if (hit)
    {
        label("THRUST", 342, 127, 1, AMBER, false);
        label("FAIL", 430, 127, 1, ORANGE, false);
        for (int i = 0; i < 16; i++)
            DrawRectangle(342 + 7 * i, 141, 5, 14, i < 14 - 15 * ease(t) ? ORANGE : MAROON);
    }
    else
    {
        DrawLine(338, 147, 458, 147, Fade(ORANGE, .46f));
        DrawCircleLines(419, 147, 24, Fade(ORANGE, .62f));
        DrawCircleLines(419, 147, 13, Fade(ORANGE, .62f));
        DrawTriangle((Vector2){416, 142}, (Vector2){416, 152}, (Vector2){426, 147}, MINT);
        for (int i = -1; i <= 1; i += 2)
        {
            float x = 342 + 27 * t + 5 * i, y = 147 + i * (17 - 4 * t);
            DrawRectangle(x - 9, y, 11, 1, RED);
            DrawPoly((Vector2){x, y}, 4, 4, 0, ORANGE);
            glow(x, y, 33, 25, RED, 1);
        }
    }
    glow(398, 104, 187, 98, RED, .36f + pulse * .53f);
}

// Keep the motor blades and the hanging service cables attached to the
// bridge as the camera passes the two towers.
static void floodplain(float travel, float rise, float size)
{
    sky(VALLEY, 65 + 84 * travel, rise * .49f);
    sky(FALLS, 248 * travel, rise);
    Matrix dam = transform(256 + (.5f - travel) * 594, 214 + 2 * rise, -220, 1.35f * size, 0,
                           .34f - travel * .57f, -.06f);
    beginSet(.93f, 1, 0);
    setPiece(AQUEDUCT, dam);
    for (int s = -1; s <= 1; s += 2)
        setPiece(IMPELLER, local(dam, 175 * s, 32, 34, s * clockTime * 2.45f));
    endCast();
    for (int j = 0; j < 2; j++)
    {
        Vector2 from = point(dam, -147, 97, -8);
        for (int i = 1; i <= 24; i++)
        {
            float u = i / 24.f;
            Vector2 to = point(dam, -147 + 294 * u, 97 - (123 + 65 * j) * u * (1 - u), -8);
            DrawLineV(from, to, Fade(black, .63f));
            from = to;
        }
    }
}

static void chase(float t)
{
    float u = t / 3.2f;
    floodplain(u, 21, .71f);
    speedLines(t, -.06f);
    Matrix high = craft(INTERCEPTOR, 16 + 130 * u, 77 + 21 * u, .46f + .47f * u,
                        .03f, -.29f, .42f + .18f * u, 1.45f);
    Matrix low = craft(INTERCEPTOR, -60 + 190 * u, 165 - 23 * u, .82f + .39f * u,
                       -.10f, -.12f, -.41f, 1);
    float x = 333 + 19 * sinf(t * 3), y = 142 + 32 * sinf(t * 2.35f);
    Matrix ship = craft(KESTREL, x, y, 1.8f - .42f * u, .06f * sinf(6 * t), .41f, .53f * cosf(t * 3), 1.25f);
    Vector2 engine = point(ship, -48, 1, 9);
    for (int i = 0; i < 4; i++)
    {
        // The last bolt reaches the exposed engine on the explosion cue.
        float p = (t - .55f * i - .96f) / .30f;
        if (p < 0 || p > (i == 3 ? 1 : 2.4f))
            continue;
        Vector2 a = point(i % 2 ? low : high, 26, 7, 32);
        float dx = engine.x - a.x;
        float dy = engine.y - a.y + (i == 3 ? 0 : i % 2 ? 51 : -49);
        Vector2 tip = {a.x + dx * p, a.y + dy * p};
        Vector2 tail = {tip.x - dx * .18f, tip.y - dy * .18f};
        DrawLineEx(tail, tip, 4, RED);
        DrawLineEx(tail, tip, 1.6f, CREAM);
        glow(tip.x, tip.y, 63, 29, RED, 1);
    }
    detonate(engine.x, engine.y, 57, t - 2.91f);
}

static void descent(float t)
{
    float u = t / 3.6f;
    floodplain(.13f + u * .78f, 30 - 64 * u, .61f + .56f * u);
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
    floodplain(.51f + t * .014f, -10, 1.18f);
    wash((Color){12, 31, 33, 255}, .29f);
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
        orbit(DAWN, 82 + 71 * u, 15 - 29 * u);
        camera(415 + 144 * u);
        craft(KESTREL, -76 + 481 * u, 190 - 78 * u, 2.1f - 1.64f * u, .17f, .68f - .6f * u, .55f - .74f * u,
              1.31f);
        label("FLOODGATE   /   LOW ORBIT", 29, 215, 1, CREAM, false);
    }
    else if (t < 8.5f)
    {
        float u = (t - 4) / 4.5f;
        cockpit(t - 4, false, false, 0, 0);
        pilot(178 - 8 * u, 180 + 2 * sinf(t * 4), 7.3f + u, -.12f, 0, false);
        if (t > 4.14f)
            transmission(t - 4.14f, false);
    }
    else if (t < 10.5f || (t >= 13.6f && t < 16))
    {
        bool hit = t > 13;
        float u = hit ? t - 13.6f : t - 8.5f;
        float pulse = .35f + .35f * sinf(u * 9);
        float j = hit ? shake(7 * (1 - unit(u))) : 0;
        cockpit(u, false, hit, pulse, j);
        pilot(164 - u * 10, 225 + j, 12.6f + u * .67f, -.16f + .28f * ease(u * 2), pulse, false);
        warning(u, hit, pulse);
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
        floodplain(.64f - u * .02f, -21, 1.17f);
        wash((Color){12, 31, 33, 255}, .44f);
        DrawRectangleGradientV(0, 138, 512, 150, BLANK, black);
        pilot(160 + 7 * u, 161, 6.9f - .49f * u, -.25f + .26f * ease(u), 0, true);
        sparks(t, 55);
        if (u > 1.3f)
        {
            DrawRectangle(276, 57, 198, 78, Fade(black, .69f));
            label("MISSION  01", 375, 66, 1, MINT, true);
            label("FLOODGATE", 375, 82, 3, AMBER, true);
            DrawRectangle(300, 111, 150 * ease(u - 1.3f), 1, CREAM);
            if (u > 1.7f)
                label("RECOVER ALL THREE SHIP PARTS", 375, 120, 1, CREAM, true);
        }
    }
}

static void darkOrbit(float t)
{
    int drift = (int)(t * 6);
    DrawTexture(horizon, -drift, -7, WHITE);
    unsigned seed = 173;
    for (int i = 0; i < 261; i++)
    {
        seed = seed * 1664525u + 1013904223u;
        int x = ((int)(seed >> 16) - (int)(t * (i % 3 ? 1 : 3)) + WIDTH) % WIDTH;
        int y = (seed & 65535) % HEIGHT;
        float u = x + drift;
        if (y > 161 + .17f * u + .00093f * u * u)
            continue;
        Color star = i % 4 ? (Color){147, 186, 239, 255} : CREAM;
        DrawPixel(x, y, Fade(star, .24f + (i % 7) * .1f));
        if (!(i % 37))
        {
            DrawRectangle(x - 1, y, 3, 1, Fade(star, .62f));
            DrawRectangle(x, y - 2, 1, 5, Fade(star, .51f));
        }
    }
}

static Vector2 carrier(Matrix m, float exposure, float windows, float doors, float beam)
{
    beginSet(exposure, windows, beam);
    setPiece(PRISON, m);
    setPiece(PORT_DOOR, local(m, -35 * doors, 0, 0, 0));
    setPiece(STARBOARD_DOOR, local(m, 35 * doors, 0, 0, 0));
    endCast();
    return point(m, 0, -32, 0);
}

static void beamCone(Vector2 source, float width, float level)
{
    Vector2 a = {source.x - width * .4f, source.y}, b = {source.x + width * .4f, source.y};
    Vector2 c = {source.x - width, 251}, d = {source.x + width, 251};
    DrawTriangle(a, c, d, Fade(ice, level));
    DrawTriangle(a, d, b, Fade(ice, level));
}

static void docking(float u)
{
    darkOrbit(2.6f + u);
    float reveal = ease(u / 1.18f), push = ease((u - 2.1f) / 2.5f);
    float doors = ease((u - .82f) / .81f) * (1 - ease((u - 4.12f) / .45f));
    float beam = ease((u - 1.53f) / .26f) * (1 - ease((u - 4) / .42f));
    float pull = ease((u - 1.91f) / 2.27f);
    camera(846 - 260 * push);
    Matrix m = transform(255 + 14 * (1 - reveal), 84 + 28 * reveal - 28 * push, -68,
                         1.41f - .32f * reveal + .67f * push, .078f - .12f * reveal + .044f * push,
                         -.42f + u * .113f, -.158f - .26f * push);
    Vector2 bay = carrier(m, .11f + .89f * reveal, ease((u - .13f) / .96f), doors, beam);
    if (beam > 0)
    {
        beamCone(bay, 69, .14f * beam);
        beamCone(bay, 49, .19f * beam);
        beamCone(bay, 26, .12f * beam);
        for (int i = 0; i < 37; i++)
        {
            float v = 1 - fmodf(i * .317f + u * (.56f + .033f * (i % 9)), 1);
            float x = bay.x + (18 + 34 * v) * sinf(17 * i);
            float y = bay.y + (250 - bay.y) * v;
            DrawRectangle(x, y, 1, 2 + i % 6, Fade(MINT, beam * .67f * (1 - v)));
        }
        glow(bay.x, bay.y, 128, 58, ice, beam * .79f);
        glow(bay.x, bay.y, 86, 12, CREAM, beam * .77f);
    }
    if (pull < 1)
    {
        float x = 151 + (bay.x - 151) * ease(u / 1.84f);
        float y = 206 + (bay.y - 206) * pull + sinf(u * 7) * 2;
        float size = (.74f - .22f * reveal) * (1 - .93f * pull);
        craft(KESTREL, x, y, size, .12f + .46f * pull, .28f + pull, .39f + 2.65f * pull,
              .8f * (1 - ease((u - 1.5f) * 2)));
        glow(x, y - size * 15, 103 * size, 45 * size, ice, beam * .5f);
    }
}

static void hangar(float t, bool escape)
{
    darkOrbit(t);
    DrawRectangle(0, 237, WIDTH, HEIGHT - 237, black);
    float x = escape ? 365 - 112 * t : 276 - 11 * t;
    Matrix m = transform(x, 144, -235, 1.34f, 0, .083f - .019f * t, 0);
    float alarm = .5f + .5f * sinf(t * (escape ? 13 : 6));
    beginSet(.64f + .12f * alarm, 1, .61f);
    setPiece(HANGAR, m);
    endCast();
    for (int i = -1; i < 2; i++)
    {
        Vector2 v = point(m, 60 + 200 * i, 88, -9);
        glow(v.x, v.y, 94, 60, RED, .27f + .5f * alarm);
    }
}

static void tractor(float t)
{
    if (t < 2.8f)
    {
        floodplain(.46f + t * .115f, -29 + 21 * t, 1.08f - .16f * t);
        craft(KESTREL, 113 + 43 * t * t, 235 - 27 * t * t, 1.65f - .22f * t, .42f + .18f * t, .15f, .23f * t,
              1.3f);
    }
    else if (t < 5.4f)
    {
        float u = t - 2.8f;
        darkOrbit(u);
        float eclipse = ease((u - .61f) * .51f);
        carrier(transform(564 - 282 * eclipse, -211 + 221 * eclipse, -164, 3.1f, -.16f, -.24f, -.23f),
                .043f, 0, 0, 0);
        craft(KESTREL, 42 + 103 * u, 185 - 20 * u, 1.53f - .25f * u, .14f, .29f, .22f, 1);
        wash(black, .52f * ease((u - 1.93f) * 1.5f));
    }
    else if (t < 10)
        docking(t - 5.4f);
    else
    {
        float u = t - 10;
        hangar(u, false);
        float land = ease(u / 1.36f), hullX = 149 - 10 * u;
        DrawEllipse(hullX, 220, 84 + 23 * land, 10, Fade(black, .32f + .32f * land));
        beginCast(.78f, .12f + .1f * sinf(u * 6), 0);
        piece(KESTREL, hullX, 139 + 40 * land, 0, 2.08f, .06f * (1 - land), .37f, -.13f);
        for (int i = 0; i < 2; i++)
        {
            float x = 469 + 63 * i - 30 * u, y = 252 + 2 * sinf(9 * u + i);
            leftFacing(TROOPER, x, y, 44, 2.89f, .04f);
            leftFacing(BOLT, x - 8, y - 62, 76, 2.9f, -.11f);
        }
        piece(WATCHER, 281 - 17 * u, 101 + 11 * sinf(2 * u), 111, 1.45f, .13f, .24f, 0);
        endCast();
        wash(ice, 1 - u * 3);
    }
}

static void salvage(float travel, float rise)
{
    sky(MESA, 49 + 66 * travel, rise * .57f);
    sky(WRECKAGE, 8 + 154 * travel, rise);
    Matrix tower = transform(668 - 262 * travel, 267 + rise * 2, -218, 1.35f, 0, -.26f + travel * .37f, 0);
    beginSet(.91f, 1, 0);
    setPiece(CRANE, tower);
    Matrix pulley = local(tower, -122, 158, 0, .13f * sinf(2 * clockTime));
    setPiece(GRAB, local(pulley, 0, -110, 0, 0));
    endCast();

    // Sand blowing across the nearer wrecks.
    for (int i = 0; i < 63; i++)
    {
        int x = 533 - (int)(i * 197 + clockTime * (45 + i % 8 * 13)) % 561;
        int y = 199 + 38 * sinf(i * 3.4f) + 6 * sinf(i + clockTime * 2);
        DrawRectangle(x, y, 2 + i % 17, 1, Fade(CREAM, .36f));
    }
}

static void meltdown(float t)
{
    if (t < 2.25f)
    {
        hangar(t, true);
        detonate(193, 175, 84, t - .45f);
        detonate(361, 137, 113, t - 1.4f);
        craft(POD, 99 + 105 * t * t, 185 - t * t * 22, 2.2f + .43f * t, .23f, -.41f, t * 2, 1.55f);
        sparks(t, 93);
        wash(RED, .13f + .08f * sinf(t * 13));
    }
    else if (t < 7.35f)
    {
        float u = t - 2.25f;
        darkOrbit(1.7f * u);
        Matrix m = transform(256, 116 + shake(unit(u) * 2), -94 - 142 * u, 1.12f,
                             -.032f - .056f * u, .21f + .14f * u, -.3f);
        if (u < 1.8f)
            carrier(m, 1, 1 - ease(u - .35f), 1, 0);
        static const Vector2 breaches[] = {{-161, 17}, {-56, 9}, {133, -14}, {-94, -9}, {20, 26},
                                           {176, 12}, {-126, 5}, {58, -31}, {0, 0}};
        for (int i = 0; i < 9; i++)
        {
            Vector2 v = point(m, breaches[i].x, breaches[i].y, 36);
            detonate(v.x, v.y, i % 2 ? 31 : 48, u - i * .16f);
        }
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
        salvage(.1f + .12f * u, 25 - 13 * u);
        float x = 48 + 135 * u, y = 47 + 44 * u + 20 * u * u;
        if (u < 1.93f)
        {
            speedLines(u, .46f);
            craft(POD, x, y, 1.23f - .42f * u, -.61f, -.27f, 4 * u, .61f);
            glow(x, y, 93, 76, ORANGE, .87f);
        }
        detonate(296, 196, 59, u - 1.84f);
        if (u > 1.84f)
            fragments(296, 196, u - 1.84f, .73f);
        sparks(u, 33);
        wash(black, 1 - u * 2);
    }
}

static Matrix citadel(float travel, float size, float tremor)
{
    sky(CALDERA, 91 + travel * 73, tremor);
    Matrix keep = transform(628 - 409 * travel, 203 + tremor, -265, size * 1.42f, 0, -.51f + travel * .61f,
                            -.08f);
    beginSet(.86f, 1, 0);
    setPiece(CITADEL, keep);
    endCast();
    for (int s = -1; s <= 1; s += 2)
    {
        Vector2 v = point(keep, s * 94, -42, 12);
        glow(v.x, v.y, 118, 110, ORANGE, .41f + .13f * sinf(13 * clockTime + s));
        v = point(keep, s * 61, 0, 39);
        glow(v.x, v.y, 81, 102, RED, .28f);
    }
    return keep;
}

static void logbook(float t)
{
    if (t < 3)
    {
        salvage(.24f + .06f * t, -5);
        wash((Color){33, 17, 26, 255}, .37f);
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
        salvage(.1f + .35f * u, -9 + u * 11);
        craft(SMUGGLER, 84 + 69 * u * u, 189 - 38 * u, 1.6f - .33f * u, .19f, .42f, .33f, 1.8f);
    }
    else
    {
        float u = t - 5.6f;
        citadel(.11f + .21f * u, .7f + .145f * u, 0);
        craft(SMUGGLER, 33 + 143 * u, 94 + 22 * u, 1.29f - .4f * u, -.17f, .83f, .34f, .83f);
        sparks(u, 92);
        wash(black, 1 - u * 3);
    }
}

static void victory(float t)
{
    if (t < 4.2f)
    {
        Matrix keep = citadel(.38f + .179f * t, 1.14f - .091f * t, shake(3));
        static const Vector2 hits[] = {{-145, 41}, {0, 19}, {63, 105}, {166, 25}, {-62, 66},
                                       {107, -8}, {-115, 32}, {0, 61}, {-58, -7}};
        for (int i = 0; i < 9; i++)
        {
            Vector2 v = point(keep, hits[i].x, hits[i].y, 25);
            detonate(v.x, v.y, i % 3 ? 40 : 60, t - .33f * i);
        }
        Vector2 door = point(keep, 0, 19, 42);
        if (t > .33f)
            fragments(door.x, door.y, t - .33f, 1.1f);
        craft(ROYAL, 130 + 28 * t * t, 208 - 10 * t * t, 1.32f + .14f * t, .16f * t, -.31f, .31f * t, 1.54f);
        sparks(t, 115);
    }
    else if (t < 6)
    {
        float u = t - 4.2f;
        orbit(LAVA, 75 + 41 * u, -25 + 29 * u);
        craft(ROYAL, 45 + 136 * u, 188 - 34 * u, 2.3f - .71f * u, .13f, .42f, .69f - .5f * u, 1.42f);
    }
    else if (t < 9.6f)
    {
        cockpit(t - 6, true, false, 0, 0);
        pilot(170, 186, 7.8f, -.1f + .12f * ease(t - 7), 0, false);
        transmission(t - 6, true);
    }
    else
    {
        float u = t - 9.6f;
        orbit(LAVA, 90 + 11 * u, 4 + 8 * u);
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

static void letterbox(void)
{
    DrawRectangle(0, 0, WIDTH, PICTURE_TOP, black);
    DrawRectangle(0, PICTURE_END, WIDTH, HEIGHT - PICTURE_END, black);
}

static void subtitles(void)
{
    const Line *lines[] = {captureLines, escapeLines, logLines, victoryLines};
    const Line *line = game.mode == INTRO ? openingLines : lines[game.stage];
    while (clockTime > line->end)
        line++;
    letterbox();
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
    bool playing = !game.waitingForAudio && (game.mode == INTRO || game.mode == LAUNCH);
    bool preview = game.waitingForAudio && game.time >= .5f;
    if (game.mode == BRIEFING)
    {
        darkOrbit(5 + 4 * sinf(clockTime * .13f));
        glow(90, 121, 427, 320, (Color){34, 123, 184, 255}, .54f);
        pilot(156, 204, 9.2f, -.063f, 0, false);
        DrawRectangleGradientV(0, 236, WIDTH, 52, BLANK, Fade(black, .8f));
    }
    else if (game.waitingForAudio)
    {
        if (preview)
        {
            opening(1.9f);
            letterbox();
        }
    }
    else if (game.mode == CLEARED)
    {
        if (game.stage == FLOODGATE)
            hangar(0, false);
        else if (game.stage == STARBASE)
            salvage(.19f, 0);
        else
            citadel(.66f, 1.24f, 0);
        wash(black, .21f);
        pilot(81, 244, 4.82f, .01f, 0, false);
        beginCast(1.15f, 0, 0);
        if (game.stage == FLOODGATE)
        {
            piece(MECH, 421, 238, 0, 1.94f, 0, -.26f, 0);
            piece(FIST, 356, 237, 41, 1.95f, -.15f, -.16f, 0);
            piece(FIST, 471, 237, 41, 1.95f, .12f, -.16f, 0);
        }
        else if (game.stage == STARBASE)
        {
            leftFacing(SNIPER, 428, 259, -23, 1.68f, 0);
            piece(TANK, 406, 307, 0, 1.76f, 0, -.1f, 0);
            piece(CANNON, 363, 219, 44, 1.8f, .16f, -.1f, 0);
        }
        else
            piece(VARK, 425, 267, 0, 2.98f, 0, -.4f, 0);
        endCast();
    }
    else if (game.mode == ESCAPED)
    {
        orbit(LAVA, 97, 0);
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
    if (playing)
    {
        DrawRectangleGradientV(0, PICTURE_TOP, WIDTH, 43, Fade(black, .46f), BLANK);
        DrawRectangleGradientV(0, PICTURE_END - 51, WIDTH, 51, BLANK, Fade(black, .72f));
        wash(black, 1 - unit(clockTime * 2.7f) * unit((reel().length - clockTime) * 2.65f));
        subtitles();
    }
    drawUI();
    EndMode2D();
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    BeginShaderMode(grade);
    // The film texture is upside down. A zero-height aperture bypasses the
    // treatment on the title and results screens, which share this pass.
    Vector4 aperture = {WIDTH, HEIGHT, HEIGHT - PICTURE_END, (playing || preview) ? PICTURE_END - PICTURE_TOP : 0};
    SetShaderValue(grade, apertureLocation, &aperture, SHADER_UNIFORM_VEC4);
    DrawTexturePro(film.texture, (Rectangle){0, 0, WIDTH, -HEIGHT},
                   (Rectangle){0, 0, GetScreenWidth(), GetScreenHeight()}, (Vector2){0}, 0, WHITE);
    EndShaderMode();
    EndDrawing();
}
