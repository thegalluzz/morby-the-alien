#ifndef MODELS_H
#define MODELS_H
#include "floodgate.h"

typedef enum
{
    SCOUT,
    CREST,
    TAIL,
    THIGH,
    GREAVE,
    BOOT,
    ARM,
    PAULDRON,
    ARC,
    RAIDER,
    SHIN,
    BOLT,
    FLIER,
    GUARDIAN,
    CLAW,
    ROAD0,
    ROAD1,
    ROAD2,
    BOX,
    CELL,
    POST,
    FERN,
    SKIFF,
    GYRO,
    DRIVE,
    // campaign.bin
    GATOR,
    SANDJAW,
    TALON,
    TROOPER,
    SNIPER,
    ELITE,
    HOWITZER,
    WATCHER,
    HORNET,
    SERVO,
    MECH,
    FIST,
    TANK,
    CANNON,
    VARK,
    WING,
    DECK,
    GANTRY,
    DUNES,
    SALVAGE,
    BASALT,
    SPIRE,
    KESTREL,
    INTERCEPTOR,
    POD,
    SMUGGLER,
    ROYAL,
    // starbase.bin
    PRISON,
    PORT_DOOR,
    STARBOARD_DOOR,
    HANGAR,
    // cinema.bin
    COCKPIT,
    AQUEDUCT,
    IMPELLER,
    CRANE,
    GRAB,
    CITADEL,
    ROYAL_BRIDGE,
    // arsenal.bin
    CHAINGUN,
    COIL,
    LANCE,
    BLUNDERBUSS,
    WALKER,
    AUGER,
    FRAG_GRENADE,
    PILLBOX,
    MINE,
    WINCH,
    PERCH,
    FIELD_KIT,
    BURNER,
    ROCKET_TUBE,
    BLADE,
    JET_SUIT,
    BLAST_SUIT,
    CHARGE_WHEEL,
    // sluice.bin
    CATWALK,
    TRESTLE,
    PUMP_HOUSE,
    GALLERY,
    SLAT,
    LIFT,
    SHUTTER_GATE,
    SHEAR_PIN,
    DREDGER_HULL,
    RAM,
    DROPSHIP,
    DEMO_PACK,
    TRUSS,
    LIFT_ROD,
    LIFT_BASE,
    // levels.bin
    BALCONY,
    FREIGHT,
    RAMPART,
    SENTINEL_BODY,
    GUN_TRUCK,
    CELL_WINDOW,
    WRECK_WINDOW,
    BASTION_WINDOW,
    MESH_COUNT
} ModelId;

extern Mesh cast[MESH_COUNT];
void loadCinema(void);
void unloadCinema(void);
void drawMovie(void);
void loadScreen(void);
void unloadScreen(void);
void beginPicture(Color background);
void endPicture(bool cinema, int top, int bottom);

// rlgl is part of the bundled Raylib library. Mirrored meshes reverse winding.
void rlDisableBackfaceCulling(void);
void rlEnableBackfaceCulling(void);
#ifdef PLATFORM_WEB
#define VERT "#version 100\n"
#define FRAG "#version 100\nprecision highp float;\n"
#define SAMPLE ""
#else
#define VERT "#version 330\n#define attribute in\n#define varying out\n"
#define FRAG "#version 330\n#define varying in\nout vec4 pixel;\n#define gl_FragColor pixel\n"
#define SAMPLE "#define texture2D texture\n"
#endif
#endif
