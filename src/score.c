#include "audio.h"

// Each bar has 16 steps. Pitches are semitone offsets from C, with the
// tonic and quality of each chord shared by the bass, pads and lead.
typedef struct
{
    int root, third;
} Chord;
static const Chord changes[STAGES][8] = {
    [FLOODGATE] = {{2, 3}, {2, 3}, {-2, 4}, {0, 4}, {2, 3}, {5, 4}, {-5, 3}, {-3, 4}},
    [STARBASE] = {{-5, 3}, {-5, 3}, {-2, 4}, {-4, 4}, {-5, 3}, {3, 4}, {0, 3}, {2, 4}},
    [BONEYARD] = {{4, 3}, {5, 4}, {4, 3}, {2, 3}, {-3, 3}, {0, 4}, {5, 4}, {4, 4}},
    [INFERNO] = {{0, 3}, {-4, 4}, {-2, 4}, {-5, 3}, {0, 3}, {3, 4}, {1, 4}, {-5, 4}}
};

int tempo(Arrangement song)
{
    if (song.soundtrack == MUSIC_HEAVY)
    {
        if (song.track == MENU) return 108;
        if (song.track == RUN) return 148;
        if (song.track == DUEL) return 172 + 6 * song.phase;
    }
    if (song.soundtrack == MUSIC_ARCADE)
    {
        if (song.track == MENU) return 128;
        if (song.track == RUN) return 156;
        if (song.track == DUEL) return 180 + 6 * song.phase;
    }
    static const int bpm[] = {126, 134, 112, 142};
    switch (song.track)
    {
    case MENU: return 90;
    case DEFEAT: return 78;
    case RUN: return bpm[song.stage];
    case DUEL: return bpm[song.stage] + 12 + 6 * song.phase;
    case EVACUATE: return 168;
    default: return 120;
    }
}

static void pad(Chord c, float level)
{
    note(STRINGS, c.root - 12, level, -.46f, 1.99f);
    note(STRINGS, c.root + c.third, level * .78f, .34f, 1.84f);
    note(STRINGS, c.root + 7, level * .68f, .52f, 1.73f);
}

static void drums(int bar, int s, bool heavy)
{
    if (s == 0 || s == 10 || (s == 6 && bar % 2 == 0) || (heavy && (s == 3 || s == 8 || s == 14)))
        note(KICK, 0, .31f, 0, 0);
    if (s == 4 || s == 12)
        note(SNARE, heavy ? -2 : 1, .26f, -.11f, 0);
    if (s % 2 == 0 || (heavy && s % 4 == 3))
        note(HAT, s % 4 ? 1 : -2, s % 4 ? .092f : .056f, .38f, 0);
    if (bar % 4 == 3 && s >= 13)
        note(TOM, 3 - (s - 13) * 4, .19f, (14 - s) * .44f, 0);
}

static void landscape(Stage stage, int bar, int s)
{
    static const Cue beds[] = {RAPIDS, TURBINE, WIND, EMBERS};
    if (!s)
        ambience(beds[stage], bar % 2 ? .93f : 1, .103f, bar % 2 ? .48f : -.48f);
    if (stage == FLOODGATE && bar % 4 == 1 && s == 7)
        ambience(CHIRP, bar % 8 == 1 ? .78f : 1.13f, .056f, .68f);
    if (stage == STARBASE && bar % 6 == 3 && s == 5)
        ambience(SHUTTER, .52f, .095f, -.63f);
    if (stage == BONEYARD && bar % 4 == 2 && s == 10)
        ambience(BREAK, .47f, .076f, .61f);
    if (stage == INFERNO && bar % 3 == 2 && s == 3)
        ambience(BOOM, .54f, .11f, -.55f);
}

static void missionScore(Arrangement song, int bar, int s)
{
    Stage stage = song.stage;
    bool duel = song.track == DUEL, rush = song.track == EVACUATE;
    Chord c = changes[stage][(bar + (duel ? 4 : 0)) % 8];
    int r = c.root;
    drums(bar, s, duel || rush || stage == INFERNO);
    if (!s && (bar % 4 == 0 || bar % 4 == 3 || duel))
        pad(c, .094f);
    if (s == 0 || s == 3 || s == 6 || s == 8 || s == 10 || s == 14)
        note(BASS, r + (s == 10 ? 7 : s == 14 ? 12 : 0), .22f, 0, s == 0 || s == 3 ? .28f : .19f);
    if (rush)
    {
        if (s % 2 == 0)
            note(KEYS, r + (s % 4 ? 7 : 12), .13f, s % 4 ? -.4f : .4f, .12f);
        if (bar % 2 == 0 && !s)
            ambience(SIREN, 1.21f, .105f, -.3f);
        return;
    }
    if (duel)
    {
        if (s == 0 || s == 3 || s == 6 || s == 10 || (song.phase && s % 4 == 1))
            note(GUITAR, r + (s == 10 ? 7 : 0), .122f, -.34f, .16f);
        if (s == 0 || s == 8 || (song.phase == 2 && s == 12))
            note(BRASS, r + (s == 8 ? c.third : 0), .15f, .17f, .41f);
    }
    // Syncopated horns, a gated station arpeggio, a reed answering plucked
    // strings in the desert, and palm-muted power chords at the fortress.
    switch (stage)
    {
    case FLOODGATE:
        if (s == 2 || s == 6 || s == 11 || s == 14)
            note(PLUCK, r + (s == 2 ? 7 : s == 6 ? 12 : s == 11 ? c.third : 7), .13f, .37f, .27f);
        if (!duel && (s == 0 || s == 3 || (s == 8 && bar % 2 == 0)))
            note(BRASS, r + (s == 3 ? c.third : s == 8 ? 7 : 0), .15f, -.27f, s == 8 ? .65f : .25f);
        break;
    case STARBASE:
        if (s % 2 == 0 || s == 7 || s == 13)
        {
            int seq[] = {0, 7, c.third, 12, 7, c.third, 7, 0};
            note(KEYS, r + seq[s / 2] + (s % 2 ? 12 : 0), .116f, s % 4 ? -.39f : .39f, .175f);
        }
        break;
    case BONEYARD:
        if (s == 0 || s == 6 || s == 10 || s == 13)
            note(PLUCK, r + (s == 0 ? -12 : s == 6 ? c.third : 7), .18f, -.41f, .4f);
        if (bar % 2 && (s == 2 || s == 5 || s == 8))
            note(REED, r + (s == 2 ? 7 : s == 5 ? c.third : 0), .139f, .27f, s == 8 ? .75f : .3f);
        if (s == 3 || s == 11)
            note(TOM, -4, .15f, .25f, 0);
        break;
    case INFERNO:
        if (!duel && (s % 4 == 0 || s == 3 || s == 10))
            note(GUITAR, r, .14f, -.31f, s == 12 ? .36f : .154f);
        if (s == 2 || s == 6 || s == 10 || s == 14)
            note(BRASS, r + (s == 14 ? c.third : 7), .132f, .36f, .19f);
        break;
    default: break;
    }
}

static void filmScore(Arrangement song, int bar, int s)
{
    // 120 BPM puts the cockpit cut at bar 2 and the dive at bar 8.
    static const Chord hunt[] = {
        {2, 3}, {-2, 4}, {-5, 3}, {-3, 4}, {-2, 4}, {2, 3}, {0, 4},
        {3, 4}, {2, 3}, {-3, 4}, {2, 3}, {-5, 3}, {-2, 4}, {0, 4}, {2, 3}
    };
    bool intro = song.track == OPENING;
    Chord c = intro ? hunt[bar % 15] : changes[song.stage][bar % 8];
    bool chase = intro ? bar >= 5 && bar <= 9 : song.stage == STARBASE || song.stage == INFERNO;
    if (intro && !bar && !s)
        ambience(ENGINE, .81f, .36f, -.24f);
    if (intro && bar == 10)
        return; // Give the crash and settling debris a full bar.
    if (!s)
    {
        pad(c, .15f);
        note(BASS, c.root, .26f, 0, 1.14f);
        note(TOM, -5, .31f, .08f, 0);
    }
    if (chase)
    {
        drums(bar, s, true);
        if (s % 4 == 2 || s == 7 || s == 15)
            note(GUITAR, c.root + (s == 15 ? 7 : 0), .14f, -.31f, .21f);
    }
    if ((intro && (bar < 2 || bar >= 12)) || (!intro && song.stage == INFERNO))
    {
        if (s == 0 || s == 6 || s == 9)
            note(BRASS, c.root + (s == 0 ? 0 : s == 6 ? 7 : c.third + 12), .23f, -.09f, s == 6 ? .3f : .69f);
    }
    else if (s == 0 || s == 6 || s == 10 || s == 13)
        note(KEYS, c.root + (s == 0 ? 7 : s == 6 ? 12 : s == 10 ? c.third : 7), .14f, .39f, .55f);
}

void scoreStep(Arrangement song, int step)
{
    int bar = step / 16, s = step % 16;
    if (song.track == MENU || song.track == RUN || song.track == DUEL || song.track == EVACUATE)
        landscape(song.stage, bar, s);
    if (song.track == DUEL && !step)
        ambience(BOSS_CALL, .88f + song.stage * .08f, .34f, 0);
    if (song.soundtrack == MUSIC_HEAVY)
    {
        heavyStep(song, bar, s);
        return;
    }
    if (song.soundtrack == MUSIC_ARCADE)
    {
        arcadeStep(song, bar, s);
        return;
    }
    switch (song.track)
    {
    case RUN:
    case DUEL:
    case EVACUATE:
        missionScore(song, bar, s);
        break;
    case OPENING:
    case TRANSITION:
        filmScore(song, bar, s);
        break;
    case DEFEAT:
        if (step <= 12 && !(s % 4))
        {
            note(BRASS, 2 - s / 2, .21f, 0, .67f);
            note(TOM, -s / 2, .19f, .11f, 0);
        }
        break;
    case CLEAR:
    case PAYDAY:
        if (step < 16 && s % 3 == 0)
        {
            static const int phrase[] = {2, 5, 9, 12, 14, 21};
            note(BRASS, phrase[s / 3], .19f, 0, .42f);
            note(BASS, 2, .21f, 0, .33f);
            note(SNARE, 0, .19f, .22f, 0);
            return;
        }
        if (!bar)
            break;
        // fall through
    case MENU:
    {
        Chord c = changes[FLOODGATE][bar % 8];
        if (song.track != MENU)
            landscape(song.stage, bar, s);
        if (!s)
        {
            pad(c, .115f);
            note(BASS, c.root, .168f, 0, .96f);
        }
        if (s == 0 || s == 6 || s == 9 || s == 12)
            note(KEYS, c.root + (s == 6 ? 7 : s == 9 ? c.third + 12 : 0), .129f, .27f, .72f);
        if (s == 3 || s == 10)
            note(PLUCK, c.root + (s == 3 ? c.third : 7), .105f, -.41f, .52f);
        break;
    }
    default: break;
    }
}
