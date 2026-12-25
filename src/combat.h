#ifndef MORBY_COMBAT_H
#define MORBY_COMBAT_H
#include "floodgate.h"

// Shared by the simulation, weapons and scripted encounters.
enum { SWEEP_TOP = 118, SWEEP_BOTTOM = 40 };
#define SWEEP_TIME 1.32f

void tell(const char *text);
void spray(float x, float y, int count, ParticleKind kind);
void blast(float x, float y, bool big);
Shot *shoot(float x, float y, float vx, float vy, ShotKind kind);
float center(Enemy e);
void strike(Enemy *enemy, int amount);
int enemyHP(EnemyKind type);
void hurt(void);
void armPilot(Input input, float dt);
void collectGear(void);
void projectiles(float dt);
void fieldHints(void);

#endif
