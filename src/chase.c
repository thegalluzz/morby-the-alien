#include "audio.h"

// Keep the same six eight-bar landmarks as Strike so the arrangements
// can trade places on any sixteenth without losing the phrase.
static void bandKit(int b, int s, float unit, bool push)
{
    const char *kick = push ? "K..k..k.K.k..k.k" :
                       b % 2 ? "K..k..k...Kk..k." : "K..k..k.K.k...k.";
    if (kick[s] != '.')
        note(STOMP_KICK, 1, kick[s] == 'K' ? .34f : .246f, 0, 0);
    if (s == 4 || s == 12)
    {
        note(MARCH_SNARE, -1, .236f, -.11f, 0);
        note(SNARE, 0, .13f, .09f, 0);
    }
    else if (s == 7 || (b % 2 && s == 11) || (s == 15 && !(b % 2)))
        note(MARCH_SNARE, s == 7 ? 1 : 0, s == 15 ? .132f : .081f, .12f, unit);

    if (!s && b % 4 == 0)
        note(CRASH, b ? 0 : -3, .19f, b ? .53f : -.53f, 0);
    else if (s == 14 && b % 2)
        note(CRASH, 1, .102f, .32f, 2 * unit);
    else if (push && !(s % 2))
        note(RIDE, b % 2 ? -2 : -1, s % 4 ? .088f : .135f, .43f, 0);
    else if (!(s % 2) || s % 8 == 3 || (push && s % 4 == 1))
        note(HAT, s % 4 ? 1 : -2, s % 4 == 2 ? .111f : .061f, .32f, 0);
}

static void overdrive(Section part, int b, int s, Chord c, int next, float unit)
{
    bool push = part == CHASE || part == FINALE || (part == CLIMB && b >= 4);
    bool sparse = part == BREAKDOWN && b < 4;
    int r = c.root;
    // Alternate snare rolls, a full beat of air, and toms across the kit.
    if ((b == 7 && s >= 10) || (b == 3 && s >= 13))
    {
        if (b == 7 && (part == CHASE || part == CLIMB) && s >= 12) return;
        if (part == CLIMB || part == OPENING_RIFF || s < 13)
            note(MARCH_SNARE, s % 2, .13f + .029f * (s - 10), s % 2 ? .16f : -.16f, 0);
        else
            note(TOM, 4 - 5 * (s - 13), .254f, .43f * (14 - s), 0);
        if (s == 10 || s == 14)
            note(KICK, 1, .28f, 0, 0);
        return;
    }
    bandKit(b, s, unit, push);

    // Eighth-note drive with a short pickup into the next root. Re-attack
    // the fifth between beats instead of jumping to the octave every bar.
    if (!(s % 2) || s == 15 || (s == 7 && push))
    {
        int pitch = s == 15 ? next - 1 : s == 14 ? r + c.third :
                    s == 10 || s == 7 ? r + 7 : r;
        if (pitch < -5) pitch += 12;
        bool shortNote = s >= 14 || (push && (s == 6 || s == 7));
        note(PICK_BASS, pitch, s % 4 ? .18f : .242f, 0, unit * (shortNote ? .91f : 1.83f));
    }
    if (s == 0 || s == 3 || s == 6 || s == 10 || (s == 13 && b % 2))
        note(CLEAN_GUITAR, r, s == 0 ? .156f : .125f, -.47f, unit * (s == 0 ? 2.6f : 1.21f));
    if (sparse)
    {
        if (s == 2 || s == 8 || s == 11)
            note(PLUCK, r + (s == 8 ? c.third : 7), .17f, .41f, unit * 2);
        return;
    }

    if (s % 2 == 0 || (push && s % 4 == 3))
    {
        int pitch = r + (s % 8 == 6 ? c.third : s % 4 == 2 ? 7 : 0);
        note(SHORT_STRINGS, pitch - 12, s % 4 ? .119f : .168f, .35f, 1.55f * unit);
    }
    if (part == THEME || part == FINALE || part == CLIMB)
    {
        strikeLead(b, s, unit, part == CLIMB, part == FINALE);
        if (!s)
            note(STRINGS, r + c.third, .088f, -.26f, unit * 13);
    }
    else if (s == 0 || s == 3 || s == 8 || (b % 2 && s == 11))
    {
        int pitch = r + (s == 3 ? c.third : s == 8 ? 7 : 0);
        float length = unit * (s == 8 && !(b % 2) ? 4.7f : 1.86f);
        note(BRASS, pitch, .189f, -.14f, length);
        if (s == 0 || part == CHASE)
            note(HORN, r + (s == 3 ? 7 : c.third) - 12, .138f, .27f, length);
    }
    if ((part == CHASE || part == FINALE) && (s == 6 || s == 14))
        note(BRASS, r + 7, .125f, .43f, unit * 1.45f);
}

static void pursuit(Section part, int b, int s, Chord c, float unit)
{
    bool sparse = part == BREAKDOWN && b < 4;
    bool rush = part == CHASE || part == FINALE;
    int r = c.root;
    // Broken kick pattern against a steady snare. At the end of each
    // phrase the low drums take over, answered by a pair of dry hits.
    if (b == 7 && s >= 8)
    {
        if (s <= 11)
            note(TOM, 5 - 4 * (s - 8), .26f, .55f - .35f * (s - 8), 0);
        if (s == 12 || s == 15)
            note(STEEL_SNARE, 2, .24f, 0, unit);
        return;
    }
    const char *kick = sparse ? "K.....k...K....." :
                       b % 2 ? "K.k....k.K.k..k." : "K.....k..Kk...k.";
    if (kick[s] != '.')
        note(STOMP_KICK, 0, kick[s] == 'K' ? .365f : .255f, 0, 0);
    if (sparse ? s == 8 : s % 8 == 4)
        note(STEEL_SNARE, 2, .317f, -.06f, .19f);
    else if (s == 7 || (s == 13 && b % 2))
        note(SNARE, 4, .11f, .26f, .087f);
    if (!s && !b && !sparse)
        note(CRASH, -4, .16f, .43f, 0);
    else if (!(s % 2) || (rush && s % 4 != 1))
        note(HAT, s % 4 ? 1 : -2, s % 4 == 2 ? .102f : .06f, s % 4 ? .46f : -.31f, 0);
    if (s == 3 || s == 10 || (rush && s == 15))
        note(TOM, s == 3 ? -5 : 1, .17f, s == 3 ? -.38f : .38f, 0);

    // Long filtered bass pulses and alternating string desks. The upper
    // line holds a common D across the first three chords, then moves.
    if (s == 0 || s == 6 || s == 10 || (s == 14 && !sparse))
        note(SYNTH_BASS, r + (s == 14 ? 7 : 0), s == 0 ? .279f : .237f, 0,
             unit * (s == 0 ? 5.2f : s == 14 ? 1.62f : 3.28f));
    if (sparse)
    {
        if (!s)
            note(STRINGS, r - 12, .145f, -.3f, unit * 15);
        if (s == 3 || s == 11)
            note(KEYS, r + 7, .142f, .48f, unit * 4);
        return;
    }
    static const int upper[] = {2, 2, 2, 4, 5, 5, 2, 1};
    bool accent = s % 8 == 0 || s % 8 == 3 || s % 8 == 6;
    if (accent || s % 2 == 0)
        note(SHORT_STRINGS, r - 12 + (accent ? 0 : 7), accent ? .19f : .104f, -.42f, unit * 1.53f);
    if (s % 4 == 1 || s % 4 == 3 || (rush && s % 4 == 2))
        note(SHORT_STRINGS, s % 8 == 5 ? r + c.third : upper[b], s % 4 == 3 ? .134f : .096f, .45f, unit);
    if (part == THEME || part == FINALE)
        strikeLead(b, s, unit, true, part == FINALE);
    else if (s == 0 || s == 6 || (rush && s == 11))
    {
        note(BRASS, r - 12, .187f, .12f, unit * 1.87f);
        note(BRASS, r - 5, .127f, -.25f, unit * 1.87f);
    }
    if (part == CLIMB || (rush && b >= 4))
    {
        if (!s || s == 8)
            note(STRINGS, s ? r + 7 : upper[b] + 12, .112f, .24f, unit * 8);
        if (part == CLIMB && b >= 4 && s % 2)
            note(MARCH_SNARE, s % 4, .064f + .027f * (b - 4), -.2f, unit);
    }
}

void chaseStep(Arrangement song, int bar, int s, Chord c, int nextRoot)
{
    Section part = bar / 8 % SECTIONS;
    float unit = 15.f / tempo(song);
    if (song.soundtrack == MUSIC_OVERDRIVE)
        overdrive(part, bar % 8, s, c, nextRoot, unit);
    else
        pursuit(part, bar % 8, s, c, unit);
}
