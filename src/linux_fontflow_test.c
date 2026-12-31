#include "fontflow.h"
#include "ff_print_macros.h"

#include "river2D_main.h"

#include "pd_util.h"
#include "pd_dyn_arr.h"

#include <dlfcn.h>
#include <inttypes.h>

#define FONT_PATH "fonts/comic-sans-ms-regular.ttf"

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

f_internal void ffInit
(
    EngineData *engine,
    FontData   *font
){
    pdArr(u16) alphabet = 0;

    for(u08 i = 0; i < 26; ++i)
    {
        pdArrPush(alphabet, (u16)('z' - i));
        pdArrPush(alphabet, (u16)('Z' - i));
    }

    pdArrPush(alphabet, '?');
    pdArrPush(alphabet, 200); //...

    glyf *glyphs = ffFindGlyphs(font, alphabet);

    rvCreateImage(engine, &engine->planes[FF_BG0], 640, 360);
    for(u64 index = 0; index < 640 * 360 * 4; index += 4)
    {
        engine->planes[FF_BG0].data[index + 3] = 255;
    }

    // NOTE: for now, just draw 'Aa' manually.
    // we need to figure out automatic offsets by font data at some point.

    RiverImage img = engine->planes[FF_BG0];

    u32 white = 0xFFFFFFFF;

    // Aa
    ffDrawGlyph32(&glyphs[2], (u32*)img.data, img.width, 0, white, 10, 10);
    ffDrawGlyph32(&glyphs[3], (u32*)img.data, img.width, 0, white, 90, 25);

    // Bb
    ffDrawGlyph32(&glyphs[4], (u32*)img.data, img.width, 0, white, 160, 11);
    ffDrawGlyph32(&glyphs[5], (u32*)img.data, img.width, 0, white, 225,  5);

    // Misc
    ffDrawGlyph32(&glyphs[0], (u32*)img.data, img.width, 0, white, 15, 111);
    ffDrawGlyph32(&glyphs[1], (u32*)img.data, img.width, 0, white, 90, 105);

    rvSyncImage(engine, &img, true);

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
