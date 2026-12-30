#include "fontflow.h"
#include "ff_print_macros.h"

#include <math.h>
#include <memory.h>
#include <inttypes.h>

s_global StringView GDEFIdent = { .data = "GDEF", .size = 4 };
s_global StringView GPOSIdent = { .data = "GPOS", .size = 4 };
s_global StringView GSUBIdent = { .data = "GSUB", .size = 4 };

s_global StringView acntIdent = { .data = "acnt", .size = 4 };
s_global StringView ankrIdent = { .data = "ankr", .size = 4 };
s_global StringView avarIdent = { .data = "avar", .size = 4 };
s_global StringView bdatIdent = { .data = "bdat", .size = 4 };
s_global StringView bhedIdent = { .data = "bhed", .size = 4 };
s_global StringView blocIdent = { .data = "bloc", .size = 4 };
s_global StringView bslnIdent = { .data = "bsln", .size = 4 };
s_global StringView cmapIdent = { .data = "cmap", .size = 4 };
s_global StringView cvarIdent = { .data = "cvar", .size = 4 };
s_global StringView cvtIdent  = { .data = "cvt ", .size = 4 };
s_global StringView DSIGIdent = { .data = "DSIG", .size = 4 };
s_global StringView EBSCIdent = { .data = "EBSC", .size = 4 };
s_global StringView fdscIdent = { .data = "fdsc", .size = 4 };
s_global StringView featIdent = { .data = "feat", .size = 4 };
s_global StringView FFTMIdent = { .data = "FFTM", .size = 4 };
s_global StringView fmtxIdent = { .data = "fmtx", .size = 4 };
s_global StringView fondIdent = { .data = "fond", .size = 4 };
s_global StringView fpgmIdent = { .data = "fpgm", .size = 4 };
s_global StringView fvarIdent = { .data = "fvar", .size = 4 };
s_global StringView gaspIdent = { .data = "gasp", .size = 4 };
s_global StringView gcidIdent = { .data = "gcid", .size = 4 };
s_global StringView glyfIdent = { .data = "glyf", .size = 4 };
s_global StringView gvarIdent = { .data = "gvar", .size = 4 };
s_global StringView hdmxIdent = { .data = "hdmx", .size = 4 };
s_global StringView headIdent = { .data = "head", .size = 4 };
s_global StringView hheaIdent = { .data = "hhea", .size = 4 };
s_global StringView hmtxIdent = { .data = "hmtx", .size = 4 };
s_global StringView hvglIdent = { .data = "hvgl", .size = 4 };
s_global StringView hvpmIdent = { .data = "hvpm", .size = 4 };
s_global StringView justIdent = { .data = "just", .size = 4 };
s_global StringView kernIdent = { .data = "kern", .size = 4 };
s_global StringView kerxIdent = { .data = "kerx", .size = 4 };
s_global StringView lcarIdent = { .data = "lcar", .size = 4 };
s_global StringView locaIdent = { .data = "loca", .size = 4 };
s_global StringView ltagIdent = { .data = "ltag", .size = 4 };
s_global StringView LTSHIdent = { .data = "LTSH", .size = 4 };
s_global StringView MATHIdent = { .data = "MATH", .size = 4 };
s_global StringView maxpIdent = { .data = "maxp", .size = 4 };
s_global StringView metaIdent = { .data = "meta", .size = 4 };
s_global StringView mortIdent = { .data = "mort", .size = 4 };
s_global StringView morxIdent = { .data = "morx", .size = 4 };
s_global StringView nameIdent = { .data = "name", .size = 4 };
s_global StringView opbdIdent = { .data = "opbd", .size = 4 };
s_global StringView OS2Ident  = { .data = "OS/2", .size = 4 };
s_global StringView postIdent = { .data = "post", .size = 4 };
s_global StringView prepIdent = { .data = "prep", .size = 4 };
s_global StringView propIdent = { .data = "prop", .size = 4 };
s_global StringView sbixIdent = { .data = "sbix", .size = 4 };
s_global StringView trakIdent = { .data = "trak", .size = 4 };
s_global StringView VDMXIdent = { .data = "VDMX", .size = 4 };
s_global StringView vheaIdent = { .data = "vhea", .size = 4 };
s_global StringView vmtxIdent = { .data = "vmtx", .size = 4 };
s_global StringView xrefIdent = { .data = "xref", .size = 4 };
s_global StringView ZapfIdent = { .data = "Zapf", .size = 4 };

f_internal void readTable_head
(
    FontData   *font,
    TableEntry *entry
){
    u64 index     = 0;
    u08 *headData = font->data + entry->offset;

    font->head.majorVersion = 0;
    font->head.minorVersion = 0;

    font->head.majorVersion  = (u16)(headData[index++] << 8);
    font->head.majorVersion |= (u16)(headData[index++]);
    font->head.minorVersion  = (u16)(headData[index++] << 8);
    font->head.minorVersion |= (u16)(headData[index++]);

    font->head.fontRevision.before  = (i16)(headData[index++] << 8);
    font->head.fontRevision.before |= (i16)(headData[index++]);
    font->head.fontRevision.after   = (u16)(headData[index++] << 8);
    font->head.fontRevision.after  |= (u16)(headData[index++]);

    FF_TRACE("head version:          %"PRIx16".%"PRIx16,
             font->head.majorVersion, font->head.minorVersion);
    FF_TRACE("head revision:         %"PRIx16".%"PRIx16,
             font->head.fontRevision.before, font->head.fontRevision.after);

    font->head.checksumAdjustment = 0;
    for(u08 i = 0; i < 4; ++i)
    {
        font->head.checksumAdjustment |= (u32)(headData[index++]) << ((3 - i) * 8);
    }
    FF_TRACE("checksumAdj:           %"PRIu32, font->head.checksumAdjustment);

    font->head.magicNumber = 0;
    for(u08 i = 0; i < 4; ++i)
    {
        font->head.magicNumber |= (u32)(headData[index++]) << ((3 - i) * 8);
    }
    FF_TRACE("magicNumber:           0x%"PRIX32, font->head.magicNumber);

    FF_ASSERT(font->head.magicNumber == 0x5F0F3CF5, "magicNumber does not equal "
              "0x5F0F3CF5, instead is: 0x%"PRIX32, font->head.magicNumber);

    font->head.flags  = (u16)(headData[index++] << 8);
    font->head.flags |= (u16)(headData[index++]);
    FF_TRACE("flags:                 %"PRIu16, font->head.flags);

    font->head.unitsPerEm  = (u16)(headData[index++] << 8);
    font->head.unitsPerEm |= (u16)(headData[index++]);
    FF_TRACE("unitsPerEm:            %"PRIu16, font->head.unitsPerEm);

    font->head.created = 0;
    for(u08 i = 0; i < 8; ++i)
    {
        font->head.created |= (i64)(headData[index++]) << ((7 - i) * 8);
    }
    FF_TRACE("created:               %"PRIi64, font->head.created);

    font->head.modified = 0;
    for(u08 i = 0; i < 8; ++i)
    {
        font->head.modified |= (i64)(headData[index++]) << ((7 - i) * 8);
    }
    FF_TRACE("modified:              %"PRIi64, font->head.modified);

    font->head.xMin  = (i16)(headData[index++] << 8);
    font->head.xMin |= (i16)(headData[index++]);
    FF_TRACE("xMin:                  %"PRIi16, font->head.xMin);

    font->head.yMin  = (i16)(headData[index++] << 8);
    font->head.yMin |= (i16)(headData[index++]);
    FF_TRACE("yMin:                  %"PRIi16, font->head.yMin);

    font->head.xMax  = (i16)(headData[index++] << 8);
    font->head.xMax |= (i16)(headData[index++]);
    FF_TRACE("xMax:                  %"PRIi16, font->head.xMax);

    font->head.yMax  = (i16)(headData[index++] << 8);
    font->head.yMax |= (i16)(headData[index++]);
    FF_TRACE("yMax:                  %"PRIi16, font->head.yMax);

    font->head.macStyle  = (u16)(headData[index++] << 8);
    font->head.macStyle |= (u16)(headData[index++]);
    FF_TRACE("macStyle:              %"PRIu16, font->head.macStyle);

    font->head.lowestRecPPEM  = (u16)(headData[index++] << 8);
    font->head.lowestRecPPEM |= (u16)(headData[index++]);
    FF_TRACE("lowestRecPPEM:         %"PRIu16, font->head.lowestRecPPEM);

    font->head.fontDirectionHint  = (i16)(headData[index++] << 8);
    font->head.fontDirectionHint |= (i16)(headData[index++]);
    FF_TRACE("fontDirectionHint:     %"PRIi16, font->head.fontDirectionHint);

    font->head.indexToLocFormat  = (i16)(headData[index++] << 8);
    font->head.indexToLocFormat |= (i16)(headData[index++]);
    FF_TRACE("indexToLocFormat:      %"PRIi16, font->head.indexToLocFormat);

    font->head.glyphDataFormat  = (i16)(headData[index++] << 8);
    font->head.glyphDataFormat |= (i16)(headData[index++]);
    FF_TRACE("glyphDataFormat:       %"PRIi16, font->head.glyphDataFormat);
}

f_internal void readTable_hhea
(
    FontData   *font,
    TableEntry *entry
){
    u64 index     = 0;
    u08 *hheaData = font->data + entry->offset;

    //
    FF_WARN("required table 'hhea' not implemented.");
    //
}

f_internal void readTable_hmtx
(
    FontData   *font,
    TableEntry *entry
){
    u64 index     = 0;
    u08 *hmtxData = font->data + entry->offset;

    //
    FF_WARN("required table 'hmtx' not implemented.");
    //
}

f_internal void readTable_loca
(
    FontData   *font,
    TableEntry *entry
){
    u64 index     = 0;
    u08 *locaData = font->data + entry->offset;

    if(font->head.indexToLocFormat == 1)
    {
        font->loca32 = (u32*)locaData;
        FF_TRACE("read offset size:      32");
    }
    else
    {
        font->loca16 = (u16*)locaData;
        FF_TRACE("read offset size:      16");
    }
}

f_internal void readTable_maxp
(
    FontData   *font,
    TableEntry *entry
){
    u64 index     = 0;
    u08 *maxpData = font->data + entry->offset;

    FFL version = {0};

    version.before  = (i16)(maxpData[index++] << 8);
    version.before |= (i16)(maxpData[index++]);
    version.after   = (u16)(maxpData[index++] << 8);
    version.after  |= (u16)(maxpData[index++]);
    FF_TRACE("maxp version:          %"PRIx16".%"PRIx16,
             version.before, version.after);

    font->maxp.numGlyphs  = (u16)(maxpData[index++] << 8);
    font->maxp.numGlyphs |= (u16)(maxpData[index++]);
    FF_TRACE("numGlyphs:             %"PRIu16, font->maxp.numGlyphs);

    // if version is 0.5 (openType fonts with 'CFF ' table, we need to abort
    // reading past numGlyphs, because that's all that this table has.
    if(!version.before && version.after == 5)
    {
        return;
    }

    font->maxp.maxPoints  = (u16)(maxpData[index++] << 8);
    font->maxp.maxPoints |= (u16)(maxpData[index++]);
    FF_TRACE("maxPoints:             %"PRIu16, font->maxp.maxPoints);

    font->maxp.maxContours  = (u16)(maxpData[index++] << 8);
    font->maxp.maxContours |= (u16)(maxpData[index++]);
    FF_TRACE("maxContours:           %"PRIu16, font->maxp.maxContours);

    font->maxp.maxCompositePoints  = (u16)(maxpData[index++] << 8);
    font->maxp.maxCompositePoints |= (u16)(maxpData[index++]);
    FF_TRACE("maxCompositePoints:    %"PRIu16, font->maxp.maxCompositePoints);

    font->maxp.maxCompositeContours  = (u16)(maxpData[index++] << 8);
    font->maxp.maxCompositeContours |= (u16)(maxpData[index++]);
    FF_TRACE("maxCompositeContours:  %"PRIu16, font->maxp.maxCompositeContours);

    font->maxp.maxZones  = (u16)(maxpData[index++] << 8);
    font->maxp.maxZones |= (u16)(maxpData[index++]);
    FF_TRACE("maxZones:              %"PRIu16, font->maxp.maxZones);

    FF_ASSERT(font->maxp.maxZones == 2, "maxZones  %"PRIu16" is not 2.",
              font->maxp.maxZones);

    font->maxp.maxTwilightPoints  = (u16)(maxpData[index++] << 8);
    font->maxp.maxTwilightPoints |= (u16)(maxpData[index++]);
    FF_TRACE("maxTwilightPoints:     %"PRIu16, font->maxp.maxTwilightPoints);

    font->maxp.maxStorage  = (u16)(maxpData[index++] << 8);
    font->maxp.maxStorage |= (u16)(maxpData[index++]);
    FF_TRACE("maxStorage:            %"PRIu16, font->maxp.maxStorage);

    font->maxp.maxFunctionDefs  = (u16)(maxpData[index++] << 8);
    font->maxp.maxFunctionDefs |= (u16)(maxpData[index++]);
    FF_TRACE("maxFunctionDefs:       %"PRIu16, font->maxp.maxFunctionDefs);

    font->maxp.maxInstructionDefs  = (u16)(maxpData[index++] << 8);
    font->maxp.maxInstructionDefs |= (u16)(maxpData[index++]);
    FF_TRACE("maxInstructionDefs:    %"PRIu16, font->maxp.maxInstructionDefs);

    font->maxp.maxStackElements  = (u16)(maxpData[index++] << 8);
    font->maxp.maxStackElements |= (u16)(maxpData[index++]);
    FF_TRACE("maxStackElements:      %"PRIu16, font->maxp.maxStackElements);

    font->maxp.maxSizeOfInstructions  = (u16)(maxpData[index++] << 8);
    font->maxp.maxSizeOfInstructions |= (u16)(maxpData[index++]);
    FF_TRACE("maxSizeOfInstructions: %"PRIu16, font->maxp.maxSizeOfInstructions);

    font->maxp.maxComponentElements  = (u16)(maxpData[index++] << 8);
    font->maxp.maxComponentElements |= (u16)(maxpData[index++]);
    FF_TRACE("maxComponentElements:  %"PRIu16, font->maxp.maxComponentElements);

    font->maxp.maxComponentDepth  = (u16)(maxpData[index++] << 8);
    font->maxp.maxComponentDepth |= (u16)(maxpData[index++]);
    FF_TRACE("maxComponentDepth:     %"PRIu16, font->maxp.maxComponentDepth);
}

f_internal void readTable_name
(
    FontData   *font,
    TableEntry *entry
){
    u64 index     = 0;
    u08 *nameData = font->data + entry->offset;

    //
    FF_WARN("required table 'name' not implemented.");
    //
}

f_internal void readTable_post
(
    FontData   *font,
    TableEntry *entry
){
    u64 index     = 0;
    u08 *postData = font->data + entry->offset;

    //
    FF_WARN("required table 'post' not implemented.");
    //
}

f_internal void readTable_vmtx
(
    FontData   *font,
    TableEntry *entry
){
    u64 index     = 0;
    u08 *vmtxData = font->data + entry->offset;

    //
    FF_WARN("required table 'vmtx' not implemented.");
    //
}

void ffReadFont
(
    FontData *font
){
    u64         index    = 0;
    OffsetTable ofsTable = {0};

    for(u08 i = 0; i < 4; ++i)
    {
        ofsTable.scalerType |= (u32)(font->data[index++]) << (3 - i) * 8;
    }
    for(u08 i = 0; i < 2; ++i)
    {
        ofsTable.numTables |= (u32)(font->data[index++]) << (1 - i) * 8;
    }
    for(u08 i = 0; i < 2; ++i)
    {
        ofsTable.searchRange |= (font->data[index++]) << (1 - i) * 8;
    }
    for(u08 i = 0; i < 2; ++i)
    {
        ofsTable.entrySelector |= (font->data[index++]) << (1 - i) * 8;
    }
    for(u08 i = 0; i < 2; ++i)
    {
        ofsTable.rangeShift |= (font->data[index++]) << (1 - i) * 8;
    }

    FF_DEBUG("reading %"PRIu16" tables.", ofsTable.numTables);
    for(u16 i = 0; i < ofsTable.numTables; ++i)
    {
        char tagBuf[4] = {0};

        TableEntry table = {0};

        table.tag.data = tagBuf;
        table.tag.size = 4;

        for(u08 j = 0; j < 4; ++j)
        {
            tagBuf[j] = (char)font->data[index++];
        }
        FF_DEBUG("\nread tag: '"PRI_SV"'", ARG_SV(table.tag));

        for(u08 j = 0; j < 4; ++j)
        {
            table.checksum |= (u32)(font->data[index++]) << (3 - j) * 8;
        }
        FF_TRACE("read table checksum:   0x%"PRIX32, table.checksum);

        for(u08 j = 0; j < 4; ++j)
        {
            table.offset |= (u32)(font->data[index++]) << (3 - j) * 8;
        }
        FF_TRACE("read table offset:     %"PRIu32, table.offset);

        for(u08 j = 0; j < 4; ++j)
        {
            table.length |= (u32)(font->data[index++]) << (3 - j) * 8;
        }
        FF_TRACE("read table length:     %"PRIu32, table.length);

        if(pdSVSame(table.tag, GDEFIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, GPOSIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, GSUBIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, acntIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, ankrIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, avarIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, bdatIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, bhedIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, blocIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, bslnIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, cmapIdent))
        {
            readTable_cmap(font, &table);
        }
        else if(pdSVSame(table.tag, cvarIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, cvtIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, DSIGIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, EBSCIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, fdscIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, featIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, FFTMIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, fmtxIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, fondIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, fpgmIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, fvarIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, gaspIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, gcidIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, glyfIdent))
        {
            readTable_glyf(font, &table);
        }
        else if(pdSVSame(table.tag, gvarIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, hdmxIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, headIdent))
        {
            readTable_head(font, &table);
        }
        else if(pdSVSame(table.tag, hheaIdent))
        {
            readTable_hhea(font, &table);
        }
        else if(pdSVSame(table.tag, hmtxIdent))
        {
            readTable_hmtx(font, &table);
        }
        else if(pdSVSame(table.tag, hvglIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, hvpmIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, justIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, kernIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, kerxIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, lcarIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, locaIdent))
        {
            readTable_loca(font, &table);
        }
        else if(pdSVSame(table.tag, ltagIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, LTSHIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, MATHIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, maxpIdent))
        {
            readTable_maxp(font, &table);
        }
        else if(pdSVSame(table.tag, metaIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, mortIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, morxIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, nameIdent))
        {
            readTable_name(font, &table);
        }
        else if(pdSVSame(table.tag, opbdIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, OS2Ident))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, postIdent))
        {
            readTable_post(font, &table);
        }
        else if(pdSVSame(table.tag, prepIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, propIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, sbixIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, trakIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, VDMXIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, vheaIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, vmtxIdent))
        {
            readTable_vmtx(font, &table);
        }
        else if(pdSVSame(table.tag, xrefIdent))
        {
            // ignore its data for now
        }
        else if(pdSVSame(table.tag, ZapfIdent))
        {
            // ignore its data for now
        }
        else
        {
            FF_ERROR("unknown tag: '"PRI_SV"'", ARG_SV(table.tag));
        }
    }
}

f_internal i16 ffLerp16
(
    i16 v1,
    i16 v2,
    f32 t
){
    return (i16)(v1 * (1.0f - t) + (v2 * t));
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

// PERF: can opt this straight line to just... well, no interpolation
// needed, really. It's just y = mx + b...
f_internal void drawLine
(
    ffCoordinate fro,
    ffCoordinate to,
    u08          *imgData,
    u64          imgWidth,
    u08          bpp
){
    u64 xOffset = 0;
    u64 yOffset = 0;

    if(fro.y == to.y)
    {
        yOffset = (u64)fro.y * imgWidth * bpp;

        u64 xOffsetStart = (u64)fro.x * bpp;
        u64 xOffsetEnd   = (u64)to.x  * bpp;

        if(xOffsetStart > xOffsetEnd)
        {
            xOffsetStart = (u64)to.x  * bpp;
            xOffsetEnd   = (u64)fro.x * bpp;
        }

        u08 *start = imgData + yOffset + xOffsetStart;
        u08 *end   = imgData + yOffset + xOffsetEnd;

        memset(start, 255, (u64)(end - start));
        return;
    }

    // HACK: how many steps to be pixel-perfect?
    f32 step = 1.0f / 128.0f;
    for(f32 t = 0; t < 1.0f; t += step)
    {
        ffCoordinate lerp;
        lerp.x = ffLerp16(fro.x, to.x, t);
        lerp.y = ffLerp16(fro.y, to.y, t);

        xOffset = (u64)(lerp.x) * bpp;
        yOffset = (u64)(lerp.y) * imgWidth * bpp;

        imgData[yOffset + xOffset + 0] = 255;
        imgData[yOffset + xOffset + 1] = 255;
        imgData[yOffset + xOffset + 2] = 255;
    }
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

        FF_ASSERT(t >= 0.0f, "t is negative: %f.", t);
        FF_ASSERT(t <= 1.0f, "t is unreachable: %f.", t);

        FF_TRACE("SOLVED: t = %f", t);
        return t;
    }

    f32 zeta = (-1.0f*a*c + a*N + b*b - 2.0f*b*N + c*N);
    f32 div  = ((f32)a - 2.0f*(f32)b + (f32)c);

    FF_ASSERT(zeta >= 0.0f, "zeta is negative, cannot take sqrtf(%f).", zeta);

    f32 t1   = ((sqrtf(zeta) + (f32)a - (f32)b) / div);
    f32 t2   = ((sqrtf(zeta) - (f32)a + (f32)b) / div) * 1.0f;

    FF_TRACE("a: %"PRIi16, a);
    FF_TRACE("b: %"PRIi16, b);
    FF_TRACE("c: %"PRIi16, c);
    FF_TRACE("zeta: %f", zeta);
    FF_TRACE("div: %f", div);

    FF_ASSERT(t1 >= 0.0f || t2 >= 0.0f,
              "both t1 and t2 are negative: %f and %f.", t1, t2);
    FF_ASSERT(t1 <= 1.0f || t2 <= 1.0f,
              "both t1 and t2 are unreachable: %f and %f.", t1, t2);

    bool t1valid = t1 >= 0.0f && t1 <= 1.0f;
    f32 tPos = t1valid ? t1 : t2;

    if(tPos == -0.0f)
    {
        tPos = 0.0f;
    }

    FF_TRACE("SOLVED: tPos = %f", tPos);
    return tPos;
}

f_internal void drawQuadCurve
(
    ffCoordinate fro,
    ffCoordinate to,
    ffCoordinate inter,
    u08          *imgData,
    u64          imgWidth,
    u08          bpp
){
    if((fro.x == to.x && to.x == inter.x) ||
       (fro.y == to.y && to.y == inter.y)
    ){
        FF_TRACE("unnecessary bezier; drawing line instead.");
        drawLine(fro, to, imgData, imgWidth, bpp);
        return;
    }

    u64 xOffset = 0;
    u64 yOffset = 0;

    if(fro.y > to.y)
    {
        ffCoordinate tmp = to;
        to  = fro;
        fro = tmp;
    }

    i16 prevX = 0;

    // FIXME: this interpolates for every y, checks if x moved more than 1, and if so,
    // then interpolates for x, but this doesn't catch every case in between.
    for(i16 y = fro.y; y < to.y; ++y)
    {
        f32 t = solveTforCurve(fro.y, inter.y, to.y, y);
        ffCoordinate lerp = ffLerpBezier(fro, to, inter, t);

        if(prevX && prevX != lerp.x && prevX != lerp.x + 1 && prevX != lerp.x - 1)
        {
            ffCoordinate tmpTo   = to;
            ffCoordinate tmpFro  = fro;
            i16          tmpLerp = lerp.x;

            if(prevX > lerp.x)
            {
                to     = tmpFro;
                fro    = tmpTo;
                lerp.x = prevX;
                prevX  = tmpLerp;
            }

            FF_TRACE("trying to fill gap between: %"PRIi16" and %"PRIi16,
                     prevX, lerp.x);

            for(i16 x = prevX; x < lerp.x; ++x)
            {
                FF_TRACE("x = %"PRIi16, x);
                f32 t2 = solveTforCurve(fro.x, inter.x, to.x, x);
                ffCoordinate lerp2 = ffLerpBezier(fro, to, inter, t2);

                xOffset = (u64)(lerp2.x) * bpp;
                yOffset = (u64)(lerp2.y) * imgWidth * bpp;

                #ifdef DEBUG
                imgData[yOffset + xOffset + 0] = 0;
                imgData[yOffset + xOffset + 1] = 255;
                imgData[yOffset + xOffset + 2] = 0;
                continue;
                #endif

                imgData[yOffset + xOffset + 0] = 255;
                imgData[yOffset + xOffset + 1] = 255;
                imgData[yOffset + xOffset + 2] = 255;
            }

            to     = tmpTo;
            fro    = tmpFro;
            lerp.x = tmpLerp;
        }
        prevX = lerp.x;

        xOffset = (u64)(lerp.x) * bpp;
        yOffset = (u64)(lerp.y) * imgWidth * bpp;

        #ifdef DEBUG
        imgData[yOffset + xOffset + 0] = 255;
        imgData[yOffset + xOffset + 1] = 0;
        imgData[yOffset + xOffset + 2] = 0;
        continue;
        #endif

        imgData[yOffset + xOffset + 0] = 255;
        imgData[yOffset + xOffset + 1] = 255;
        imgData[yOffset + xOffset + 2] = 255;
    }

    // f32 step = 1.0f / 128.0f;
    // for(f32 time = 0; time < 1.0f; time += step)
    // {
    //     ffCoordinate lerp = ffLerpBezier(fro, to, inter, time);
    //
    //     xOffset = (u64)(lerp.x) * bpp;
    //     yOffset = (u64)(lerp.y) * imgWidth * bpp;
    //
    //     #ifdef DEBUG
    //     imgData[yOffset + xOffset + 0] = 255;
    //     imgData[yOffset + xOffset + 1] = 0;
    //     imgData[yOffset + xOffset + 2] = 0;
    //     continue;
    //     #endif
    //
    //     imgData[yOffset + xOffset + 0] = 255;
    //     imgData[yOffset + xOffset + 1] = 255;
    //     imgData[yOffset + xOffset + 2] = 255;
    // }
}

void ffDrawGlyph
(
    glyf *glyph,
    u08  *imgData,
    u64  imgWidth,
    f32  fontSize,
    u08  bpp,
    i16  offsetX,
    i16  offsetY
){
    // HACK: font size regulated here, which is... something.
    // TODO: actually use fontSize to regulate pixel font size!
    i16 s = 20;

    // TODO: hide thickness in release, really
    // #ifdef DEBUG
    u08 thickness = 1;
    // #endif

    u16 contourStart = 0;

    if(glyph->numberOfContours < 0)
    {
        FF_WARN("COMPOSITE GLYPHS UNHANDLED.");
        return;
    }

    for(u16 c = 0; c < glyph->numberOfContours; ++c)
    {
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

            currOnCurve = glyph->flags[i] & FF_FLAG_ON_CURVE_POINT;
            glyphPoint.x = offsetX + (glyph->xCoordinates[i] - glyph->xMin) / s;
            glyphPoint.y = offsetY + (glyph->yMax -
                                      glyph->yCoordinates[i] - glyph->yMin) / s;

            nextOnCurve = glyph->flags[j] & FF_FLAG_ON_CURVE_POINT;
            next.x = offsetX + (glyph->xCoordinates[j] - glyph->xMin) / s;
            next.y = offsetY + (glyph->yMax -
                               glyph->yCoordinates[j] - glyph->yMin) / s;

            afterNextOnCurve = glyph->flags[k] & FF_FLAG_ON_CURVE_POINT;
            afterNext.x = offsetX + (glyph->xCoordinates[k] - glyph->xMin) / s;
            afterNext.y = offsetY + (glyph->yMax -
                                    glyph->yCoordinates[k] - glyph->yMin) / s;

            u64 yOffset = 0;
            u64 xOffset = 0;
            #ifdef DEBUG
            for(u08 y = 0; y < thickness; ++y)
            {
                yOffset = (u64)(glyphPoint.y + y) * imgWidth * bpp;
                for(u08 x = 0; x < thickness; ++x)
                {
                    xOffset = (u64)(glyphPoint.x + x) * bpp;
                    if(currOnCurve)
                    {
                        imgData[yOffset + xOffset + 0] = 255;
                        imgData[yOffset + xOffset + 1] = 255;
                        imgData[yOffset + xOffset + 2] = 255;
                    }
                    else
                    {
                        imgData[yOffset + xOffset + 0] = 128;
                        imgData[yOffset + xOffset + 1] = 128;
                        imgData[yOffset + xOffset + 2] = 255;
                    }
                }
            }
            #endif

            if(currOnCurve && nextOnCurve)
            {
                FF_TRACE("ON -> ON");
                drawLine(glyphPoint, next, imgData, imgWidth, bpp);
            }
            else if(nextOnCurve)
            {
                FF_TRACE("SKIPPING");
                continue;
            }
            else if(currOnCurve && !nextOnCurve && afterNextOnCurve)
            {
                FF_TRACE("ON -> OFF -> ON");
                drawQuadCurve(glyphPoint, afterNext, next, imgData, imgWidth, bpp);
            }
            else if(currOnCurve && !nextOnCurve && !afterNextOnCurve)
            {
                FF_TRACE("ON -> OFF -> ON (derived)");

                ffCoordinate onCurve;
                onCurve.x = (next.x + afterNext.x) / 2;
                onCurve.y = (next.y + afterNext.y) / 2;
                drawQuadCurve(glyphPoint, onCurve, next, imgData, imgWidth, bpp);
            }
            else if(!currOnCurve && !nextOnCurve && afterNextOnCurve)
            {
                FF_TRACE("OFF -> OFF -> ON");

                ffCoordinate onCurve;
                onCurve.x = (glyphPoint.x + next.x) / 2;
                onCurve.y = (glyphPoint.y + next.y) / 2;
                drawQuadCurve(onCurve, afterNext, next, imgData, imgWidth, bpp);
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
                drawQuadCurve(onCurve, secondOnCurve, next, imgData, imgWidth, bpp);
            }
        }

        contourStart = contourEnd + 1;
    }
}
