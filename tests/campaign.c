#include "audio.h"
#include "combat.h"
#include "sluice.h"
#include <assert.h>
#include <stdio.h>

// Exercise the real simulation and movie clock without a window or audio device.
Settings settings = {.volume = DEFAULT_VOLUME};

static const float step = 1.f / 120;
static Input fight(bool grenades);
static float mixLevel(int blocks)
{
    float buffer[2 * 1024], energy = 0;
    for (int i = 0; i < blocks; i++)
    {
        mixAudio(buffer, 1024);
        for (int j = 0; j < 2048; j++)
        {
            assert(isfinite(buffer[j]) && fabsf(buffer[j]) < 1.f);
            energy += buffer[j] * buffer[j];
        }
    }
    return sqrtf(energy / (blocks * 2048));
}

static void checkSoundtracks(void)
{
    assert(settings.soundtrack == MUSIC_OVERDRIVE);
    assert(tempo((Arrangement){.track = RUN, .stage = FLOODGATE, .soundtrack = MUSIC_OVERDRIVE}) == 154);
    assert(tempo((Arrangement){.track = RUN, .stage = FLOODGATE, .soundtrack = MUSIC_PURSUIT}) == 160);
    assert(tempo((Arrangement){.track = DUEL, .stage = FLOODGATE, .soundtrack = MUSIC_OVERDRIVE}) == 138);
    assert(tempo((Arrangement){.track = RUN, .stage = STARBASE, .soundtrack = MUSIC_PURSUIT}) == 134);
    assert(tempo((Arrangement){.track = RUN, .stage = FLOODGATE, .soundtrack = MUSIC_STRIKE}) == 144);
    assert(tempo((Arrangement){.track = RUN, .stage = STARBASE, .soundtrack = MUSIC_STRIKE}) == 134);
    assert(tempo((Arrangement){.track = DUEL, .stage = FLOODGATE, .soundtrack = MUSIC_STRIKE}) == 138);
    assert(tempo((Arrangement){.track = MENU, .soundtrack = MUSIC_HEAVY}) == 108);
    assert(tempo((Arrangement){.track = RUN, .soundtrack = MUSIC_HEAVY}) == 148);
    assert(tempo((Arrangement){.track = DUEL, .soundtrack = MUSIC_HEAVY, .phase = 1}) == 178);
    assert(tempo((Arrangement){.track = MENU, .soundtrack = MUSIC_ARCADE}) == 128);
    assert(tempo((Arrangement){.track = RUN, .soundtrack = MUSIC_ARCADE}) == 156);
    assert(tempo((Arrangement){.track = DUEL, .soundtrack = MUSIC_ARCADE, .phase = 1}) == 186);
    assert(tempo((Arrangement){.track = RUN, .soundtrack = MUSIC_ORIGINAL}) == 126);

    // Let the last notes and stereo reflections decay before comparing
    // the river bed with the three versions of the title music.
    settings.soundtrack = MUSIC_OFF;
    updateAudio();
    mixLevel(32);
    // Measure over multiple bars: switching mid-bar can miss the sustained
    // chord on the downbeat of the first bar.
    float river = mixLevel(256);
    assert(river > 0);
    settings.soundtrack = MUSIC_ORIGINAL;
    updateAudio();
    float original = mixLevel(256);
    settings.soundtrack = MUSIC_ARCADE;
    updateAudio();
    float arcade = mixLevel(256);
    settings.soundtrack = MUSIC_HEAVY;
    updateAudio();
    float heavy = mixLevel(256);
    printf("Title mix RMS: ambience %.3f, original %.3f, arcade %.3f, heavy %.3f\n", river, original, arcade, heavy);
    assert(original > 2 * river && arcade > 2 * river && heavy > 2 * river);
    settings.soundtrack = MUSIC_OVERDRIVE;
    updateAudio();
}

static void checkOpening(void)
{
    float buffer[2 * 1024];
    initMixer();
    resetGame(BRIEFING);
    updateAudio();
    for (int i = 0; i < 120; i++)
        tick((Input){0}, step);
    assert(game.mode == BRIEFING);
    beginIntro(true);
    updateAudio();
    for (int i = 0; i < 120; i++)
        tick((Input){0}, step);
    assert(game.waitingForAudio && game.scene == 0);
    mixAudio(buffer, 1024);
    updateAudio();
    assert(!game.waitingForAudio && game.scene == 0);
    float peak = 0, stereo = 0;
    for (int i = 0; i < 2048; i += 2)
    {
        peak = fmaxf(peak, fabsf(buffer[i]));
        stereo += fabsf(buffer[i] - buffer[i + 1]);
    }
    assert(peak > .04f && stereo > .1f);
    finishMovie();
    updateAudio();
    assert(game.mode == PLAY && game.remaining == mission()->seconds);
    settings.muted = true;
    beginIntro(false);
    assert(!game.waitingForAudio);
}

static void simulate(Input input)
{
    static int remainder;
    tick(input, step);
    updateAudio();
    float buffer[2 * (RATE / 120 + 1)];
    remainder += RATE;
    int frames = remainder / 120;
    remainder %= 120;
    mixAudio(buffer, frames);
    for (int i = 0; i < 2 * frames; i++)
        assert(isfinite(buffer[i]) && fabsf(buffer[i]) < 1.f);
}

static void waitUntil(Mode mode, int seconds)
{
    for (int i = 0; i < seconds * 120 && game.mode != mode; i++)
        simulate((Input){0});
    assert(game.mode == mode);
}

static void checkStick(void)
{
    startStage(FLOODGATE, 0);
    // Keep aim assistance from changing the requested angles.
    for (int i = 0; i < mission()->count; i++)
        game.foes[i].hp = 0;
    Input idle = stickInput((Vector2){5, -4});
    assert(!idle.dir && !idle.up && !idle.duck && !idle.jump);
    Input up = stickInput((Vector2){9, -35});
    float x = game.hero.x;
    for (int i = 0; i < 30; i++)
        tick(up, step);
    assert(up.up && !up.jump && game.hero.x == x && game.hero.y == 0 && game.hero.aim > 1.55f);
    for (int dir = -1; dir <= 1; dir += 2)
    {
        Input diagonal = stickInput((Vector2){dir * 25, -25});
        tick(diagonal, step);
        assert(!diagonal.jump && game.hero.dir == dir && (game.hero.x - x) * dir > 0);
        assert(!game.hero.y && fabsf(game.hero.aim - PI / 4) < .01f);
        x = game.hero.x;
    }
    up.jump = true;
    tick(up, step);
    assert(game.hero.y > 0);
    tick(stickInput((Vector2){0, 30}), step);
    assert(game.hero.aim < -1.55f);
    tick(stickInput((Vector2){24, 24}), step);
    assert(fabsf(game.hero.aim + PI / 4) < .01f);
}

static void checkTraining(void)
{
    resetGame(PRACTICE);
    for (int n = 0; n < LESSON_COUNT; n++)
    {
        assert(game.mode == PRACTICE && game.lesson == (Lesson)n);
        // Waiting, shooting straight at the drone, or firing instead of
        // throwing a grenade should never advance the lesson.
        for (int i = 0; i < (n == LEARN_DUCK ? 840 : 180); i++)
            simulate((Input){.fire = n != LEARN_FIRE});
        assert(game.lesson == (Lesson)n && game.success <= 0 && game.hero.hp == ARMOR);
        for (int i = 0; i < 360 && game.success <= 0; i++)
        {
            Input in = {.dir = n == LEARN_MOVE || n == LEARN_JUMP || n == LEARN_COLLECT,
                        .jump = !i && (n == LEARN_JUMP || n == LEARN_SLIDE || n == LEARN_CLIMB || n == LEARN_DROP),
                        .duck = n == LEARN_DUCK || n == LEARN_SLIDE || n == LEARN_DROP,
                        .fire = n == LEARN_FIRE || n == LEARN_AIM, .up = n == LEARN_AIM,
                        .bomb = !i && n == LEARN_BOMB};
            simulate(in);
        }
        assert(game.success > 0 && game.lesson == (Lesson)n);
        if (n == LEARN_CLIMB)
            assert(game.hero.onDeck && game.hero.y == 54);
        if (n == LEARN_DROP)
            assert(!game.hero.onDeck && !game.hero.y && game.hero.slide <= 0);
        game.mode = PAUSE;
        tick((Input){0}, step);
        assert(game.success == SUCCESS_TIME);
        game.mode = PRACTICE;
        for (int i = 0; i < 120 && game.success > 0; i++)
            simulate((Input){0});
    }
    assert(game.mode == TRAINED && collected() == 1 && game.hero.hp == ARMOR);
    beginIntro(true);
    finishMovie();
    assert(game.mode == PLAY && !game.score && !collected() && game.bombs == 3);
    assert(game.learned & HINT_BIT(DUCK_HINT));
    assert(game.learned & HINT_BIT(DROP_HINT));
    assert(!(game.learned & HINT_BIT(PLUNGE_HINT)));
    resetGame(BRIEFING);
    assert(!game.learned);
}

static void checkHints(void)
{
    assert(settings.hints == HINTS_AUTO);
    startStage(FLOODGATE, 0);
    game.notice = 0;
    game.hero.x = 186;
    for (int i = 0; i < mission()->count; i++)
        game.foes[i].hp = 0;
    for (int i = 0; i < 690; i++)
        tick((Input){0}, step);
    assert(game.hint == FIRE_HINT && game.hintTime > 0);
    for (int i = 0; i < 90; i++)
        tick((Input){0}, step);
    assert(!game.hint && !(game.learned & HINT_BIT(FIRE_HINT)));
    game.hero.x = 110;
    fieldHints();
    game.hero.x = 186;
    fieldHints();
    assert(game.hint == FIRE_HINT);
    tick((Input){.fire = true}, step);
    assert(!game.hint && (game.learned & HINT_BIT(FIRE_HINT)));

    // Missing a crouch reminder doesn't consume it. Once performed, Auto
    // remembers the move on a retry. Always can teach it again.
    game.foes[0] = (Enemy){.type = RIFLEMAN, .hp = 5, .x = 390, .fire = 10};
    fieldHints();
    assert(game.hint == DUCK_HINT);
    game.foes[0].hp = 0;
    fieldHints();
    assert(!game.hint);
    game.foes[0].hp = 5;
    fieldHints();
    assert(game.hint == DUCK_HINT);
    tick((Input){.duck = true}, step);
    assert(!game.hint && (game.learned & HINT_BIT(DUCK_HINT)));
    enter(LOST);
    startStage(FLOODGATE, 0);
    game.notice = 0;
    game.foes[0].type = RIFLEMAN;
    fieldHints();
    assert(!game.hint && (game.learned & HINT_BIT(DUCK_HINT)));
    settings.hints = HINTS_ALWAYS;
    fieldHints();
    assert(game.hint == DUCK_HINT);
    settings.hints = HINTS_OFF;
    fieldHints();
    assert(!game.hint);
    tick((Input){.bomb = true}, step);
    assert(game.learned & HINT_BIT(GRENADE_HINT));
    settings.hints = HINTS_AUTO;

    game.hero.x = 400;
    game.hero.onDeck = true;
    game.hero.y = 54;
    fieldHints();
    assert(game.hint == PLUNGE_HINT);
    tick((Input){.duck = true, .fire = true}, step);
    assert((game.learned & HINT_BIT(PLUNGE_HINT)) && game.hint == DROP_HINT);
    tick((Input){.duck = true, .jump = true}, step);
    assert(!game.hint && (game.learned & HINT_BIT(DROP_HINT)));

    game.hero = (Pilot){.x = 2770, .dir = 1, .hp = ARMOR};
    game.crossing.gate = SPILLWAY;
    game.cam = 2615;
    fieldHints();
    assert(game.hint == ROLL_HINT);
    tick((Input){.duck = true, .bomb = true}, step);
    assert(game.learned & HINT_BIT(ROLL_HINT));
    enter(CLEARED);
    startStage(STARBASE, 0);
    assert(game.learned & HINT_BIT(ROLL_HINT));
}

static void checkEncounter(void)
{
    startStage(FLOODGATE, 0);
    Input advance = {.dir = 1, .fire = true};
    int wall = 0;
    while (wall < mission()->count && game.foes[wall].type != NEST)
        wall++;
    assert(wall + 2 < mission()->count);
    Enemy *nest = &game.foes[wall];
    bool sawWindow = false;
    for (int i = 0; i < 1200 && game.hint != DUCK_HINT; i++)
    {
        tick(fight(true), step);
        sawWindow |= game.hint == WINDOW_HINT;
    }
    assert(sawWindow);
    assert(game.hint == DUCK_HINT && nest->fire > .5f);
    for (int i = 0; i < 350; i++)
        tick((Input){.duck = true, .dir = 1}, step);
    assert(nest->cycle >= 5 && game.hero.duck);
    tick((Input){0}, step);
    assert(game.hint == GRENADE_HINT && game.hero.x > 900);
    assert(game.hero.hp == ARMOR && game.bombs == 3);
    int hp = nest->hp;
    for (int i = 0; i < 43; i++)
        tick(advance, step);
    assert(nest->hp == hp); // Walking fire ricochets off the mantlet.
    tick((Input){.dir = 1, .bomb = true, .fire = true}, step);
    assert(game.hint == NO_HINT && game.bombs == 2 && game.hero.throwing > 0);
    for (int i = 0; i < 110; i++)
        tick(advance, step);
    assert(nest->hp <= 0 && nest[1].hp <= 0 && nest[2].hp <= 0);
    assert(game.bombs == 2 && game.hero.hp == ARMOR);

    // The next bunker is a chance to repeat the throw without a reminder.
    while (game.mode == PLAY && game.hint != JUMP_HINT)
    {
        tick(game.hero.x < 3400 ? fight(true) : advance, step);
        assert(game.hint != GRENADE_HINT);
    }
    assert(game.hint == JUMP_HINT && collected() == 1 && game.crossing.gate == SPILLWAY);
    int armor = game.hero.hp;
    tick((Input){.dir = 1, .jump = true, .fire = true}, step);
    assert(game.hero.y > 0 && game.hint == NO_HINT);
    // Release the trigger so the emitter is still intact on landing.
    for (int i = 0; i < 350; i++)
        tick((Input){.dir = 1}, step);
    assert(game.hero.hp == armor);

    // A broken kit stays in the world until Morby collects it.
    startStage(FLOODGATE, 0);
    game.crates[0] = (Crate){350, 3, KIT};
    armPilot((Input){.bomb = true}, step);
    for (int i = 0; i < 120; i++)
        projectiles(step);
    assert(game.bombs == 2 && !game.crates[0].hp && !game.crates[0].taken);
    game.hero.x = game.crates[0].x;
    collectGear();
    collectGear();
    assert(game.bombs == 3 && game.crates[0].taken);
}

static void checkWalkways(void)
{
    startStage(FLOODGATE, 0);
    game.foes[0].hp = 0;
    game.hero.x = 322;
    for (int i = 0; i < 100; i++)
        tick((Input){.dir = 1, .jump = !i}, step);
    assert(game.hero.onDeck && game.hero.y == 54 && game.hero.vy == 0);
    tick((Input){.duck = true, .bomb = true}, step);
    assert(game.hero.duck && game.shots[0].kind == BOMB && !game.shots[0].vx);
    tick((Input){.duck = true, .jump = true}, step);
    assert(!game.hero.onDeck && game.hero.slide <= 0 && game.hero.vy < 0);
    for (int i = 0; i < 60; i++)
        tick((Input){0}, step);
    assert(!game.hero.y);

    // Jump from underneath, run to the very edge, then jump to the roof.
    game.hero.x = 545;
    for (int i = 0; i < 100; i++)
        tick((Input){.jump = !i}, step);
    assert(game.hero.onDeck && !game.hero.walk);
    while (game.hero.onDeck)
        tick((Input){.dir = 1}, step);
    assert(!grounded(game.hero));
    for (int i = 0; i < 100; i++)
        tick((Input){.dir = 1, .jump = !i}, step);
    assert(game.hero.onDeck && game.hero.y == 104);
    for (int i = 0; i < 240; i++)
        tick((Input){.dir = 1}, step);
    assert(game.hero.y == 54 && game.hero.onDeck);
    // Ride the first jack through both reversals and drop through it on
    // the rise. The deck must not catch the player again on the way down.
    startStage(FLOODGATE, 0);
    game.crossing.gate = VIADUCT;
    for (int i = 0; i < mission()->count; i++)
        game.foes[i].hp = 0;
    Walkway lift = {0};
    for (int i = 0; i < route()->count && !lift.travel; i++)
        lift = route()->spans[i];
    assert(lift.travel);
    game.hero.x = lift.left + 40;
    game.hero.y = 110;
    game.cam = game.hero.x - 155;
    for (int i = 0; i < 600; i++)
    {
        tick((Input){0}, step);
        if (i > 65)
            assert(game.hero.onDeck && game.hero.y == deckHeight(lift, game.time));
    }
    tick((Input){.duck = true, .jump = true}, step);
    for (int i = 0; i < 80; i++)
        tick((Input){0}, step);
    assert(!game.hero.y && !game.hero.onDeck);
    startStage(STARBASE, 0);
    assert(landingHeight(400, 55, 53, step) == 54);
    resetGame(PRACTICE);
    assert(!landingHeight(400, 55, 53, step));
}

static int liveShots(ShotKind kind)
{
    int total = 0;
    for (int i = 0; i < SHOTS; i++)
        total += game.shots[i].live && game.shots[i].kind == kind;
    return total;
}

static void arrive(int gate)
{
    startStage(FLOODGATE, 0);
    game.crossing.gate = gate;
    game.parts[0].taken = gate > INTAKE;
    game.parts[1].taken = gate > PUMP_ROOM;
    game.cam = route()->gates[gate].x - GATE_FRAME;
    game.hero.x = game.cam + 155;
    tick((Input){0}, step);
    assert(game.crossing.wave == route()->gates[gate].firstWave);
}

static void clearWave(void)
{
    for (int i = 0; i < mission()->count; i++)
        if (mission()->wave[i].wave == game.crossing.wave && game.foes[i].hp > 0)
            strike(&game.foes[i], game.foes[i].hp);
}

static void checkIntake(void)
{
    arrive(INTAKE);
    float cam = game.cam;
    for (int i = 0; i < 80; i++)
        tick((Input){.dir = 1, .fire = true}, step);
    for (int i = 0; i < mission()->count; i++)
        if (mission()->wave[i].wave)
            assert(!game.foes[i].hp);
    float time = game.crossing.elapsed;
    game.mode = PAUSE;
    for (int i = 0; i < 120; i++)
        tick((Input){.dir = 1}, step);
    assert(game.crossing.elapsed == time && game.cam == cam);
    game.mode = PLAY;
    for (int i = 0; i < 40; i++)
        tick((Input){0}, step);
    clearWave();
    for (int i = 0; i < 120; i++)
        tick((Input){.dir = -1}, step);
    assert(game.crossing.wave == route()->gates[INTAKE].lastWave && game.cam == cam);
    clearWave();
    for (int i = 0; i < 150; i++)
        tick((Input){.dir = -1}, step);
    assert(game.hero.x == cam + 20 && game.cam == cam);
    assert(game.parts[0].dropped && !collected() && !game.crossing.lift);
    for (int i = 0; i < 500 && !game.crossing.go; i++)
    {
        tick((Input){.dir = 1}, step);
        assert(game.hero.x <= route()->gates[INTAKE].x - 40);
    }
    assert(collected() == 1 && game.crossing.go && game.crossing.gate == SPILLWAY);
    for (int i = 0; i < 75; i++)
        tick((Input){.dir = 1}, step);
    assert(game.hero.x > route()->gates[INTAKE].x);
    for (int i = 0; i < 220; i++)
        tick((Input){.dir = -1}, step);
    assert(game.hero.x < route()->gates[INTAKE].x && !game.crossing.wave && !game.crossing.go);
}

static void checkBreach(void)
{
    arrive(OUTER_WALL);
    for (int i = 0; i < 110; i++)
        tick((Input){0}, step);
    assert(pinsLeft() == 2);
    // One directed shot cuts the hoist. The explosion on the road takes
    // the bunker and lower pin, calls reinforcements and releases the water.
    tick((Input){.mouse = true, .cursor = {354, FLOOR_Y - 83}}, step);
    for (int i = 0; i < 60 && !liveShots(FALLING_PACK); i++)
        tick((Input){0}, step);
    assert(liveShots(FALLING_PACK) && pinsLeft() == 2);
    for (int i = 0; i < 45; i++)
        tick((Input){0}, step);
    assert(pinsLeft() == 1 && !game.crossing.lift && game.crossing.spill > 0);
    assert(game.crossing.wave == route()->gates[OUTER_WALL].lastWave && game.bombs == 3);
    for (int i = 0; i < mission()->count; i++)
        if (game.foes[i].type == NEST && mission()->wave[i].wave)
            assert(game.foes[i].hp <= 0);
    for (int i = 0; i < 140; i++)
        tick((Input){0}, step);
    assert(liveShots(SURGE));
    for (int i = 0; i < mission()->count; i++)
        if (game.foes[i].type == PIN && game.foes[i].hp > 0)
            strike(&game.foes[i], enemyHP(PIN));
    tick((Input){0}, step);
    assert(!pinsLeft() && game.crossing.lift > 0); // No need to kill the flankers.

    // A grenade hitting the bunker can cut the hoist as well. The first
    // blast stays at the bunker; only the second one reaches the low pin.
    arrive(OUTER_WALL);
    for (int i = 0; i < 110; i++)
        tick((Input){0}, step);
    tick((Input){.bomb = true, .lob = true, .lobX = 340}, step);
    for (int i = 0; i < 110 && !liveShots(FALLING_PACK); i++)
        tick((Input){0}, step);
    assert(liveShots(FALLING_PACK) == 1 && pinsLeft() == 2 && game.blastTime > 0);
    float first = game.blastX;
    for (int i = 0; i < 45; i++)
        tick((Input){0}, step);
    assert(!liveShots(FALLING_PACK) && pinsLeft() == 1 && game.blastX > first + 40);
}

static void checkCarrier(void)
{
    // At the entry mark a prepared Vulcan can still cancel the drop.
    // A late burst can save the second rope, but cannot recall the first.
    const float delay[] = {0, .3f, .8f};
    for (int released = 0; released <= 2; released++)
    {
        arrive(VIADUCT);
        for (int i = 0; i < 110; i++)
            tick((Input){0}, step);
        clearWave();
        tick((Input){0}, step);
        assert(transportWave() && game.crossing.ropes == 2);
        game.gear = VULCAN;
        game.ammo = 150;
        Enemy *ship = NULL;
        for (int i = 0; i < mission()->count; i++)
            if (game.foes[i].type == CARRIER)
                ship = &game.foes[i];
        assert(ship && enemyHP(CARRIER) == 18);
        while (game.mode == PLAY && game.crossing.elapsed < ENTRY_TIME + 2.4f && transportWave())
        {
            bool fire = game.crossing.elapsed >= ENTRY_TIME + delay[released] && ship->hp > 0;
            tick((Input){.up = true, .fire = fire}, step);
        }
        int ropes = 0;
        for (int i = 0; i < mission()->count; i++)
            if (game.foes[i].tactic == FAST_ROPE && game.foes[i].hp > 0)
                ropes++;
        assert(game.mode == PLAY && ship->hp <= 0 && ship->cycle == released && ropes == released);
        assert(transportWave() == (released > 0));
        if (released)
        {
            clearWave();
            tick((Input){0}, step);
        }
        assert(game.crossing.wave == nextGate()->lastWave);
    }
}

static void checkReinforcements(void)
{
    for (Stage stage = FLOODGATE; stage < STAGES; stage++)
    {
        startStage(stage, 0);
        int flank = -1, ship = -1;
        for (int i = 0; i < mission()->count; i++)
        {
            if (game.foes[i].tactic == REAR_DROP && flank < 0)
                flank = i;
            if (game.foes[i].type == CARRIER)
                ship = i;
        }
        assert(flank >= 0 && ship >= 0);
        Enemy *rear = &game.foes[flank];
        game.hero.x = rear->x - 1;
        game.cam = game.hero.x - 155;
        while (nextGate() && nextGate()->x < game.hero.x)
            game.crossing.gate++;
        tick((Input){0}, step);
        assert(rear->y == FLOOR_Y);
        for (int i = 0; i < 40; i++)
            tick((Input){.dir = 1}, step);
        assert(rear->x < game.hero.x && rear->y > 0 && rear->y < FLOOR_Y && !rear->cycle);

        startStage(stage, 0);
        int wave = mission()->wave[ship].wave;
        while (nextGate() && nextGate()->lastWave < wave)
            game.crossing.gate++;
        assert(nextGate() && nextGate()->firstWave < wave);
        game.cam = nextGate()->x - GATE_FRAME;
        game.hero.x = game.cam + 155;
        // Finish the preceding squad, then let the transport leave intact.
        game.crossing.wave = wave - 1;
        game.crossing.elapsed = ENTRY_TIME;
        tick((Input){0}, step);
        int squad = stage < BONEYARD ? 2 : 3;
        assert(transportWave() && game.crossing.ropes == squad && ship + squad < mission()->count);
        Enemy *carrier = &game.foes[ship];
        for (int i = 0; i < squad; i++)
        {
            float release = ENTRY_TIME + 1.45f + .60f * i;
            while (game.mode == PLAY && game.crossing.wave == wave && game.crossing.elapsed < release - .02f)
                tick((Input){0}, step);
            assert(game.mode == PLAY && game.crossing.wave == wave && carrier->cycle == i);
            for (int j = 0; j < 38; j++)
                tick((Input){0}, step);
            assert(carrier->cycle == i + 1);
            Enemy marine = game.foes[ship + i + 1];
            assert(marine.tactic == FAST_ROPE && marine.hp == enemyHP(MARINE));
            assert(marine.y > 61 && marine.y < 69);
        }
        for (int i = 0; i < 150; i++)
            tick((Input){0}, step);
        assert(!carrier->hp && game.crossing.wave == wave && !game.crossing.lift);
        clearWave();
        tick((Input){0}, step);
        assert(game.crossing.lift || game.crossing.wave == wave + 1);
    }
}

static void checkDredger(void)
{
    arrive(PUMP_ROOM);
    // Reach the weapon over the tank using two jumps. The first surge
    // crosses below Morby while he can fire and drop a grenade through it.
    for (int i = 0; i < 305; i++)
    {
        bool climb = game.hero.onDeck && game.hero.y == 54;
        tick((Input){.dir = game.hero.x < (i < 90 ? 9008 : 9106), .jump = !i || climb, .fire = true}, step);
    }
    const Enemy *tank = dredger();
    assert(tank && tank->open > 0 && liveShots(SURGE));
    assert(game.hero.onDeck && game.hero.y == 104 && game.gear == VULCAN);
    int hp = tank->hp;
    tick((Input){.duck = true, .bomb = true}, step);
    for (int i = 0; i < 46; i++)
        tick((Input){0}, step);
    assert(tank->hp < hp && game.bombs == 2 && game.hero.hp == ARMOR);
    clearWave();
    tick((Input){0}, step);
    assert(game.parts[1].dropped && !game.parts[2].dropped && !game.crossing.lift);
    assert(liveShots(SURGE) == 1 && boss()->type == WARDEN && boss()->hp == 176);
    enter(LOST);
    assert(!canRetryBoss());
}

static void checkRoutes(void)
{
    for (Stage stage = FLOODGATE; stage < STAGES; stage++)
    {
        assert(missions[stage].count <= FOES);
        startStage(stage, 0);
        const Route *r = route();
        assert(r->count <= (int)(sizeof(game.collapse) / sizeof(*game.collapse)));
        int lifts = 0, upper = 0, windows = 0;
        for (int i = 0; i < r->count; i++)
        {
            Walkway w = r->spans[i];
            assert(w.left < w.right && (!i || w.left > r->spans[i - 1].right + 8));
            if (w.travel)
                lifts++;
            if (w.y > 68)
            {
                assert(i && w.left - r->spans[i - 1].right < 96);
                upper++;
            }
        }
        for (int i = 0; i < CRATES; i++)
        {
            Crate b = game.crates[i];
            if (b.y)
                assert(landingHeight(b.x, b.y + 1, b.y - 1, step) == b.y);
        }
        for (int i = 0; i < mission()->count; i++)
        {
            Spawn s = mission()->wave[i];
            if (s.tactic == WINDOW || s.tactic == VAULT)
            {
                assert(landingHeight(s.x, s.drop + 1, s.drop - 1, step) == s.drop);
                windows += s.x < 1000;
            }
            if (s.wave)
            {
                int g = 0;
                while (g < GATE_COUNT && s.wave > r->gates[g].lastWave)
                    g++;
                assert(g < GATE_COUNT && s.wave >= r->gates[g].firstWave);
                assert(s.x > r->gates[g].x - GATE_FRAME && s.x < r->gates[g].x - 24);
                assert(!game.foes[i].hp);
            }
        }
        assert(lifts && upper && windows);
        // Jump up from street level, then reach the first roof and drop
        // through it without starting a kick. No enemy-free movement mode.
        game.hero.x = r->spans[0].left;
        for (int i = 0; i < 104; i++)
            tick((Input){.jump = !i, .fire = true, .dir = 1}, step);
        assert(game.hero.onDeck && game.hero.y == 54);
        while (game.hero.x < r->spans[0].right - 22 && game.mode == PLAY)
            tick((Input){.dir = 1, .fire = true}, step);
        for (int i = 0; i < 104; i++)
            tick((Input){.dir = 1, .fire = true, .jump = !i}, step);
        assert(game.hero.onDeck && game.hero.y == 104);
        tick((Input){.duck = true, .jump = true}, step);
        assert(!game.hero.onDeck && game.hero.vy < 0 && game.hero.slide <= 0);
    }
}

static void checkHazards(void)
{
    startStage(BONEYARD, 0);
    int i = 0;
    while (i < route()->count && route()->spans[i].kind != FRAGILE)
        i++;
    assert(i < route()->count);
    Walkway w = route()->spans[i];
    game.hero.x = w.left + 45;
    game.hero.y = w.y;
    game.hero.onDeck = true;
    game.cam = game.hero.x - 155;
    for (int j = 0; j < 80; j++)
        tick((Input){.fire = true}, step);
    assert(game.collapse[i] && game.hero.onDeck);
    game.mode = PAUSE;
    float age = game.collapse[i];
    for (int j = 0; j < 100; j++)
        tick((Input){0}, step);
    assert(game.collapse[i] == age);
    game.mode = PLAY;
    for (int j = 0; j < 120; j++)
        tick((Input){.fire = true}, step);
    assert(!spanWidth(i) && !game.hero.onDeck && !game.hero.y);

    startStage(INFERNO, 0);
    i = 0;
    while (i < route()->count && route()->spans[i].kind != RETRACTING)
        i++;
    assert(i < route()->count);
    w = route()->spans[i];
    for (int j = 0; j < 540; j++)
    {
        game.time += step;
        float width = spanWidth(i);
        assert((landingHeight(w.left + 5, 55, 53, step) > 0) == ((1 - width) * (w.right - w.left) <= 9));
    }
    game.crossing = (Crossing){.gate = 2, .wave = 5, .elapsed = 3.1f};
    assert(lavaHeight() > 20);
    game.hero.y = 54;
    updateSpans(step);
    assert(game.hero.hp == ARMOR);
    game.hero.y = 0;
    updateSpans(step);
    assert(game.hero.hp == ARMOR - 1);
    game.crossing.lift = step;
    assert(!lavaHeight());
}

static void checkHangar(void)
{
    startStage(STARBASE, 1200);
    game.relays = 2;
    game.crossing.gate = GATE_COUNT - 1;
    const Gate *g = nextGate();
    assert(g && g->battle == SECURITY);
    game.cam = g->x - GATE_FRAME;
    game.hero.x = game.cam + 155;
    for (int i = 0; i < 110; i++)
        tick((Input){0}, step);
    clearWave();
    tick((Input){0}, step);
    assert(game.crossing.wave == g->lastWave);
    for (int i = 0; i < 240; i++)
    {
        Pilot p = game.hero;
        tick((Input){.dir = i >= 97, .jump = !i || (p.onDeck && p.y == 54), .fire = true}, step);
    }
    assert(game.hero.onDeck && game.hero.y == 104 && game.gear == ARC_GUN);
    assert(boss()->type == JAILOR && boss()->hp == mission()->bossHP);
    for (int i = 0; i < 90 && !liveShots(SHOCK); i++)
        tick((Input){0}, step);
    assert(liveShots(SHOCK) == 1);
    clearWave();
    tick((Input){0}, step);
    assert(game.crossing.lift && game.relays == 2 && game.remaining > 15);
    assert(liveShots(SHOCK) == 1);
    enter(LOST);
    assert(!canRetryBoss());
}

static void checkCloseCombat(void)
{
    startStage(FLOODGATE, 0);
    game.foes[0].x = game.hero.x + 57;
    tick((Input){.dir = 1, .duck = true, .jump = true}, step);
    assert(game.hero.slide > 0 && !game.hero.y);
    for (int i = 0; i < 24; i++)
        tick((Input){.dir = -1, .fire = true}, step);
    assert(game.foes[0].hp <= 0 && game.hero.kicked && game.hero.dir == 1 && !liveShots(PULSE));
    assert(shoot(game.hero.x, 10, 0, 0, HOT));
    projectiles(step);
    assert(game.hero.hp == ARMOR - 1); // Sliding under a beam doesn't protect against low shots.
    for (int i = 0; i < 20; i++)
        tick((Input){0}, step);
    tick((Input){.duck = true, .jump = true}, step);
    assert(game.hero.slide <= 0 && game.hero.slideCooldown > 0);

    startStage(INFERNO, 0);
    Enemy *elite = game.foes;
    elite->x = game.hero.x + 27;
    for (int i = 0; i < 50; i++)
        tick((Input){.fire = true}, step);
    assert(game.hero.combo == 3 && elite->hp <= 0 && !liveShots(PULSE));

    startStage(FLOODGATE, 0);
    tick((Input){.duck = true, .bomb = true}, step);
    assert(game.bombs == 2 && liveShots(ROLL_BOMB) == 1);
    for (int i = 0; i < 75; i++)
        tick((Input){0}, step);
    assert(!game.crates[0].hp && !liveShots(ROLL_BOMB));
    game.hero.y = 56;
    tick((Input){.duck = true, .bomb = true}, step);
    assert(game.bombs == 1 && liveShots(BOMB) == 1 && !game.shots[0].vx && game.shots[0].vy < 0);
    for (int i = 0; i < 65; i++)
        tick((Input){0}, step);
    assert(game.blastX == game.hero.x && !liveShots(BOMB));
    tick((Input){.duck = true, .bomb = true, .lob = true, .lobX = 390}, step);
    assert(!game.bombs && liveShots(BOMB) == 1 && game.shots[0].vy > 0);
}

static void checkGear(void)
{
    startStage(FLOODGATE, 0);
    Enemy *foe = game.foes;
    foe->x = game.hero.x + 30;
    game.gear = VULCAN;
    game.ammo = 1;
    tick((Input){.fire = true}, step);
    assert(foe->hp == 1 && game.hero.slash > 0 && game.ammo == 1);
    for (int i = 0; i < 30; i++)
        tick((Input){.fire = true}, step);
    assert(foe->hp <= 0 && game.hero.combo == 2 && game.ammo == 1);
    for (int i = 0; i < 20; i++)
        tick((Input){.fire = true}, step);
    assert(!game.ammo && game.gear == STANDARD);

    startStage(FLOODGATE, 0);
    for (int i = 0; i < 4; i++)
        foe[i] = (Enemy){.type = GUARD, .x = 180 + i * 70, .hp = 3};
    assert(shoot(180, 23, 491, 0, ARC_ROUND));
    projectiles(step);
    assert(game.arcs[2].life > 0);
    for (int i = 0; i < 4; i++)
        assert(foe[i].hp == 1);
    assert(shoot(180, 23, 885, 0, SLUG));
    foe[0].hp = 10;
    for (int i = 0; i < 36; i++)
        projectiles(step);
    assert(foe[0].hp == 2 && foe[3].hp <= 0); // Pierce once per target.
    game.hero.y = 40;
    tick((Input){.duck = true, .fire = true}, step);
    assert(game.hero.aim < -1);
}

static void checkSpecialists(void)
{
    for (int duck = 0; duck < 2; duck++)
    {
        startStage(FLOODGATE, 0);
        game.foes[0] = (Enemy){.type = JETPACK, .x = 295, .home = 295, .y = 100, .fire = .8f, .hp = 4};
        for (int i = 0; i < 205; i++)
            tick((Input){.duck = duck}, step);
        assert(game.foes[0].x < game.hero.x && game.foes[0].dir == -1);
        assert(game.hero.hp == (duck ? ARMOR : ARMOR - 1));
    }

    startStage(FLOODGATE, 0);
    game.foes[0] = (Enemy){.type = SAPPER, .x = 308, .home = 308, .hp = 5, .fire = .64f};
    for (int i = 0; i < 85; i++)
        tick((Input){0}, step);
    assert(liveShots(CHARGE) == 1 && game.foes[0].hp == 5);
    assert(shoot(272, 15, 453, 0, PULSE));
    projectiles(step);
    assert(!liveShots(CHARGE) && game.foes[0].hp == 1 && game.hero.hp == ARMOR);
    assert(shoot(game.hero.x, 9, -174, 0, CHARGE));
    tick((Input){.duck = true}, step);
    assert(game.hero.hp == ARMOR - 1 && !liveShots(CHARGE));

    startStage(FLOODGATE, 0);
    game.foes[0] = (Enemy){.type = MARINE, .tactic = LOW_BURST, .x = 300, .hp = 4, .fire = .15f};
    for (int i = 0; i < 130; i++)
        tick((Input){.duck = true}, step);
    assert(game.crates[0].hp == 1 && game.hero.hp == ARMOR);

    startStage(FLOODGATE, 0);
    game.crates[0].hp = 0;
    game.foes[0] = (Enemy){.type = MARINE, .tactic = LOW_BURST, .x = 300, .hp = 4, .fire = .15f};
    for (int i = 0; i < 130; i++)
        tick((Input){.duck = true}, step);
    assert(game.foes[0].cycle == 2 && game.hero.hp == ARMOR - 1);

    startStage(FLOODGATE, 0);
    game.notice = 0;
    game.crates[0].hp = 0;
    game.foes[0] = (Enemy){.type = MARINE, .tactic = LOW_BURST, .x = 345, .hp = 4, .fire = .6f};
    assert(shoot(318, 26, 453, 0, PULSE));
    for (int i = 0; i < 144 && !game.hint; i++)
        tick((Input){0}, step);
    assert(game.hint == LOW_HINT && liveShots(HOT) == 2 && game.foes[0].hp == 4);
    for (int i = 0; i < 125; i++)
        tick((Input){.jump = i == 0}, step);
    assert(game.hero.hp == ARMOR && !game.hero.y);

    startStage(FLOODGATE, 0);
    game.foes[0] = (Enemy){.type = MORTAR, .tactic = TWIN_MORTAR, .x = 356, .hp = 6, .fire = step};
    tick((Input){0}, step);
    assert(liveShots(SHELL) == 1);
    for (int i = 0; i < 60; i++)
        tick((Input){.dir = 1}, step);
    assert(liveShots(SHELL) == 2 && game.foes[0].fire > 2);
}

static void checkHeavyWeapons(void)
{
    startStage(FLOODGATE, 0);
    game.crates[0] = (Crate){game.hero.x, 0, FLAMER};
    collectGear();
    assert(game.gear == FLAMER && game.ammo == 54);
    game.notice = game.pickupTime = 0;
    fieldHints();
    assert(game.hint == FLAME_HINT);
    Enemy *pack = game.foes;
    for (int i = 0; i < 3; i++)
        pack[i] = (Enemy){.type = GUARD, .x = game.hero.x + 82 + 53 * i, .hp = 3};
    armPilot((Input){.fire = true}, step);
    for (int i = 0; i < 45; i++)
        projectiles(step);
    assert(game.ammo == 53 && !liveShots(FLAME));
    assert(pack[0].hp == 2 && pack[1].hp == 2 && pack[2].hp == 3);
    game.hero.fire = 0;
    game.hero.duck = true;
    armPilot((Input){.fire = true, .duck = true}, step);
    assert(game.ammo == 51 && liveShots(FIRE_LINE) == 1);
    fieldHints();
    assert(!game.hint && (game.learned & HINT_BIT(FLAME_HINT)));
    for (int i = 0; i < 90; i++)
        projectiles(step);
    assert(pack[0].hp == 0 && pack[1].hp == 0 && pack[2].hp == 1);
    // A fresh target can step into the flame behind its leading edge.
    pack[0].hp = 5;
    pack[0].x = 220;
    assert(shoot(151, 7, 235, 0, FIRE_LINE));
    for (int i = 0; i < 50; i++)
        projectiles(step);
    assert(pack[0].hp == 3);
    pack[1].hp = 5;
    pack[1].x = 220;
    for (int i = 0; i < 40; i++)
        projectiles(step);
    assert(pack[0].hp == 3 && pack[1].hp == 3);

    startStage(FLOODGATE, 0);
    game.crates[0] = (Crate){game.hero.x, 0, LAUNCHER};
    collectGear();
    assert(game.gear == LAUNCHER && game.ammo == 9);
    game.notice = game.pickupTime = 0;
    fieldHints();
    assert(game.hint == ROCKET_HINT);
    armPilot((Input){.fire = true}, step);
    assert(liveShots(ROCKET) == 1 && game.ammo == 8);
    for (int i = 0; i < 100; i++)
        projectiles(step);
    assert(pack[0].hp <= 0 && !liveShots(ROCKET));
    for (int i = 0; i < 3; i++)
        pack[i] = (Enemy){.type = DRONE, .x = 300 + 77 * i, .y = 120 - i * 31, .hp = 3};
    game.hero.fire = 0;
    game.ammo = 3;
    armPilot((Input){.up = true, .fire = true}, step);
    assert(liveShots(SEEKER) == 3 && !game.ammo && game.gear == STANDARD);
    assert(game.learned & HINT_BIT(ROCKET_HINT));
    for (int i = 0; i < 3; i++)
        assert(game.shots[i].target == i);
    for (int i = 0; i < 170; i++)
        projectiles(step);
    assert(!liveShots(SEEKER) && !pack[0].hp && !pack[1].hp && !pack[2].hp);

    // Hidden reserves, buried beasts and targets behind Morby are ineligible.
    // Exposing them after launch must not redirect an unguided salvo.
    startStage(FLOODGATE, 0);
    pack[0] = (Enemy){.type = MARINE, .tactic = REAR_DROP, .x = 268, .y = FLOOR_Y, .hp = 4};
    pack[1] = (Enemy){.type = BURROWER, .x = 356, .fire = 1, .hp = 3};
    pack[2] = (Enemy){.type = DRONE, .x = 60, .y = 120, .hp = 2};
    game.gear = LAUNCHER;
    game.ammo = 3;
    armPilot((Input){.up = true, .fire = true}, step);
    pack[0].y = 100;
    for (int i = 0; i < 15; i++)
        projectiles(step);
    for (int i = 0; i < 3; i++)
        assert(game.shots[i].live && game.shots[i].target == -1 && game.shots[i].vx > 0);

    // Only the extra touch assist lifts a level shot toward a drone. A closer
    // supply crate still wins, and aiming level must not spend a salvo.
    startStage(FLOODGATE, 0);
    pack[0] = (Enemy){.type = DRONE, .x = game.hero.x + 145, .y = 63, .hp = 3};
    armPilot((Input){.fire = true}, step);
    assert(game.hero.aim == 0);
    game.gear = LAUNCHER;
    game.ammo = 9;
    game.hero.fire = 0;
    armPilot((Input){.fire = true, .touchAssist = true}, step);
    assert(game.hero.aim > .14f && game.ammo == 8 && !liveShots(SEEKER));
    game.crates[0] = (Crate){game.hero.x + 75, 3};
    armPilot((Input){.fire = true, .touchAssist = true}, step);
    assert(game.hero.aim == 0);

    // Aim assist may lower the muzzle to a distant drone. The gesture still
    // chooses the three-rocket attack.
    startStage(FLOODGATE, 0);
    pack[0] = (Enemy){.type = DRONE, .x = 361, .y = 81, .hp = 3};
    game.gear = LAUNCHER;
    game.ammo = 9;
    armPilot((Input){.fire = true, .aimY = 62}, step);
    assert(game.hero.aim < .5f && liveShots(SEEKER) == 3 && game.ammo == 6);
}

static void setUpAttack(Stage stage, Attack attack)
{
    startStage(stage, 0);
    game.crossing.gate = GATE_COUNT;
    for (int i = 0; i < mission()->count - 1; i++)
        game.foes[i].hp = 0;
    game.relays = 2;
    game.hero.x = boss()->home - 250;
    game.cam = game.hero.x - 155;
    if (stage == INFERNO)
    {
        boss()->phase = 2;
        boss()->hp = mission()->bossHP / 3;
    }
    while (boss()->cycle < 6 && nextAttack(*boss()) != attack)
        boss()->cycle++;
    assert(nextAttack(*boss()) == attack);
    boss()->fire = step;
    tick((Input){0}, step);
}

static void checkBossAttacks(void)
{
    // Killing the Warden mid-volley must not erase his rounds or another
    // shooter's bullet. Duck under the beams, then take the low shot.
    setUpAttack(FLOODGATE, SIGHT);
    Shot *round = shoot(game.hero.x + 180, 15, -100, 0, HOT);
    assert(round && liveShots(BEAM) == 4);
    strike(boss(), boss()->hp);
    assert(round->live && liveShots(BEAM) == 4);
    float x = round->x;
    for (int i = 0; i < 180; i++)
        tick((Input){.duck = true}, step);
    assert(round->live && round->x < x && game.hero.hp == ARMOR);
    for (int i = 0; i < 120; i++)
        tick((Input){0}, step);
    assert(!round->live && game.hero.hp == ARMOR - 1 && !liveShots(BEAM));

    setUpAttack(FLOODGATE, AFTERSHOCK);
    assert(liveShots(SHOCK) == 1 && !liveShots(BEAM));
    game.mode = PAUSE;
    float delay = game.follow.delay;
    tick((Input){0}, step);
    assert(game.follow.delay == delay);
    game.mode = PLAY;
    for (int i = 0; i < 145; i++)
        tick((Input){.jump = i == 74}, step);
    assert(liveShots(BEAM) == 4 && boss()->open > 0);
    for (int i = 0; i < 155; i++)
        tick((Input){.duck = true}, step);
    assert(game.hero.hp == ARMOR);

    for (int duck = 0; duck < 2; duck++)
    {
        setUpAttack(STARBASE, SWEEP);
        assert(liveShots(SWEEP_BEAM) == 1);
        for (int i = 0; i < 172; i++)
            tick((Input){.duck = duck}, step);
        assert(!liveShots(SWEEP_BEAM) && game.hero.hp == (duck ? ARMOR : ARMOR - 1));
    }

    setUpAttack(BONEYARD, CARPET);
    assert(liveShots(SHELL) == 1 && game.follow.left == 3);
    for (int i = 0; i < 95; i++)
        tick((Input){.dir = 1}, step);
    assert(liveShots(SHELL) == 3 && game.follow.left == 1);
    strike(boss(), boss()->hp);
    assert(!game.follow.left && liveShots(SHELL) == 3);
    for (int i = 0; i < 120; i++)
        tick((Input){0}, step);
    assert(!liveShots(SHELL) && game.hero.hp == ARMOR - 1);

    setUpAttack(INFERNO, STORM);
    assert(liveShots(COLUMN) && !liveShots(HOT));
    for (int i = 0; i < 80; i++)
        tick((Input){.dir = -1}, step);
    assert(liveShots(COLUMN) && liveShots(HOT) == 3);
    strike(boss(), boss()->hp);
    assert(liveShots(COLUMN) && liveShots(HOT) == 3);
}

// React to visible threats using ordinary controls. No teleportation, time
// skips, invulnerability or changes to enemy behaviour during a run.
// Wait for angled fire to close before jumping. A high burst can be
// ducked, even when it comes from behind.
static void dodgeBurst(Input *in, Pilot p, Shot s)
{
    if (!grounded(p)) return;
    float speed = s.vx - (p.walk ? p.dir * 125 : 0);
    if (!speed) return;
    float time = (p.x - s.x) / speed;
    if (time < -.09f || time > .34f) return;
    float height = s.y + s.vy * time - p.y;
    if (height < -7 || height > 52) return;
    if (height > 20 && fabsf(s.vy) < 12)
        in->duck = true;
    else
        in->jump = true;
}

// Directional controls only. Turn to engage the nearest wave member, duck
// on a walkway to shoot down and go back for any parts we ran past.
static Input holdLock(bool grenades)
{
    Pilot p = game.hero;
    Input in = {.fire = true};
    Crossing c = game.crossing;
    const Gate *g = nextGate();
    if (c.lift)
        return (Input){.dir = 1};
    const Enemy *target = NULL;
    float best = WIDTH;
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy *e = &game.foes[i];
        if (e->hp <= 0 || !mission()->wave[i].wave || e->x < game.cam || e->x > game.cam + WIDTH ||
            center(*e) > FLOOR_Y)
            continue;
        float score = fabsf(e->x - p.x) + (e->type == PIN || e->type == NEST ? 100 : 0);
        if (score < best)
        {
            target = e;
            best = score;
        }
    }
    if (target)
    {
        int dir = target->x < p.x ? -1 : 1;
        if (p.dir != dir)
            in.dir = dir;
        float height = center(*target) - p.y - 22;
        in.up = height > 19;
        in.duck = height < -23 || (!in.up && !p.y && (infantry(target->type) || target->type == NEST));
        if (target->type == DREDGER || target->type == SENTINEL)
        {
            // Fight the Sentinel under the high deck, clear of the lower platform.
            int range = target->type == SENTINEL ? 240 : 324;
            in.dir = p.x < g->x - range || p.dir < 0 ? 1 : 0;
            in.bomb = grenades && game.bombs && target->open > 0 && p.throwing <= 0;
        }
    }
    else if (g->part && game.parts[g->part - 1].dropped)
    {
        in.dir = game.parts[g->part - 1].x < p.x ? -1 : 1;
        in.jump = in.duck = p.onDeck;
    }
    for (int i = 0; i < SHOTS; i++)
    {
        Shot s = game.shots[i];
        if (!s.live || !hostile(s.kind))
            continue;
        if (s.kind == COLUMN && s.age > .18f && fabsf(p.x - s.x) < 52)
        {
            in.dir = s.x < g->x - 340 ? 1 : -1;
            in.duck = false;
        }
        float d = (s.x - p.x) * (s.vx < 0 ? 1 : -1);
        if (s.kind == HOT)
        {
            dodgeBurst(&in, p, s);
            continue;
        }
        if (d > 99 || d < -14)
            continue;
        if (s.kind == SHELL && s.age > .71f && fabsf(s.x + s.vx * (1 - s.age) - p.x) < 52)
            in.jump = !p.y;
        if (s.kind == SURGE || s.kind == SHOCK || s.kind == CHARGE)
            in.jump = !p.y;
        else if (!p.y && s.kind == BEAM)
            in.duck = true;
    }
    if (g->battle == MAGMA && c.elapsed < .85f)
        return (Input){.dir = p.x < g->x - 195, .jump = !p.y, .fire = true};
    if (in.jump && (target || !p.onDeck))
        in.duck = false;
    // Drop before the next wave so ground bursts can be ducked.
    if (p.onDeck && g->battle != MAGMA && c.elapsed < ENTRY_TIME)
        in.jump = in.duck = true;
    if (in.duck)
        in.up = false;
    return in;
}

static Input fight(bool grenades)
{
    if (game.crossing.wave)
        return holdLock(grenades);
    Pilot p = game.hero;
    Input in = {.dir = 1, .fire = true};
    bool danger = false, overhead = false, behind = false, dive = false;
    for (int i = 0; i < mission()->count; i++)
    {
        Enemy e = game.foes[i];
        float d = e.x - p.x;
        if (e.hp > 0 && e.type == JETPACK && e.fire < 0 && fabsf(d) < 90)
            dive = true;
        if (e.hp > 0 && beast(e.type) && !buried(e) && d >= -120 && d < 0)
            behind = true;
        if (e.hp <= 0 || d < 0 || d > 320 || center(e) > FLOOR_Y || buried(e))
            continue;
        // Clear incoming fire before running under a second firing lane.
        if (d < 215 && d > 16 && (e.type == LOOKOUT || e.type == DRONE || e.type == WASP ||
                                 e.type == SNAPPER || e.type == CRAWLER))
            in.dir = 0;
        if (e.type == NEST && d < 266)
        {
            if (grenades && game.bombs && d > 236 && p.throwing <= 0)
                in.bomb = true;
            if (!grenades || !game.bombs || d < 115)
                in.duck = true;
        }
        if (e.type == ROLLER && d < 255 && e.tactic != OUTFALL)
            in.duck = true;
        // Take cover beneath a squad's burst while clearing it with the rifle.
        if (d < 225 && (e.type == MARINE || e.type == IMMORTAL))
        {
            in.dir = 0;
            in.duck = true;
        }
        if (game.gear == STANDARD && d < 190 && e.type == MORTAR)
            in.dir = 0;
        if ((elevated(e.type) || e.tactic == VAULT) && d < 269 && d > 16)
        {
            in.up = true;
            if (d < 100)
                overhead = true;
        }
        if (e.type >= WARDEN)
        {
            int range = e.type == OVERLORD && e.phase == 2 ? 300 : 259;
            in.dir = (p.x < e.home - range) - (p.x > e.home - range + 11);
            in.up = e.y >= 12;
            if (grenades && e.open > 0 && game.bombs && p.throwing <= 0 && d > 158 && e.y < 26)
                in.bomb = true;
        }
        if (e.type == BURROWER && d < 124 && e.fire < .4f)
            danger = true;
    }
    if (game.stage == INFERNO)
        for (int i = 0; i < VENTS; i++)
            if (ventX(i) - p.x >= -14 && ventX(i) - p.x < (in.dir > 0 ? 76 : 18) && ventTime(i) > 2.24f)
                danger = true;
    for (int i = 0; i < SHOTS; i++)
    {
        Shot s = game.shots[i];
        if (!s.live || !hostile(s.kind))
            continue;
        float d = (s.x - p.x) * (s.vx < 0 ? 1 : -1);
        if (s.kind == HOT && boss()->home - p.x > 410)
            dodgeBurst(&in, p, s);
        else if (s.kind == SWEEP_BEAM)
            in.duck = true;
        else if (s.kind == COLUMN)
        {
            if (s.age > .22f && boss()->hp > 0)
                in.dir = p.x > s.x - 58 ? -1 : 0;
        }
        else if (s.kind == SHELL)
        {
            if (s.age > .71f && fabsf(s.x + s.vx * (1 - s.age) - p.x) < 64)
                danger = true;
        }
        else if (d >= -12 && d < 86)
        {
            if (s.kind == BEAM || (s.kind == HOT && s.y > 21 && fabsf(s.vy) < 8))
                in.duck = true;
            else if (s.y < 60)
                danger = true;
        }
    }
    in.jump |= danger && !p.y;
    if (in.jump || p.y > 0 || overhead)
        in.duck = false;
    if (dive && !p.y && !in.jump)
        in.duck = true;
    if (in.duck)
        in.up = false;
    // Turn on a leaping beast if it gets past the muzzle.
    if (behind && !p.y)
    {
        in.dir = -1;
        in.up = in.bomb = false;
        in.duck = true;
    }
    if (p.onDeck && !in.dir && (!in.up || game.gear == FLAMER))
        in.jump = in.duck = true;
    if (p.onDeck && in.dir && !in.up)
        for (int i = 0; i < mission()->count; i++)
        {
            Enemy e = game.foes[i];
            float d = (e.x - p.x) * p.dir;
            if (e.hp > 0 && !buried(e) && center(e) < p.y && d > 0 && d < 192)
                in.duck = true;
        }
    // Collect road supplies instead of walking over them on a catwalk.
    if (p.onDeck && p.hp < ARMOR)
        for (int i = 0; i < CRATES; i++)
        {
            Crate box = game.crates[i];
            if (box.gear == KIT && !box.y && !box.taken && box.x >= p.x && box.x < p.x + 82)
                in.jump = in.duck = true;
        }
    return in;
}

static void checkBalance(Stage stage)
{
    assert(missions[stage].count > 0 && missions[stage].count <= FOES);
    startStage(stage, 0);
    while (game.mode == PLAY)
        tick((Input){.dir = 1, .fire = true}, step);
    assert(game.mode == LOST && boss()->hp == mission()->bossHP && game.remaining > 0);
    assert(!canRetryBoss());
    // An empty grenade belt and missing weapon drops must never soft-lock a stage.
    startStage(stage, 0);
    game.bombs = 0;
    for (int i = 0; i < CRATES; i++)
        if (game.crates[i].gear != KIT)
            game.crates[i].gear = STANDARD;
    while (game.mode == PLAY)
        tick(fight(false), step);
    assert(game.mode != LOST && boss()->hp <= 0 && game.gear == STANDARD);
}

static void checkArenaRetry(void)
{
    startStage(FLOODGATE, 0);
    while (game.mode == PLAY && boss()->hp == mission()->bossHP)
        tick(fight(true), step);
    assert(game.mode == PLAY && collected() == 2 && !nextGate());
    while (game.mode == PLAY)
        tick((Input){0}, step);
    assert(canRetryBoss());
    retryBoss();
    assert(game.mode == PLAY && game.crossing.gate == GATE_COUNT && !game.crossing.wave);
    assert(game.parts[0].taken && game.parts[1].taken && !game.parts[2].dropped);
    assert(boss()->hp == 176 && mission()->seconds == 255);

    startStage(STARBASE, 3200);
    while (game.mode == PLAY && boss()->hp == mission()->bossHP)
        tick(fight(true), step);
    assert(game.mode == PLAY && game.relays == 2);
    float time = game.remaining;
    while (game.mode == PLAY)
        tick((Input){0}, step);
    assert(canRetryBoss());
    retryBoss();
    assert(game.mode == PLAY && game.remaining > time && game.score > game.entryScore);
    assert(game.relays == 2 && boss()->hp == mission()->bossHP);
    assert(!game.follow.left && !liveShots(SWEEP_BEAM));
    int score = game.score, bombs = game.bombs;
    time = game.remaining;
    tick((Input){.bomb = true}, step);
    assert(game.bombs == bombs - 1);
    while (game.mode == PLAY)
        tick((Input){0}, step);
    retryBoss();
    assert(game.mode == PLAY && game.bombs == bombs && game.score == score && game.remaining == time);
    startStage(game.stage, game.entryScore);
    enter(LOST);
    assert(!canRetryBoss() && game.score == 3200 && game.relays == 0);
}

static void runStage(Stage stage, int score)
{
    startStage(stage, score);
    assert(boss()->hp == mission()->bossHP);
    assert(game.score == score && game.hero.hp == ARMOR);
    int phases = 0, gear = 0;
    float arrival = 0;
    while (game.mode == PLAY)
    {
        phases |= 1 << boss()->phase;
        gear |= 1 << game.gear;
        if (!arrival && boss()->home - game.cam < WIDTH)
            arrival = game.time;
        simulate(fight(true));
        assert(game.bombs >= 0 && game.bombs <= GRENADES);
        assert(game.time < mission()->seconds + 16);
    }
    assert(game.mode != LOST && game.score > score && boss()->hp <= 0);
    assert(arrival > 95 && game.time - arrival > 14);
    const Gear unlocks[] = {VULCAN, ARC_GUN, RAIL, SCATTER};
    assert(gear & (1 << unlocks[stage]));
    if (stage == FLOODGATE || stage == INFERNO)
        assert(gear & (1 << FLAMER));
    if (stage == STARBASE || stage == INFERNO)
        assert(gear & (1 << LAUNCHER));
    if (stage == BONEYARD)
        assert(gear & (1 << RIG));
    printf("%s: %.1fs to boss, %.1fs to finish, %d HP\n", mission()->name, arrival, game.time, game.hero.hp);
    if (stage == FLOODGATE)
    {
        assert(game.mode == WRECK && collected() == 3);
        enter(REPAIR);
        waitUntil(POWERED, 4);
        enter(LAUNCH);
    }
    if (stage == STARBASE)
        assert(game.relays == 2 && game.remaining <= 15);
    if (stage == INFERNO)
        assert(phases == 7);
    assert(game.mode == LAUNCH);
    Mode result = stage == INFERNO ? ESCAPED : CLEARED;
    waitUntil(result, 15);
    int total = game.score;
    enter(LAUNCH);
    finishMovie();
    assert(game.mode == result && game.score == total);
    printf("%s clear: %d\n", mission()->name, total);
}

int main(void)
{
    checkOpening();
    waitUntil(BRIEFING, 29);
    settings.muted = false;
    checkSoundtracks();
    beginIntro(true);
    waitUntil(PLAY, 29);
    assert(game.stage == FLOODGATE && game.score == 0 && game.remaining == mission()->seconds);
    checkStick();
    checkTraining();
    startStage(STARBASE, 3200);
    game.beforePause = game.mode;
    game.mode = PAUSE;
    simulate((Input){.dir = 1});
    assert(game.scene == 0 && game.remaining == mission()->seconds);
    game.mode = PLAY;
    game.remaining = step;
    simulate((Input){0});
    assert(game.mode == LOST);
    startStage(game.stage, game.entryScore);
    assert(game.stage == STARBASE && game.score == 3200 && game.relays == 0);
    settings.muted = true;
    checkHints();
    checkEncounter();
    checkWalkways();
    checkIntake();
    checkBreach();
    checkCarrier();
    checkReinforcements();
    checkDredger();
    checkRoutes();
    checkHazards();
    checkHangar();
    checkCloseCombat();
    checkGear();
    checkSpecialists();
    checkHeavyWeapons();
    checkBossAttacks();
    checkArenaRetry();
    for (int i = 0; i < STAGES; i++)
        checkBalance(i);
    settings.muted = false;
    int total = 0;
    for (int i = 0; i < STAGES; i++)
    {
        runStage(i, total);
        total = game.score;
    }
    freeMixer();
    return 0;
}
