#include "audio.h"
#include <stdatomic.h>

// Only the game thread writes commands. Only the raylib audio callback touches
// live voices and the sequencer. On the web the callback can start much later.
enum { QUEUE = 16, EFFECTS = 16, VOICES = 32 };
typedef struct
{
    Cue id;
    float pan;
} Effect;
typedef struct
{
    Arrangement song;
    Effect effects[EFFECTS];
    int count;
} Command;
typedef struct
{
    Cue id;
    float cursor, rate, left, right, sweep;
    int remaining;
    bool music;
} Voice;

static AudioStream stream;
static Sample bank[SOUND_COUNT];
static Command queue[QUEUE], pending;
static atomic_uint written, played;
static Arrangement current;
static Voice voices[VOICES];
static int count, step;
static double untilStep;
static float duck;

void applyVolume(void)
{
    if (IsAudioDeviceReady())
        SetMasterVolume(settings.muted ? 0.f : settings.volume / 100.f);
}

void cueAt(Cue id, float x)
{
    if (pending.count == EFFECTS || settings.muted || !settings.volume)
        return;
    // One blast for a simultaneous volley (including the King's three shells).
    for (int i = 0; i < pending.count; i++)
        if (pending.effects[i].id == id)
            return;
    float pan = (x - game.cam - WIDTH * .5f) / (WIDTH * .65f);
    pending.effects[pending.count++] = (Effect){id, limit(pan, -.78f, .78f)};
}

void cue(Cue id) { cueAt(id, game.cam + WIDTH * .5f); }

static Arrangement arrangement(void)
{
    bool paused = game.mode == PAUSE;
    Mode mode = paused ? game.beforePause : game.mode;
    Track track = MENU;
    if (mode == INTRO)
        track = OPENING;
    else if (mode == LAUNCH)
        track = TRANSITION;
    else if (mode == PLAY)
    {
        if (boss()->hp <= 0)
            track = game.stage == STARBASE ? EVACUATE : CLEAR;
        else
            track = boss()->home - game.cam < 510 ? DUEL : RUN;
    }
    else if (mode == CLEARED || mode == WRECK || mode == REPAIR || mode == POWERED)
        track = CLEAR;
    else if (mode == LOST)
        track = DEFEAT;
    else if (mode == ESCAPED)
        track = PAYDAY;
    Soundtrack soundtrack = settings.soundtrack;
    if (floodgateMix(soundtrack) && !(game.stage == FLOODGATE && track == RUN))
        soundtrack = MUSIC_ORIGINAL;
    if ((soundtrack == MUSIC_HEAVY || soundtrack == MUSIC_ARCADE) && track != MENU &&
        !(game.stage == FLOODGATE && (track == RUN || track == DUEL)))
        soundtrack = MUSIC_ORIGINAL;
    return (Arrangement){track, game.stage, boss()->phase, paused, soundtrack};
}

void updateAudio(void)
{
    Arrangement next = arrangement(), last = pending.song;
    unsigned end = atomic_load(&written);
    if (pending.count || next.track != last.track || next.stage != last.stage || next.phase != last.phase ||
        next.paused != last.paused || next.soundtrack != last.soundtrack)
    {
        if (end - atomic_load(&played) == QUEUE)
        {
            pending.count = 0;
            return; // Device suspended. Retry the latest scene on the next frame.
        }
        pending.song = next;
        queue[end % QUEUE] = pending;
        pending.count = 0;
        atomic_store(&written, ++end);
    }
    // A resumed browser context may still have delivered zero audio buffers.
    if (game.waitingForAudio && end == atomic_load(&played))
        game.waitingForAudio = false;
}

static void voice(Cue id, float rate, float level, float pan, int frames, bool music)
{
    int slot = count;
    if (count < VOICES)
        count++;
    else
    {
        slot = 0;
        for (int i = 1; i < count; i++)
            if (voices[i].remaining < voices[slot].remaining)
                slot = i;
    }
    int length = (int)((bank[id].frames - 1) / rate);
    if (frames && frames < length)
        length = frames;
    float sweep = id == FLYBY ? (sqrtf(1.61f) - sqrtf(.39f)) / length : 0;
    if (sweep)
        pan = -.61f;
    voices[slot] = (Voice){id, 0, rate, level * sqrtf(1 - pan), level * sqrtf(1 + pan),
                           sweep * level, length, music};
}

void note(Cue id, int semitones, float level, float pan, float seconds)
{
    if (current.soundtrack == MUSIC_OFF)
        return;
    // Leave room for gunfire, and keep the title quieter than the mission.
    if (current.soundtrack == MUSIC_OVERDRIVE)
        level *= .72f;
    else if (current.soundtrack == MUSIC_PURSUIT)
        level *= .77f;
    else if (current.soundtrack == MUSIC_STRIKE)
        level *= .80f;
    else if (current.soundtrack == MUSIC_ARCADE)
        level *= current.track == MENU ? .76f : .89f;
    else if (current.soundtrack == MUSIC_HEAVY)
        level *= current.track == DUEL ? .98f : .85f;
    voice(id, exp2f(semitones / 12.f), level, pan, (int)(seconds * RATE), true);
}

void ambience(Cue id, float pitch, float level, float pan)
{
    voice(id, pitch, level, pan, 0, false);
}

static void effect(Effect e)
{
    static const float gain[SOUND_COUNT] = {
        [BLIP] = .25f,       [JUMP] = .22f,        [SHOT] = .48f,       [HIT] = .35f,
        [BOOM] = .65f,       [ALARM] = .25f,       [ENGINE] = .43f,     [CHIME] = .34f,
        [SIREN] = .19f,      [FLYBY] = .38f,       [TRACTOR] = .36f,    [IMPACT] = .86f,
        [RICOCHET] = .19f,   [HURT] = .55f,        [THROW] = .32f,      [LAND] = .25f,
        [FOOT] = .11f,       [BREAK] = .35f,       [BARK] = .31f,       [SERVO_DASH] = .28f,
        [RIFLE] = .35f,      [ZAP] = .26f,         [CANNON_FIRE] = .48f, [LOCK_ON] = .23f,
        [VENT] = .42f,       [WELD] = .23f,        [RELAY_DOWN] = .38f, [BOSS_CALL] = .32f,
        [SONAR] = .24f,      [SHUTTER] = .28f,     [CHIRP] = .12f,       [GRENADE_BLAST] = .95f,
        [KNIFE] = .53f,      [SPIN] = .34f,        [DISCHARGE] = .41f,   [RAIL_SHOT] = .59f,
        [SCATTER_SHOT] = .63f, [ARM_UP] = .45f
    };
    static unsigned variation;
    variation = 1664525u * variation + 1013904223u;
    bool fixed = e.id == CHIME || e.id == BLIP || e.id == LOCK_ON || e.id == SONAR;
    float pitch = fixed ? 1 : .945f + (variation >> 24) * .00043f;
    if (e.id == IMPACT || e.id == HURT || e.id == BOOM || e.id == GRENADE_BLAST)
        duck = .52f;
    voice(e.id, pitch, gain[e.id], e.pan, 0, false);
}

static void receive(const Command *cmd)
{
    Arrangement next = cmd->song;
    bool change = next.track != current.track || next.stage != current.stage;
    bool switchMusic = next.soundtrack != current.soundtrack;
    bool cut = change && (current.track == TRANSITION || current.track == OPENING ||
                          next.track == OPENING || next.track == TRANSITION || next.track == MENU);
    for (int i = 0; i < count; i++)
    {
        Voice *v = &voices[i];
        if (cut || next.paused || (v->music && (change || switchMusic)))
            if (v->remaining > RATE / 50)
                v->remaining = RATE / 50;
    }
    if (change)
    {
        step = 0;
        untilStep = 0;
    }
    else if (switchMusic)
        // Keep the beat and leave environmental sounds and attack cues alone.
        untilStep *= (double)tempo(current) / tempo(next);
    current = next;
    for (int i = 0; i < cmd->count; i++)
        effect(cmd->effects[i]);
}

// Short, filtered stereo reflections give the sampled instruments some space.
// The soft knee leaves normal transients alone and catches stacked explosions.
static float roomL[3571], roomR[4933];
static float dampL, dampR;
static int tapL, tapR;
static float soften(float x)
{
    float over = fabsf(x) - .65f;
    return over > 0 ? copysignf(.65f + over / (1 + 3 * over), x) : x;
}

void mixAudio(void *data, unsigned frames)
{
    unsigned end = atomic_load(&written);
    for (unsigned i = atomic_load(&played); i != end; i++)
        receive(&queue[i % QUEUE]);
    float *out = data;
    for (unsigned f = 0; f < frames; f++)
    {
        if (!current.paused && current.track != QUIET && untilStep-- <= 0)
        {
            scoreStep(current, step++);
            untilStep += 15.0 * RATE / tempo(current); // sixteenths
        }
        float l = 0, r = 0;
        duck = duck > .0001f ? duck * .9998f : 0;
        for (int i = 0; i < count;)
        {
            Voice *v = &voices[i];
            Sample s = bank[v->id];
            int j = (int)v->cursor;
            if (!v->remaining || j >= s.frames - 1)
            {
                voices[i] = voices[--count];
                continue;
            }
            float a = s.data[j] + (s.data[j + 1] - s.data[j]) * (v->cursor - j);
            if (v->remaining < RATE / 50)
                a *= v->remaining * (50.f / RATE);
            if (v->music)
                a *= 1 - duck;
            l += a * v->left;
            r += a * v->right;
            v->left -= v->sweep;
            v->right += v->sweep;
            v->cursor += v->rate;
            v->remaining--;
            i++;
        }
        dampL += .43f * (roomL[tapL] - dampL);
        dampR += .43f * (roomR[tapR] - dampR);
        if (fabsf(dampL) < .000001f) dampL = 0;
        if (fabsf(dampR) < .000001f) dampR = 0;
        roomL[tapL] = r * .12f + dampR * .27f;
        roomR[tapR] = l * .12f + dampL * .27f;
        tapL = (tapL + 1) % 3571;
        tapR = (tapR + 1) % 4933;
        *out++ = soften(l + dampL);
        *out++ = soften(r + dampR);
    }
    if (frames)
        atomic_store(&played, end);
}

void initMixer(void) { buildBank(bank); }
void freeMixer(void)
{
    for (int i = 0; i < SOUND_COUNT; i++)
        MemFree(bank[i].data);
}

void loadAudio(void)
{
    InitAudioDevice();
    if (!IsAudioDeviceReady())
        return;
    applyVolume();
    initMixer();
    updateAudio();
    stream = LoadAudioStream(RATE, 32, 2);
    if (stream.buffer)
    {
        SetAudioStreamCallback(stream, mixAudio);
        PlayAudioStream(stream);
    }
}

void unloadAudio(void)
{
    if (!IsAudioDeviceReady())
        return;
    if (stream.buffer)
        UnloadAudioStream(stream);
    CloseAudioDevice();
    freeMixer();
}
