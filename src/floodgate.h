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
    ARMOR = 4,
    GRENADES = 4,
    FOES = 128,
    MAX_SPANS = 64,
    CRATES = 32,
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
    CLEARED,
    ESCAPED,
    LOST
} Mode;
typedef enum
{
    LEARN_MOVE, LEARN_JUMP, LEARN_DUCK, LEARN_FIRE, LEARN_AIM, LEARN_BOMB,
    LEARN_SLIDE, LEARN_CLIMB, LEARN_DROP, LEARN_COLLECT, LESSON_COUNT
} Lesson;
#define SUCCESS_TIME .95f
typedef enum
{
    GUARD,
    DRONE,
    SNAPPER,
    MORTAR,
    MARINE,
    CRAWLER,
    RELAY,
    RIFLEMAN,
    BURROWER,
    IMMORTAL,
    WASP,
    NEST,
    CREW,
    ROLLER,
    LASER,
    LOOKOUT,
    JETPACK,
    SAPPER,
    PIN,
    CARGO,
    CARRIER,
    DREDGER,
    SENTINEL,
    WARDEN,
    JAILOR,
    KING,
    OVERLORD
} EnemyKind;
typedef enum
{
    FLOODGATE,
    STARBASE,
    BONEYARD,
    INFERNO,
    STAGES
} Stage;
typedef enum
{
    STANDARD, VULCAN, ARC_GUN, RAIL, SCATTER, RIG, FLAMER, LAUNCHER, KIT
} Gear;
typedef struct
{
    int x;
    Gear gear;
    int y;
} Cache;
typedef enum
{
    NO_HINT, RUN_HINT, FIRE_HINT, GRENADE_HINT, JUMP_HINT, AIM_HINT, DUCK_HINT,
    LASER_HINT, SCOPE_HINT, VENT_HINT, CORE_HINT, DIVE_HINT, CHARGE_HINT, LOW_HINT,
    CATWALK_HINT, DROP_HINT, WINDOW_HINT, CARGO_HINT, SURGE_HINT, PLUNGE_HINT, ROLL_HINT,
    FLAME_HINT, ROCKET_HINT
} Hint;
#define HINT_BIT(h) (1u << (h))
typedef enum { HINTS_AUTO, HINTS_ALWAYS, HINTS_OFF, HINT_MODES } HintMode;
typedef enum
{
    STOMP, BARRAGE, SIGHT, RUSH, ARTILLERY, CROSS_FIRE, ORBITAL,
    AFTERSHOCK, SWEEP, CARPET, STORM
} Attack;
typedef struct
{
    Attack attack;
    float delay, target;
    int left;
} FollowUp;
typedef enum
{
    REGULAR, LOW_BURST, STRAFE, TWIN_MORTAR, REAR_DROP,
    DOOR, WINDOW, VAULT, FAST_ROPE, OUTFALL, MOTORCADE
} Tactic;
typedef struct
{
    int x;
    EnemyKind type;
    int part, drop;
    Tactic tactic;
    int wave;
} Spawn;
typedef struct
{
    const char *name, *boss, *order, *tip, *exitName;
    int seconds, exitX, bossHP;
    Cache crates[CRATES];
    int count;
    const Spawn *wave;
} Mission;
extern const Mission missions[STAGES];
typedef enum
{
    PULSE,
    HOT,
    SHELL,
    BOMB,
    ROLL_BOMB,
    AUTO_ROUND,
    ARC_ROUND,
    SLUG,
    RIG_ROUND,
    PELLET,
    FLAME,
    FIRE_LINE,
    ROCKET,
    SEEKER,
    SHOCK,
    BEAM,
    CHARGE,
    SWEEP_BEAM,
    SURGE,
    FALLING_PACK,
    COLUMN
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
    SIREN,
    FLYBY,
    TRACTOR,
    IMPACT,
    RICOCHET,
    HURT,
    THROW,
    LAND,
    FOOT,
    BREAK,
    BARK,
    SERVO_DASH,
    RIFLE,
    ZAP,
    CANNON_FIRE,
    LOCK_ON,
    VENT,
    WELD,
    RELAY_DOWN,
    BOSS_CALL,
    SONAR,
    SHUTTER,
    CHIRP,
    RAPIDS,
    TURBINE,
    WIND,
    EMBERS,
    KICK,
    SNARE,
    HAT,
    TOM,
    BASS,
    KEYS,
    STRINGS,
    BRASS,
    PLUCK,
    GUITAR,
    REED,
    GRENADE_BLAST,
    KNIFE,
    SPIN,
    DISCHARGE,
    RAIL_SHOT,
    SCATTER_SHOT,
    ARM_UP,
    STOMP_KICK,
    MARCH_SNARE,
    CRASH,
    PICK_BASS,
    HORN,
    POWER_CHORD,
    LEAD_GUITAR,
    RIFF_LEFT,
    RIFF_RIGHT,
    GRIT_BASS,
    STEEL_SNARE,
    FEEDBACK,
    BRAKE_DRUM,
    SHORT_STRINGS,
    CLEAN_GUITAR,
    SYNTH_BASS,
    RIDE,
    SOUND_COUNT
} Cue;
typedef struct
{
    float x, y, vy, aim, shield, flash, fire, recoil, jump;
    float throwing, slash, comboTime, slide, slideCooldown, hiss;
    float ledgeTime;
    int dir, hp, combo;
    bool walk, duck, kicked, underhand, onDeck;
} Pilot;
static inline bool grounded(Pilot p) { return !p.y || p.onDeck; }
typedef struct
{
    float stride, hip, kick, x, y, dx, dy, tipX, tipY;
} Pose;
typedef struct
{
    EnemyKind type;
    Tactic tactic;
    float home, x, y, fire, flash, recoil, fall, open, rush;
    int hp, dir, part, cycle, phase;
    bool walk;
} Enemy;
typedef struct
{
    float x;
    int hp;
    Gear gear;
    bool taken;
    float y;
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
    int target;
    unsigned pierced[(FOES + 31) / 32];
} Shot;
typedef struct
{
    Vector2 a, b;
    float life;
} Arc;
typedef struct
{
    float x, y, vx, vy, life, age;
    ParticleKind kind;
} Particle;
typedef struct
{
    int gate, wave, ropes;
    float elapsed, lift, go, spill;
} Crossing;
typedef struct
{
    Mode mode, beforePause;
    Stage stage;
    bool waitingForAudio, deployAfterIntro;
    int entryScore, relays;
    float time, scene, remaining, cam, shake, notice;
    const char *message;
    Lesson lesson;
    float lessonTime, success;
    int score, bombs, nextParticle;
    Gear gear;
    int ammo, plating;
    Hint hint;
    unsigned learned, dismissed;
    float hintTime, pickupTime, blastTime, blastX, blastY;
    Gear pickup;
    FollowUp follow;
    Crossing crossing;
    float collapse[MAX_SPANS];
    Arc arcs[3];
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
    bool up, duck, jump, fire, bomb, mouse, lob, touchAssist;
    float aimX, aimY, lobX;
    Vector2 cursor;
} Input;

extern Game game;
static inline bool trainingDeck(void)
{
    return game.lesson >= LEARN_CLIMB && (game.mode == PRACTICE || game.mode == TRAINED ||
           (game.mode == PAUSE && game.beforePause == PRACTICE));
}
static inline const Mission *mission(void) { return &missions[game.stage]; }
static inline Enemy *boss(void) { return &game.foes[mission()->count - 1]; }
static inline bool flying(EnemyKind kind) { return kind == DRONE || kind == WASP || kind == JETPACK; }
static inline bool beast(EnemyKind kind) { return kind == SNAPPER || kind == BURROWER; }
static inline bool infantry(EnemyKind kind)
{
    return kind == GUARD || kind == MARINE || kind == RIFLEMAN || kind == IMMORTAL ||
           kind == CREW || kind == LOOKOUT || kind == SAPPER;
}
static inline bool kneeling(Enemy e)
{
    return (e.tactic == LOW_BURST && e.fire < 1.05f) ||
           (e.type == SAPPER && (e.fire < .8f || e.recoil > 0));
}
static inline bool buried(Enemy e)
{
    return (e.type == BURROWER && e.fire > .4f) ||
           ((e.tactic == WINDOW || e.tactic == VAULT) && e.open > 0);
}
static inline bool hostile(ShotKind kind)
{
    return kind == HOT || kind == SHELL || kind == SHOCK || kind == BEAM || kind == COLUMN ||
           kind == CHARGE || kind == SWEEP_BEAM || kind == SURGE;
}
static inline bool elevated(EnemyKind kind)
{
    return flying(kind) || kind == LASER || kind == LOOKOUT || kind == CARRIER || kind == CARGO;
}
extern const char *gearNames[];
Attack nextAttack(Enemy e);
float grenadeRange(void);
typedef enum { DISPLAY_AUTO, DISPLAY_ARCADE, DISPLAY_TV, DISPLAY_SHARP, DISPLAY_COUNT } DisplayMode;
typedef enum
{
    MUSIC_OVERDRIVE, MUSIC_PURSUIT, MUSIC_STRIKE, MUSIC_ORIGINAL, MUSIC_ARCADE, MUSIC_HEAVY, MUSIC_OFF, SOUNDTRACKS
} Soundtrack;
typedef struct
{
    int volume;
    bool muted, screenShake;
    Soundtrack soundtrack;
    DisplayMode display;
    HintMode hints;
} Settings;
extern Settings settings;
extern bool touch;
void applyVolume(void);
extern const char *partNames[3];
static inline float limit(float n, float lo, float hi) { return fminf(hi, fmaxf(lo, n)); }
static inline int collected(void) { return game.parts[0].taken + game.parts[1].taken + game.parts[2].taken; }
void resetGame(Mode mode);
void beginIntro(bool deploy);
void startStage(Stage stage, int score);
bool canRetryBoss(void);
void retryBoss(void);
void finishMovie(void);
void updateMovie(float dt);
float ventTime(int index);
int ventX(int index);
enum
{
    VENTS = 15
};
void enter(Mode mode);
void tick(Input input, float dt);
Pose pose(Pilot p);
float objective(void);
void cue(Cue sound);
void cueAt(Cue sound, float x);
void loadAudio(void);
void updateAudio(void);
void unloadAudio(void);
void loadScene(void);
void unloadScene(void);
void drawScene(void);
void drawMoveGuide(void);
int enemyHP(EnemyKind type);
void loadUI(void);
void unloadUI(void);
void drawUI(void);
void initInput(void);
Input stickInput(Vector2 delta);
void label(const char *text, int x, int y, int size, Color color, bool center);
#define CREAM CLITERAL(Color){255, 244, 201, 255}
#define AMBER CLITERAL(Color){255, 187, 51, 255}
#define MINT CLITERAL(Color){137, 255, 224, 255}
#define INK CLITERAL(Color){18, 21, 17, 255}
void handleInput(Input *input);
#endif
