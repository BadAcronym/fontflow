#ifndef FONTFLOW_H
#define FONTFLOW_H

#include "pd_int_types.h"
#include "pd_string_view.h"

#define f_internal static
#define s_global   static

#define FF_BG0 0

#define FF_FLAG_ON_CURVE_POINT 0x01
#define FF_FLAG_X_SHORT_VECTOR 0x02
#define FF_FLAG_Y_SHORT_VECTOR 0x04
#define FF_FLAG_REPEAT         0x08
#define FF_FLAG_X_IS_SAME_POSX 0x10
#define FF_FLAG_Y_IS_SAME_POSY 0x20
#define FF_FLAG_OVERLAP_SIMPLE 0x40
#define FF_FLAG_RESERVED       0x80

typedef struct FFL
{
    i16 before;
    // unsure whether 'after' is u16 or i16, intuitively it's u16 tho
    u16 after;
}
FFL;

typedef struct SHR
{
    u16 firstCode;
    u16 entryCount;
    i16 idDelta;
    u16 idRangeOffset;
}
SHR;

typedef struct SMG
{
    u32 startCharCode;
    u32 endCharCode;
    u32 startGlyphID;
}
SMG;

typedef struct CMG
{
    u32 startCharCode;
    u32 endCharCode;
    u32 glyphID;
}
CMG;

typedef struct VSL
{
    u32 varSelector : 24;
    u32 defaultUVSOffset;
    u32 nonDefaultUVSOffset;
}
VSL;

typedef struct OffsetTable
{
    u32 scalerType;
    u16 numTables;
    u16 searchRange;
    u16 entrySelector;
    u16 rangeShift;
}
OffsetTable;

typedef struct TableEntry
{
    StringView tag;
    u32        checksum;
    u32        offset;
    u32        length;
}
TableEntry;

typedef struct CmapSubtableInfo
{
    u08 *subtableData;
    u64 subIndex;
    u16 subtableFormat;
    u16 platformID;
    u16 platformSpecificID;
}
CmapSubtableInfo;

typedef struct cmap
{
    u16 subtableFormat;
    u16 platformID;
    u16 platformSpecificID;

    u32 length;
    u32 language;

    // format 0
    u08 glyphIdArray8[256];

    // format 2
    u16 subHeaderKeys[256];
    SHR *subHeaders;

    // format 4
    u16 segCountX2;
    u16 searchRange;
    u16 entrySelector;
    u16 rangeShift;
    u16 *endCode;
    u16 *startCode;
    i16 *idDelta;
    u16 *idRangeOffset;

    // format 6
    u16 firstCode;
    u16 entryCount;

    // format 8
    u08 is32[8192];

    // format 8, 12, 13
    u32 numGroups;
    SMG *sequentialGroups;
    CMG *constantGroups;

    // format 10
    u32 startCharCode;
    u32 numChars;

    // format 14
    u32 numVarSelectorRecords;
    VSL *varSelector;

    // format 2, 4, 6, 10
    u16 *glyphIdArray16;
}
cmap;

typedef struct glyf
{
    u16 character;
    u16 numberOfPoints;
    i16 numberOfContours;
    i16 xMin;
    i16 yMin;
    i16 xMax;
    i16 yMax;
    u16 *endPtsOfContours;
    u16 instructionLength;
    u08 *instructions;
    u08 *flags;
    i16 *xCoordinates;
    i16 *yCoordinates;
}
glyf;

typedef struct head
{
    u16 majorVersion;
    u16 minorVersion;
    FFL fontRevision;
    u32 checksumAdjustment;
    u32 magicNumber;
    u16 flags;
    u16 unitsPerEm;
    i64 created;
    i64 modified;
    i16 xMin;
    i16 yMin;
    i16 xMax;
    i16 yMax;
    u16 macStyle;
    u16 lowestRecPPEM;
    i16 fontDirectionHint;
    i16 indexToLocFormat;
    i16 glyphDataFormat;
}
head;

typedef struct maxp
{
    FFL version;
    u16 numGlyphs;
    u16 maxPoints;
    u16 maxContours;
    u16 maxCompositePoints;
    u16 maxCompositeContours;
    u16 maxZones;
    u16 maxTwilightPoints;
    u16 maxStorage;
    u16 maxFunctionDefs;
    u16 maxInstructionDefs;
    u16 maxStackElements;
    u16 maxSizeOfInstructions;
    u16 maxComponentElements;
    u16 maxComponentDepth;
}
maxp;

typedef struct ffCoordinate
{
    i16 x;
    i16 y;
}
ffCoordinate;

typedef struct FontData
{
    u08  *data;
    cmap cmap;
    u08  *glyfData;
    head head;
    u16  *loca16;
    u32  *loca32;
    maxp maxp;
}
FontData;

extern void ffReadFont
(
    FontData *font
);

extern glyf* ffFindGlyphs
(
    FontData *font,
    u16      *arr
);

extern void readTable_cmap
(
    FontData   *font,
    TableEntry *entry
);

extern void readTable_glyf
(
    FontData   *font,
    TableEntry *entry
);

extern glyf readGlyph
(
    FontData *font,
    u32      glyph
);

extern void ffDrawGlyph32
(
    glyf *glyph,
    u32  *imgData,
    u64  imgWidth,
    f32  fontSize,
    u32  colour,
    u64  offsetX,
    u64  offsetY
);

#define FF_PLATFORM_ID_UNICODE   0
#define FF_PLATFORM_ID_MACINTOSH 1
#define FF_PLATFORM_ID_MICROSOFT 3

#endif
