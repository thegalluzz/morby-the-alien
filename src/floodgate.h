#ifndef FLOODGATE_H
#define FLOODGATE_H
#ifdef PLATFORM_WEB
// lib/webassembly is Raylib 5.5; its Mesh ABI differs from Windows 5.0.
#include "raylib_web.h"
#else
#include "raylib.h"
#endif
#include <math.h>
#include <stddef.h>

enum
{
    DEFAULT_VOLUME = 25,
    WIDTH = 512,
    HEIGHT = 288,
    FLOOR_Y = 226,
    FOES = 12,
    CRATES = 8,
    SHOTS = 96,
    PARTICLES = 300
};
typedef enum
{
    INTRO,
    BRIEFING,
    PRACTICE,
    TRAINED,
    PLAY,
    PAUSE,
    WRECK,
    REPAIR,
    POWERED,
    LAUNCH,
    ESCAPED,
    LOST
} Mode;
typedef enum
{
    GUARD,
    DRONE,
    WARDEN
} EnemyKind;
typedef enum
{
    PULSE,
    HOT,
    BOMB
} ShotKind;
typedef enum
{
    SPARK,
    CHIP,
    FIRE
} ParticleKind;
typedef enum
{
    BLIP,
    JUMP,
    SHOT,
    HIT,
    BOOM,
    ALARM,
    ENGINE,
    CHIME,
    SOUND_COUNT
} Cue;
typedef struct
{
    float x, y, vy, aim, shield, flash, fire, recoil, jump;
    int dir, hp;
    bool walk, duck;
} Pilot;
typedef struct
{
    float stride, hip, kick, x, y, dx, dy, tipX, tipY;
} Pose;
typedef struct
{
    EnemyKind type;
    float home, x, y, fire, flash, recoil, fall;
    int hp, dir, part, cycle;
    bool walk;
} Enemy;
typedef struct
{
    float x;
    int hp;
} Crate;
typedef struct
{
    float x, y, vy;
    bool dropped, taken;
} Part;
typedef struct
{
    float x, y, vx, vy, age;
    ShotKind kind;
    bool live;
} Shot;
typedef struct
{
    float x, y, vx, vy, life, age;
    ParticleKind kind;
} Particle;
typedef struct
{
    Mode mode, beforePause;
    float time, scene, remaining, cam, shake, notice;
    const char *message;
    int lesson, score, bombs, nextParticle;
    Pilot hero;
    Enemy foes[FOES];
    Crate crates[CRATES];
    Part parts[3];
    Shot shots[SHOTS];
    Particle particles[PARTICLES];
} Game;
typedef struct
{
    int dir;
    bool up, duck, jump, fire, bomb, mouse;
    Vector2 cursor;
} Input;

extern Game game;
typedef struct
{
    int volume;
    bool muted, screenShake;
} Settings;
extern Settings settings;
extern bool touch;
void applyVolume(void);
extern const char *partNames[3];
static inline float limit(float n, float lo, float hi) { return fminf(hi, fmaxf(lo, n)); }
static inline int collected(void) { return game.parts[0].taken + game.parts[1].taken + game.parts[2].taken; }
void resetGame(Mode mode);
void enter(Mode mode);
void tick(Input input, float dt);
Pose pose(Pilot p);
float objective(void);
void cue(Cue sound);
void loadScene(void);
void unloadScene(void);
void drawScene(void);
void drawUI(void);
void initInput(void);
void label(const char *text, int x, int y, int size, Color color, bool center);
#define CREAM CLITERAL(Color){255, 244, 201, 255}
#define AMBER CLITERAL(Color){255, 187, 51, 255}
#define MINT CLITERAL(Color){137, 255, 224, 255}
#define INK CLITERAL(Color){18, 21, 17, 255}
void handleInput(Input *input);
#endif
