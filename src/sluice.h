#ifndef MORBY_SLUICE_H
#define MORBY_SLUICE_H
#include "floodgate.h"

// Only foreground spans support feet. The same geometry drives drawing
// and landing, including travel and the instant a span gives way.
typedef enum { SOLID_SPAN, FRAGILE, RETRACTING } SpanKind;
typedef struct
{
    int left, right, y, travel;
    SpanKind kind;
} Walkway;
float deckHeight(Walkway w, float time);
float spanWidth(int index);
float lavaHeight(void);
void updateSpans(float dt);
float landingHeight(float x, float from, float to, float dt);

enum { INTAKE, SPILLWAY, VIADUCT, PUMP_ROOM, OUTER_WALL, GATE_COUNT };
enum { GATE_FRAME = 466, DREDGER_HP = 78 };
#define ENTRY_TIME .88f
#define LIFT_TIME .72f
#define ROPE_TIME 2.45f
typedef enum { SQUAD, SLUICE, COOLANT, EMITTERS, CONVOY, SECURITY, SIEGE, MAGMA } Battle;
typedef struct
{
    int x, firstWave, lastWave, part;
    const char *name;
    Battle battle;
} Gate;
typedef struct
{
    const Walkway *spans;
    int count;
    Gate gates[GATE_COUNT];
} Route;
extern const Route routes[STAGES];
static inline const Route *route(void) { return &routes[game.stage]; }
static inline const Gate *nextGate(void)
{
    return game.crossing.gate < GATE_COUNT ? &route()->gates[game.crossing.gate] : NULL;
}
static inline bool barricaded(float x)
{
    const Gate *g = nextGate();
    return g && x >= g->x - 24;
}
static inline bool transportWave(void)
{
    return game.stage == FLOODGATE && game.crossing.gate == VIADUCT && game.crossing.wave == 5;
}
static inline bool doorway(Tactic t) { return t == DOOR || t == WINDOW || t == VAULT; }
void updateCrossing(float dt);
void limitCrossing(Pilot *p);
void moveDredger(Enemy *e, float dt);
float barrelAngle(const Enemy *e);
void moveCarrier(Enemy *e);
const Enemy *dredger(void);
int pinsLeft(void);

#endif
