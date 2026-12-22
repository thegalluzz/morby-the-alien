#include "floodgate.h"
#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>

// The bundled raylib/miniaudio unlocks on click and touchend only. Resume
// its existing context inside the actual gesture, before the next game frame.
EM_JS(void, installAudioUnlock, (), {
    const resume = () => {
        for (const device of window.miniaudio.devices) {
            const ctx = device && device.webaudio;
            if (ctx && (ctx.state === 'suspended' || ctx.state === 'interrupted'))
                ctx.resume().catch(err => console.warn('Audio resume failed', err));
        }
    };
    for (const event of ['keydown', 'mousedown', 'touchend'])
        window.addEventListener(event, resume, true);
});
EM_JS(int, audioBlocked, (), {
    return window.miniaudio.devices.some(device =>
        device && device.webaudio && device.webaudio.state === 'suspended');
});
#endif

Settings settings = {.volume = DEFAULT_VOLUME, .screenShake = true};
static Sound sounds[SOUND_COUNT];

void applyVolume(void)
{
    if (IsAudioDeviceReady())
        SetMasterVolume(settings.muted ? 0.f : settings.volume / 100.f);
}

// A two-bar bass ostinato, detuned fifths, descending bell and kick.
static float score(float t)
{
    static const float notes[] = {55, 55, 82.407f, 55, 65.406f, 65.406f, 49, 41.203f};
    int step = (int)(4 * t);
    float beat = t - step * .25f, root = notes[(step / 4) % 8];
    float bass = sinf(2 * PI * root * beat) + .43f * sinf(4 * PI * root * beat);
    float kick = sinf(2 * PI * (46 * beat - 1.6f * expf(-beat * 48)));
    float bell = sinf(2 * PI * root * 8 * fmodf(t, 1));
    float pad = sinf(2 * PI * 82.41f * t) + sinf(2 * PI * 82.9f * t);
    return .28f * bass * expf(-beat * 10) + (step % 4 ? 0 : .7f * kick * expf(-beat * 19)) +
           .13f * bell * expf(-fmodf(t, 1) * 4) + .14f * pad;
}

static void loadSounds(void)
{
    InitAudioDevice();
    if (!IsAudioDeviceReady())
        return;
    applyVolume();
    const float tones[SOUND_COUNT][3] = {
        {440, 880, .22f}, {148, 481, .24f}, {1180, 175, .126f}, {231, 49, .46f}, {110, 24, .66f},
        {299, 86, .23f},  {44, 440, 1.9f},  {392, 1175, .55f},  {55, 55, 8},     {193, 460, 1.42f}};
    for (int i = 0; i < SOUND_COUNT; i++)
    {
        int frames = 22050 * tones[i][2];
        short *samples = MemAlloc(frames * sizeof(short));
        float phase = 0;
        for (int j = 0; j < frames; j++)
        {
            float u = (float)j / frames;
            float freq = tones[i][0] * powf(tones[i][1] / tones[i][0], u);
            phase += freq * 2 * PI / 22050;
            float wave = sinf(phase);
            if (i == BOOM || i == ENGINE || i == SHOT)
                wave += GetRandomValue(-500, 500) * .001f;
            if (i == HUNT)
                wave = score(j / 22050.f) * fminf(1, (1 - u) * 7);
            else if (i == SIREN)
                wave = (.5f * sinf(phase) + .35f * sinf(phase * 1.03f)) * sinf(PI * u * 4);
            else
                wave *= (1 - u) * (1 - u);
            samples[j] = (short)(wave * (i == SHOT ? 3800 : 6700));
        }
        sounds[i] = LoadSoundFromWave((Wave){frames, 22050, 16, 1, samples});
        MemFree(samples);
    }
}
void cue(Cue sound)
{
    if (!settings.muted && settings.volume && sounds[sound].frameCount)
        PlaySound(sounds[sound]);
}
void stopMovieAudio(void)
{
    const Cue cues[] = {HUNT, SIREN, ENGINE};
    for (int i = 0; i < 3; i++)
        if (sounds[cues[i]].frameCount)
            StopSound(sounds[cues[i]]);
}
static void frame(void)
{
    Input input = {0};
    handleInput(&input);
#ifdef PLATFORM_WEB
    // Keep the first musical cue aligned with the opening if autoplay is blocked.
    if (game.waitingForAudio)
    {
        game.waitingForAudio = audioBlocked();
        if (game.waitingForAudio)
        {
            drawScene();
            return;
        }
    }
#endif
    float elapsed = limit(GetFrameTime(), .001f, .08f);
    int steps = (int)ceilf(elapsed * 120);
    for (int i = 0; i < steps; i++)
    {
        tick(input, elapsed / steps);
        input.jump = input.bomb = false;
    }
    drawScene();
}

//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------
int main(void)
{
    // Initialization
    //--------------------------------------------------------------------------------------
    const int screenWidth = WIDTH * 2;
    const int screenHeight = HEIGHT * 2;

    InitWindow(screenWidth, screenHeight, "Morby The Alien");

    const Image icon = LoadImage("assets/alien.png");
    SetWindowIcon(icon);
    UnloadImage(icon);

    SetExitKey(KEY_NULL);
    loadScene();
    loadSounds();
    initInput();
    resetGame(INTRO);
#ifdef PLATFORM_WEB
    if (IsAudioDeviceReady())
    {
        installAudioUnlock();
        game.waitingForAudio = audioBlocked();
    }
    emscripten_set_main_loop(frame, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose())
        frame();
#endif

    // De-Initialization
    //--------------------------------------------------------------------------------------
    unloadScene();
    for (int i = 0; i < SOUND_COUNT; i++)
        if (sounds[i].frameCount)
            UnloadSound(sounds[i]);
    if (IsAudioDeviceReady())
        CloseAudioDevice();
    CloseWindow(); // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}
