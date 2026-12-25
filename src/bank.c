#include "audio.h"

// Render the instruments and effects once. All subsequent pitch changes are
// sample playback, including the variation between successive shots.
static const float duration[SOUND_COUNT] = {
    [BLIP] = .12f,       [JUMP] = .23f,      [SHOT] = .21f,        [HIT] = .21f,
    [BOOM] = .93f,       [ALARM] = .42f,     [ENGINE] = 2.95f,     [CHIME] = .81f,
    [SIREN] = 1.62f,     [FLYBY] = 2.07f,    [TRACTOR] = 3.38f,   [IMPACT] = 2.12f,
    [RICOCHET] = .17f,   [HURT] = .44f,      [THROW] = .32f,       [LAND] = .2f,
    [FOOT] = .11f,       [BREAK] = .32f,     [BARK] = .39f,        [SERVO_DASH] = .44f,
    [RIFLE] = .29f,      [ZAP] = .29f,       [CANNON_FIRE] = .48f, [LOCK_ON] = .54f,
    [VENT] = .84f,       [WELD] = .59f,      [RELAY_DOWN] = .95f,  [BOSS_CALL] = 1.41f,
    [SONAR] = 1.1f,      [SHUTTER] = .29f,   [CHIRP] = .65f,       [RAPIDS] = 4,
    [TURBINE] = 4,       [WIND] = 4,         [EMBERS] = 4,         [KICK] = .4f,
    [SNARE] = .25f,      [HAT] = .15f,       [TOM] = .4f,          [BASS] = 1.28f,
    [KEYS] = 1.8f,       [STRINGS] = 3.1f,   [BRASS] = 1.6f,       [PLUCK] = 1.3f,
    [GUITAR] = .97f,     [REED] = 1.72f,     [GRENADE_BLAST] = 1.26f,
    [KNIFE] = .27f,      [SPIN] = .13f,      [DISCHARGE] = .36f,    [RAIL_SHOT] = .73f,
    [SCATTER_SHOT] = .54f, [ARM_UP] = .53f,
    [STOMP_KICK] = .43f, [MARCH_SNARE] = .42f, [CRASH] = 1.65f, [PICK_BASS] = 1.15f,
    [HORN] = 2.4f, [POWER_CHORD] = 1.6f, [LEAD_GUITAR] = 2.6f,
    [RIFF_LEFT] = 1.95f, [RIFF_RIGHT] = 1.95f, [GRIT_BASS] = 1.8f,
    [STEEL_SNARE] = .5f, [FEEDBACK] = 3.2f, [BRAKE_DRUM] = .8f, [SHORT_STRINGS] = .54f,
    [CLEAN_GUITAR] = .82f, [SYNTH_BASS] = 1.15f, [RIDE] = .96f
};

static float wave(float cycles) { return sinf(2 * PI * cycles); }
static float rise(float t, float speed) { return 1 - expf(-speed * t); }
static float bell(float t, float hz)
{
    if (t < 0)
        return 0;
    return (wave(t * hz) + .43f * wave(t * hz * 2.01f) * expf(-8 * t)) * expf(-5.4f * t);
}

// Render two takes of a low-tuned rhythm guitar. Picked strings go sharp
// briefly, then settle at slightly different rates on each side.
static float riff(float t, float pick, bool right)
{
    float p = (right ? 65.23f : 65.59f) * t + .18f * rise(t, right ? 52 : 64);
    float q = p * (right ? 1.501f : 1.497f) + (right ? .14f : .03f);
    float bite = expf(-6 * t);
    float strings = wave(p) + .77f * wave(q) + .54f * wave(2.003f * p) +
                    .41f * wave(3.008f * q) + .26f * wave(5.012f * p) +
                    bite * (.28f * wave(7.05f * p) + .19f * wave(9.03f * q));
    float drive = tanhf(3.6f * strings + 1.9f * pick * expf(-80 * t));
    return (drive + .44f * bite * wave(p)) * rise(t, 900) * expf(-1.45f * t);
}

// Keep the seed local so sound has no effect on simulation randomness.
typedef struct
{
    unsigned seed;
    float low, mid, high;
} Noise;
static float synth(Cue id, float t, float u, Noise *n)
{
    n->seed = n->seed * 1664525u + 1013904223u;
    float noise = (n->seed >> 8) * (2.f / 16777216) - 1;
    n->low += .021f * (noise - n->low);
    n->mid += .18f * (noise - n->mid);
    n->high += .62f * (noise - n->high);
    float low = n->low * 8, mid = (n->mid - n->low) * 3, high = n->high - n->mid;
    float z = 261.626f * t, p;
    switch (id)
    {
    case BLIP:
        return bell(t, 784) + bell(t - .042f, 1175);
    case CHIME:
        return bell(t, 587.33f) + bell(t - .085f, 880) + bell(t - .17f, 1174.66f) +
               .8f * bell(t - .255f, 1479.98f);
    case SONAR:
        return bell(t, 659) + .58f * bell(t - .19f, 988) + .23f * bell(t - .39f, 1318);
    case LOCK_ON:
        return bell(t, 1047) + bell(t - .16f, 1047) + bell(t - .31f, 1397);
    case ALARM:
        return (wave(580 * t) + .48f * wave(887 * t)) * expf(-13 * fmodf(t, .21f));
    case SIREN:
        p = 340 * t - 8 * wave(1.6f * t);
        return (wave(p) + .4f * wave(p * 1.008f) + .3f * wave(2 * p)) * sinf(PI * u);
    case JUMP:
        return (wave(146 * t + 560 * t * t) + .55f * mid + .33f * high) * expf(-12 * t);
    case LAND:
    case FOOT:
        return (wave(85 * t + rise(t, 60)) + .66f * low + .67f * mid) * expf(-32 * t) +
               high * expf(-65 * fabsf(t - .029f));
    case THROW:
        return (mid + .54f * wave(470 * t - 580 * t * t)) * sinf(PI * u) +
               (2 * high + wave(2150 * t)) * expf(-80 * t) + high * expf(-78 * fabsf(t - .063f));
    case GRENADE_BLAST:
        return (1.25f * low + wave(44 * t + 3 * rise(t, 37))) * expf(-5.4f * t) +
               (mid + high) * (expf(-19 * t) + .75f * expf(-30 * fabsf(t - .09f))) +
               .8f * high * expf(-3.2f * t) * (noise > .88f);
    case KNIFE:
        return (wave(580 * t + 2130 * t * t) + 2 * high) * expf(-34 * fabsf(t - .057f)) +
               (.5f * mid + wave(158 * t)) * expf(-23 * fabsf(t - .106f));
    case SPIN:
        return (wave(121 * t + 2.4f * rise(t, 80)) + .85f * mid + 1.1f * high) * expf(-41 * t);
    case DISCHARGE:
        p = 740 * t - 900 * t * t + .13f * wave(69 * t);
        return (wave(p + .3f * mid) + wave(2.01f * p) + high) * expf(-12 * t);
    case RAIL_SHOT:
        return (low + 1.3f * mid + wave(85 * t + 12 * rise(t, 40))) * expf(-8 * t) +
               .4f * wave(772 * t + 8 * rise(t, 9)) * expf(-4.5f * t);
    case SCATTER_SHOT:
        return (low + 1.6f * mid + high + wave(63 * t + 2 * rise(t, 76))) * expf(-11 * t) +
               (mid + high) * expf(-55 * fabsf(t - .22f));
    case ARM_UP:
        return bell(t, 392) + bell(t - .064f, 523) + bell(t - .13f, 784) +
               bell(t - .19f, 1047) + (mid + high) * expf(-57 * fabsf(t - .1f));
    case SHOT:
        // Capacitor snap, descending plasma pulse and a short bolt click.
        p = 122 * t + 5.2f * rise(t, 68);
        return (wave(p) + .4f * wave(p * 2.04f) + .58f * mid) * expf(-24 * t) +
               (1.35f * high + .38f * wave(1710 * t)) * expf(-95 * t) +
               .4f * high * expf(-95 * fabsf(t - .067f));
    case RIFLE:
        return (1.2f * high + .8f * mid) * expf(-46 * t) +
               (.75f * wave(168 * t + 1.5f * rise(t, 83)) + .42f * low) * expf(-19 * t);
    case ZAP:
        p = 222 * t + 31 * rise(t, 27);
        return (wave(p + .17f * wave(2.1f * p)) + .2f * high) * expf(-15 * t);
    case CANNON_FIRE:
        return (wave(74 * t + 3 * rise(t, 32)) + .79f * low + .51f * mid) * expf(-10 * t) +
               high * expf(-48 * t);
    case HIT:
    case BREAK:
    case SHUTTER:
        p = id == HIT ? 130 : id == BREAK ? 340 : 970;
        return (wave(p * t + .18f * mid) + .7f * mid) * expf(-32 * t) +
               (high + .4f * wave(p * 1.73f * t)) * expf(-39 * fabsf(t - .069f)) +
               (id == BREAK ? .8f * mid * expf(-24 * fabsf(t - .148f)) : 0);
    case RICOCHET:
        return (wave(1640 * t - 2740 * t * t) + high) * expf(-25 * t);
    case HURT:
        p = 75 * t + 14 * rise(t, 12);
        return (wave(p) + .6f * wave(1.46f * p) + .46f * mid) * expf(-8 * t) + high * expf(-37 * t);
    case BOOM:
    case IMPACT:
        p = id == IMPACT ? t * .46f : t;
        return (low * 1.35f + wave(47 * t + 1.9f * rise(p, 40))) * expf(-4.3f * p) +
               mid * (expf(-15 * t) + .72f * expf(-13 * fabsf(p - .13f))) +
               high * (expf(-22 * t) + .34f * expf(-7 * fabsf(p - .28f)));
    case BARK:
        p = 83 * t + 4 * rise(t, 24) + .072f * mid;
        return (wave(p + .32f * wave(2 * p)) + .51f * wave(3 * p)) * expf(-7 * t);
    case SERVO_DASH:
        p = 150 * t + 53 * rise(t, 8);
        return (wave(p) * (.6f + .3f * wave(51 * t)) + high + .4f * mid) * sinf(PI * u);
    case ENGINE:
        p = 55 * t + 12 * t * t;
        return (wave(p) + .56f * wave(2.015f * p) + .32f * wave(5.96f * p) + low + .36f * mid) *
               rise(t, 12) * sinf(PI * (.15f + .85f * u));
    case FLYBY:
        p = 168 * t - 27 * t * t;
        return (wave(p) + .54f * wave(2 * p) + .29f * wave(4.05f * p) + mid + low) /
               (1 + 29 * (u - .45f) * (u - .45f));
    case TRACTOR:
        p = 76 * t + 14 * t * t;
        return (wave(p + .14f * wave(3 * p)) + .55f * wave(2.01f * p) + .4f * low) *
               (.7f + .27f * wave(4 * t + 1.1f * t * t)) * sinf(PI * u);
    case VENT:
        return (mid + low + .62f * high) * rise(t, 36) * (1 - u);
    case WELD:
        return (high + .47f * mid + .37f * wave(119 * t)) * (.65f + .35f * wave(37 * t)) *
               (.6f + .4f * wave(9.4f * t));
    case RELAY_DOWN:
        return (wave(150 * t + 97 * rise(t, 7)) + .56f * high) * expf(-4 * t) +
               low * expf(-8 * fabsf(t - .26f));
    case BOSS_CALL:
        p = 55 * t + 1.4f * rise(t, 12);
        return (wave(p) + wave(1.5f * p) + .51f * wave(3.01f * p) + .28f * wave(6.02f * p)) *
               rise(t, 23) * (1 - u);
    case CHIRP:
        p = fmodf(t, .215f);
        return wave(1830 * p + 1240 * p * p + 2.2f * wave(21 * p)) * sinf(PI * p / .215f) * (1 - u);
    case RAPIDS:
        return (low * .48f + mid + high * .58f) * (.85f + .14f * wave(.79f * t)) * sinf(PI * u);
    case TURBINE:
        return (.36f * mid + low + wave(73 * t) + .41f * wave(147.3f * t)) * sinf(PI * u);
    case WIND:
        return (mid + .68f * low + .31f * wave(421 * t + 6 * wave(.57f * t))) * sinf(PI * u);
    case EMBERS:
        return (low + .52f * mid + high * (noise > .973f ? 3 : .11f)) * sinf(PI * u);
    case KICK:
        return (wave(49 * t + 2.3f * rise(t, 48)) + .52f * high * expf(-142 * t)) * expf(-12 * t);
    case SNARE:
        return (.86f * wave(184 * t + .6f * rise(t, 55)) * expf(-30 * t) +
                (.75f * mid + 1.24f * high) * expf(-15 * t));
    case HAT:
        return (noise - n->high + .14f * wave(6971 * t) + .13f * wave(4367 * t)) * expf(-42 * t);
    case TOM:
        return (wave(105 * t + 1.21f * rise(t, 31)) + .21f * mid) * expf(-10 * t);
    case BASS:
        p = z * .25f;
        return (wave(p) + .53f * wave(2 * p) + .26f * wave(3 * p) + .21f * wave(5 * p) * expf(-13 * t)) *
               expf(-2.2f * t);
    case KEYS:
        return wave(z + .28f * wave(2.01f * z) * expf(-8 * t)) * expf(-2.5f * t);
    case STRINGS:
        return (wave(.996f * z) + wave(1.004f * z) + .8f * wave(z) + .54f * wave(2 * z) +
                .25f * wave(3.01f * z)) * rise(t, 6) * expf(-.44f * t);
    case BRASS:
        p = z - .17f * rise(t, 50) + .014f * wave(5 * t);
        return (wave(p) + .62f * wave(2 * p) + .37f * wave(3 * p) + .21f * wave(4.01f * p)) *
               rise(t, 39) * expf(-1.57f * t);
    case PLUCK:
        return (wave(z) + .65f * wave(2.004f * z) + (.61f * wave(3 * z) + .34f * wave(5.02f * z) +
                .21f * high) * expf(-17 * t)) * expf(-5 * t);
    case GUITAR:
        p = z * .25f;
        return tanhf(2.1f * (wave(p) + .71f * wave(1.499f * p) + .31f * wave(2.01f * p))) *
               expf(-4.6f * t);
    case REED:
        p = z + .037f * wave(5.3f * t);
        return (wave(p) + .46f * wave(3 * p) + .2f * wave(5 * p) + .06f * mid) * rise(t, 21) * expf(-2 * t);
    // The kick's pitch drop and the snare's short wire rattle leave room
    // for the next stroke in a fast roll.
    case STOMP_KICK:
        p = 54 * t + 2.65f * rise(t, 62);
        return tanhf(1.7f * wave(p) + .42f * wave(2 * p)) * expf(-13 * t) +
               (.57f * high + .27f * wave(1940 * t)) * expf(-185 * t);
    case MARCH_SNARE:
        p = 213 * t + .52f * rise(t, 88);
        return tanhf(1.38f * wave(p) + .57f * wave(1.69f * p) + .83f * mid) * expf(-30 * t) +
               tanhf(1.3f * high + .6f * mid) * expf(-15 * t);
    case CRASH:
        return (.85f * high + .24f * mid + .13f * wave(3748 * t + 2 * wave(1325 * t)) +
                .12f * wave(5530 * t + 3 * wave(863 * t))) * rise(t, 180) * expf(-3.55f * t);
    case PICK_BASS:
        p = .25f * z + .09f * rise(t, 90);
        return (wave(p) + .53f * wave(2 * p) + .28f * wave(3 * p) +
                (.42f * wave(5 * p) + .26f * wave(8 * p) + .21f * mid) * expf(-29 * t)) * expf(-2.6f * t);
    case HORN:
        // A short scoop into the note, then vibrato on the held notes.
        p = z - .32f * rise(t, 58) + .049f * wave(5.3f * t) * rise(t, 3);
        return (wave(p) + .77f * wave(2 * p) + .58f * wave(3 * p) + .38f * wave(4 * p) +
                (.31f * wave(5 * p) + .27f * wave(6 * p) + .17f * wave(8 * p)) * expf(-4 * t) +
                .38f * wave(1.004f * p) + .15f * mid * expf(-24 * t)) * rise(t, 100) * expf(-.92f * t);
    case POWER_CHORD:
        // Distort the root and fifth together, with a detuned second take.
        p = .25f * z + .12f * rise(t, 58);
        return (tanhf(2.4f * (wave(p) + .78f * wave(1.5f * p) + .4f * wave(2.002f * p) +
                              .24f * wave(4 * p) + .22f * mid * expf(-52 * t))) +
                .45f * tanhf(2 * wave(1.006f * p) + 1.4f * wave(1.497f * p))) * expf(-2.55f * t);
    case LEAD_GUITAR:
        p = z - .84f * rise(t, 32) + .091f * wave(5.9f * t) * rise(t, 4);
        return (tanhf(2.1f * wave(p) + .84f * wave(2 * p) + .57f * wave(3 * p) +
                      .33f * wave(5 * p) + .2f * high * expf(-42 * t)) +
                .36f * wave(2.005f * p)) * rise(t, 220) * expf(-1.17f * t);
    case RIFF_LEFT:
    case RIFF_RIGHT:
        return riff(t, mid, id == RIFF_RIGHT);
    case GRIT_BASS:
        p = .125f * z + .08f * rise(t, 84);
        return (wave(p) + .86f * tanhf(1.7f * wave(2 * p) + .8f * wave(3 * p) +
                .44f * wave(5 * p) + .23f * wave(7 * p))) * expf(-1.6f * t);
    case STEEL_SNARE:
        p = 166 * t + .88f * rise(t, 110);
        return tanhf(1.9f * wave(p) + .81f * wave(1.62f * p)) * expf(-18 * t) +
               tanhf(1.45f * mid + .95f * high) * expf(-10 * t) * (1 - rise(t * t * t, 125));
    case FEEDBACK:
        p = z + .12f * wave(4.4f * t) - 2.2f * rise(t, 9);
        return (wave(p) + .62f * wave(1.008f * p) + .5f * wave(2.002f * p) +
                .36f * wave(3.014f * p)) * rise(t, 5) * expf(-.65f * t);
    case BRAKE_DRUM:
        return (.62f * wave(423 * t) + .68f * wave(713 * t) + .34f * wave(1354 * t) +
                (wave(2507 * t) + mid + high) * expf(-48 * t)) * expf(-8 * t);
    case SHORT_STRINGS:
        // A tight bow attack for the chase rhythm, close in tone to STRINGS.
        p = z + .064f * rise(t, 84);
        return (wave(.994f * p) + wave(1.005f * p) + .78f * wave(p) + .75f * wave(2 * p) +
                .46f * wave(3.008f * p) + .29f * wave(3.984f * p) + .21f * wave(5.02f * p) +
                .44f * mid * expf(-40 * t)) * rise(t, 112) * expf(-11 * t);
    case CLEAN_GUITAR:
        // A clipped strum on the two upper strings, with the pick noise
        // and bright upper partials dying away before the chord.
        p = .25f * z + .07f * rise(t, 130);
        return tanhf(.73f * wave(2 * p) + .57f * wave(2.997f * p) + .35f * wave(4.01f * p) +
                     (.52f * wave(6.02f * p) + .31f * wave(10 * p) + .18f * wave(14 * p) +
                      .28f * mid) * expf(-38 * t)) * rise(t, 740) * expf(-7 * t);
    case SYNTH_BASS:
        // Keep the sub octave steady while the harmonics close down.
        p = .25f * z + .1f * rise(t, 110);
        return (wave(.125f * z) + .85f * wave(p) +
                tanhf((wave(2 * p) + .6f * wave(3.008f * p) + .36f * wave(4 * p)) *
                      (1.42f * expf(-15 * t) + .28f))) * rise(t, 460) * expf(-2.7f * t);
    case RIDE:
        return ((high + .23f * mid) * expf(-6 * t) +
                (.39f * wave(2761 * t + .75f * wave(831 * t)) + .29f * wave(4037 * t) +
                 .31f * wave(5719 * t)) * expf(-14 * t)) * rise(t, 570);
    default:
        return 0;
    }
}

void buildBank(Sample bank[SOUND_COUNT])
{
    Noise n = {.seed = 42};
    for (int id = 0; id < SOUND_COUNT; id++)
    {
        int frames = (int)(duration[id] * RATE);
        float *data = MemAlloc(frames * sizeof(float)), peak = .001f;
        float bottom = 0, cone = 0, top = 0;
        for (int i = 0; i < frames; i++)
        {
            float t = (float)i / RATE;
            float fade = fminf(1, fminf(t * 1250, (duration[id] - t) * 24));
            float value = synth(id, t, (float)i / frames, &n);
            if (id == RIFF_LEFT || id == RIFF_RIGHT)
            {
                // Guitar cabinet: roll off the sub-bass and the harsh top
                // of the clipped signal once, before storing the sample.
                bottom += .018f * (value - bottom);
                cone += .48f * (value - bottom - cone);
                top += .48f * (cone - top);
                value = top;
            }
            data[i] = value * fade;
            peak = fmaxf(peak, fabsf(data[i]));
        }
        for (int i = 0; i < frames; i++)
            data[i] /= peak;
        bank[id] = (Sample){data, frames};
    }
}
