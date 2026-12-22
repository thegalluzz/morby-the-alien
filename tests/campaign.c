#include "floodgate.h"
#include <assert.h>
#include <stdio.h>

// Exercise the real simulation and movie clock without a window or audio device.
Settings settings;
void applyVolume(void) {}
void cue(Cue sound) { (void)sound; }
void stopMovieAudio(void) {}

static const float step = 1.f / 120;
static void waitUntil(Mode mode, int seconds)
{
    for (int i = 0; i < seconds * 120 && game.mode != mode; i++)
        tick((Input){0}, step);
    assert(game.mode == mode);
}

static void runStage(Stage stage, int score)
{
    startStage(stage, score);
    assert(mission()->count <= FOES && boss()->hp == mission()->bossHP);
    assert(game.score == score && game.hero.hp == 6);
    int phases = 0;
    float jump = 0, bomb = 0;
    // Use only inputs available on the touch controls. Stop short of the boss
    // and throw bombs when it is on the ground.
    while (game.mode == PLAY)
    {
        float x = game.hero.x;
        Input input = {.dir = 1, .fire = true};
        if (boss()->hp > 0 && boss()->x - x < 230)
        {
            phases |= 1 << boss()->phase;
            input.dir = boss()->x - x > 205;
            if (game.time > bomb && game.bombs && boss()->y < 30)
            {
                input.bomb = true;
                bomb = game.time + .45f;
            }
        }
        if (game.time > jump)
        {
            if (stage == INFERNO)
                for (int i = 0; i < VENTS; i++)
                    if (ventX(i) - x > -14 && ventX(i) - x < 76 && ventTime(i) > 2.25f)
                    {
                        input.jump = true;
                        jump = game.time + 1.05f;
                    }
            for (int i = 0; i < SHOTS; i++)
            {
                Shot s = game.shots[i];
                if (s.live && s.kind == HOT && s.x > x && s.x - x < 62 && s.y < 45)
                {
                    input.jump = true;
                    jump = game.time + 1.23f;
                }
            }
        }
        tick(input, step);
        assert(game.time < mission()->seconds + 16);
    }
    assert(game.mode != LOST && game.score > score && boss()->hp <= 0);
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
    resetGame(INTRO);
    waitUntil(BRIEFING, 29);
    resetGame(PRACTICE);
    for (int i = 0; i < 600 && game.mode == PRACTICE; i++)
        tick((Input){.dir = 1, .fire = true, .jump = game.lesson == 1}, step);
    assert(game.mode == TRAINED);
    startStage(STARBASE, 3200);
    game.mode = PAUSE;
    tick((Input){.dir = 1}, step);
    assert(game.scene == 0 && game.remaining == mission()->seconds);
    game.mode = PLAY;
    game.remaining = step;
    tick((Input){0}, step);
    assert(game.mode == LOST);
    startStage(game.stage, game.entryScore);
    assert(game.stage == STARBASE && game.score == 3200 && game.relays == 0);
    int total = 0;
    for (int i = 0; i < STAGES; i++)
    {
        runStage(i, total);
        total = game.score;
    }
    return 0;
}
