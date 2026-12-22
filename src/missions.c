#include "floodgate.h"

// Each wave ends with its boss. Only Floodgate uses ship part IDs.
static const Spawn forest[] = {{345, GUARD},  {438, DRONE},     {574, GUARD, 1},  {730, SNAPPER},
                               {808, DRONE},  {960, MORTAR},    {1120, GUARD},    {1220, SNAPPER},
                               {1335, GUARD}, {1430, DRONE, 2}, {1600, MORTAR},   {1740, GUARD},
                               {1860, DRONE}, {1990, SNAPPER},  {2130, GUARD},    {2250, MORTAR},
                               {2370, DRONE}, {2490, SNAPPER},  {2740, WARDEN, 3}};
static const Spawn station[] = {{320, MARINE},  {478, CRAWLER},  {600, DRONE},    {745, MARINE},
                                {884, RELAY},   {1010, CRAWLER}, {1100, MARINE},  {1280, DRONE},
                                {1410, MARINE}, {1540, CRAWLER}, {1660, CRAWLER}, {1820, DRONE},
                                {1920, MARINE}, {2090, RELAY},   {2210, CRAWLER}, {2380, MARINE},
                                {2450, DRONE},  {2580, MARINE},  {2750, CRAWLER}, {3000, JAILOR}};
static const Spawn market[] = {
    {330, BURROWER},  {490, RIFLEMAN},  {630, GUARD},     {750, BURROWER},  {880, MORTAR},  {1030, RIFLEMAN},
    {1170, DRONE},    {1330, BURROWER}, {1460, GUARD},    {1610, RIFLEMAN}, {1750, MORTAR}, {1890, BURROWER},
    {2030, BURROWER}, {2140, RIFLEMAN}, {2270, GUARD},    {2410, DRONE},    {2570, MORTAR}, {2720, BURROWER},
    {2860, RIFLEMAN}, {3070, GUARD},    {3200, BURROWER}, {3430, KING}};
static const Spawn fortress[] = {
    {350, IMMORTAL},  {510, WASP},      {640, CRAWLER},  {815, IMMORTAL},  {955, WASP},     {1110, MARINE},
    {1260, CRAWLER},  {1400, IMMORTAL}, {1560, WASP},    {1690, RIFLEMAN}, {1860, CRAWLER}, {1990, WASP},
    {2160, IMMORTAL}, {2270, IMMORTAL}, {2410, WASP},    {2570, CRAWLER},  {2690, MARINE},  {2860, RIFLEMAN},
    {3000, IMMORTAL}, {3150, WASP},     {3320, CRAWLER}, {3430, IMMORTAL}, {3570, WASP},    {3840, OVERLORD}};

#define WAVE(a) (int)(sizeof(a) / sizeof((a)[0])), a
const Mission missions[STAGES] = {
    [FLOODGATE] = {"FLOODGATE",
                   "WARDEN",
                   "RECOVER ALL THREE PARTS",
                   "REPAIR YOUR SHIP BEFORE THE GATE CLOSES",
                   "SHIP",
                   90,
                   2908,
                   54,
                   {258, 501, 685, 864, 1012, 1280, 1490, 1680, 1910, 2050, 2320, 2580},
                   WAVE(forest)},
    [STARBASE] = {"STARBASE",
                  "THE JAILOR",
                  "DESTROY BOTH COOLANT RELAYS",
                  "BEAT THE JAILOR AND RUN FOR THE ESCAPE POD",
                  "POD",
                  95,
                  3550,
                  62,
                  {242, 530, 790, 970, 1210, 1480, 1710, 2010, 2280, 2510, 2800, 3190, 3380},
                  WAVE(station)},
    [BONEYARD] = {"THE BONEYARD",
                  "SCRAP KING",
                  "HUNT DOWN THE SCRAP KING",
                  "TAKE HIS FLIGHT LOG AND STEAL A FREIGHTER",
                  "SHIP",
                  100,
                  3630,
                  70,
                  {260, 565, 810, 1100, 1280, 1560, 1810, 1970, 2200, 2470, 2650, 2940, 3140},
                  WAVE(market)},
    [INFERNO] = {"INFERNO",
                 "OVERLORD VARK",
                 "COLLECT THE BOUNTY ON VARK",
                 "JUMP THE FIRE VENTS AND STEAL HIS STARSHIP",
                 "SHIP",
                 115,
                 4050,
                 90,
                 {260, 580, 900, 1180, 1470, 1760, 2070, 2340, 2490, 2780, 3080, 3370, 3500},
                 WAVE(fortress)}};

int ventX(int index)
{
    static const int vents[VENTS] = {740, 1340, 1920, 2620, 3240, 3670};
    return vents[index];
}

float ventTime(int index)
{
    // The last vent opens only during Vark's last stand.
    if (index == VENTS - 1 && (boss()->hp <= 0 || boss()->phase < 2))
        return 0;
    return fmodf(game.time + 1.37f * index, 3.6f);
}
