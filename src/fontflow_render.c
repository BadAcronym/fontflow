#include "fontflow.h"
#include "ff_print_macros.h"

#include "pd_dyn_arr.h"
#include "pd_int_types.h"

#include <math.h>
#include <memory.h>
#include <inttypes.h>

f_internal inline void memset32
(
    u32 *data,
    u32 value,
    u64 count
){
    for(u64 i = 0; i < count; ++i)
    {
        data[i] = value;
    }
}

f_internal f32 ffLerpF
(
    f32 v1,
    f32 v2,
    f32 t
){
    return (f32)(v1 * (1.0f - t) + (v2 * t));
}

f_internal ffCoordinate ffLerpBezier
(
    ffCoordinate fro,
    ffCoordinate to,
    ffCoordinate inter,
    f32          t
){
    f32 abX = ffLerpF((f32)fro.x,   (f32)inter.x, t);
    f32 bcX = ffLerpF((f32)inter.x, (f32)to.x,    t);

    f32 abY = ffLerpF((f32)fro.y,   (f32)inter.y, t);
    f32 bcY = ffLerpF((f32)inter.y, (f32)to.y,    t);

    ffCoordinate result;
    result.x = (i16)ffLerpF(abX, bcX, t);
    result.y = (i16)ffLerpF(abY, bcY, t);

    return result;
}

f_internal void drawLine32
(
    ffCoordinate fro,
    ffCoordinate to,
    pdArr(u64)   *pixelOffsets,
    u32          *imgData,
    u64          imgWidth,
    u32          colour
){
    pdArr(u64) offsetArr = *pixelOffsets;

    u64 xOffset = 0;
    u64 yOffset = 0;
    if(fro.y == to.y)
    {
        yOffset = (u64)fro.y * imgWidth;

        u64 xOffsetStart = (u64)fro.x;
        u64 xOffsetEnd   = (u64)to.x;

        if(xOffsetStart > xOffsetEnd)
        {
            xOffsetStart = (u64)to.x;
            xOffsetEnd   = (u64)fro.x;
        }

        u32 *start = imgData + yOffset + xOffsetStart;
        u32 *end   = imgData + yOffset + xOffsetEnd;

        u64 setSize = (u64)(end - start);
        if(!setSize)
        {
            setSize = 1;
        }

        pdArrPush(offsetArr, (yOffset + xOffsetEnd));

        #ifdef DEBUG
        memset32(start, 0x00FF00FFL, setSize);
        #else
        memset32(start, colour, setSize);
        #endif

        *pixelOffsets = offsetArr;
        return;
    }
    else if(fro.x == to.x)
    {
        xOffset = (u64)fro.x;

        u64 yOffsetStart = (u64)fro.y;
        u64 yOffsetEnd   = (u64)to.y;

        if(yOffsetStart > yOffsetEnd)
        {
            yOffsetStart = (u64)to.y;
            yOffsetEnd   = (u64)fro.y;
        }

        for(u64 y = yOffsetStart; y < yOffsetEnd; ++y)
        {
            u64 offset = y * imgWidth + xOffset;

            pdArrPush(offsetArr, offset);

            #ifdef DEBUG
            imgData[offset] = 0x00FF00FFL;
            #else
            imgData[offset] = colour;
            #endif
        }

        *pixelOffsets = offsetArr;
        return;
    }

    i64 dx = llabs(to.x - fro.x);
    i64 sx = (fro.x < to.x) ? 1 : -1;
    i64 dy = -llabs(to.y - fro.y);
    i64 sy = (fro.y < to.y) ? 1 : -1;
    i64 error = dx + dy;

    for(;;)
    {
        u64 offset = ((u64)fro.y * imgWidth + (u64)fro.x);

        pdArrPush(offsetArr, offset);

        #ifdef DEBUG
        imgData[offset] = 0xFF0000FFL;
        #else
        imgData[offset] = colour;
        #endif

        if(fro.x == to.x && fro.y == to.y)
        {
            break;
        }

        i64 twiceError = 2 * error;

        if(twiceError >= dy)
        {
            error += dy;
            fro.x += sx;
        }

        if(twiceError <= dx)
        {
            error += dx;
            fro.y += sy;
        }
    }

    *pixelOffsets = offsetArr;
}

f_internal f32 solveTforCurve
(
    i16 a,
    i16 b,
    i16 c,
    i16 N
){
    if((a == 2*b - c) && (b != c))
    {
        f32 div = -1.0f * (2.0f*((f32)b - (f32)c));
        f32 t   = (-2.0f*b + (f32)c + (f32)N) / div;

        if(t == -0.0f)
        {
            t = 0.0f;
        }
        return t;
    }

    f32 zeta = (-1.0f*a*c + a*N + b*b - 2.0f*b*N + c*N);
    f32 div  = ((f32)a - 2.0f*(f32)b + (f32)c);

    if(zeta < 0.0f)
    {
        return NAN;
    }

    f32 t1 = ((sqrtf(zeta) + (f32)a - (f32)b) / div);
    f32 t2 = ((sqrtf(zeta) - (f32)a + (f32)b) / div) * 1.0f;

    bool t1valid = t1 >= 0.0f && t1 <= 1.0f;
    f32 tPos = t1valid ? t1 : t2;

    if(tPos == -0.0f)
    {
        tPos = 0.0f;
    }
    return tPos;
}

f_internal void drawQuadCurve32
(
    ffCoordinate fro,
    ffCoordinate to,
    ffCoordinate inter,
    pdArr(u64)   *pixelOffsets,
    u32          *imgData,
    u64          imgWidth,
    u32          colour
){
    if((fro.x == to.x && to.x == inter.x) ||
       (fro.y == to.y && to.y == inter.y)
    ){
        FF_TRACE("unnecessary interpolation; drawing line instead.");
        drawLine32(fro, to, pixelOffsets, imgData, imgWidth, colour);
        return;
    }

    if(fro.y > to.y)
    {
        ffCoordinate tmp = to;
        to  = fro;
        fro = tmp;
    }

    for(i16 y = fro.y; y < to.y; ++y)
    {
        f32 t1 = solveTforCurve(fro.y, inter.y, to.y, y);
        f32 t2 = solveTforCurve(fro.y, inter.y, to.y, y + 1);

        if(!(t1 >= 0.0f && t1 <= 1.0f && t2 >= 0.0f && t2 <= 1.0f))
        {
            continue;
        }

        ffCoordinate lerpStart = ffLerpBezier(fro, to, inter, t1);
        ffCoordinate lerpEnd   = ffLerpBezier(fro, to, inter, t2);

        drawLine32(lerpStart, lerpEnd, pixelOffsets, imgData, imgWidth, colour);
    }
}

void ffDrawGlyph32
(
    glyf *glyph,
    u32  *imgData,
    u64  imgWidth,
    f32  fontSize,
    u32  colour,
    u64  offsetX,
    u64  offsetY
){
    // HACK: font size regulated here, which is... something.
    // TODO: actually use fontSize to regulate pixel font size!
    u16 s = 25;

    if(glyph->numberOfContours < 0)
    {
        FF_WARN("COMPOSITE GLYPHS UNHANDLED.");
        return;
    }

    u16 contourStart = 0;
    for(u16 c = 0; c < glyph->numberOfContours; ++c)
    {
        pdArr(u64) pixelOffsets = 0;

        ffCoordinate glyphPoint;
        ffCoordinate next;
        ffCoordinate afterNext;

        u16 contourEnd  = glyph->endPtsOfContours[c] >> 8;
        contourEnd     |= (glyph->endPtsOfContours[c] & 0xFF) << 8;

        u16  count            = contourEnd - contourStart + 1;
        bool currOnCurve      = 0;
        bool nextOnCurve      = 0;
        bool afterNextOnCurve = 0;

        for(u16 segment = 0; segment < count; ++segment)
        {
            u16 i = contourStart + segment;
            u16 j = contourStart + ((segment + 1) % count);
            u16 k = contourStart + ((segment + 2) % count);

            // FIXME: really shouldn't be casting the offsets to i16, but rather keeping
            // all of this in its original coordinates until it's time to draw?

            currOnCurve = glyph->flags[i] & FF_FLAG_ON_CURVE_POINT;
            glyphPoint.x = (i16)offsetX + (glyph->xCoordinates[i] - glyph->xMin) / s;
            glyphPoint.y = (i16)offsetY + (glyph->yMax -
                                           glyph->yCoordinates[i] - glyph->yMin) / s;

            nextOnCurve = glyph->flags[j] & FF_FLAG_ON_CURVE_POINT;
            next.x = (i16)offsetX + (glyph->xCoordinates[j] - glyph->xMin) / s;
            next.y = (i16)offsetY + (glyph->yMax -
                                     glyph->yCoordinates[j] - glyph->yMin) / s;

            afterNextOnCurve = glyph->flags[k] & FF_FLAG_ON_CURVE_POINT;
            afterNext.x = (i16)offsetX + (glyph->xCoordinates[k] - glyph->xMin) / s;
            afterNext.y = (i16)offsetY + (glyph->yMax -
                                          glyph->yCoordinates[k] - glyph->yMin) / s;

            if(currOnCurve && nextOnCurve)
            {
                FF_TRACE("ON -> ON");
                drawLine32(glyphPoint, next, &pixelOffsets, imgData, imgWidth, colour);
            }
            else if(nextOnCurve)
            {
                FF_TRACE("SKIPPING");
                continue;
            }
            else if(currOnCurve && !nextOnCurve && afterNextOnCurve)
            {
                FF_TRACE("ON -> OFF -> ON");
                drawQuadCurve32(glyphPoint, afterNext, next, &pixelOffsets, imgData,
                                imgWidth, colour);
            }
            else if(currOnCurve && !nextOnCurve && !afterNextOnCurve)
            {
                FF_TRACE("ON -> OFF -> ON (derived)");

                ffCoordinate onCurve;
                onCurve.x = (next.x + afterNext.x) / 2;
                onCurve.y = (next.y + afterNext.y) / 2;
                drawQuadCurve32(glyphPoint, onCurve, next, &pixelOffsets, imgData,
                                imgWidth, colour);
            }
            else if(!currOnCurve && !nextOnCurve && afterNextOnCurve)
            {
                FF_TRACE("OFF -> OFF -> ON");

                ffCoordinate onCurve;
                onCurve.x = (glyphPoint.x + next.x) / 2;
                onCurve.y = (glyphPoint.y + next.y) / 2;
                drawQuadCurve32(onCurve, afterNext, next, &pixelOffsets, imgData,
                                imgWidth, colour);
            }
            else if(!currOnCurve && !nextOnCurve && !afterNextOnCurve)
            {
                FF_TRACE("OFF -> OFF -> OFF");

                ffCoordinate onCurve;
                onCurve.x = (glyphPoint.x + next.x) / 2;
                onCurve.y = (glyphPoint.y + next.y) / 2;

                ffCoordinate secondOnCurve;
                secondOnCurve.x = (next.x + afterNext.x) / 2;
                secondOnCurve.y = (next.y + afterNext.y) / 2;
                drawQuadCurve32(onCurve, secondOnCurve, next, &pixelOffsets, imgData,
                                imgWidth, colour);
            }
        }
        contourStart = contourEnd + 1;

        if(!pixelOffsets)
        {
            continue;
        }

        pdArrSort(pixelOffsets);

        // TODO: skip very first and very last scanline.

        // CURRENT: fill in the contour!
        size iterSize = pdArrSize(pixelOffsets) - 1;
        for(size o = 0; o < iterSize; ++o)
        {
            u64 widthDiff = pixelOffsets[o + 1] - pixelOffsets[o];
            if(widthDiff <= 1)
            {
                continue;
            }

            u64 currentWidth   = pixelOffsets[o]     % imgWidth;
            u64 nextWidth      = pixelOffsets[o + 1] % imgWidth;

            if(nextWidth <= currentWidth)
            {
                FF_TRACE("skipping scanline skip from %"PRIu64" to %"PRIu64,
                         pixelOffsets[o], pixelOffsets[o + 1]);

                FF_TRACE("currentWidth:   %"PRIu64,   currentWidth);
                FF_TRACE("nextWidth:      %"PRIu64,      nextWidth);
                FF_TRACE("widthDiff:      %"PRIu64,      widthDiff);
                continue;
            }

            FF_TRACE("found fill of size %"PRIu64" at y = %"PRIu64" and x1 = %"PRIu64
                     ", x2 = %"PRIu64, widthDiff - 1, pixelOffsets[o] / imgWidth,
                     pixelOffsets[o], pixelOffsets[o + 1]);

            // if(outOfContour)
            // {
            //     // TODO: we need to figure out whether this fill would be
            //     // out-of-contour. if so, we skip.
            //     continue;
            // }

            #ifdef DEBUG
            memset32(imgData + pixelOffsets[o], 0xFF00FFFFL, widthDiff);
            #else
            memset32(imgData + pixelOffsets[o], colour, widthDiff);
            #endif
        }

        pdArrFree(pixelOffsets);
    }
}
