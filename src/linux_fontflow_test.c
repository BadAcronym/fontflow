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

i16 ffLerpBezier
(
    i16 fro,
    i16 to,
    i16 inter,
    f32 t
){
    i16 ab = ffLerp16(fro, inter, t);
    i16 bc = ffLerp16(inter, to, t);

    return ffLerp16(ab, bc, t);
}

void ffDrawGlyph
(
    glyf       *glyph,
    RiverImage *image,
    u08        bpp,
    i16        offsetX,
    i16        offsetY
){
    // HACK: font size regulated here
    i16 s = 15;

    // HACK: point/line thickness
    u08 thickness = 3;

    // LOOKUP: how many steps to be pixel-perfect?
    f32 step = 1.0f / 512.0f;

    i16  glyphPointX      = 0;
    i16  glyphPointY      = 0;
    i16  nextX            = 0;
    i16  nextY            = 0;
    i16  afterNextX       = 0;
    i16  afterNextY       = 0;
    bool currOnCurve      = 0;
    bool nextOnCurve      = 0;
    bool afterNextOnCurve = 0;

    for(u16 i = 0; i < glyph->numberOfPoints; ++i)
    {
        currOnCurve = glyph->flags[i] & FF_FLAG_ON_CURVE_POINT;
        glyphPointX = offsetX + (glyph->xCoordinates[i] - glyph->xMin) / s;
        glyphPointY = offsetY + (glyph->yMax -
                                 glyph->yCoordinates[i] - glyph->yMin) / s;

        // DEBUG: draw point independent of line
        u64 yOffset = 0;
        u64 xOffset = 0;
        for(u08 y = 0; y < thickness; ++y)
        {
            yOffset = (u64)(glyphPointY + y) * image->width * bpp;
            for(u08 x = 0; x < thickness; ++x)
            {
                xOffset = (u64)(glyphPointX + x) * bpp;
                if(currOnCurve)
                {
                    image->data[yOffset + xOffset + 0] = 255;
                    image->data[yOffset + xOffset + 1] = 255;
                    image->data[yOffset + xOffset + 2] = 255;
                }
                #ifdef DEBUG
                if(!currOnCurve)
                {
                    image->data[yOffset + xOffset + 0] = 128;
                    image->data[yOffset + xOffset + 1] = 128;
                    image->data[yOffset + xOffset + 2] = 255;
                }
                #endif
            }
        }

        if(i == glyph->numberOfPoints - 1)
        {
            // no next or second next?
            //
            continue;
            //
        }
        else if(i == glyph->numberOfPoints - 2)
        {
            // next yes, second next no
            //
            continue;
            //
        }
        else
        {
            nextOnCurve = glyph->flags[i + 1] & FF_FLAG_ON_CURVE_POINT;
            nextX = offsetX + (glyph->xCoordinates[i + 1] - glyph->xMin) / s;
            nextY = offsetY + (glyph->yMax -
                               glyph->yCoordinates[i + 1] - glyph->yMin) / s;

            afterNextOnCurve = glyph->flags[i + 2] & FF_FLAG_ON_CURVE_POINT;
            afterNextX = offsetX + (glyph->xCoordinates[i + 2] - glyph->xMin) / s;
            afterNextY = offsetY + (glyph->yMax -
                                    glyph->yCoordinates[i + 2] - glyph->yMin) / s;
        }

        // PERF: can opt this straight line to just... well, no interpolation needed,
        // really.
        if(currOnCurve && nextOnCurve)
        {
            // FIXME: drawing nonsensical lines sometimes?
            FF_TRACE("ON -> ON");

            for(f32 t = 0; t < 1.0f; t += step)
            {
                i16 lerpX = ffLerp16(glyphPointX, nextX, t);
                i16 lerpY = ffLerp16(glyphPointY, nextY, t);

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
        else if(nextOnCurve)
        {
            FF_TRACE("SKIPPING");
            continue;
        }
        else if(currOnCurve && !nextOnCurve && !afterNextOnCurve)
        {
            FF_TRACE("ON -> OFF -> ON");

            i16 onCurveX = (nextX + afterNextX) / 2;
            i16 onCurveY = (nextY + afterNextY) / 2;
            for(f32 t = 0; t < 1.0f; t += step)
            {
                // show implicit on-curve point
                #ifdef DEBUG
                for(u08 y = 0; y < thickness; ++y)
                {
                    yOffset = (u64)(onCurveY + y) * image->width * bpp;
                    for(u08 x = 0; x < thickness; ++x)
                    {
                        xOffset = (u64)(onCurveX + x) * bpp;
                        image->data[yOffset + xOffset + 0] = 255;
                        image->data[yOffset + xOffset + 1] = 128;
                        image->data[yOffset + xOffset + 2] = 128;
                    }
                }
                #endif

                i16 lerpX = ffLerpBezier(glyphPointX, onCurveX, nextX, t);
                i16 lerpY = ffLerpBezier(glyphPointY, onCurveY, nextY, t);

                for(u08 y = 0; y < thickness; ++y)
                {
                    yOffset = (u64)(lerpY + y) * image->width * bpp;
                    for(u08 x = 0; x < thickness; ++x)
                    {
                        xOffset = (u64)(lerpX + x) * bpp;
                        #ifdef DEBUG
                        image->data[yOffset + xOffset + 0] = 0;
                        image->data[yOffset + xOffset + 1] = 255;
                        image->data[yOffset + xOffset + 2] = 0;
                        continue;
                        #endif
                        image->data[yOffset + xOffset + 0] = 255;
                        image->data[yOffset + xOffset + 1] = 255;
                        image->data[yOffset + xOffset + 2] = 255;
                    }
                }
            }
        }
        else if(!currOnCurve && !nextOnCurve && afterNextOnCurve)
        {
            // FIXME: drawing nonsensical lines sometimes?
            FF_TRACE("OFF -> OFF -> ON");

            i16 onCurveX = (glyphPointX + nextX) / 2;
            i16 onCurveY = (glyphPointY + nextY) / 2;
            for(f32 t = 0; t < 1.0f; t += step)
            {
                // show implicit on-curve point
                #ifdef DEBUG
                for(u08 y = 0; y < thickness; ++y)
                {
                    yOffset = (u64)(onCurveY + y) * image->width * bpp;
                    for(u08 x = 0; x < thickness; ++x)
                    {
                        xOffset = (u64)(onCurveX + x) * bpp;
                        #ifdef DEBUG
                        image->data[yOffset + xOffset + 0] = 255;
                        image->data[yOffset + xOffset + 1] = 0;
                        image->data[yOffset + xOffset + 2] = 0;
                        continue;
                        #endif
                        image->data[yOffset + xOffset + 0] = 255;
                        image->data[yOffset + xOffset + 1] = 128;
                        image->data[yOffset + xOffset + 2] = 128;
                    }
                }
                #endif

                i16 lerpX = ffLerpBezier(onCurveX, afterNextX, nextX, t);
                i16 lerpY = ffLerpBezier(onCurveY, afterNextY, nextY, t);

                for(u08 y = 0; y < thickness; ++y)
                {
                    yOffset = (u64)(lerpY + y) * image->width * bpp;
                    for(u08 x = 0; x < thickness; ++x)
                    {
                        xOffset = (u64)(lerpX + x) * bpp;
                        #ifdef DEBUG
                        image->data[yOffset + xOffset + 0] = 0;
                        image->data[yOffset + xOffset + 1] = 0;
                        image->data[yOffset + xOffset + 2] = 255;
                        continue;
                        #endif
                        image->data[yOffset + xOffset + 0] = 255;
                        image->data[yOffset + xOffset + 1] = 255;
                        image->data[yOffset + xOffset + 2] = 255;
                    }
                }
            }
        }
        else if(!currOnCurve && !nextOnCurve && !afterNextOnCurve)
        {
            FF_TRACE("OFF -> OFF -> OFF");

            i16 onCurveX = (glyphPointX + nextX) / 2;
            i16 onCurveY = (glyphPointY + nextY) / 2;
            i16 secondOnCurveX = (nextX + afterNextX) / 2;
            i16 secondOnCurveY = (nextY + afterNextY) / 2;
            for(f32 t = 0; t < 1.0f; t += step)
            {
                // show implicit on-curve point
                #ifdef DEBUG
                for(u08 y = 0; y < thickness; ++y)
                {
                    yOffset = (u64)(onCurveY + y) * image->width * bpp;
                    for(u08 x = 0; x < thickness; ++x)
                    {
                        xOffset = (u64)(onCurveX + x) * bpp;
                        image->data[yOffset + xOffset + 0] = 255;
                        image->data[yOffset + xOffset + 1] = 128;
                        image->data[yOffset + xOffset + 2] = 128;
                    }
                }
                #endif

                i16 lerpX = ffLerpBezier(onCurveX, secondOnCurveX, nextX, t);
                i16 lerpY = ffLerpBezier(onCurveY, secondOnCurveY, nextY, t);

                for(u08 y = 0; y < thickness; ++y)
                {
                    yOffset = (u64)(lerpY + y) * image->width * bpp;
                    for(u08 x = 0; x < thickness; ++x)
                    {
                        xOffset = (u64)(lerpX + x) * bpp;
                        #ifdef DEBUG
                        image->data[yOffset + xOffset + 0] = 255;
                        image->data[yOffset + xOffset + 1] = 255;
                        image->data[yOffset + xOffset + 2] = 128;
                        continue;
                        #endif
                        image->data[yOffset + xOffset + 0] = 255;
                        image->data[yOffset + xOffset + 1] = 255;
                        image->data[yOffset + xOffset + 2] = 255;
                    }
                }
            }
        }
    }
}

// TODO: use whatever abstraction I've created here, like ffDrawGlyph or something,
// instead of parsing & drawing the bezier curves here
void ffInit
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

    glyf *glyphs = ffFindGlyphs(font, alphabet);

    rvCreateImage(engine, &engine->planes[FF_BG0], 1920, 1080);
    for(u64 index = 0; index < 1920 * 1080 * 4; index += 4)
    {
        engine->planes[FF_BG0].data[index + 3] = 255;
    }

    // NOTE: for now, just draw 'Aa' manually.
    // we need to figure out automatic offsets by font data at some point.

    // Aa
    ffDrawGlyph(&glyphs[0], &engine->planes[FF_BG0], RV_BPP, 15,  50);
    ffDrawGlyph(&glyphs[1], &engine->planes[FF_BG0], RV_BPP, 125, 71);

    // Bb
    ffDrawGlyph(&glyphs[2], &engine->planes[FF_BG0], RV_BPP, 250, 50);
    ffDrawGlyph(&glyphs[3], &engine->planes[FF_BG0], RV_BPP, 350, 42);

    // Cc
    ffDrawGlyph(&glyphs[4], &engine->planes[FF_BG0], RV_BPP, 475, 43);
    ffDrawGlyph(&glyphs[5], &engine->planes[FF_BG0], RV_BPP, 575, 67);

    // Dd
    ffDrawGlyph(&glyphs[6], &engine->planes[FF_BG0], RV_BPP, 700, 43);
    ffDrawGlyph(&glyphs[7], &engine->planes[FF_BG0], RV_BPP, 815, 38);

    // Ee
    ffDrawGlyph(&glyphs[8], &engine->planes[FF_BG0], RV_BPP, 950, 50);
    ffDrawGlyph(&glyphs[9], &engine->planes[FF_BG0], RV_BPP, 1050, 70);

    // Ff
    ffDrawGlyph(&glyphs[10], &engine->planes[FF_BG0], RV_BPP, 1200, 50);
    ffDrawGlyph(&glyphs[11], &engine->planes[FF_BG0], RV_BPP, 1300, 45);

    // Gg
    ffDrawGlyph(&glyphs[12], &engine->planes[FF_BG0], RV_BPP, 1400, 50);
    ffDrawGlyph(&glyphs[13], &engine->planes[FF_BG0], RV_BPP, 1525, 50);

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
