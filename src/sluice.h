#ifndef MORBY_SLUICE_H
#define MORBY_SLUICE_H
#include "floodgate.h"

// Only the amber edges in the foreground support feet. The narrow, rusty
// spans on the aqueduct in the distance still move with the background.
typedef struct
{
    int left, right, y, travel;
} Walkway;
extern const Walkway walkways[];
extern const int walkwayCount;
float deckHeight(Walkway w, float time);
float landingHeight(float x, float from, float to, float dt);

enum { INTAKE, SPILLWAY, VIADUCT, PUMP_ROOM, OUTER_WALL, GATE_COUNT };
enum { GATE_FRAME = 466, DREDGER_HP = 78 };
#define ENTRY_TIME .88f
#define LIFT_TIME .72f
#define ROPE_TIME 2.45f
typedef struct
{
    int x, firstWave, lastWave, part;
    const char *name;
} Gate;
extern const Gate gates[GATE_COUNT];
static inline const Gate *nextGate(void)
{
    return game.stage == FLOODGATE && game.crossing.gate < GATE_COUNT ? &gates[game.crossing.gate] : NULL;
}
static inline bool barricaded(float x)
{
    const Gate *g = nextGate();
    return g && x >= g->x - 24;
}
static inline bool transportWave(void)
{
    return game.crossing.gate == VIADUCT && game.crossing.wave == gates[VIADUCT].firstWave + 1;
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
