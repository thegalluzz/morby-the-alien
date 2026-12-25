#include "audio.h"

// Four-bar riffs on the lowest string. Each cell is a sixteenth:
// fret number, x for a palm mute, - to ring out, . for a hard stop.
typedef struct
{
    char guitar[4][17];
    char kick[2][17];
    bool halfTime;
} Riff;

// Title: leave the downbeat hanging before the first pair of mutes.
static const Riff breach = {
    {"0----.xx0---1-..", "0----.xx0-.6-5-.", "0----.xx0---1-..", "3--.1--.0-......"},
    {"K.....kkK...k...", "K.....kkK..k.k.."}, true};
static const Riff march = {
    {"x.x.0--.x.x.1-..", "x.x.0--.6--.5.1.", "x.x.0--.x.x.1-..", "3---.1--.0--.xx."},
    {"K.k...k.K.k...k.", "K.k...k.K...kk.."}, false};
static const Riff ruins = {
    {"6-------5-------", "1-------0---.xx.", "6-------5---3---", "1-------........"},
    {"K.......K..k....", "K..k..k.K....kk."}, true};

// Floodgate: short bursts on a low D. The two answering bars cut the
// descending figure off one stroke earlier the second time.
static const Riff contact = {
    {"0-.xx.1-.0-.6.5.", "xx.0-.xx.3-.1-..", "0-.xx.1-.0-.6.5.", "xx.0-.xx.3-....."},
    {"K..kk.K..k..k.k.", "Kk.k..kk.K..k..."}, false};
static const Riff crossfire = {
    {"x.xx0.x.xx0.3-1-", "x.xx0.x.xx0.1-..", "x.xx0.x.xx0.3-1-", "6-.5-.3-.1-.xx.."},
    {"K.kk..K.kk..K.k.", "K..k..K..k..Kk.."}, false};
static const Riff ambush = {
    {"0------.1--.0-..", "0------.6---5---", "0------.1--.0-..", "3-.1-.0-........"},
    {"K..k..k.K...K...", "K.....kkK..k..k."}, true};
static const Riff pursuit = {
    {"5--.xx5--.xx6-5-", "3--.xx3--.xx1-..", "0--.xx0--.xx1-0-", "0-.xx.0-.xx.3.1."},
    {"K...kkK...kkK.k.", "K..k..K..k..K.k."}, false};

// Warden: groups of three against the backbeat. Drop a semitone below
// the title riff, then push the kick to double time on the last phase.
static const Riff crusher = {
    {"0.xx.xx.0.xx.1-.", "0.xx.xx.6-5-1-..", "0.xx.xx.0.xx.1-.", "6-.6-.5-.3-.1-.."},
    {"K.kk.kk.K.kk.k..", "K.kk.kk.K.k.K.k."}, false};
static const Riff barrage = {
    {"x.x.x.x.1.x.x.x.", "6.x.x.x.5.x.3.x.", "x.x.x.x.1.x.x.x.", "3-.1-.0-.xx.xx.."},
    {"KkKk..KkKkKk..Kk", "Kk..KkKkK.k.K.k."}, false};
static const Riff lockdown = {
    {"0--.0--.0--.0-1-", "0--.0--.0--.6---", "0--.0--.0--.0-1-", "1---....1---...."},
    {"K..K..K..K..K.k.", "K..K..K.K...K..."}, true};

static const Riff *const menu[] = {&breach, &march, &breach, &march, &ruins, &ruins, &march, &breach};
static const Riff *const run[] = {&contact, &contact, &crossfire, &pursuit, &contact, &pursuit,
                                 &ambush, &ambush, &crossfire, &crossfire, &pursuit, &contact};
static const Riff *const duel[] = {&crusher, &crusher, &barrage, &crusher, &lockdown, &lockdown, &barrage, &crusher};

static void strings(const char *tab, int tuning, int s, float unit, bool bassOnly)
{
    char fret = tab[s];
    if (fret == '-' || fret == '.') return;
    bool mute = fret == 'x';
    int pitch = tuning + (mute ? 0 : fret - '0');
    int steps = 1;
    while (s + steps < 16 && tab[s + steps] == '-') steps++;
    float time = unit * (mute ? .78f : steps - .08f);
    note(GRIT_BASS, pitch, mute ? .16f : .226f, 0, time);
    if (bassOnly) return;
    float level = mute ? .094f : .136f;
    note(RIFF_LEFT, pitch, level, -.78f, time);
    note(RIFF_RIGHT, pitch, level, .78f, time);
}

static void percussion(const Riff *riff, int bar, int s, bool fast)
{
    bool fill = bar % 8 == 7 && s >= 10;
    char kick = riff->kick[bar % 2][s];
    if (kick != '.' || (fast && s % 4 < 2 && !riff->halfTime))
        note(STOMP_KICK, -1, kick == 'K' ? .37f : .274f, 0, 0);
    if (fill)
    {
        int i = s - 10;
        if (i < 2 || bar % 16 == 15)
            note(STEEL_SNARE, i % 2 ? -1 : 0, .14f + i * .028f, .05f, .16f);
        else
            note(TOM, 6 - 3 * i, .29f, .8f - .25f * i, 0);
        return;
    }
    if (riff->halfTime ? s == 8 : s == 4 || s == 12)
        note(STEEL_SNARE, -1, .354f, .04f, 0);
    else if (bar % 2 && (s == 15 || (s == 7 && !riff->halfTime)))
        note(STEEL_SNARE, 1, .093f, -.19f, .096f);
    if (!s && bar % 4 == 0)
        note(CRASH, -4, .218f, bar % 8 ? -.48f : .48f, 0);
    else if (s % 4 == 0 && (fast || bar % 4 == 3))
        note(CRASH, -6, .108f, -.37f, .24f);
    else if (!(s % 2))
        note(HAT, -4, s % 4 ? .065f : .104f, .35f, 0);
    if ((riff->halfTime && (s == 2 || s == 14)) || (bar % 4 == 2 && s == 6))
        note(BRAKE_DRUM, -9, .145f, s == 2 ? -.6f : .56f, 0);
}

void heavyStep(Arrangement song, int bar, int s)
{
    bool boss = song.track == DUEL, jungle = song.track == RUN;
    int tuning = boss ? -1 : jungle ? 2 : 0;
    const Riff *const *form = boss ? duel : jungle ? run : menu;
    int groups = (boss ? sizeof duel : jungle ? sizeof run : sizeof menu) / sizeof *form;
    bar %= groups * 4;
    const Riff *riff = form[bar / 4];
    float unit = 15.f / tempo(song);
    bool fast = boss && song.phase;
    bool strip = riff->halfTime && bar % 8 < 4 && bar >= 16 && !fast;
    strings(riff->guitar[bar % 4], tuning, s, unit, strip);
    percussion(riff, bar, s, fast);

    // Let a bent harmonic hang over the low pedal. Keep the centre clear
    // between phrases for the weapon transients.
    static const int tension[] = {7, 6, 1, 0, 7, 6, 3, 1};
    if (!s && (bar % 8 >= 4 || riff->halfTime || fast))
    {
        int interval = tension[bar % 8];
        note(FEEDBACK, tuning + interval, .085f, -.42f, unit * 14);
        if (strip || fast)
            note(FEEDBACK, tuning - 12, .079f, .52f, unit * 15);
    }
    if ((riff == &pursuit || riff == &barrage) && (s == 0 || s == 6 || s == 12))
    {
        int pitch = tuning + tension[(bar % 4) + (s == 12 ? 4 : 0)];
        note(LEAD_GUITAR, pitch - 12, .105f, .35f, unit * (s == 12 ? 3 : 5));
    }
}
