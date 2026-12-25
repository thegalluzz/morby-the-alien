#include "audio.h"
#include <string.h>

// Each line is a bar of sixteenths. Upper case starts at C4, lower case
// at C5. H = B flat, S = C sharp, T = E flat. A dash holds a note.
// Write in D minor, then move the whole band to the key of each scene.
typedef enum { Dm, Bb, C, F, Gm, A, Eb, Am, G } Harmony;
static const int root[] = {2, -2, 0, 5, -5, -3, 3, -3, -5};
typedef struct
{
    Harmony chord;
    char line[17];
} Bar;

// Cosmic Bounty: a horn call, a rising answer, a half-time bridge, then
// the call returns with guitar in octaves and a different turnaround.
static const Bar title[] = {
    {Dm, "D--.A.F.G--A..d-"}, {Bb, "---.c.H.A--F...."},
    {F,  "A--.c..d---.c.A."}, {C,  "G----...E.G.c..."},
    {Gm, "D--.H.G.A--H..d-"}, {Bb, "---.f.e.d--A..H."},
    {C,  "c--.G.c.e--.d.c."}, {A,  "A----...E.F.G.S."},

    {Bb, "F---..A.H--.d.c."}, {C,  "G---..H.c--.e.d."},
    {Dm, "A.d..A..f---e.d."}, {Am, "c--.A--.E--.G.A."},
    {Bb, "H.d.f---...d.c.H"}, {Gm, "G--.H.d.g---f.d."},
    {Eb, "t---H--.G--.F.T."}, {A,  "E...A...s...e..."},

    {Dm, "d-------....A.c."}, {C,  "e---d.c.G---...."},
    {Bb, "F.A.H.d.---.A.F."}, {Gm, "G-----....D.F.G."},
    {Dm, "A--.F.D.A--.d.A."}, {F,  "c---A.G.F--.G.A."},
    {Gm, "H...d...g---f.d."}, {A,  "e-------..s.e.A."},

    {Dm, "D--.A.F.G--A..d-"}, {Bb, "---.c.H.A--F...."},
    {F,  "A--.c..d---.c.A."}, {C,  "G----.E.G.c.e.g."},
    {Gm, "g--.f.d.H--d..g-"}, {Bb, "---.f.d.H--A..F."},
    {A,  "E--.A.s.e--.s.A."}, {Dm, "d----...D..D..A."}
};

// Jungle Warfare: leave holes for the horn section to answer the lead.
// The second half trades four bars of bass breaks for a guitar solo.
static const Bar flood[] = {
    {Dm, "..A.d..c.A.FD..F"}, {Dm, "G.A..F.G--..D..."},
    {Gm, "..H.d..f.d.HG..H"}, {C,  "c--.G.E.G..A..c."},
    {Dm, "..A.d..c.A.FD..F"}, {F,  "A.c..d.f--.e..c."},
    {Bb, "H..A..F.D.F..G.."}, {A,  "A--.E..S.D.E.G.."},

    {Gm, "G--H..d.---.H.A."}, {Bb, "F--A..H.d..c..H."},
    {Dm, "A..F..D...F.G.A."}, {C,  "G--.c---..G.A.c."},
    {Gm, "H..G..H.d.f..g.."}, {F,  "f--.c.A.F..G..A."},
    {Eb, "H..G..T.F..G..H."}, {A,  "A----...s.e..s.."},

    {Dm, "d---..A.F..G..A."}, {Bb, "H--.A..F.D..F..."},
    {C,  "E.G.c--.e..d..c."}, {Dm, "A--.F..G.A..d..."},
    {F,  "f--.e.d.c---A.c."}, {G,  "B.d..g..---.d.B."},
    {Bb, "H--.d..H.F..G..A"}, {A,  "---.E.A.s..e..A."},

    {Dm, "................"}, {Dm, "........D..F..A."},
    {Gm, "................"}, {A,  "....E..A..s..e.."},
    {Dm, "d-cA.FGA..d.f.d."}, {C,  "e--.cAGE.GAcd.c."},
    {Bb, "H.d.f..g.fed.cH."}, {A,  "A---.s.e.a--g.e."},

    {Gm, "d..H..G.DGHd.f.."}, {C,  "e--.d.c.GAcd.e.."},
    {F,  "f..c..A.cdef..a."}, {Bb, "f---d..c.HA.F..A"},
    {Gm, "H.d..g..---f.d.H"}, {Dm, "A.FD..A.d..c..A."},
    {Eb, "G.H.t..g..t.H.G."}, {A,  "E.A.s.e.---....."},

    {Dm, "..A.d..c.A.FD..F"}, {Dm, "G.A..F.G--..D..."},
    {Gm, "..H.d..f.d.HG..H"}, {C,  "c--.G.E.G..A..c."},
    {Bb, "d--.f.d.H..A..F."}, {Gm, "G..H..d.g--.f.d."},
    {A,  "e..s..A.E..G..S."}, {Dm, "D..D..A.d---...."}
};

// No Surrender: the Warden's semitone lunge cuts across the gallop.
// The middle eight drops the backbeat to half speed.
static const Bar warden[] = {
    {Dm, "D..D..T.D..A..D."}, {Eb, "T--.G..H..G.T..."},
    {Dm, "D..D..T.D..A..d."}, {A,  "s--.A--.E..G..E."},
    {Dm, "D..D..T.D..A..D."}, {Bb, "F..H..d.f..d..H."},
    {Gm, "G--.d.H.G--.F.D."}, {A,  "E..S..E.A..s..e."},

    {Dm, "d---A..d.f--e.d."}, {C,  "c.G..c..e--.d.c."},
    {Bb, "H..d..f.g---f.d."}, {A,  "e--.s..A..E.G.A."},
    {Gm, "H.d..g..---.f.d."}, {Dm, "A.d..f..---.e.d."},
    {Eb, "t--.H..G.T.G.H.."}, {A,  "s.e.a---....e.s."},

    {Dm, "D...A.F.G--A..d-"}, {Eb, "---.t.d.H---...."},
    {Dm, "D...A.F.G--A..d-"}, {Bb, "---.f.d.H---A.F."},
    {Gm, "G..H..d.g---d.H."}, {F,  "A..c..f.a---f.c."},
    {Eb, "H.G.T..H.t..g.t."}, {A,  "e---s---A..G..E."},

    {Dm, "d.Ad.fd.e.d.A.F."}, {Eb, "G.H.t..g.t.H.G.T"},
    {Dm, "D.F.A..d.f.e.d.A"}, {A,  "s.AE..A.s.e..s.."},
    {Bb, "d..f..d.H..A..F."}, {Gm, "G..H..d.g..f..d."},
    {Eb, "t.HG..T.G.H..t.."}, {A,  "e..s..A.E...S..."}
};

static void kit(Track track, int bar, int s, bool half, bool fast)
{
    bool boss = track == DUEL, jungle = track == RUN;
    bool fill = bar % 8 == 7 && s >= 10;
    const char *kick = half ? "x.....x...x..x.." :
                       boss ? "x.xx..x.x.xx..x." :
                       jungle ? (bar % 2 ? "x..x..x...x..x.." : "x.....x.x..x..x.") :
                       "x..x....x.x...x.";
    if (kick[s] == 'x' || (boss && fast && !half && s % 4 == 1))
        note(STOMP_KICK, 0, s % 4 ? .248f : .32f, 0, 0);
    if (fill)
    {
        int i = s - 10;
        if (i < 3 || bar % 16 == 15)
            note(MARCH_SNARE, i % 2, .14f + i * .023f, -.16f + .06f * i, 0);
        else
            note(TOM, 4 - 5 * (i - 3), .24f, .42f - .4f * (i - 3), 0);
        return;
    }
    if (half ? s == 8 : s % 8 == 4)
        note(MARCH_SNARE, boss ? -2 : 0, .28f, -.07f, 0);
    else if ((s == 15 && bar % 2) || (s == 7 && jungle) || (bar % 4 == 3 && s >= 13))
        note(MARCH_SNARE, 2, s == 15 ? .15f : .086f, .12f, 0);
    if (!s && bar % 4 == 0)
        note(CRASH, bar % 8 ? -3 : 0, .17f, bar % 8 ? -.53f : .53f, 0);
    else if (s == 14 && bar % 2 == 0)
        note(CRASH, 1, .10f, .43f, .17f);
    else if (!(s % 2) || (jungle && s % 8 == 3))
        note(HAT, s % 4 ? -1 : 1, s % 4 == 2 ? .112f : .069f, .39f, 0);
}

static void rhythm(Track track, int r, int next, int bar, int s, float beat, bool half)
{
    bool jungle = track == RUN, boss = track == DUEL;
    bool answer = bar % 4 == 3;
    // Bassline symbols: root, fifth, octave and chromatic pickup to the next bar.
    const char *bass = half ? "r...r.fo..r..f.p" :
                       answer ? "r..f..o.rf..of.p" :
                       jungle && bar / 8 == 2 ? "r.r..fo.r..o.f.p" :
                       jungle ? "r..o..r.f.or..fp" :
                       boss ? "r.rrf.r.r.rro.fp" : "r..r..f.o.r..f.p";
    char b = bass[s];
    if (b != '.')
    {
        int pitch = b == 'p' ? next - 1 : r + (b == 'f' ? 7 : b == 'o' ? 12 : 0);
        if (pitch < -5) pitch += 12;
        int length = 1;
        while (s + length < 16 && bass[s + length] == '.') length++;
        note(PICK_BASS, pitch, b == 'r' ? .222f : .183f, 0, beat * (length - .15f));
    }

    const char *guitar = half ? "X.....x...X....." : answer ? "X..x..X...x....." :
                         boss ? "X.xx..x.X.xx..x." : jungle ? "..x..x...x..x.x." : "X.....x.X..x..x.";
    if (guitar[s] != '.')
    {
        int pitch = r < 0 ? r + 12 : r;
        bool ring = guitar[s] == 'X';
        note(POWER_CHORD, pitch, jungle ? .084f : .115f, -.55f, beat * (ring ? (half ? 5 : 2) : .93f));
        if (boss && ring)
            note(GUITAR, pitch, .101f, .58f, beat * 2);
    }
}

static void lead(const Bar *bar, const Bar *next, int transpose, int s, float beat, bool solo, bool doubleLead)
{
    const char *keys = "CSDTEF G AHBcsdtef g ahb";
    const char *key = strchr(keys, bar->line[s]);
    if (!key || !bar->line[s]) return;
    int length = 1;
    while (s + length < 16 && bar->line[s + length] == '-') length++;
    // Count the sustain of a tie over the bar line.
    if (s + length == 16)
        for (int i = 0; next->line[i] == '-'; i++) length++;
    int pitch = (int)(key - keys) + transpose;
    float time = beat * (length - .09f);
    float accent = length >= 3 ? 1.12f : s % 2 ? .87f : 1;
    note(solo ? LEAD_GUITAR : HORN, pitch, accent * (solo ? .134f : .199f), solo ? .2f : -.08f, time);
    if (doubleLead || length >= 4)
        note(solo ? HORN : LEAD_GUITAR, pitch - 12, solo ? .096f : .073f, .35f, time);
}

void arcadeStep(Arrangement song, int bar, int s)
{
    bool jungle = song.track == RUN, boss = song.track == DUEL;
    const Bar *score = jungle ? flood : boss ? warden : title;
    int bars = (jungle ? sizeof flood : boss ? sizeof warden : sizeof title) / sizeof(Bar);
    bar %= bars;
    int section = bar / 8;
    bool half = jungle ? bar >= 24 && bar < 28 : section == 2;
    bool solo = jungle ? bar >= 28 && bar < 40 : boss ? section == 1 || section == 3 : half;
    const Bar *now = score + bar, *next = score + (bar + 1) % bars;
    int transpose = jungle ? -2 : boss ? 2 : 0;
    int r = root[now->chord] + transpose;
    float beat = 15.f / tempo(song);
    kit(song.track, bar, s, half, song.phase > 0);
    rhythm(song.track, r, root[next->chord] + transpose, bar, s, beat, half);
    lead(now, next, transpose, s, beat, solo, bar >= bars - 8);

    // Offbeat section hits against the jungle bass, sustained backing on
    // the bridge and short answers to the guitar during the duel.
    int third = now->chord == Dm || now->chord == Gm || now->chord == Am ? 3 : 4;
    if (half && !s)
    {
        note(STRINGS, r, .09f, .54f, beat * 15);
        note(STRINGS, r + third, .068f, -.47f, beat * 15);
    }
    if (jungle ? (s == 3 || s == 11 || (s == 14 && bar % 2)) :
        boss ? (s == 0 || s == 6 || (s == 10 && song.phase)) : (s == 0 || s == 6 || s == 12))
    {
        float duration = beat * (jungle ? 1.25f : 1.85f);
        note(BRASS, r - 12, .114f, .5f, duration);
        note(HORN, r + third, .098f, -.42f, duration);
        note(HORN, r + 7, .076f, .42f, duration);
    }
}
