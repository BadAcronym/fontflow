#include "fontflow.h"
#include "ff_print_macros.h"

#include "pd_dyn_arr.h"
#include "pd_int_types.h"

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
            u64 remainingWidth = imgWidth - currentWidth;

            if(nextWidth <= currentWidth)
            {
                FF_TRACE("skipping scanline skip from %"PRIu64" to %"PRIu64,
                         pixelOffsets[o], pixelOffsets[o + 1]);

                FF_TRACE("currentWidth:   %"PRIu64,   currentWidth);
                FF_TRACE("nextWidth:      %"PRIu64,      nextWidth);
                FF_TRACE("remainingWidth: %"PRIu64, remainingWidth);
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
