#include "sluice.h"

// The jump peaks at 68. A running jump reaches a 54-high span after 92
// units, with enough slack to start well before the painted lip.
const Walkway walkways[] = {
    {358, 582, 54}, {610, 802, 104}, {828, 988, 54},
    {1640, 1816, 54}, {1848, 2016, 104},
    {2230, 2390, 54}, {2430, 2654, 104}, {2710, 2918, 54}, {2934, 3126, 104},
    {3210, 3402, 54},

    {4032, 4192, 54}, {4256, 4448, 54},
    {4512, 4672, 54}, {4704, 4848, 104},
    {5104, 5280, 54}, {5336, 5544, 54}, {5576, 5752, 104},
    {5792, 5984, 54}, {6040, 6216, 54}, {6256, 6480, 104},

    {7030, 7190, 54}, {7432, 7608, 54}, {7640, 7816, 104},
    {8056, 8216, 54}, {8280, 8472, 54}, {8504, 8696, 104},
    {8864, 9040, 54}, {9080, 9176, 104},

    {9440, 9616, 54}, {9664, 9840, 54},
    {10184, 10344, 54}, {10368, 10560, 104},
    {10840, 11032, 54}, {11088, 11280, 54}, {11320, 11496, 104},
    {11592, 11736, 54}, {11760, 11920, 104},
    {12176, 12352, 54}, {12384, 12576, 104}, {12616, 12808, 54}, {12856, 13032, 54}
};
const int walkwayCount = sizeof(walkways) / sizeof(*walkways);

float landingHeight(float x, float from, float to)
{
    if (game.stage != FLOODGATE || game.mode != PLAY || !from || from < to)
        return 0;
    for (int i = 0; i < walkwayCount; i++)
    {
        Walkway w = walkways[i];
        if (x < w.left - 4)
            break;
        if (x <= w.right + 4 && from >= w.y && to <= w.y)
            return w.y;
    }
    return 0;
}
