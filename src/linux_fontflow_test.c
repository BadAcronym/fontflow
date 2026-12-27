#include "fontflow.h"

#include "river2D_main.h"

#include "pd_util.h"
#include "pd_dyn_arr.h"

#include <dlfcn.h>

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

void ffInit
(
    EngineData *engine,
    FontData   *font
){
    pdArr(u16) alphabet = 0;

    for(u16 i = 0; i < 26; ++i)
    {
        pdArrPush(alphabet, (u16)('a' + i));
        pdArrPush(alphabet, (u16)('A' + i));
    }

    glyf *glyphs = ffFindGlyphs(font, alphabet);

    for(u16 i = 0; i < pdArrSize(glyphs); ++i)
    {
        // TODO: draw glyph onto image at appropriate offset
    }

    // TODO: put image with rendered glyphs into the engine backbuffer, ready for
    // presenting

    for(u16 i = 0; i < pdArrSize(glyphs); ++i)
    {
        pdArrFree(glyphs[i].flags);
        pdArrFree(glyphs[i].xCoordinates);
        pdArrFree(glyphs[i].yCoordinates);
    }

    pdArrFree(glyphs);
    pdArrFree(alphabet);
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

    i64 nsThreshold = (i64)(1e9f / (float)24.0f);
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

            // ffUpdate(&engine, &game);
            rvBltBuffer(&engine);
            lastPresentTime = rvQueryTime();
        }
    }

    free(file.data);

    return rvShutdown(&engine);
}
