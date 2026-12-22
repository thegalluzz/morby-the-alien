#include "floodgate.h"

bool touch;
enum { NEW_GAME, TUTORIAL, OPTIONS, REPLAY_OPENING };
static const Rectangle choices[] = {{244, 130, 246, 33}, {244, 166, 246, 33},
                                    {244, 201, 246, 33}, {244, 236, 246, 31}};
static int selection;
static bool canReplay;
static Rectangle action = {185, 127, 142, 28};
static Rectangle pauseOptions = {260, 137, 96, 28}, resume = {156, 137, 96, 28};
static Rectangle quieter = {132, 106, 28, 27}, louder = {352, 106, 28, 27}, track = {168, 106, 176, 27};
static Rectangle mute = {122, 145, 76, 27}, music = {204, 145, 88, 27}, shake = {298, 145, 92, 27};
static Rectangle back = {201, 202, 110, 27}, silent = {396, 6, 108, 22};
static bool settingsOpen, dragging;
static Rectangle skip = {8, 6, 75, 22}, pauseButton = {482, 6, 23, 22}, audioButton = {454, 6, 23, 22};
static Rectangle pad[] = {{6, 244, 40, 40},   {51, 244, 40, 40},  {96, 244, 40, 40},
                          {375, 244, 40, 40}, {420, 244, 40, 40}, {465, 244, 40, 40}};
static Vector2 cursor;
static bool pressed;
static bool clicked(Rectangle rect) { return pressed && CheckCollisionPointRec(cursor, rect); }
#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
// Keep short taps until the next render frame, including on slow phones.
static bool pending, mouseHeld;
static Vector2 points[32], pressAt, mouseAt;
static int pointCount;
static Vector2 canvasPoint(int x, int y)
{
    double w, h;
    emscripten_get_element_css_size("#canvas", &w, &h);
    return (Vector2){x * WIDTH / w, y * HEIGHT / h};
}
static bool touchEvent(int event, const EmscriptenTouchEvent *e, void *unused)
{
    (void)unused;
    touch = true;
    pointCount = 0;
    for (int i = 0; i < e->numTouches; i++)
    {
        EmscriptenTouchPoint p = e->touches[i];
        if ((event == EMSCRIPTEN_EVENT_TOUCHEND || event == EMSCRIPTEN_EVENT_TOUCHCANCEL) && p.isChanged)
            continue;
        Vector2 v = canvasPoint(p.targetX, p.targetY);
        points[pointCount++] = v;
        if (event == EMSCRIPTEN_EVENT_TOUCHSTART && p.isChanged)
        {
            pressAt = v;
            pending = true;
        }
    }
    return true;
}
static bool mouseEvent(int event, const EmscriptenMouseEvent *e, void *unused)
{
    (void)unused;
    if (event == EMSCRIPTEN_EVENT_MOUSEUP)
    {
        mouseHeld = false;
        return false;
    }
    mouseAt = canvasPoint(e->targetX, e->targetY);
    if (event == EMSCRIPTEN_EVENT_MOUSEDOWN && !e->button)
    {
        mouseHeld = pending = true;
        pressAt = mouseAt;
        touch = false;
    }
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
static bool holding(Rectangle rect)
{
    for (int i = 0; i < pointCount; i++)
        if (CheckCollisionPointRec(points[i], rect))
            return true;
    return clicked(rect);
}
#else
void initInput(void) {}
static Vector2 logical(Vector2 screen)
{
    return (Vector2){screen.x * WIDTH / GetScreenWidth(), screen.y * HEIGHT / GetScreenHeight()};
}
static bool holding(Rectangle rect)
{
    for (int i = 0; i < GetTouchPointCount(); i++)
        if (CheckCollisionPointRec(logical(GetTouchPosition(i)), rect))
            return true;
    return false;
}
static bool mouseHeld;
#endif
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
static void adjustSettings(const bool *key)
{
    if (clicked(back) || key[KEY_ESCAPE] || key[KEY_ENTER] || key[KEY_V])
    {
        settingsOpen = dragging = false;
        cue(BLIP);
        return;
    }
    if (clicked(mute) || key[KEY_M])
        toggleMute();
    if (clicked(music) || key[KEY_B])
    {
        settings.musicOff = !settings.musicOff;
        cue(BLIP);
    }
    if (clicked(shake) || key[KEY_S])
    {
        settings.screenShake = !settings.screenShake;
        cue(BLIP);
    }

    bool held = mouseHeld;
#ifdef PLATFORM_WEB
    if (touch)
    {
        held = pointCount > 0;
        if (held && !pressed)
            cursor = points[0];
    }
#endif
    int step = (clicked(louder) || key[KEY_RIGHT]) - (clicked(quieter) || key[KEY_LEFT]);
    if (clicked(track))
        dragging = true;
    if (dragging || step)
    {
        float target = dragging ? 100 * (cursor.x - track.x) / track.width : settings.volume + step * 5;
        settings.volume = (int)roundf(limit(target, 0, 100));
        settings.muted = false;
        applyVolume();
        if (!dragging || !held)
            cue(BLIP);
    }
    if (!held)
        dragging = false;
}

static void selectMenu(const bool *key, bool mouseMoved)
{
    int count = canReplay ? 4 : 3;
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
    const int shortcuts[] = {KEY_M, KEY_T, KEY_V, KEY_R};
    for (int i = 0; i < count; i++)
        if (key[shortcuts[i]] || clicked(choices[i]))
            choice = i;
    if (choice < 0)
        return;
    selection = NEW_GAME;
    if (choice == OPTIONS)
    {
        settingsOpen = true;
        cue(BLIP);
    }
    else if (choice == TUTORIAL)
        resetGame(PRACTICE);
    else
        beginIntro(choice == NEW_GAME);
}

void handleInput(Input *input)
{
    static bool oldJump, oldBomb, blockClick;
    Vector2 previous = cursor;
#ifdef PLATFORM_WEB
    if (!IsWindowFocused())
    {
        pointCount = 0;
        mouseHeld = false;
    }
    pressed = pending;
    pending = false;
    if (pressed || !touch)
        cursor = pressed ? pressAt : mouseAt;
#else
    cursor = logical(GetMousePosition());
    pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    mouseHeld = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
#endif
    if (!mouseHeld && !pressed)
        blockClick = false;
    bool key[512] = {0};
    for (int k = GetKeyPressed(); k; k = GetKeyPressed())
        if (k > 0 && k < 512)
            key[k] = true;
    bool enterKey = key[KEY_ENTER], cancel = key[KEY_ESCAPE], m = key[KEY_M];
    bool use = key[KEY_E] || enterKey || clicked(action);
    if (settingsOpen)
    {
        blockClick = true;
        adjustSettings(key);
        return;
    }
    if (game.mode == PAUSE && (clicked(pauseOptions) || key[KEY_V]))
    {
        settingsOpen = true;
        cue(BLIP);
        return;
    }
    if (!game.waitingForAudio && clicked(audioButton))
    {
        toggleMute();
        blockClick = true;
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
    bool left = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT) || (touch && holding(pad[0]));
    bool right = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT) || (touch && holding(pad[1]));
    input->dir = right - left;
    input->up = IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);
    input->duck = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN) || (touch && holding(pad[2]));
    bool jump = touch && holding(pad[4]), bomb = touch && holding(pad[3]);
    input->jump = key[KEY_SPACE] || (jump && !oldJump);
    input->bomb = key[KEY_K] || (bomb && !oldBomb);
    oldJump = jump;
    oldBomb = bomb;
    input->fire = key[KEY_J] || IsKeyDown(KEY_J) || (touch && holding(pad[5]));
    input->mouse = !touch && !blockClick && (pressed || mouseHeld);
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
    NPatchInfo patch = {{100 + 17 * finish, 132, 17, 17}, 8, 8, 8, 8, NPATCH_NINE_PATCH};
    DrawTextureNPatch(title, patch, rect, (Vector2){0}, 0, WHITE);
}
static void panel(int x, int y, int w, int h)
{
    plate((Rectangle){x - 1, y - 1, w + 2, h + 3}, RECESSED);
}
static bool highlighted(Rectangle rect)
{
    return touch ? holding(rect) : CheckCollisionPointRec(cursor, rect);
}
static void button(Rectangle rect, const char *name, bool focus)
{
    plate(rect, focus || highlighted(rect) ? VERMILION : IRON);
    label(name, rect.x + rect.width / 2, rect.y + rect.height / 2 - 5, 1, CREAM, true);
}
typedef enum { SPEAKER, MUTED, PAUSE_BARS } Icon;
static void iconButton(Rectangle rect, Icon icon)
{
    plate(rect, highlighted(rect) ? VERMILION : IRON);
    DrawTextureRec(title, (Rectangle){40 + icon * 20, 132, 20, 16}, (Vector2){rect.x + 1, rect.y + 2}, WHITE);
}
static void settingsPanel(void)
{
    DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(INK, .42f));
    panel(107, 47, 298, 194);
    label("SETTINGS", 256, 60, 2, AMBER, true);
    label("MASTER VOLUME", 132, 89, 1, CREAM, false);
    label(TextFormat("%d%%", settings.volume), 360, 89, 1, MINT, true);
    button(quieter, "-", false);
    button(louder, "+", false);
    int level = (int)roundf(track.width * settings.volume / 100.f);
    DrawRectangle(track.x, 116, track.width, 7, (Color){69, 75, 64, 255});
    DrawRectangle(track.x, 116, level, 7, settings.muted ? GRAY : MINT);
    DrawRectangle(track.x + level - 3, 111, 6, 17, AMBER);
    button(mute, settings.muted || !settings.volume ? "UNMUTE" : "MUTE", false);
    button(music, settings.musicOff ? "MUSIC OFF" : "MUSIC ON", false);
    button(shake, settings.screenShake ? "SHAKE ON" : "SHAKE OFF", false);
    label(touch ? "DRAG TO ADJUST VOLUME" : "ARROWS VOLUME   M MUTE   B MUSIC   S SHAKE", 256, 183, 1, CREAM, true);
    button(back, touch ? "BACK" : "BACK  ESC", true);
}
static void bar(int x, int y, int w, float f)
{
    DrawRectangle(x - 1, y - 1, w + 2, 7, INK);
    DrawRectangle(x, y, w, 5, (Color){80, 47, 33, 255});
    DrawRectangle(x, y, w * f, 5, (Color){255, 105, 38, 255});
    DrawRectangle(x, y, w * f, 1, CREAM);
}
static void strip(void)
{
    panel(33, 260, 446, 21);
    label("A D MOVE   W S AIM / DUCK   SPACE JUMP   J/CLICK FIRE   K BOMB", 256, 267, 1, CREAM, true);
}
static void mainMenu(void)
{
    const char *names[] = {"NEW GAME", "TUTORIAL", "SETTINGS", "REPLAY INTRO"};
    const char *keys[] = {"M", "T", "V", "R"};
    int x = touch ? 373 : 364;
    for (int i = 0; i < (canReplay ? 4 : 3); i++)
    {
        Rectangle r = choices[i];
        bool focus = i == selection;
        int size = i == REPLAY_OPENING ? 2 : 3;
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
    panel(76, 14, 360, 149);
    label("TRAINING COMPLETE", 256, 27, 1, MINT, true);
    label("READY TO DEPLOY", 256, 45, 2, AMBER, true);
    label("RECOVER THE POWER CELL AND GYRO FROM MARKED ENEMIES", 256, 81, 1, CREAM, true);
    label("BEAT THE WARDEN FOR THE DRIVE CORE", 256, 95, 1, CREAM, true);
    label("REACH THE WRECK IN 90 SECONDS AND REPAIR YOUR SHIP", 256, 109, 1, AMBER, true);
    button(action, touch ? "NEW GAME" : "NEW GAME  ENTER", true);
    if (!touch)
        strip();
}
static void practice(void)
{
    static const char *titles[] = {"MOVE RIGHT", "JUMP", "BREAK THE CRATE", "COLLECT THE PART"};
    static const char *tips[] = {"HOLD D OR THE RIGHT ARROW", "PRESS SPACE TO JUMP",
                                 "FACE RIGHT AND HOLD J OR CLICK AND HOLD ON THE CRATE",
                                 "WALK OVER THE GLOWING POWER CELL"};
    static const char *mobile[] = {"HOLD RIGHT", "TAP JUMP", "FACE RIGHT AND HOLD FIRE",
                                   "MOVE RIGHT OVER THE POWER CELL"};
    int n = game.lesson;
    button(skip, "SKIP", false);
    panel(82, 40, 348, 72);
    label(TextFormat("TUTORIAL  %i/4", n + 1), 256, 49, 1, MINT, true);
    label(titles[n], 256, 66, 2, AMBER, true);
    label(touch ? mobile[n] : tips[n], 256, 93, 1, CREAM, true);
    if (!n)
        label(">", 176, 196, 2, AMBER, true);
    if (n == 2)
        label("TARGET", 350, 177, 1, AMBER, true);
    if (!touch)
        strip();
}
static void status(void)
{
    panel(8, 7, 128, 29);
    label("1P", 13, 12, 1, AMBER, false);
    label("MORBY", 31, 12, 1, CREAM, false);
    label(TextFormat("%07i", game.score), 82, 12, 1, AMBER, false);
    for (int i = 0; i < 6; i++)
        bar(13 + i * 13, 24, 12, i < game.hero.hp);
    label(TextFormat("B%02i", game.bombs), 104, 23, 1, CREAM, false);
    label(TextFormat("%02i", (int)ceilf(game.remaining)), 256, 10, 3, game.remaining < 11 ? ORANGE : AMBER,
          true);
    panel(370, 7, 77, 22);
    if (game.stage == FLOODGATE)
        label("PARTS", 375, 14, 1, CREAM, false);
    else if (game.stage == STARBASE)
        label(boss()->hp <= 0 ? "MELTDOWN" : TextFormat("RELAYS %d/2", game.relays), 409, 14, 1, AMBER, true);
    else
        label(game.stage == BONEYARD ? "MISSION 03" : "MISSION 04", 409, 14, 1, AMBER, true);
    for (int i = 0; i < 3 && game.stage == FLOODGATE; i++)
    {
        DrawRectangle(412 + i * 11, 12, 8, 12, game.parts[i].taken ? AMBER : GRAY);
        DrawRectangle(413 + i * 11, 13, 6, 10, INK);
        DrawRectangle(414 + i * 11, 14, 4, 8, game.parts[i].taken ? MINT : DARKGRAY);
    }
    if (boss()->x - game.cam < 510 && boss()->hp > 0)
    {
        label(mission()->boss, 256, 39, 1, CREAM, true);
        bar(199, 50, 114, (float)boss()->hp / mission()->bossHP);
    }
    if (game.notice > 0)
        label(game.message, 256, 69, 1, AMBER, true);
    float x = objective() - game.cam;
    const char *target = game.stage == FLOODGATE && collected() < 3  ? "PART"
                         : game.stage == STARBASE && game.relays < 2 ? "RELAY"
                         : boss()->hp > 0                            ? "BOSS"
                                                                     : mission()->exitName;
    if (x < 0 || x > 512)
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
void drawUI(void)
{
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
        label("MORBY THE ALIEN", 256, 11, 1, AMBER, true);
        button(silent, touch ? "PLAY SILENTLY" : "PLAY SILENTLY S", false);
        label("STARTING AUDIO   /   TAP TO RETRY", 256, 260, 1, MINT, true);
        return;
    }
    iconButton(audioButton, settings.muted || !settings.volume ? MUTED : SPEAKER);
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
            const char *keys[] = {"LEFT", "RIGHT", "DUCK", "BOMB", "JUMP", "FIRE"};
            const int hints[] = {1, 4, 5, 1};
            for (int i = 0; i < 6; i++)
                button(pad[i], keys[i], mode == PRACTICE && i == hints[game.lesson]);
        }
    }
    break;
    case WRECK:
    case REPAIR:
    case POWERED:
        dock();
        break;
    case PAUSE:
        panel(133, 94, 246, 85);
        label("PAUSED", 256, 108, 2, AMBER, true);
        button(resume, touch ? "RESUME" : "RESUME P", true);
        button(pauseOptions, touch ? "SETTINGS" : "SETTINGS V", false);
        break;
    case LOST:
        button(skip, "MENU", false);
        panel(107, 58, 298, 111);
        label("MISSION FAILED", 256, 74, 2, AMBER, true);
        label(game.remaining > 0        ? "SUIT OFFLINE"
              : game.stage == FLOODGATE ? "THE GATE HAS CLOSED"
                                        : "TIME EXPIRED",
              256, 105, 1, MINT, true);
        button(action, touch ? "RETRY MISSION" : "RETRY MISSION  ENTER", true);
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
}
