#include "floodgate.h"
#include "sluice.h"
#include <string.h>

bool touch;
enum { NEW_GAME, TUTORIAL, OPTIONS, CONTROLS, REPLAY_OPENING };
static const Rectangle choices[] = {{244, 130, 246, 33}, {244, 166, 246, 33},
                                    {244, 201, 246, 30}, {244, 232, 246, 27}, {244, 259, 246, 26}};
static int selection;
static bool canReplay;
static Rectangle action = {185, 127, 142, 28};
static Rectangle retryArena = {185, 160, 142, 28};
static Rectangle pauseOptions = {260, 137, 96, 28}, resume = {156, 137, 96, 28};

typedef struct
{
    Rectangle less, track, more, mute;
} VolumeControls;
static const VolumeControls optionsVolume = {
    {122, 101, 28, 27}, {154, 101, 204, 27}, {362, 101, 28, 27}, {229, 74, 65, 26}};
static const VolumeControls quickVolume = {
    {289, 4, 23, 24}, {313, 4, 86, 24}, {400, 4, 23, 24}, {427, 4, 23, 24}};
static const Rectangle audioButton = {412, 6, 65, 22}, volumeBar = {288, 3, 190, 26}, closeVolume = {454, 4, 23, 24};
static Mode volumeMode;
static double volumeUntil;

static const char *displayNames[DISPLAY_COUNT] = {"AUTO", "ARCADE", "CRT TV", "SHARP"};
static const Rectangle displays[DISPLAY_COUNT] = {
    {188, 33, 40, 26}, {232, 33, 52, 26}, {288, 33, 51, 26}, {343, 33, 47, 26}};
static const Rectangle hintModes[HINT_MODES] = {{232, 189, 46, 26}, {282, 189, 61, 26}, {347, 189, 43, 26}};
static double displayUntil;
static const Rectangle musicModes[SOUNDTRACKS] = {
    {180, 130, 77, 26}, {261, 130, 67, 26}, {332, 130, 58, 26},
    {180, 157, 65, 26}, {249, 157, 53, 26}, {306, 157, 45, 26}, {355, 157, 35, 26}};
static Rectangle shake = {298, 74, 92, 26};
static Rectangle back = {270, 239, 110, 27}, silent = {396, 6, 108, 22};
static Rectangle bindings = {132, 239, 124, 27}, pauseKeys = {192, 175, 128, 28};
static Rectangle keyboardTab = {171, 15, 137, 27}, touchTab = {312, 15, 72, 27}, closeKeys = {399, 15, 90, 27};
static bool controlsOpen, showTouch;
static bool settingsOpen, dragging;
static Rectangle skip = {8, 6, 75, 22}, pauseButton = {482, 6, 23, 22};
static const Rectangle touchOptions = {213, 237, 86, 31}, touchBack = {190, 238, 132, 31};
static Rectangle controlsRect(void) { return touch ? (Rectangle){122, 237, 86, 31} : bindings; }
static Rectangle backRect(void) { return touch ? (Rectangle){304, 237, 86, 31} : back; }
static const Rectangle touchRows[] = {{125, 38, 262, 30}, {125, 71, 262, 30}, {125, 104, 262, 30},
                                      {125, 137, 262, 30}, {125, 170, 262, 30}, {125, 203, 262, 30}};
static bool touchSettings, compact, autoFire, assist = true, floating, swipe = true;
static int opacity = 65;
enum { STICK, BOMB_BUTTON, JUMP_BUTTON, FIRE_BUTTON, BUTTON_COUNT };
static const Vector2 centers[] = {{58, 231}, {477, 171}, {391, 246}, {461, 238}};
static float radius(int i)
{
    static const float sizes[] = {39, 22, 25, 32};
    return sizes[i] * (compact ? .8f : 1);
}
typedef struct
{
    int id;
    bool held, tapped;
} Finger;
static Finger fingers[BUTTON_COUNT];
static Vector2 stickOrigin, stickDelta;
static int stickDir(void)
{
    float threshold = fmaxf(8, .38f * fmaxf(0, stickDelta.y));
    return (stickDelta.x > threshold) - (stickDelta.x < -threshold);
}
static bool stickDown(void) { return stickDelta.y > fmaxf(12, .55f * fabsf(stickDelta.x)); }
static Vector2 cursor, pointerAt, fireDelta;
static bool pressed, pointerHeld;
static bool clicked(Rectangle rect) { return pressed && CheckCollisionPointRec(cursor, rect); }
#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
// Keep short taps until the next render frame, including on slow phones.
static bool pending, pendingLob, swipeReady;
static Vector2 pressAt, mouseAt, lobAt, fireStart;
static float swipeStart;
static int pointerId;
static double firePressedAt;
static Vector2 canvasPoint(int x, int y)
{
    double w, h;
    emscripten_get_element_css_size("#canvas", &w, &h);
    return (Vector2){x * WIDTH / w, y * HEIGHT / h};
}
static int controlAt(Vector2 v)
{
    if (v.x < 148 && v.y > 152)
        return STICK;
    // Let adjacent hit areas overlap, choosing the closest button edge.
    float best = 10;
    int choice = -1;
    for (int i = BOMB_BUTTON; i < BUTTON_COUNT; i++)
    {
        float distance = hypotf(v.x - centers[i].x, v.y - centers[i].y) - radius(i);
        if (distance < best)
        {
            choice = i;
            best = distance;
        }
    }
    return choice;
}

static void moveStick(Vector2 v, bool start)
{
    if (start)
    {
        stickOrigin = floating ? v : centers[STICK];
        swipeStart = v.y;
        swipeReady = true;
    }
    stickDelta = (Vector2){v.x - stickOrigin.x, v.y - stickOrigin.y};
    // Require actual upward travel. A tap high on the stick should never jump.
    if (stickDelta.y >= -6)
    {
        swipeReady = true;
        swipeStart = fminf(v.y, stickOrigin.y);
    }
    if (swipe && swipeReady && stickDelta.y < -17 && swipeStart - v.y > 17)
    {
        fingers[JUMP_BUTTON].tapped = true;
        swipeReady = false;
    }
}

static bool touchEvent(int event, const EmscriptenTouchEvent *e, void *unused)
{
    (void)unused;
    touch = true;
    for (int i = 0; i < e->numTouches; i++)
    {
        EmscriptenTouchPoint p = e->touches[i];
        if (!p.isChanged)
            continue;
        bool cancel = event == EMSCRIPTEN_EVENT_TOUCHCANCEL;
        bool ended = event == EMSCRIPTEN_EVENT_TOUCHEND || cancel;
        bool start = event == EMSCRIPTEN_EVENT_TOUCHSTART;
        Vector2 v = canvasPoint(p.targetX, p.targetY);
        int control = -1;
        if (start && (game.mode == PLAY || game.mode == PRACTICE))
            control = controlAt(v);
        else if (!start)
            for (int j = 0; j < BUTTON_COUNT; j++)
                if (fingers[j].held && fingers[j].id == p.identifier)
                    control = j;
        if (control >= 0)
        {
            Finger *finger = &fingers[control];
            if (start && finger->held)
                continue;
            if (start)
                *finger = (Finger){p.identifier, true, true};
            if (cancel)
                finger->tapped = false;
            else if (control == STICK)
                moveStick(v, start);
            else if (control == FIRE_BUTTON)
            {
                if (start)
                {
                    fireStart = v;
                    firePressedAt = GetTime();
                }
                fireDelta = (Vector2){v.x - fireStart.x, fireStart.y - v.y};
            }
            finger->held = !ended;
            continue;
        }
        if (start && !dragging)
        {
            pointerId = p.identifier;
            pressAt = v;
            pending = true;
        }
        if (p.identifier == pointerId)
        {
            pointerAt = v;
            pointerHeld = !ended;
            if (cancel)
                pending = false;
        }
    }
    return true;
}
static bool mouseEvent(int event, const EmscriptenMouseEvent *e, void *unused)
{
    (void)unused;
    if (event == EMSCRIPTEN_EVENT_MOUSEUP)
    {
        if (!touch && !e->button)
            pointerHeld = false;
        return false;
    }
    mouseAt = canvasPoint(e->targetX, e->targetY);
    if (event == EMSCRIPTEN_EVENT_MOUSEDOWN && e->button == 2)
    {
        touch = false;
        pendingLob = true;
        lobAt = mouseAt;
    }
    if (event == EMSCRIPTEN_EVENT_MOUSEDOWN && !e->button)
    {
        pointerHeld = pending = true;
        touch = false;
        pressAt = mouseAt;
    }
    // Hover can move again between button-up and the next rendered frame.
    if (!touch && pointerHeld)
        pointerAt = mouseAt;
    return false;
}
void initInput(void)
{
    // Hide keyboard shortcuts on a phone even before the first tap.
    touch = EM_ASM_INT({ return window.matchMedia('(pointer: coarse)').matches; });
    emscripten_set_touchstart_callback("#canvas", NULL, true, touchEvent);
    emscripten_set_touchmove_callback("#canvas", NULL, true, touchEvent);
    emscripten_set_touchend_callback("#canvas", NULL, true, touchEvent);
    emscripten_set_touchcancel_callback("#canvas", NULL, true, touchEvent);
    emscripten_set_mousedown_callback("#canvas", NULL, true, mouseEvent);
    emscripten_set_mousemove_callback("#canvas", NULL, true, mouseEvent);
    emscripten_set_mouseup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, true, mouseEvent);
}
#else
void initInput(void) {}
static Vector2 logical(Vector2 screen)
{
    return (Vector2){screen.x * WIDTH / GetScreenWidth(), screen.y * HEIGHT / GetScreenHeight()};
}
#endif
static bool volumeOpen(void) { return volumeUntil > 0 && volumeMode == game.mode; }
static bool silentVolume(void) { return settings.muted || !settings.volume; }

static void toggleMute(void)
{
    if (!settings.volume)
    {
        settings.volume = DEFAULT_VOLUME;
        settings.muted = false;
    }
    else
        settings.muted = !settings.muted;
    applyVolume();
    cue(BLIP);
}

static int volumeStep(const bool *key, Rectangle hover)
{
    int step = (key[KEY_EQUAL] || key[KEY_KP_ADD]) - (key[KEY_MINUS] || key[KEY_KP_SUBTRACT]);
    if (!touch && CheckCollisionPointRec(cursor, hover))
    {
        float wheel = GetMouseWheelMove();
        step += (wheel > 0) - (wheel < 0);
    }
    return step;
}

// Keep four pixels of hit area beyond each end so taps can reach 0 and 100.
static bool adjustVolume(const VolumeControls *controls, int step, bool muteKey)
{
    Rectangle track = controls->track;
    if (clicked(controls->mute) || muteKey)
    {
        toggleMute();
        return true;
    }
    step += clicked(controls->more) - clicked(controls->less);
    if (clicked(track))
        dragging = true;
    if (!dragging && !step)
        return false;
    float target = dragging ? 100 * (pointerAt.x - track.x - 4) / (track.width - 8) : settings.volume + step * 5;
    settings.volume = (int)roundf(limit(target, 0, 100));
    settings.muted = false;
    applyVolume();
    dragging = dragging && pointerHeld;
    if (!dragging)
        cue(BLIP);
    return true;
}

static bool handleVolume(bool *key)
{
    bool available = !game.waitingForAudio && IsWindowFocused();
    if (!available || !volumeOpen())
    {
        volumeUntil = 0;
        dragging = false;
        if (!available)
            return false;
        int step = volumeStep(key, audioButton);
        if (!clicked(audioButton) && !step)
            return false;
        volumeMode = game.mode;
        volumeUntil = GetTime() + 4;
        if (step)
            adjustVolume(&quickVolume, step, false);
        return pressed;
    }
    if (key[KEY_ESCAPE] || clicked(closeVolume) || (pressed && !clicked(volumeBar)))
    {
        key[KEY_ESCAPE] = false;
        volumeUntil = 0;
        dragging = false;
        return pressed;
    }
    // Keep movement keys available during play, even while the slider is up.
    int step = volumeStep(key, volumeBar);
    if (game.mode != PLAY && game.mode != PRACTICE)
        step += key[KEY_RIGHT] - key[KEY_LEFT];
    bool adjusted = adjustVolume(&quickVolume, step, key[KEY_M]);
    key[KEY_M] = false;
    if (adjusted || clicked(volumeBar) || (!touch && CheckCollisionPointRec(cursor, volumeBar)))
        volumeUntil = GetTime() + 4;
    else if (GetTime() >= volumeUntil)
        volumeUntil = 0;
    return pressed;
}

static void showSettings(bool open)
{
    volumeUntil = 0;
    displayUntil = 0;
    dragging = false;
    settingsOpen = open;
    cue(BLIP);
}

static void openControls(void)
{
    controlsOpen = true;
    showTouch = touch;
    volumeUntil = displayUntil = 0;
    dragging = false;
    cue(BLIP);
}

static void selectDisplay(DisplayMode mode)
{
    settings.display = mode;
    if (!settingsOpen)
        displayUntil = GetTime() + 1.15;
    cue(BLIP);
}

static void adjustSettings(const bool *key)
{
    if (touchSettings)
    {
        if (clicked(touchBack) || key[KEY_ESCAPE] || key[KEY_ENTER])
            touchSettings = false;
        else if (clicked(touchRows[0]))
            compact = !compact;
        else if (clicked(touchRows[1]))
            opacity = opacity == 65 ? 90 : opacity == 90 ? 40 : 65;
        else if (clicked(touchRows[2]))
            autoFire = !autoFire;
        else if (clicked(touchRows[3]))
            assist = !assist;
        else if (clicked(touchRows[4]))
            floating = !floating;
        else if (clicked(touchRows[5]))
            swipe = !swipe;
        else
            return;
        cue(BLIP);
        return;
    }
    if (touch && clicked(touchOptions))
    {
        touchSettings = true;
        cue(BLIP);
        return;
    }
    if (clicked(controlsRect()) || key[KEY_C])
    {
        openControls();
        return;
    }
    if (clicked(backRect()) || key[KEY_ESCAPE] || key[KEY_ENTER] || key[KEY_V])
    {
        showSettings(false);
        return;
    }
    for (int i = 0; i < DISPLAY_COUNT; i++)
        if (clicked(displays[i]))
            selectDisplay(i);
    for (int i = 0; i < HINT_MODES; i++)
        if (clicked(hintModes[i]) || (key[KEY_H] && i == ((int)settings.hints + 1) % HINT_MODES))
        {
            settings.hints = i;
            game.hint = NO_HINT;
            game.dismissed = 0;
            cue(BLIP);
            break;
        }
    int step = volumeStep(key, optionsVolume.track) + key[KEY_RIGHT] - key[KEY_LEFT];
    adjustVolume(&optionsVolume, step, key[KEY_M]);
    for (int i = 0; i < SOUNDTRACKS; i++)
        if (clicked(musicModes[i]) || (key[KEY_B] && i == ((int)settings.soundtrack + 1) % SOUNDTRACKS))
        {
            settings.soundtrack = i;
            cue(BLIP);
            break;
        }
    if (clicked(shake) || key[KEY_S])
    {
        settings.screenShake = !settings.screenShake;
        cue(BLIP);
    }
}

static void selectMenu(const bool *key, bool mouseMoved)
{
    int count = canReplay ? 5 : 4;
    // A parked pointer must not override arrow navigation or a return from Settings.
    if (mouseMoved)
        for (int i = 0; i < count; i++)
            if (CheckCollisionPointRec(cursor, choices[i]))
                selection = i;
    int move = key[KEY_DOWN] - key[KEY_UP];
    if (move)
    {
        selection = (selection + move + count) % count;
        cue(BLIP);
    }
    int choice = key[KEY_ENTER] ? selection : -1;
    const int shortcuts[] = {KEY_M, KEY_T, KEY_V, KEY_C, KEY_R};
    for (int i = 0; i < count; i++)
        if (key[shortcuts[i]] || clicked(choices[i]))
            choice = i;
    if (choice < 0)
        return;
    selection = NEW_GAME;
    if (choice == CONTROLS)
        openControls();
    else if (choice == OPTIONS)
        showSettings(true);
    else if (choice == TUTORIAL)
        resetGame(PRACTICE);
    else
        beginIntro(choice == NEW_GAME);
}

void handleInput(Input *input)
{
    static bool blockClick;
    Vector2 previous = cursor;
    bool choosingSalvo = false;
    bool stick = false, jump = false, bomb = false;
#ifdef PLATFORM_WEB
    bool rotate = EM_ASM_INT({
        const pause = Module['pauseForRotation'];
        Module['pauseForRotation'] = false;
        return !!(pause || Module['portrait']);
    });
    if (rotate || !IsWindowFocused())
    {
        pointerHeld = pending = pendingLob = dragging = false;
    }
    if (rotate || !IsWindowFocused() || !touch || (game.mode != PLAY && game.mode != PRACTICE))
        memset(fingers, 0, sizeof(fingers));
    if (rotate)
    {
        if (game.mode == PLAY || game.mode == PRACTICE)
        {
            game.beforePause = game.mode;
            game.mode = PAUSE;
        }
        while (GetKeyPressed()) {}
        return;
    }
    stick = fingers[STICK].held || fingers[STICK].tapped;
    jump = fingers[JUMP_BUTTON].tapped;
    bomb = fingers[BOMB_BUTTON].tapped;
    Finger fire = fingers[FIRE_BUTTON];
    bool lob = pendingLob, trigger = fire.tapped || fire.held;
    Vector2 target = lobAt;
    // Let an upward drag select a salvo before spending the first rocket.
    // A quick tap fires on release; holding still starts ordinary fire.
    choosingSalvo = fire.tapped && fire.held && game.gear == LAUNCHER && game.ammo >= 3 &&
                    GetTime() - firePressedAt < .15 && hypotf(fireDelta.x, fireDelta.y) <= 9;
    for (int i = 0; i < BUTTON_COUNT; i++)
        fingers[i].tapped = i == FIRE_BUTTON && choosingSalvo;
    pendingLob = false;
    pressed = pending;
    pending = false;
    cursor = pressed ? pressAt : touch ? pointerAt : mouseAt;
#else
    cursor = pointerAt = logical(GetMousePosition());
    pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    pointerHeld = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool lob = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT), trigger = false;
    Vector2 target = cursor;
#endif
    if (!pointerHeld && !pressed)
        blockClick = false;
    bool key[512] = {0};
    for (int k = GetKeyPressed(); k; k = GetKeyPressed())
        if (k > 0 && k < 512)
        {
            key[k] = true;
            if (game.mode == BRIEFING || game.mode == PAUSE)
                touch = false;
        }
    if (controlsOpen)
    {
        blockClick = true;
        if (key[KEY_ESCAPE] || key[KEY_ENTER] || key[KEY_C] || clicked(closeKeys))
            controlsOpen = false;
        else if (key[KEY_LEFT] || clicked(keyboardTab))
            showTouch = false;
        else if (key[KEY_RIGHT] || clicked(touchTab))
            showTouch = true;
        else
            return;
        cue(BLIP);
        return;
    }
    if (key[KEY_F2])
        selectDisplay((settings.display + 1) % DISPLAY_COUNT);
    if (settingsOpen)
    {
        blockClick = true;
        adjustSettings(key);
        return;
    }
    if (handleVolume(key))
        blockClick = true;
    bool enterKey = key[KEY_ENTER], cancel = key[KEY_ESCAPE], m = key[KEY_M];
    bool use = key[KEY_E] || enterKey || clicked(action);
    if (game.mode == PAUSE && (clicked(pauseOptions) || key[KEY_V]))
    {
        showSettings(true);
        return;
    }
    if (game.mode == INTRO || game.mode == LAUNCH)
    {
        if (game.mode == INTRO)
            canReplay = true;
        if (game.waitingForAudio && game.time >= .5f && (clicked(silent) || key[KEY_S]))
        {
            settings.muted = true;
            applyVolume();
            game.waitingForAudio = false;
            blockClick = true;
            return;
        }
        if (enterKey || cancel || key[KEY_SPACE] || clicked(skip))
        {
            blockClick = true;
            finishMovie();
            if (game.mode == BRIEFING)
                cue(BLIP);
        }
        return;
    }
    bool pause = key[KEY_P] || cancel || clicked(pauseButton);
    if (game.mode == PAUSE)
    {
        if (clicked(pauseKeys) || key[KEY_C])
        {
            openControls();
            return;
        }
        if (pause || enterKey || clicked(resume))
        {
            game.mode = game.beforePause;
            cue(BLIP);
            blockClick = true;
        }
        return;
    }
    if (game.mode == PLAY || game.mode == PRACTICE)
    {
        if (pause || !IsWindowFocused())
        {
            game.beforePause = game.mode;
            game.mode = PAUSE;
            cue(BLIP);
            return;
        }
    }
    else
    {
        blockClick = true;
        switch (game.mode)
        {
        case BRIEFING:
            selectMenu(key, !touch && (cursor.x != previous.x || cursor.y != previous.y));
            break;
        case TRAINED:
            if (use || m)
                beginIntro(true);
            break;
        case WRECK:
            if (use)
                enter(REPAIR);
            break;
        case POWERED:
            if (use)
                enter(LAUNCH);
            break;
        case LOST:
            if (enterKey || clicked(action))
                startStage(game.stage, game.entryScore);
            else if (canRetryBoss() && (key[KEY_B] || clicked(retryArena)))
                retryBoss();
            else if (cancel || clicked(skip))
                resetGame(BRIEFING);
            break;
        case CLEARED:
        case ESCAPED:
            if (enterKey || clicked(action))
            {
                if (game.mode == ESCAPED)
                    resetGame(BRIEFING);
                else
                    startStage(game.stage + 1, game.score);
            }
            else if (clicked(skip) || key[KEY_R])
                enter(LAUNCH);
            break;
        default:
            break;
        }
        return;
    }
    if (game.mode == PRACTICE && (m || clicked(skip)))
    {
        blockClick = true;
        beginIntro(true);
        return;
    }
    int motion = stick ? stickDir() : 0;
    bool left = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT) || motion < 0;
    bool right = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT) || motion > 0;
    input->dir = right - left;
    input->up = IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);
    input->duck = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN) || (stick && stickDown());
    input->jump = key[KEY_SPACE] || jump;
    input->lob = lob && !CheckCollisionPointRec(target, pauseButton) &&
                 !CheckCollisionPointRec(target, volumeOpen() ? volumeBar : audioButton) &&
                 !(game.mode == PRACTICE && CheckCollisionPointRec(target, skip));
    input->lobX = target.x;
    input->bomb = input->lob || key[KEY_E] || bomb;
    bool shooting = !choosingSalvo && (trigger || (autoFire && motion));
    input->fire = key[KEY_J] || IsKeyDown(KEY_J) || shooting;
    input->touchAssist = shooting && assist && game.mode == PLAY;
    if (touch && trigger && hypotf(fireDelta.x, fireDelta.y) > 9)
    {
        input->aimX = fireDelta.x;
        input->aimY = fireDelta.y;
    }
    input->mouse = !touch && !blockClick && (pressed || pointerHeld);
    input->cursor = cursor;
}

// tools/letters.py draws each size separately, with the same silhouettes for
// the enamel and gold palettes. Measure the painted widths once on load.
enum { GLYPH_SIZE = 28, GLYPHS = 64, SIZES = 3 };
static Rectangle glyphs[SIZES][GLYPHS];
static Texture2D letters, title;

void loadUI(void)
{
    Image sheet = LoadImage("assets/letters.png");
    if (sheet.width != GLYPH_SIZE * GLYPHS || sheet.height != GLYPH_SIZE * SIZES * 2)
        TraceLog(LOG_FATAL, "Missing arcade lettering");
    for (int row = 0; row < SIZES; row++)
    {
        glyphs[row][0].width = 4 * (row + 1) + 1;
        for (int i = 1; i < GLYPHS; i++)
        {
            Rectangle src = {i * GLYPH_SIZE, row * GLYPH_SIZE, GLYPH_SIZE, GLYPH_SIZE};
            Image cell = ImageFromImage(sheet, src);
            Rectangle box = GetImageAlphaBorder(cell, 0);
            UnloadImage(cell);
            src.width = box.width ? box.width : glyphs[row][0].width;
            src.height = box.y + box.height;
            glyphs[row][i] = src;
        }
    }
    letters = LoadTextureFromImage(sheet);
    UnloadImage(sheet);
    title = LoadTexture("assets/title.png");
}
void unloadUI(void)
{
    UnloadTexture(letters);
    UnloadTexture(title);
}

static Rectangle glyph(char c, int size)
{
    int i = c - ' ';
    return glyphs[size - 1][i >= 0 && i < GLYPHS ? i : 0];
}
static int textWidth(const char *text, int size)
{
    int width = 0;
    for (; *text; text++)
        width += glyph(*text, size).width - 1;
    return width - 1;
}

void label(const char *text, int x, int y, int size, Color color, bool center)
{
    if (center)
        x -= textWidth(text, size) / 2;
    int ink = ColorToInt(color);
    bool gold = ink == ColorToInt(AMBER) || ink == ColorToInt(ORANGE);
    Color tint = ink == ColorToInt(CREAM) || ink == ColorToInt(AMBER) ? WHITE : color;
    for (; *text; text++)
    {
        Rectangle src = glyph(*text, size);
        if (gold)
            src.y += GLYPH_SIZE * SIZES;
        if (src.height)
            DrawTextureRec(letters, src, (Vector2){x - 1, y - 1}, tint);
        x += src.width - 1; // Adjacent letters share one pixel of outline.
    }
}

// Only stretch the middle pixel; keep the battered corners at native size.
typedef enum { IRON, VERMILION, RECESSED } Finish;
static void plate(Rectangle rect, Finish finish)
{
    NPatchInfo patch = {{160 + 17 * finish, 132, 17, 17}, 8, 8, 8, 8, NPATCH_NINE_PATCH};
    DrawTextureNPatch(title, patch, rect, (Vector2){0}, 0, WHITE);
}
static void panel(int x, int y, int w, int h)
{
    plate((Rectangle){x - 1, y - 1, w + 2, h + 3}, RECESSED);
}
static bool highlighted(Rectangle rect)
{
    return touch ? clicked(rect) || (pointerHeld && CheckCollisionPointRec(pointerAt, rect))
                 : CheckCollisionPointRec(cursor, rect);
}
static void button(Rectangle rect, const char *name, bool focus)
{
    plate(rect, focus || highlighted(rect) ? VERMILION : IRON);
    label(name, rect.x + rect.width / 2, rect.y + rect.height / 2 - 5, 1, CREAM, true);
}
typedef enum { SPEAKER, MUTED, PAUSE_BARS, MINUS, PLUS, CLOSE } Icon;
static void drawIcon(Icon icon, int x, int y)
{
    DrawTextureRec(title, (Rectangle){40 + icon * 20, 132, 20, 16}, (Vector2){x, y}, WHITE);
}
static void iconButton(Rectangle rect, Icon icon)
{
    plate(rect, highlighted(rect) ? VERMILION : IRON);
    drawIcon(icon, rect.x + (int)(rect.width - 20) / 2, rect.y + (int)rect.height / 2 - 9);
}
static void volumeSlider(const VolumeControls *controls, int y)
{
    iconButton(controls->less, MINUS);
    iconButton(controls->more, PLUS);
    int x = controls->track.x + 4, w = controls->track.width - 8;
    int level = (int)roundf(w * settings.volume / 100.f);
    DrawRectangle(x - 1, y - 4, w + 2, 9, (Color){7, 9, 12, 255});
    DrawRectangle(x, y - 3, w, 7, (Color){58, 65, 59, 255});
    DrawRectangle(x, y - 3, level, 7, settings.muted ? GRAY : MINT);
    DrawRectangle(x, y + 1, level, 3, settings.muted ? DARKGRAY : (Color){49, 175, 138, 255});
    for (int i = 1; i < 20; i++)
        DrawRectangle(x + w * i / 20, y - 3, 1, 7, INK);
    Rectangle knob = controls == &quickVolume ? (Rectangle){211, 132, 7, 11} : (Rectangle){218, 132, 7, 17};
    DrawTextureRec(title, knob, (Vector2){x + level - 3, y - (int)knob.height / 2}, WHITE);
}
static void volumeControl(void)
{
    Icon icon = silentVolume() ? MUTED : SPEAKER;
    if (!volumeOpen())
    {
        plate(audioButton, highlighted(audioButton) ? VERMILION : IRON);
        for (int i = 0; i < 4; i++)
            DrawRectangle(416 + i, 16 - i, 1, i * 2 + 1, AMBER);
        label(TextFormat("%d%%", settings.muted ? 0 : settings.volume), 437, 12, 1, CREAM, true);
        drawIcon(icon, 454, 8);
        return;
    }
    plate(quickVolume.track, RECESSED);
    label(silentVolume() ? "MUTED" : "VOLUME", 317, 7, 1, silentVolume() ? AMBER : CREAM, false);
    const char *percent = TextFormat("%d%%", settings.volume);
    label(percent, 395 - textWidth(percent, 1), 7, 1, settings.muted ? LIGHTGRAY : MINT, false);
    volumeSlider(&quickVolume, 21);
    iconButton(quickVolume.mute, icon);
    iconButton(closeVolume, CLOSE);
}
static void settingsPanel(void)
{
    DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(INK, .42f));
    panel(107, 3, 298, 277);
    if (touchSettings)
    {
        label("TOUCH SETTINGS", 256, 10, 2, AMBER, true);
        const char *names[] = {"CONTROL SIZE", "OPACITY", "AUTO FIRE", "AIM ASSIST", "JOYSTICK", "SWIPE TO JUMP"};
        const char *values[] = {compact ? "SMALL" : "LARGE", TextFormat("%i%%", opacity),
                                autoFire ? "ON" : "OFF", assist ? "ON" : "OFF",
                                floating ? "FLOATING" : "FIXED", swipe ? "ON" : "OFF"};
        for (int i = 0; i < 6; i++)
        {
            Rectangle r = touchRows[i];
            plate(r, highlighted(r) ? VERMILION : IRON);
            label(names[i], 139, r.y + 10, 1, CREAM, false);
            label(values[i], 335, r.y + 10, 1, MINT, true);
        }
        button(touchBack, "BACK", true);
        return;
    }
    label("SETTINGS", 256, 10, 2, AMBER, true);
    label(touch ? "DISPLAY" : "DISPLAY F2", 122, 41, 1, CREAM, false);
    for (int i = 0; i < DISPLAY_COUNT; i++)
    {
        Rectangle r = displays[i];
        bool selected = settings.display == (DisplayMode)i;
        plate(r, selected ? VERMILION : IRON);
        label(displayNames[i], r.x + r.width / 2, r.y + 8, 1, !selected && highlighted(r) ? AMBER : CREAM, true);
    }
    label(settings.display == DISPLAY_AUTO ? "SHARP GAMEPLAY / ARCADE MENUS + CUTSCENES"
                                           : TextFormat("%s ON ALL SCREENS", displayNames[settings.display]),
          256, 61, 1, MINT, true);
    label("VOLUME", 122, 82, 1, CREAM, false);
    label(TextFormat("%d%%", settings.volume), 196, 82, 1, MINT, true);
    button(optionsVolume.mute, TextFormat("%s%s", silentVolume() ? "UNMUTE" : "MUTE", touch ? "" : " M"), false);
    button(shake, TextFormat("SHAKE %s%s", settings.screenShake ? "ON" : "OFF", touch ? "" : " S"), false);
    volumeSlider(&optionsVolume, 114);
    static const char *tracks[] = {"OVERDRIVE", "PURSUIT", "STRIKE", "ORIGINAL", "ARCADE", "HEAVY", "OFF"};
    label(touch ? "MUSIC" : "MUSIC B", 122, 152, 1, CREAM, false);
    for (int i = 0; i < SOUNDTRACKS; i++)
        button(musicModes[i], tracks[i], settings.soundtrack == (Soundtrack)i);
    static const char *names[] = {"AUTO", "ALWAYS", "OFF"};
    static const char *help[] = {"HIDE EACH TIP ONCE YOU USE THE MOVE", "REPEAT TIPS AT EACH ENCOUNTER",
                                 "ONLY SHOW OBJECTIVES AND WARNINGS"};
    label(touch ? "GAMEPLAY HINTS" : "GAMEPLAY HINTS H", 122, 197, 1, CREAM, false);
    for (int i = 0; i < HINT_MODES; i++)
        button(hintModes[i], names[i], settings.hints == (HintMode)i);
    label(help[settings.hints], 256, 220, 1, MINT, true);
    button(controlsRect(), touch ? "CONTROLS" : "CONTROLS  C", false);
    if (touch)
        button(touchOptions, "TOUCH", false);
    button(backRect(), touch ? "BACK" : "BACK  ESC", true);
}
static void bar(int x, int y, int w, float f)
{
    DrawRectangle(x - 1, y - 1, w + 2, 7, INK);
    DrawRectangle(x, y, w, 5, (Color){80, 47, 33, 255});
    DrawRectangle(x, y, w * f, 5, (Color){255, 105, 38, 255});
    DrawRectangle(x, y, w * f, 1, CREAM);
}
static void controlsPanel(void)
{
    static const char *rows[][3] = {
        {"MOVE", "A D / LEFT RIGHT", "LEFT STICK"},
        {"JUMP", "SPACE", "JUMP"},
        {"CROUCH", "HOLD S / DOWN", "STICK DOWN"},
        {"AIM UP", "W / UP", "DRAG FIRE UP"},
        {"FIRE", "J / LEFT CLICK", "HOLD FIRE"},
        {"AIM AND FIRE", "HOLD LEFT CLICK", "DRAG FIRE"},
        {"GRENADE", "E / RIGHT CLICK", "BOMB"},
        {"SLIDE KICK", "S + SPACE", "DOWN + JUMP"},
        {"DROP THROUGH", "S + SPACE", "DOWN + JUMP"},
        {"SHOOT DOWN", "S + J", "DOWN + FIRE"},
        {"ROLL / DROP", "S + E", "DOWN + BOMB"},
        {"KNIFE COMBO", "HOLD J UP CLOSE", "FIRE UP CLOSE"},
        {"PAUSE", "P / ESC", "PAUSE ICON"},
        {"REPAIR / LAUNCH", "E / ENTER", "TAP ACTION"}
    };
    DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(INK, .65f));
    panel(10, 6, 492, 274);
    label("CONTROLS", 26, 19, 2, AMBER, false);
    button(keyboardTab, "KEYBOARD + MOUSE", !showTouch);
    button(touchTab, "TOUCH", showTouch);
    button(closeKeys, touch ? "BACK" : "BACK ESC", false);
    for (int i = 0; i < 14; i++)
    {
        int x = i < 7 ? 23 : 263, y = 49 + 21 * (i % 7);
        plate((Rectangle){x + 107, y, 119, 20}, i == 2 ? VERMILION : IRON);
        label(rows[i][0], x, y + 5, 1, i == 2 ? AMBER : CREAM, false);
        const char *binding = showTouch && i == 1 && swipe ? "JUMP / SWIPE UP" : rows[i][showTouch ? 2 : 1];
        label(binding, x + 166, y + 5, 1, i == 2 ? CREAM : MINT, true);
    }
    DrawRectangle(23, 201, 466, 1, Fade(AMBER, .6f));
    drawMoveGuide();
    label("CROUCH", 91, 214, 1, AMBER, false);
    label("DODGE HIGH FIRE", 91, 230, 1, CREAM, false);
    label("ON GROUND", 257, 214, 1, AMBER, false);
    label("SLIDE OR ROLL", 257, 230, 1, CREAM, false);
    label("ON A DECK", 407, 214, 1, AMBER, false);
    label("DROP OR AIM", 407, 230, 1, CREAM, false);
    label("FLAMER   CROUCH + FIRE       ROCKETS   AIM UP + FIRE", 256, 259, 1, MINT, true);
}
static void mainMenu(void)
{
    const char *names[] = {"NEW GAME", "TUTORIAL", "SETTINGS", "CONTROLS", "REPLAY INTRO"};
    const char *keys[] = {"M", "T", "V", "C", "R"};
    int x = touch ? 373 : 364;
    for (int i = 0; i < (canReplay ? 5 : 4); i++)
    {
        Rectangle r = choices[i];
        bool focus = i == selection;
        int size = i == REPLAY_OPENING || (canReplay && i == CONTROLS) ? 2 : 3;
        int y = r.y + r.height / 2;
        if (focus)
        {
            int bullet = x - textWidth(names[i], size) / 2 - 45 + roundf(2 * sinf(8 * game.scene));
            DrawTextureRec(title, (Rectangle){0, 96, 256, 36}, (Vector2){252, y - 18}, WHITE);
            DrawTextureRec(title, (Rectangle){0, 132, 40, 16}, (Vector2){bullet, y - 8}, WHITE);
        }
        label(names[i], x, y - (size == 3 ? 11 : 8), size, focus ? AMBER : CREAM, true);
        if (!touch)
        {
            int w = focus ? 42 : 19;
            plate((Rectangle){467 - w / 2, y - 8, w, 18}, RECESSED);
            label(focus ? "ENTER" : keys[i], 467, y - 4, 1, focus ? CREAM : (Color){227, 231, 219, 255}, true);
        }
    }
}

static void trained(void)
{
    panel(76, 31, 360, 132);
    label("TRAINING COMPLETE", 256, 39, 1, MINT, true);
    label("READY TO DEPLOY", 256, 55, 2, AMBER, true);
    label("RECOVER THE POWER CELL AND GYRO FROM MARKED ENEMIES", 256, 81, 1, CREAM, true);
    label("BEAT THE WARDEN FOR THE DRIVE CORE", 256, 95, 1, CREAM, true);
    label("REACH THE WRECK AND REPAIR YOUR SHIP", 256, 109, 1, AMBER, true);
    button(action, touch ? "NEW GAME" : "NEW GAME  ENTER", true);
}
enum { RIGHT_PAD = 1 << 1, DUCK_PAD = 1 << 2, BOMB_PAD = 1 << 3, JUMP_PAD = 1 << 4, FIRE_PAD = 1 << 5 };
static const struct
{
    const char *title, *keys, *mobile;
    int pads;
} lessons[LESSON_COUNT] = {
    [LEARN_MOVE] = {"REACH THE MARKER", "HOLD D / RIGHT", "PUSH LEFT STICK RIGHT", RIGHT_PAD},
    [LEARN_JUMP] = {"JUMP OVER THE CRATE", "HOLD RIGHT + TAP SPACE", "STICK RIGHT + TAP JUMP", RIGHT_PAD | JUMP_PAD},
    [LEARN_DUCK] = {"CROUCH UNDER FIRE", "HOLD S / DOWN", "HOLD STICK DOWN", DUCK_PAD},
    [LEARN_FIRE] = {"SHOOT THE CRATE", "HOLD J / LEFT CLICK", "HOLD FIRE", FIRE_PAD},
    [LEARN_AIM] = {"AIM AT THE DRONE", "HOLD W + J / CLICK DRONE", "DRAG FIRE UP", FIRE_PAD},
    [LEARN_BOMB] = {"GRENADE THE BUNKER", "E / RIGHT CLICK BUNKER", "TAP BOMB", BOMB_PAD},
    [LEARN_SLIDE] = {"SLIDE KICK THE GUARD", "HOLD S + TAP SPACE", "STICK DOWN + TAP JUMP", DUCK_PAD | JUMP_PAD},
    [LEARN_CLIMB] = {"JUMP ONTO THE DECK", "TAP SPACE", "TAP JUMP", JUMP_PAD},
    [LEARN_DROP] = {"DROP THROUGH THE DECK", "HOLD S + TAP SPACE", "STICK DOWN + TAP JUMP", DUCK_PAD | JUMP_PAD},
    [LEARN_COLLECT] = {"COLLECT THE POWER CELL", "HOLD D / RIGHT", "PUSH LEFT STICK RIGHT", RIGHT_PAD}
};

static void practice(void)
{
    Lesson n = game.lesson;
    bool done = game.success > 0;
    button(skip, touch ? "SKIP" : "SKIP  M", false);
    panel(82, 35, 348, 79);
    label(done ? "CLEAR!" : TextFormat("TUTORIAL  %02i/%i", n + 1, LESSON_COUNT), 96, 44, 1, MINT, false);
    for (int i = 0; i < LESSON_COUNT; i++)
    {
        int x = 225 + i * 19;
        DrawRectangle(x, 46, 16, 5, i < (int)n ? MINT : i == (int)n ? AMBER : DARKGRAY);
        if (done && i == (int)n)
            DrawRectangle(x, 46, 16 * limit((SUCCESS_TIME - game.success) * 3, 0, 1), 5, MINT);
    }
    label(lessons[n].title, 256, 60, 2, done ? MINT : AMBER, true);
    const char *tip = touch ? lessons[n].mobile : lessons[n].keys;
    if (touch && n == LEARN_JUMP && swipe)
        tip = "STICK RIGHT + TAP JUMP OR SWIPE UP ON STICK";
    int w = textWidth(tip, 1) + 32;
    plate((Rectangle){256 - w / 2, 83, w, 24}, done ? IRON : VERMILION);
    label(tip, 256, 90, 1, done ? MINT : CREAM, true);
    if (done)
        return;
    int bob = 3 * sinf(6 * game.scene);
    if (n == LEARN_MOVE)
    {
        DrawEllipse(170, FLOOR_Y, 15, 3, MINT);
        label(">>", 176 + bob, 199, 2, AMBER, true);
    }
    if (n == LEARN_DUCK)
        for (int x = game.hero.x + 22; x < 404; x += 12)
            DrawRectangle(x, FLOOR_Y - 33, 6, 2, Fade(ORANGE, .8f));
    if (n == LEARN_AIM || n == LEARN_BOMB || n == LEARN_FIRE || n == LEARN_SLIDE)
    {
        int x = n == LEARN_FIRE ? game.crates[0].x : game.foes[0].x;
        int y = n == LEARN_AIM ? FLOOR_Y - game.foes[0].y - 6 : FLOOR_Y - 27;
        label(">", x - 37 - bob, y, 1, AMBER, true);
        label("<", x + 37 + bob, y, 1, AMBER, true);
    }
}

static void grenadeIcon(int x, int y)
{
    DrawTextureRec(title, (Rectangle){0, 149, 20, 16}, (Vector2){x, y}, game.bombs ? WHITE : GRAY);
}

static int promptPads(void)
{
    switch (game.hint)
    {
    case RUN_HINT: return RIGHT_PAD;
    case DIVE_HINT:
    case DUCK_HINT: return DUCK_PAD;
    case CHARGE_HINT:
    case FLAME_HINT:
    case PLUNGE_HINT: return DUCK_PAD | FIRE_PAD;
    case DROP_HINT: return DUCK_PAD | JUMP_PAD;
    case GRENADE_HINT: return game.bombs ? BOMB_PAD : DUCK_PAD | FIRE_PAD;
    case ROLL_HINT: return DUCK_PAD | BOMB_PAD;
    case JUMP_HINT:
    case SURGE_HINT:
    case CATWALK_HINT:
    case LOW_HINT:
    case VENT_HINT: return JUMP_PAD;
    case FIRE_HINT:
    case AIM_HINT:
    case WINDOW_HINT:
    case CARGO_HINT:
    case LASER_HINT:
    case SCOPE_HINT:
    case ROCKET_HINT:
    case CORE_HINT: return FIRE_PAD;
    default: return 0;
    }
}

// Keep the upper galleries clear during a firefight. Leave some room
// between the message and the player's thumbs on small screens.
static int promptY(int width)
{
    bool below = game.crossing.wave || game.crossing.go || game.hero.onDeck ||
                 game.hint == WINDOW_HINT || game.hint == CARGO_HINT;
    return below && (!touch || (width <= 205 && !(floating && fingers[STICK].held))) ? 248 : 62;
}

static void fieldPrompt(void)
{
    bool grenade = game.hint == GRENADE_HINT && game.bombs;
    const char *key = "", *action = "";
    switch (game.hint)
    {
    case RUN_HINT: key = touch ? "STICK RIGHT" : "D"; action = "MOVE OUT"; break;
    case FIRE_HINT: key = touch ? "FIRE" : "J / CLICK"; action = "BREAK THE CRATE"; break;
    case GRENADE_HINT:
        key = grenade ? (touch ? "TAP BOMB" : "E / RIGHT CLICK") : (touch ? "DOWN + FIRE" : "S + J");
        action = grenade ? "LOB A GRENADE" : "SHOOT THE LOW VENT";
        break;
    case ROLL_HINT: key = touch ? "DOWN + BOMB" : "S + E"; action = "ROLL A GRENADE"; break;
    case FLAME_HINT: key = touch ? "DOWN + FIRE" : "S + J"; action = "BURN THE FLOOR"; break;
    case ROCKET_HINT: key = touch ? "DRAG FIRE UP" : "W + J / AIM UP"; action = "3 GUIDED ROCKETS"; break;
    case JUMP_HINT: key = touch ? "JUMP" : "SPACE"; action = "CLEAR THE SHOCKWAVE"; break;
    case CATWALK_HINT: key = touch ? "JUMP" : "SPACE"; action = "TAKE THE HIGH ROUTE"; break;
    case DROP_HINT: key = touch ? "DOWN + JUMP" : "S + SPACE"; action = "DROP THROUGH"; break;
    case PLUNGE_HINT: key = touch ? "DOWN + FIRE" : "S + J"; action = "SHOOT DOWN"; break;
    case WINDOW_HINT: key = touch ? "DRAG FIRE UP" : "W + J / AIM"; action = "HIT THE GUNNER"; break;
    case CARGO_HINT: key = touch ? "DRAG FIRE UP" : "W + J / AIM"; action = "DROP THE CHARGE"; break;
    case SURGE_HINT: key = touch ? "JUMP" : "SPACE"; action = "GET ABOVE THE WATER"; break;
    case AIM_HINT: key = touch ? "DRAG FIRE UP" : "W + J / AIM"; action = "HIT THE DRONE"; break;
    case DUCK_HINT: key = touch ? "STICK DOWN" : "HOLD S / DOWN"; action = "CROUCH UNDER FIRE"; break;
    case DIVE_HINT: key = touch ? "STICK DOWN" : "S"; action = "DUCK UNDER THE RAIDER"; break;
    case CHARGE_HINT: key = touch ? "DOWN + FIRE" : "S + J"; action = "SHOOT THE CHARGE"; break;
    case LOW_HINT:
        key = touch ? "JUMP" : "SPACE";
        action = game.hero.duck ? "STAND AND JUMP" : "JUMP THE LOW BURST";
        break;
    case LASER_HINT: key = touch ? "DRAG FIRE UP" : "AIM HIGH"; action = "BREAK THE EMITTER"; break;
    case SCOPE_HINT: key = touch ? "DRAG FIRE UP" : "AIM HIGH"; action = "SNIPER ON THE PERCH"; break;
    case VENT_HINT: key = touch ? "JUMP" : "SPACE"; action = "JUMP THE FIRE VENTS"; break;
    case CORE_HINT: key = touch ? "FIRE" : "J / CLICK"; action = "CORE EXPOSED"; break;
    default: return;
    }
    int w = textWidth(key, 1) + 18, width = w + textWidth(action, 1) + (grenade ? 41 : 19);
    int x = (WIDTH - width) / 2;
    int y = promptY(width);
    panel(x, y, width, 24);
    plate((Rectangle){x + 2, y + 2, w, 21}, VERMILION);
    label(key, x + 2 + w / 2, y + 7, 1, CREAM, true);
    if (grenade)
        grenadeIcon(x + w + 6, y + 4);
    label(action, x + w + (grenade ? 30 : 10), y + 7, 1, AMBER, false);
}

static void equipmentBar(void)
{
    panel(8, 6, 128, 39);
    label("1P", 13, 11, 1, AMBER, false);
    label(TextFormat("%07i", game.score), 31, 11, 1, CREAM, false);
    for (int i = 0; i < ARMOR; i++)
        bar(84 + i * 12, 12, 11, i < game.hero.hp);
    DrawRectangle(13, 22, 118, 1, (Color){89, 79, 58, 255});
    DrawTextureRec(title, (Rectangle){20 + 34 * game.gear, 149, 34, 16}, (Vector2){11, 24}, WHITE);
    if (game.gear)
        label(TextFormat("%03d", game.ammo), 48, 29, 1, game.ammo < 6 ? ORANGE : AMBER, false);
    else
        DrawTextureRec(title, (Rectangle){292, 149, 20, 16}, (Vector2){48, 25}, WHITE);
    if (game.plating)
        DrawRectangle(84, 18, game.plating * 23, 2, MINT);
    if (!touch)
        label("E", 82, 29, 1, game.hint == GRENADE_HINT ? AMBER : CREAM, false);
    grenadeIcon(92, 24);
    label(TextFormat("%02d", game.bombs), 113, 29, 1, game.bombs ? AMBER : GRAY, false);
    if (game.pickupTime > 0 && game.pickup == KIT)
        label("FIELD KIT +", 83, 48, 1, MINT, false);
}
static void crossingStatus(void)
{
    Crossing c = game.crossing;
    if (c.go > 0)
    {
        int x = 444 + (int)(game.time * 36) % 12;
        if (c.go > .5f || (int)(c.go * 9) % 2)
        {
            label("GO!", x - 11, 99, 2, AMBER, true);
            label(">>", x + 26, 99, 2, MINT, true);
        }
        return;
    }
    const Gate *g = nextGate();
    if (!g || !c.wave || c.lift > 0)
        return;
    const Enemy *machine = dredger();
    if (machine)
    {
        label(g->name, 256, 39, 1, CREAM, true);
        bar(199, 50, 114, (float)machine->hp / DREDGER_HP);
        return;
    }
    const char *text;
    if (g->part && game.parts[g->part - 1].dropped && !game.parts[g->part - 1].taken)
        text = TextFormat("RECOVER THE %s", partNames[g->part - 1]);
    else if (g->battle == SLUICE)
        text = TextFormat("%s   BREAK THE PINS   %d/2", g->name,
                          c.elapsed < ENTRY_TIME && c.wave == g->firstWave ? 0 : 2 - pinsLeft());
    else if (game.stage == FLOODGATE && c.gate == PUMP_ROOM)
        text = "PUMP ROOM   /   DREDGER";
    else if (g->battle == SECURITY && c.wave == g->lastWave)
    {
        int hp = enemyHP(SENTINEL);
        for (int i = 0; i < mission()->count; i++)
            if (game.foes[i].type == SENTINEL)
                hp = game.foes[i].hp;
        label("HANGAR   /   SENTINEL", 256, 39, 1, CREAM, true);
        bar(199, 50, 114, c.elapsed < ENTRY_TIME ? 1 : (float)hp / enemyHP(SENTINEL));
        return;
    }
    else if (g->battle == SIEGE && c.wave == g->lastWave && (pinsLeft() || c.elapsed < ENTRY_TIME))
        text = TextFormat("%s   BREAK BOTH LOCKS", g->name);
    else if (g->battle == COOLANT && c.wave == g->lastWave && game.relays < (c.gate ? 2 : 1))
        text = c.gate ? "HIT THE UPPER RELAY" : "DESTROY THE RELAY";
    else if (g->battle == EMITTERS && c.wave == g->firstWave)
        text = "BREAK THE LASERS AND CLEAR THE GUARDS";
    else if (g->battle == MAGMA && fmodf(c.elapsed, 3.8f) > 1.6f)
        text = "LAVA RISING   GET ABOVE THE FLOOR";
    else if (transportWave())
    {
        // Keep the carrier, its propellers and the descent clear of text.
        const char *order = c.elapsed < ENTRY_TIME + ROPE_TIME ? "SHOOT THE TRANSPORT" : "CLEAR THE DROP";
        text = TextFormat("%d/%d   %s", c.wave - g->firstWave + 1, g->lastWave - g->firstWave + 1, order);
        label(text, 256, 258, 1, AMBER, true);
        return;
    }
    else
        text = TextFormat("%s   WAVE %d/%d", g->name, c.wave - g->firstWave + 1, g->lastWave - g->firstWave + 1);
    label(text, 256, 42, 1, AMBER, true);
}

static void status(void)
{
    equipmentBar();
    label(TextFormat("%02i", (int)ceilf(game.remaining)), 256, 10, 3, game.remaining < 11 ? ORANGE : AMBER,
          true);
    // Leave room for the expanded volume control without covering the mission or timer.
    int panelX = volumeOpen() ? 144 : 328;
    panel(panelX, 7, 77, 22);
    if (game.stage == FLOODGATE)
        label("PARTS", panelX + 5, 14, 1, CREAM, false);
    else if (game.stage == STARBASE)
        label(boss()->hp <= 0 ? "MELTDOWN" : TextFormat("RELAYS %d/2", game.relays), panelX + 39, 14, 1, AMBER, true);
    else
        label(game.stage == BONEYARD ? "MISSION 03" : "MISSION 04", panelX + 39, 14, 1, AMBER, true);
    for (int i = 0; i < 3 && game.stage == FLOODGATE; i++)
    {
        int x = panelX + 42 + i * 11;
        DrawRectangle(x, 12, 8, 12, game.parts[i].taken ? AMBER : GRAY);
        DrawRectangle(x + 1, 13, 6, 10, INK);
        DrawRectangle(x + 2, 14, 4, 8, game.parts[i].taken ? MINT : DARKGRAY);
    }
    if (boss()->x - game.cam < 510 && boss()->hp > 0)
    {
        label(mission()->boss, 256, 39, 1, CREAM, true);
        bar(199, 50, 114, (float)boss()->hp / mission()->bossHP);
    }
    else
        crossingStatus();
    // Keep notices above the carrier instructions between the touch pads.
    if (game.notice > 0)
        label(game.message, 256, transportWave() ? 239 : promptY(textWidth(game.message, 1)) + 7, 1, AMBER, true);
    else if (game.hint)
        fieldPrompt();
    else if (!transportWave() && game.pickupTime > 0 && game.pickup != KIT)
    {
        const char *effect[KIT] = {"", "RAPID FIRE", "CHAIN LIGHTNING", "PIERCES ARMOR",
                                   "CLOSE RANGE", "ARMORED CANNON"};
        const char *name = gearNames[game.pickup];
        if (effect[game.pickup] && settings.hints != HINTS_OFF)
            name = TextFormat("%s   %s", name, effect[game.pickup]);
        label(name, 256, promptY(textWidth(name, 1)) + 7, 1, MINT, true);
    }
    float x = objective() - game.cam;
    const char *target = game.stage == FLOODGATE && collected() < 3  ? "PART"
                         : game.stage == STARBASE && game.relays < 2 ? "RELAY"
                         : boss()->hp > 0                            ? "BOSS"
                                                                     : mission()->exitName;
    const Gate *g = nextGate();
    if ((!g || g->x > game.cam + WIDTH + 40) && !game.crossing.go && (x < 0 || x > WIDTH))
        label(x < 0 ? TextFormat("< %s", target) : TextFormat("%s >", target), x < 0 ? 11 : 461, 53, 1, MINT,
              false);
    if (game.stage == FLOODGATE && game.hero.x > mission()->exitX - 88 && collected() < 3)
        label("PARTS MISSING", 428, 145, 1, AMBER, true);
}
static void dock(void)
{
    panel(111, 55, 290, 109);
    label(game.mode == POWERED ? "SYSTEMS ONLINE" : "CRASH SITE", 256, 68, 2, AMBER, true);
    if (game.mode == REPAIR)
    {
        label(TextFormat("INSTALLING %s", partNames[(int)game.scene]), 256, 101, 1, MINT, true);
        bar(161, 131, 190, game.scene / 3);
    }
    else
    {
        label(game.mode == POWERED ? "TRACKING VARK AGAIN" : "ALL THREE PARTS RECOVERED", 256, 101, 1, CREAM,
              true);
        button(action,
               game.mode == POWERED ? (touch ? "LAUNCH" : "LAUNCH  E")
                                    : (touch ? "REPAIR SHIP" : "REPAIR SHIP  E"),
               true);
    }
}
static void touchPad(Vector2 at, float r, bool held, bool focus, Color accent)
{
    float alpha = opacity / 100.f;
    DrawCircleV(at, r - 2, Fade(held ? (Color){182, 63, 24, 255} : INK, alpha));
    DrawRing(at, r - 2, r, 0, 360, 48, Fade(held ? CREAM : focus ? AMBER : accent, focus || held ? 1 : alpha));
    if (focus)
        DrawRing(at, r + 2, r + 4, 0, 360, 48, Fade(AMBER, .7f + .3f * sinf(7 * game.scene)));
}

static void drawTouch(int focus)
{
    bool active = fingers[STICK].held;
    Vector2 base = active ? stickOrigin : centers[STICK];
    float r = radius(STICK);
    touchPad(base, r, false, focus & (RIGHT_PAD | DUCK_PAD), active ? MINT : CREAM);
    int x = base.x, y = base.y, d = r - 6;
    label("<", x - d + 2, y - 5, 1, CREAM, true);
    label(">", x + d - 2, y - 5, 1, focus & RIGHT_PAD ? AMBER : CREAM, true);
    DrawTriangle((Vector2){x - 6, y + d - 7}, (Vector2){x, y + d}, (Vector2){x + 6, y + d - 7},
                 focus & DUCK_PAD ? AMBER : CREAM);
    if (swipe)
        DrawTriangle((Vector2){x, y - d}, (Vector2){x - 6, y - d + 7}, (Vector2){x + 6, y - d + 7}, CREAM);
    Vector2 knob = base;
    if (active)
    {
        float scale = (r - 10) / fmaxf(r - 10, hypotf(stickDelta.x, stickDelta.y));
        knob.x += stickDelta.x * scale;
        knob.y += stickDelta.y * scale;
    }
    DrawCircleV(knob, r * .42f, Fade(active ? MINT : CREAM, opacity / 100.f));
    DrawRing(knob, r * .42f - 2, r * .42f, 0, 360, 32, active ? MINT : CREAM);

    const int flags[] = {0, BOMB_PAD, JUMP_PAD, FIRE_PAD};
    const char *names[] = {"", "BOMB", "JUMP", "FIRE"};
    for (int i = BOMB_BUTTON; i < BUTTON_COUNT; i++)
    {
        Vector2 a = centers[i];
        bool held = fingers[i].held || (i == FIRE_BUTTON && autoFire && active && stickDir());
        touchPad(a, radius(i), held, focus & flags[i], i == FIRE_BUTTON ? AMBER : CREAM);
        bool icon = i == BOMB_BUTTON && !compact;
        if (icon)
            grenadeIcon(a.x - 10, a.y - 15);
        label(names[i], a.x, a.y + (icon ? 3 : -5), 1, i == BOMB_BUTTON && !game.bombs ? GRAY : CREAM, true);
    }
    if (fingers[FIRE_BUTTON].held && hypotf(fireDelta.x, fireDelta.y) > 9)
    {
        Vector2 a = centers[FIRE_BUTTON];
        float len = radius(FIRE_BUTTON) / hypotf(fireDelta.x, fireDelta.y);
        Vector2 b = {a.x + fireDelta.x * len, a.y - fireDelta.y * len};
        DrawCircleV(b, 5, INK);
        DrawCircleV(b, 3, MINT);
    }
}

void drawUI(void)
{
    if (controlsOpen)
    {
        controlsPanel();
        return;
    }
    if (game.mode == BRIEFING)
        DrawTextureRec(title, (Rectangle){0, 0, 256, 96}, (Vector2){244, 25}, WHITE);
    if (settingsOpen)
    {
        settingsPanel();
        return;
    }
    Mode mode = game.mode;
    if (game.waitingForAudio)
    {
        if (game.time < .5f)
            return;
        button(skip, "SKIP", false);
        label("COSMIC BOUNTY", 256, 11, 1, AMBER, true);
        button(silent, touch ? "PLAY SILENTLY" : "PLAY SILENTLY S", false);
        label("STARTING AUDIO   /   TAP TO RETRY", 256, 260, 1, MINT, true);
        return;
    }
    switch (mode)
    {
    case INTRO:
    case LAUNCH:
        button(skip, "SKIP", false);
        break;
    case BRIEFING:
        mainMenu();
        break;
    case TRAINED:
        trained();
        break;
    case PLAY:
    case PRACTICE:
    {
        if (mode == PLAY)
            status();
        else
            practice();
        iconButton(pauseButton, PAUSE_BARS);
        if (touch)
        {
            int focus = mode == PRACTICE ? (game.success > 0 ? 0 : lessons[game.lesson].pads)
                                         : promptPads();
            drawTouch(focus);
        }
    }
    break;
    case WRECK:
    case REPAIR:
    case POWERED:
        dock();
        break;
    case PAUSE:
        panel(133, 94, 246, 119);
        label("PAUSED", 256, 108, 2, AMBER, true);
        button(resume, touch ? "RESUME" : "RESUME P", true);
        button(pauseOptions, touch ? "SETTINGS" : "SETTINGS V", false);
        button(pauseKeys, touch ? "CONTROLS" : "CONTROLS C", false);
        label(touch ? "HOLD STICK DOWN TO CROUCH" : "HOLD S OR DOWN TO CROUCH", 256, 241, 1, CREAM, true);
        if (game.hero.onDeck)
            label(touch ? "DOWN + JUMP   DROP THROUGH     DOWN + FIRE   SHOOT DOWN"
                        : "DOWN + SPACE   DROP THROUGH     DOWN + J   SHOOT DOWN", 256, 220, 1, MINT, true);
        else
            label(touch ? "DOWN + JUMP   SLIDE     DOWN + BOMB   ROLL OR DROP"
                        : "DOWN + SPACE   SLIDE     DOWN + E   ROLL OR DROP", 256, 220, 1, MINT, true);
        break;
    case LOST:
        button(skip, "MENU", false);
        panel(107, 58, 298, canRetryBoss() ? 142 : 111);
        label("MISSION FAILED", 256, 74, 2, AMBER, true);
        label(game.remaining > 0        ? "SUIT OFFLINE"
              : game.stage == FLOODGATE ? "THE GATE HAS CLOSED"
                                        : "TIME EXPIRED",
              256, 105, 1, MINT, true);
        button(action, touch ? "RETRY MISSION" : "RETRY MISSION  ENTER", true);
        if (canRetryBoss())
            button(retryArena, touch ? "RETRY BOSS" : "RETRY BOSS  B", false);
        break;
    case CLEARED:
    {
        const Mission *next = &missions[game.stage + 1];
        button(skip, touch ? "REPLAY" : "REPLAY R", false);
        panel(81, 31, 350, 137);
        label(TextFormat("MISSION 0%d CLEAR   /   SCORE %07d", game.stage + 1, game.score), 256, 43, 1, MINT,
              true);
        label(next->name, 256, 61, 3, AMBER, true);
        label(next->order, 256, 94, 1, CREAM, true);
        label(next->tip, 256, 107, 1, CREAM, true);
        button(action, touch ? "NEXT MISSION" : "NEXT MISSION  ENTER", true);
        break;
    }
    case ESCAPED:
        button(skip, touch ? "REPLAY" : "REPLAY R", false);
        panel(99, 41, 314, 127);
        label("CONTRACT COMPLETE", 256, 57, 2, AMBER, true);
        label("1000000 CREDITS TRANSFERRED", 256, 86, 1, MINT, true);
        label(TextFormat("FINAL SCORE   %07d", game.score), 256, 105, 1, CREAM, true);
        button(action, touch ? "MENU" : "MENU  ENTER", true);
        break;
    }
    volumeControl();
    if (GetTime() < displayUntil)
    {
        bool inPlay = mode == PLAY || mode == PRACTICE;
        int y = inPlay ? 261 : 7;
        int x = !inPlay && volumeOpen() ? 240 : 256;
        panel(x - 37, y, 74, 20);
        label(displayNames[settings.display], x, y + 6, 1, AMBER, true);
    }
}
