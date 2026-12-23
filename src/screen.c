#include "models.h"
#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>
#endif

// Gameplay and cinema share the same two 512x288 buffers. Process the picture
// at its native resolution, then add the HUD before the final screen pass.
static RenderTexture2D picture, composite;
static Shader grade, screen;
static int gradeArea, response, screenArea, beam;
static const Rectangle source = {0, 0, WIDTH, -HEIGHT};

// The PS1's 4x4 pattern repeats eight thresholds. Anchor it to the source
// raster so it doesn't flicker between frames or change with window size.
static const char *video =
    FRAG SAMPLE
    "varying vec2 fragTexCoord;uniform sampler2D texture0;"
    "uniform vec4 aperture,response;"
    "const vec3 luma=vec3(.299,.587,.114);"
    "float threshold(vec2 p){"
    "vec2 a=mod(p,2.),b=mod(floor(p*.5),2.);"
    "return (4.*abs(a.x-a.y)+2.*a.y+abs(b.x-b.y)+.5)*.125;}"
    "vec3 colorAt(vec2 uv){"
    "vec4 c=texture2D(texture0,uv);"
    "return c.rgb*mix(1.,c.a,response.w);}"
    "void main(){"
    "vec2 uv=fragTexCoord;vec2 p=floor(uv*aperture.xy);"
    "vec3 src=colorAt(uv);"
    "if(p.y<aperture.z||p.y>=aperture.z+aperture.w){gl_FragColor=vec4(src,1.);return;}"
    "vec2 dx=vec2(1.35/aperture.x,0.),dy=vec2(0.,1./aperture.y);"
    "vec3 l=colorAt(uv-dx),r=colorAt(uv+dx);"
    "vec3 t=colorAt(uv+dy),b=colorAt(uv-dy);"
    "vec3 sides=(l+r)*.5;"
    "vec3 c=mix(src,mix(sides,(t+b)*.5,.32),response.x);"
    "vec3 delta=sides-c;"
    "c+=response.y*(delta-dot(delta,luma));"
    "vec3 light=(l*l*l+r*r*r+t*t*t+b*b*b)*.25;"
    "c+=response.z*max(vec3(0.),light-src*src*src)*(1.-c);"
    "c=mix(vec3(dot(c,luma)),c,1.11);"
    "c+=.49*c*(c-.5)*(1.-c);"
    "c=floor(clamp(c,0.,1.)*31.+threshold(p))/31.;"
    "gl_FragColor=vec4(c,1.);}";

// The output is normally 2x. Shift each sample a fraction of a texel from
// its center to round the beam horizontally. Bright phosphors fill more of
// the gap between lines. Keep the letterbox and subtitles on pixel centers.
static const char *finish =
    FRAG SAMPLE
    "varying vec2 fragTexCoord;uniform sampler2D texture0;uniform vec4 aperture,beam;"
    "void main(){vec2 uv=fragTexCoord;vec2 p=uv-.5;"
    "vec2 px=uv*aperture.xy;"
    "float y=px.y-aperture.z;"
    "bool activeLine=y>=0.&&y<aperture.w;"
    "vec2 offset=activeLine?(fract(px)-.5)*beam.xy:vec2(0.);"
    "vec4 texel=texture2D(texture0,(floor(px)+.5+offset)/aperture.xy);"
    // Sharp preserves gameplay alpha and the original letterboxed film treatment.
    "if(beam==vec4(0.)){gl_FragColor=texel;return;}"
    "vec3 c=texel.rgb;"
    "if(activeLine&&aperture.w<aperture.y){"
    "vec2 pitch=aperture.xw/vec2(424.,176.);"
    "vec2 cell=vec2(px.x,y)/pitch;"
    "vec2 center=(floor(cell)+.5)*pitch+vec2(0.,aperture.z);"
    "c=mix(c,texture2D(texture0,center/aperture.xy).rgb,.52);"
    "if(beam.x==0.){"
    "vec2 q=mod(floor(cell),2.);"
    "float d=(2.*abs(q.x-q.y)+q.y+.5)*.25;"
    "c=mix(c,floor(c*31.+d)/31.,.4);"
    "c*=1.036-.16*abs(fract(cell.y)-.5);}}"
    "if(activeLine)c+=c*(1.-.62*c)*beam.z*sin(6.283185*fract(px.y));"
    "float vignette=smoothstep(.12,.48,dot(p,p));"
    "c*=1.-beam.w*vignette;"
    "gl_FragColor=vec4(c,1.);}";

void loadScreen(void)
{
    picture = LoadRenderTexture(WIDTH, HEIGHT);
    composite = LoadRenderTexture(WIDTH, HEIGHT);
    SetTextureFilter(picture.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(composite.texture, TEXTURE_FILTER_BILINEAR);
    grade = LoadShaderFromMemory(NULL, video);
    gradeArea = GetShaderLocation(grade, "aperture");
    response = GetShaderLocation(grade, "response");
    screen = LoadShaderFromMemory(NULL, finish);
    screenArea = GetShaderLocation(screen, "aperture");
    beam = GetShaderLocation(screen, "beam");
}

void unloadScreen(void)
{
    UnloadShader(screen);
    UnloadShader(grade);
    UnloadRenderTexture(composite);
    UnloadRenderTexture(picture);
}

void beginPicture(Color background)
{
    BeginTextureMode(picture);
    ClearBackground(background);
}

// Let the scanlines fade away before they alias on smaller phone displays.
static float lineStrength(void)
{
#ifdef PLATFORM_WEB
    float height = EM_ASM_DOUBLE({ return Module.canvas.clientHeight * window.devicePixelRatio; });
#else
    float height = GetScreenHeight();
#endif
    return limit((height / HEIGHT - 1.5f) * 2, 0, 1);
}

void endPicture(bool cinema, int top, int bottom)
{
    DisplayMode display = settings.display;
    if (display == DISPLAY_AUTO)
    {
        // These menus use the level as their backdrop.
        bool menu = game.mode == PAUSE || game.mode == LOST || game.mode == TRAINED;
        display = cinema || menu ? DISPLAY_ARCADE : DISPLAY_SHARP;
    }
    bool tv = display == DISPLAY_TV, sharp = display == DISPLAY_SHARP;
#ifdef PLATFORM_WEB
    // Fractional browser scaling must follow the picture on scene changes too.
    static bool pixelated;
    if (pixelated != sharp)
    {
        EM_ASM({ Module.canvas.style.imageRendering = $0 ? 'pixelated' : 'auto'; }, sharp);
        pixelated = sharp;
    }
#endif
    // Both render textures are upside down.
    Vector4 area = {WIDTH, HEIGHT, HEIGHT - bottom, bottom - top};
    Vector4 spot = {0};
    if (!sharp)
    {
        EndTextureMode();
        BeginTextureMode(composite);
        BeginShaderMode(grade);
        // Softness, horizontal color bleed, glow and backdrop attenuation.
        // The gameplay haze uses alpha over black; the film is opaque.
        float haze = cinema ? 0 : .82f;
        Vector4 color = tv ? (Vector4){.43f, .25f, .39f, haze} : (Vector4){.25f, .1f, .30f, haze};
        SetShaderValue(grade, gradeArea, &area, SHADER_UNIFORM_VEC4);
        SetShaderValue(grade, response, &color, SHADER_UNIFORM_VEC4);
        DrawTextureRec(picture.texture, source, (Vector2){0}, WHITE);
        EndShaderMode();
        // Beam width, height, scanline strength and corner falloff.
        spot = tv ? (Vector4){.91f, .38f, .11f, .19f} : (Vector4){.65f, .21f, .14f, .13f};
        spot.z *= lineStrength();
    }
    if (cinema)
        spot.w = .33f;
    drawUI();
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    BeginShaderMode(screen);
    SetShaderValue(screen, screenArea, &area, SHADER_UNIFORM_VEC4);
    SetShaderValue(screen, beam, &spot, SHADER_UNIFORM_VEC4);
    DrawTexturePro(sharp ? picture.texture : composite.texture, source,
                   (Rectangle){0, 0, GetScreenWidth(), GetScreenHeight()}, (Vector2){0}, 0, WHITE);
    EndShaderMode();
    EndDrawing();
}
