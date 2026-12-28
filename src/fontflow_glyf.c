#include "fontflow.h"
#include "ff_print_macros.h"

#include "pd_stack.h"
#include "pd_dyn_arr.h"

#include <inttypes.h>

void readTable_glyf
(
    FontData   *font,
    TableEntry *entry
){
    font->glyfData = font->data + entry->offset;
}

glyf readGlyph
(
    FontData *font,
    u32      glyphIndex
){
    u32 start = 0;
    u32 end   = 0;

    u08 *glyphData = font->glyfData;

    if(font->loca16)
    {
        start = (font->loca16[glyphIndex] >> 8)
        | (u16)((font->loca16[glyphIndex] & 0xFF) << 8);

        end   = (font->loca16[glyphIndex + 1] >> 8)
        | (u16)((font->loca16[glyphIndex + 1] & 0xFF) << 8);

        start *= 2;
        end   *= 2;
    }
    else // font->loca32
    {
        start = ((font->loca32[glyphIndex] & 0xFF000000) >> 24)
        |  (u32)((font->loca32[glyphIndex] & 0x00FF0000) >> 8)
        |  (u32)((font->loca32[glyphIndex] & 0x0000FF00) << 8)
        |  (u32)((font->loca32[glyphIndex] & 0x000000FF) << 24);

        end   = ((font->loca32[glyphIndex + 1] & 0xFF000000) >> 24)
        |  (u32)((font->loca32[glyphIndex + 1] & 0x00FF0000) >> 8)
        |  (u32)((font->loca32[glyphIndex + 1] & 0x0000FF00) << 8)
        |  (u32)((font->loca32[glyphIndex + 1] & 0x000000FF) << 24);
    }

    FF_ASSERT(end >= start, "parser error, offsetNext (%"PRIu32") cannot be smaller "
              "than offset (%"PRIu32").", end, start);

    if(start == end)
    {
        return (glyf){0};
    }

    FF_ASSERT(start <= end, "start cannot be bigger than end: %"PRIu32" > %"PRIu32,
              start, end)

    FF_ASSERT(end - start > 10, "can't read less than 10 bytes (%"PRIu32") for header.",
              end - start)

    glyf glyph = {0};

    glyph.numberOfContours  = (i16)(glyphData[start++] << 8);
    glyph.numberOfContours |= glyphData[start++];

    if(glyph.numberOfContours == -1)
    {
        FF_ERROR("composite glyphs are unimplemented.");
        return glyph;
    }

    glyph.xMin  = (i16)(glyphData[start++] << 8);
    glyph.xMin |= glyphData[start++];
    glyph.yMin  = (i16)(glyphData[start++] << 8);
    glyph.yMin |= glyphData[start++];
    glyph.xMax  = (i16)(glyphData[start++] << 8);
    glyph.xMax |= glyphData[start++];
    glyph.yMax  = (i16)(glyphData[start++] << 8);
    glyph.yMax |= glyphData[start++];

    FF_TRACE("offset: %5"PRIu32", contours: %2"PRIi16,
             start, glyph.numberOfContours);

    if(start > end)
    {
        FF_ERROR("read past the end of the glyph.");
        return (glyf){0};
    }

    glyph.endPtsOfContours = (u16*)&glyphData[start];
    start = start + (u32)(glyph.numberOfContours * 2);

    if(start > end)
    {
        FF_ERROR("read past the end of the glyph.");
        return (glyf){0};
    }

    if(start > end)
    {
        FF_ERROR("read past the end of the glyph.");
        return (glyf){0};
    }

    glyph.instructionLength  = (u16)(glyphData[start++] << 8);
    glyph.instructionLength |= glyphData[start++];

    if(start > end)
    {
        FF_ERROR("read past the end of the glyph.");
        return (glyf){0};
    }

    if(glyph.instructionLength)
    {
        glyph.instructions = &glyphData[start];
        start += glyph.instructionLength;
    }

    if(start > end)
    {
        FF_ERROR("read past the end of the glyph.");
        return (glyf){0};
    }

    u16 numberOfPoints;
    numberOfPoints  = (glyph.endPtsOfContours[glyph.numberOfContours - 1] >> 8);
    numberOfPoints |= (glyph.endPtsOfContours[glyph.numberOfContours - 1] & 0xFF) << 8;
    ++numberOfPoints;

    glyph.numberOfPoints = numberOfPoints;

    pdArrReserve(glyph.flags, numberOfPoints);
    for(u16 i = 0; i < numberOfPoints; ++i)
    {
        if(start > end)
        {
            FF_ERROR("read past the end of the glyph.");
        }
        u08 flag = glyphData[start++];
        FF_ASSERT((flag & FF_FLAG_RESERVED) == 0, "flag reserved bit needs to be 0.");

        pdArrPush(glyph.flags, flag);

        if(flag & FF_FLAG_REPEAT)
        {
            u08 repeat = glyphData[start++];
            i += repeat;

            for(u08 j = 0; j < repeat; ++j)
            {
                pdArrPush(glyph.flags, flag);
            }
        }
    }

    FF_ASSERT(pdArrSize(glyph.flags) == numberOfPoints,
              "must read exactly numberOfPoints flags. read: %"
              PRIu64", expected: %"PRIu16,
              pdArrSize(glyph.flags), numberOfPoints);

    pdArrReserve(glyph.xCoordinates, numberOfPoints);
    i16 xCoordPrev = 0;
    for(u16 i = 0; i < numberOfPoints; ++i)
    {
        if(start > end)
        {
            FF_ERROR("read past the end of the glyph.");
            return (glyf){0};
        }
        i16 xCoord = 0;
        if(glyph.flags[i] & FF_FLAG_X_SHORT_VECTOR)
        {
            xCoord = glyphData[start++];

            if(!(glyph.flags[i] & FF_FLAG_X_IS_SAME_POSX))
            {
                xCoord *= -1;
            }
        }
        else if(glyph.flags[i] & FF_FLAG_X_IS_SAME_POSX)
        {
            xCoord = 0;
        }
        else
        {
            xCoord  = (i16)(glyphData[start++] << 8);
            xCoord |= (i16)(glyphData[start++]);
        }

        FF_ASSERT(xCoord + xCoordPrev <= glyph.xMax,
                  "coordinate (%"PRIi16") cannot be bigger than xMax (%"PRIi16")",
                  xCoord + xCoordPrev, glyph.xMax);

        FF_ASSERT(xCoord + xCoordPrev >= glyph.xMin,
                  "coordinate (%"PRIi16") cannot be smaller than xMin (%"PRIi16")",
                  xCoord + xCoordPrev, glyph.xMin);

        pdArrPush(glyph.xCoordinates, xCoord + xCoordPrev);
        xCoordPrev += xCoord;
    }

    pdArrReserve(glyph.yCoordinates, numberOfPoints);
    i16 yCoordPrev = 0;
    for(u16 i = 0; i < numberOfPoints; ++i)
    {
        if(start > end)
        {
            FF_ERROR("read past the end of the glyph.");
            return (glyf){0};
        }
        i16 yCoord = 0;
        if(glyph.flags[i] & FF_FLAG_Y_SHORT_VECTOR)
        {
            yCoord = glyphData[start++];

            if(!(glyph.flags[i] & FF_FLAG_Y_IS_SAME_POSY))
            {
                yCoord *= -1;
            }
        }
        else if(glyph.flags[i] & FF_FLAG_Y_IS_SAME_POSY)
        {
            yCoord = 0;
        }
        else
        {
            yCoord  = (i16)(glyphData[start++] << 8);
            yCoord |= (i16)(glyphData[start++]);
        }

        FF_ASSERT(yCoord + yCoordPrev <= glyph.yMax,
                  "coordinate (%"PRIi16") cannot be bigger than yMax (%"PRIi16")",
                  yCoord + yCoordPrev, glyph.yMax);

        FF_ASSERT(yCoord + yCoordPrev >= glyph.yMin,
                  "coordinate (%"PRIi16") cannot be smaller than yMin (%"PRIi16")",
                  yCoord + yCoordPrev, glyph.yMin);

        pdArrPush(glyph.yCoordinates, yCoord + yCoordPrev);
        yCoordPrev += yCoord;
    }

    #ifdef FF_PRI_TRACE
    for(u16 i = 0; i < numberOfPoints; ++i)
    {
        FF_TRACE("point: (%5"PRIi16", %5"PRIi16"), ON_CURVE: %"PRIu8,
                 glyph.xCoordinates[i], glyph.yCoordinates[i],
                 (glyph.flags[i] & FF_FLAG_ON_CURVE_POINT) != 0);
    }
    #endif

    if(start > end)
    {
        FF_ERROR("read past the end of the glyph.");
        return (glyf){0};
    }

    return glyph;
}

f_internal u16 getGlyphIndex
(
    cmap *cmap,
    u64  i,
    u16  c,
    u16  fixedStartCode
){
    i16 fixedIdDelta        = cmap->idDelta[i] >> 8;
    fixedIdDelta           |= (i16)((cmap->idDelta[i] & 0xFF) << 8);

    u16 fixedIdRangeOffset  = cmap->idRangeOffset[i] >> 8;
    fixedIdRangeOffset     |= (u16)((cmap->idRangeOffset[i] & 0xFF) << 8);

    if(!fixedIdRangeOffset)
    {
        return (u16)(fixedIdDelta + c);
    }

    u08 *glyphIndexAddr = (u08*)(fixedIdRangeOffset + 2 *
                                (c - fixedStartCode) + &cmap->idRangeOffset[i]);

    u16 glyphIndex  = (u16)(*glyphIndexAddr++ << 8);
    glyphIndex     |= *glyphIndexAddr;

    if(glyphIndex)
    {
        glyphIndex += fixedIdDelta;
    }

    return glyphIndex;
}

glyf* ffFindGlyphs
(
    FontData *font,
    u16      *input
){
    u16 *stack = 0;
    pdStackReserve(stack, pdArrSize(input));
    memcpy(stack, input, pdArrSize(input) * sizeof(u16));
    pdStackSize(stack) = pdArrSize(input);

    glyf *glyphs = 0;
    pdArrReserve(glyphs, pdArrSize(input));

    FF_TRACE("");
    u16 *startCode = font->cmap.startCode;
    u16 *endCode   = font->cmap.endCode;
    u16 segCount   = font->cmap.segCountX2 / 2;
    u16 current = 0;

    for(u16 i = 0; i < segCount; ++i)
    {
        u16 j = 0;
        while(j < pdStackSize(stack))
        {
            u16 fixedStartCode  = (startCode[i] >> 8);
            fixedStartCode     |= (startCode[i] & 0xFF) << 8;
            u16 fixedEndCode    = (endCode[i] >> 8);
            fixedEndCode       |= (endCode[i] & 0xFF) << 8;

            if(fixedStartCode <= stack[j] && fixedEndCode >= stack[j])
            {
                pdStackPop(stack, current);
                u16 glyphIndex = getGlyphIndex(&font->cmap, i, current, fixedStartCode);

                FF_DEBUG("glyphIndex of '%c' (0x%X) is %3"PRIu16".",
                         current, current, glyphIndex);

                FF_ASSERT(glyphIndex < font->maxp.numGlyphs, "glyphIndex of %"PRIu16
                          " is outside the valid range (< %"PRIu16")",
                          glyphIndex, font->maxp.numGlyphs);

                glyf tmp = readGlyph(font, glyphIndex);
                tmp.character = current;

                pdArrPush(glyphs, tmp);
            }
            else
            {
                ++j;
            }
        }
    }

    pdArrFree(stack);

    return glyphs;
}
