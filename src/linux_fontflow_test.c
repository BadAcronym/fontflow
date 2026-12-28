#include "fontflow.h"
#include "ff_print_macros.h"

#include "river2D_main.h"

#include "pd_util.h"
#include "pd_dyn_arr.h"

#include <dlfcn.h>
#include <inttypes.h>

#define FONT_PATH "fonts/dejavu/DejaVuSans.ttf"

#define BILLION 1000000000L

#ifdef ASAN
    #define LIBPATH "./vendor/river2D/bin/asan/"
#else
    #ifdef DEBUG
        #define LIBPATH "./vendor/river2D/bin/debug/"
    #else
        #define LIBPATH "./vendor/river2D/bin/release/"
    #endif
#endif

i16 ffLerp16
(
    i16 v1,
    i16 v2,
    f32 t
){
    return (i16)(v1 * (1.0f - t) + (v2 * t));
}

// TODO: use whatever abstraction I've created here, like ffDrawGlyph or something,
// instead of parsing & drawing the bezier curves here
void ffInit
(
    EngineData *engine,
    FontData   *font
){
    pdArr(u16) alphabet = 0;

    for(i08 i = 25; i > -1; --i)
    {
        pdArrPush(alphabet, (u16)('a' + i));
        pdArrPush(alphabet, (u16)('A' + i));
    }

    glyf *glyphs = ffFindGlyphs(font, alphabet);

    rvCreateImage(engine, &engine->planes[FF_BG0], 1920, 1080);
    for(u64 index = 0; index < 1920 * 1080 * 4; index += 4)
    {
        engine->planes[FF_BG0].data[index + 3] = 255;
    }

    // HACK: font size regulated here
    i16 s = 4;

    i16 lastGlyphPointX = 0;
    i16 lastGlyphPointY = 0;

    // HACK: base offset so we don't draw on the top left of the screen
    u64 ofs = 100;

    // NOTE: for now, just put a char on the screen
    glyf glyph = glyphs[0];

    u08 bpp = RV_BPP;
    RiverImage *image = &engine->planes[FF_BG0];
    // TODO: absorb above/below into function
    // ffDrawGlyph(glyph, image, bpp, offsetX, offsetY);

    for(u16 j = 0; j < glyph.numberOfPoints; ++j)
    {
        i16 glyphPointY = (i16)ofs + (glyph.yMax - glyph.yCoordinates[j] - glyph.yMin) / s;
        i16 glyphPointX = (i16)ofs + (glyph.xCoordinates[j] - glyph.xMin) / s;

        u64 yOffset   = 0;
        u64 xOffset   = 0;
        u08 thickness = 3;
        for(u08 y = 0; y < thickness; ++y)
        {
            yOffset = (u64)(glyphPointY + y) * image->width * bpp;
            for(u08 x = 0; x < thickness; ++x)
            {
                xOffset = (u64)(glyphPointX + x) * bpp;
                image->data[yOffset + xOffset + 0] = 255;
                image->data[yOffset + xOffset + 1] = 255;
                image->data[yOffset + xOffset + 2] = 255;
            }
        }

        if(j > 1)
        {
            // LOOKUP: how many steps to be pixel-perfect?
            f32 step = 1.0f / 512.0f;
            for(f32 t = 0; t < 1.0f; t += step)
            {
                i16 lerpY = ffLerp16(lastGlyphPointY, glyphPointY, t);
                i16 lerpX = ffLerp16(lastGlyphPointX, glyphPointX, t);

                for(u08 y = 0; y < thickness; ++y)
                {
                    yOffset = (u64)(lerpY + y) * image->width * bpp;
                    for(u08 x = 0; x < thickness; ++x)
                    {
                        xOffset = (u64)(lerpX + x) * bpp;
                        image->data[yOffset + xOffset + 0] = 255;
                        image->data[yOffset + xOffset + 1] = 255;
                        image->data[yOffset + xOffset + 2] = 255;
                    }
                }
            }
        }

        lastGlyphPointY = glyphPointY;
        lastGlyphPointX = glyphPointX;
    }
    // FIXME: connect last point back to previous?
    // FIXME: not all points should be connected, respect ON_CURVE settings

    rvSyncImage(engine, &engine->planes[FF_BG0], true);

    for(u16 i = 0; i < pdArrSize(glyphs); ++i)
    {
        pdArrFree(glyphs[i].flags);
        pdArrFree(glyphs[i].xCoordinates);
        pdArrFree(glyphs[i].yCoordinates);
    }

    pdArrFree(glyphs);
    pdArrFree(alphabet);
}

void ffUpdate
(
    EngineData *engine
){
    rvCompositeSettings comp = {0};
    comp.src        = &engine->planes[FF_BG0];
    comp.dst        = &engine->backbuffer;
    comp.pictop     = RV_PICTOP_OVER;
    comp.cropWidth  = engine->planes[FF_BG0].width;
    comp.cropHeight = engine->planes[FF_BG0].height;

    rvCompositeImage(engine, &comp);
}

int main
(
    void
){
    BinBuffer file = pdBBReadFile(FONT_PATH);

    FontData font = {0};
    font.data = file.data;

    EngineData engine = {0};
    RiverImage planes[RV_MAX_PLANES] = {0};

    ffReadFont(&font);

    StringView libpath = pdCstrSV(LIBPATH);
    rvResolveFunctions(&engine, libpath, RV_RENDERER_SOFTWARE);

    engine.config.choices |= RV_CHOICE_STATIC_CANVAS_BIT;
    engine.windowName = "fontflow test display";

    rvLoadConfig(&engine.config);
    rvInit(&engine, planes);
    ffInit(&engine, &font);

    Atom WM_DELETE = engine.xInternAtom(engine.display, "WM_DELETE_WINDOW", false);
    engine.xSetWMProtocols(engine.display, engine.window, &WM_DELETE, 1);

    bool mapped = false;

    u32 resizeWidth  = engine.backbuffer.width;
    u32 resizeHeight = engine.backbuffer.height;

    i64 nsThreshold = (i64)(1e9f / (f32)24.0f);
    if(nsThreshold < 0)
    {
        nsThreshold = 0;
    }

    RiverTime lastPresentTime = rvQueryTime();

    while(engine.running)
    {
        while(engine.xPending(engine.display))
        {
            XEvent event = {0};
            engine.xNextEvent(engine.display, &event);
            switch(event.type)
            {
                case ClientMessage:
                {
                    if(event.xclient.data.l[0] == (long)WM_DELETE)
                    {
                        engine.running = false;
                    }
                    break;
                }
                case ConfigureNotify:
                {
                    resizeWidth  = (u32)event.xconfigure.width;
                    resizeHeight = (u32)event.xconfigure.height;

                    if(resizeWidth  != engine.config.windowWidth ||
                       resizeHeight != engine.config.windowHeight
                    ){
                        engine.config.windowWidth  = resizeWidth;
                        engine.config.windowHeight = resizeHeight;
                    }
                    break;
                }
                case UnmapNotify:
                {
                    mapped = false;
                    break;
                }
                case MapNotify:
                {
                    mapped = true;
                    break;
                }
            }
        }

        if(mapped)
        {
            i64 delta = (i64)(rvDeltaTime_now_ns(&lastPresentTime));

            if(delta < nsThreshold)
            {
                i64 durationNS = nsThreshold - delta;
                struct timespec duration = {0};
                duration.tv_sec  = durationNS / BILLION;
                duration.tv_nsec = durationNS % BILLION;
                nanosleep(&duration, NULL);
            }

            ffUpdate(&engine);
            rvBltBuffer(&engine);
            lastPresentTime = rvQueryTime();
        }
    }

    free(file.data);

    return rvShutdown(&engine);
}
