#include "floodgate.h"
#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>

// Request playback inside the gesture. The mixer confirms it separately.
EM_JS(void, installAudioUnlock, (), {
    const resume = () => {
        if (!window.miniaudio) return;
        for (const device of window.miniaudio.devices) {
            const ctx = device && device.webaudio;
            if (ctx && (ctx.state === 'suspended' || ctx.state === 'interrupted'))
                ctx.resume().catch(err => console.warn('Audio resume failed', err));
        }
    };
    for (const event of ['keydown', 'mousedown', 'touchend', 'click'])
        window.addEventListener(event, resume, true);
});
#endif

Settings settings = {.volume = DEFAULT_VOLUME, .screenShake = true, .display = DISPLAY_ARCADE};

static void frame(void)
{
    Input input = {0};
    handleInput(&input);
    float elapsed = limit(GetFrameTime(), .001f, .08f);
    int steps = (int)ceilf(elapsed * 120);
    for (int i = 0; i < steps; i++)
    {
        tick(input, elapsed / steps);
        input.jump = input.bomb = false;
    }
    updateAudio();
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
    initInput();
    resetGame(BRIEFING);
    loadAudio();
#ifdef PLATFORM_WEB
    if (IsAudioDeviceReady())
        installAudioUnlock();
    emscripten_set_main_loop(frame, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose())
        frame();
#endif

    // De-Initialization
    //--------------------------------------------------------------------------------------
    unloadScene();
    unloadAudio();
    CloseWindow(); // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}
