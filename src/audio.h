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
    bool paused, musicOff;
} Arrangement;

void buildBank(Sample bank[SOUND_COUNT]);
void initMixer(void);
void mixAudio(void *data, unsigned frames);
void freeMixer(void);
int tempo(Arrangement song);
void scoreStep(Arrangement song, int step);
// Pitched instruments are sampled at middle C (bass and guitar two octaves below).
void note(Cue id, int semitones, float level, float pan, float seconds);
void ambience(Cue id, float pitch, float level, float pan);

#endif
