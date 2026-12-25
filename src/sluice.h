#ifndef MORBY_SLUICE_H
#define MORBY_SLUICE_H
#include "floodgate.h"

// Only the amber edges in the foreground support feet. The narrow, rusty
// spans on the aqueduct in the distance still move with the background.
typedef struct
{
    int left, right, y;
} Walkway;
extern const Walkway walkways[];
extern const int walkwayCount;
float landingHeight(float x, float from, float to);

#endif
