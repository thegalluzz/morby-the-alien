#ifndef MORBY_AUDIO_H
#define MORBY_AUDIO_H

#include "floodgate.h"

// Private interface between the sample bank, sequencer and stereo mixer.
enum { RATE = 32000 };
typedef struct
{
    float *data;
    int frames;
} Sample;

typedef enum
{
    QUIET, OPENING, MENU, RUN, DUEL, EVACUATE, TRANSITION, CLEAR, DEFEAT, PAYDAY
} Track;

typedef struct
{
    Track track;
    Stage stage;
    int phase;
    bool paused;
    Soundtrack soundtrack;
} Arrangement;

typedef struct
{
    int root, third;
} Chord;

typedef enum { OPENING_RIFF, THEME, CHASE, BREAKDOWN, CLIMB, FINALE, SECTIONS } Section;

static inline bool floodgateMix(Soundtrack track)
{
    return track == MUSIC_OVERDRIVE || track == MUSIC_PURSUIT || track == MUSIC_STRIKE;
}

void buildBank(Sample bank[SOUND_COUNT]);
void initMixer(void);
void mixAudio(void *data, unsigned frames);
void freeMixer(void);
int tempo(Arrangement song);
void scoreStep(Arrangement song, int step);
void arcadeStep(Arrangement song, int bar, int s);
void heavyStep(Arrangement song, int bar, int s);
void chaseStep(Arrangement song, int bar, int s, Chord c, int nextRoot);
void strikeLead(int b, int s, float unit, bool strings, bool octave);
// GRIT_BASS is sampled at C1, other bass and rhythm guitars at C2, leads at C4.
void note(Cue id, int semitones, float level, float pan, float seconds);
void ambience(Cue id, float pitch, float level, float pan);

#endif
