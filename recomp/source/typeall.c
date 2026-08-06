#define QMAJIK_TURBO_CALL_HEADER "typcall.h"
#include "qconst.h"
/* Historical C1DE8 path, action, and effect translation unit. */

/* ===== Begin inlined source: typedata.c ===== */
#include "qapi.h"
/*
 * Type-definition data recovered from MAJIK.EXE segment 4CA5 (image
 * 0x4CA50).  master_variant_table is the master variant table: 129 entries of 33
 * bytes, indexed by a record's kind word (low fifteen bits); see
 * recomp/NAMING-catalog.md section 7 for the entry layout (divisor
 * +0x03, glyph +0x04, name +0x05, handlers +0x0d..+0x13).  The
 * master_variant_table_end blob that follows carries the handler table (at
 * +1584, image 0x4E121), message strings, and shared scratch words.
 * The initializer is generated serialized data.  Hexadecimal is retained in
 * this file because it exposes the byte image and relocation offsets rather
 * than executable numeric constants.  Its tail fields distinguish opaque
 * catalog payload runs from linker-relocated pointer slots; stable ordinals
 * preserve their generated ordering without inventing gameplay semantics.
 */

#include "qconst.h"
#include "typedata.h"

#define CATALOG_TAIL_POINTER(offset) \
    ((char far *)(&master_variant_table_end + \
                  ((offset) - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET)))

master_variant_catalog_entry near \
    master_variant_table[QMAJIK_MASTER_VARIANT_COUNT] = {
    {{0x01, 0x01, 0x01, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x19e5),
      {0x10, 0x00, 0x09, 0x10, 0x8a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x19f4),
      {0x10, 0x00, 0x09, 0x10, 0x8a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1a01),
      {0x10, 0x00, 0x09, 0x10, 0x8a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1a0e),
      {0x10, 0x00, 0x09, 0x10, 0x8a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1a1e),
      {0x10, 0x00, 0x09, 0x10, 0x8a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x02, 0x01, 0x01, 0x70},
      CATALOG_TAIL_POINTER(0x1a2c),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x04, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0x2b},
      CATALOG_TAIL_POINTER(0x1a3a),
      {0x00, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      CATALOG_TAIL_POINTER(0x1a41),
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0x70},
      CATALOG_TAIL_POINTER(0x1a49),
      {0x00, 0x00, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      CATALOG_TAIL_POINTER(0x1a50),
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0x70},
      CATALOG_TAIL_POINTER(0x1a57),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00},
      CATALOG_TAIL_POINTER(0x1a64),
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0x70},
      CATALOG_TAIL_POINTER(0x1a69),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1a77),
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0x70},
      CATALOG_TAIL_POINTER(0x1a7c),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1a8a),
      {0x00, 0x00}},
    {{0x01, 0x02, 0x01, 0x01, 0x70},
      CATALOG_TAIL_POINTER(0x1a96),
      {0x00, 0x11, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x30, 0x00, 0xfe, 0x03, 0xf4, 0x01},
      CATALOG_TAIL_POINTER(0x1aa5),
      {0x25, 0x00}},
    {{0x01, 0x01, 0x01, 0x05, 0xa7},
      CATALOG_TAIL_POINTER(0x1aad),
      {0x00, 0x00, 0x0d, 0x18, 0x88, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x05, 0xa7},
      CATALOG_TAIL_POINTER(0x1abe),
      {0x00, 0x00, 0x0d, 0x18, 0x88, 0x00, 0x00, 0x00, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x01, 0xa7},
      CATALOG_TAIL_POINTER(0x1acd),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x06, 0x7e},
      CATALOG_TAIL_POINTER(0x1adb),
      {0x00, 0x00, 0x09, 0x10, 0x75, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x19, 0x00},
      CATALOG_TAIL_POINTER(0x1ae7),
      {0x00, 0x00, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x00, 0x25, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x19, 0x00},
      CATALOG_TAIL_POINTER(0x1af7),
      {0x80, 0x00, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x00, 0x00, 0x17, 0x00, 0x25, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x06, 0x00},
      CATALOG_TAIL_POINTER(0x1b08),
      {0x00, 0x00, 0x09, 0x10, 0x75, 0x00, 0x67, 0x00, 0x68, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x01, 0x01, 0x10, 0x23},
      CATALOG_TAIL_POINTER(0x1b11),
      {0x00, 0x00, 0x00, 0x00, 0x88, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x02, 0x02, 0x01, 0x07, 0x7d},
      CATALOG_TAIL_POINTER(0x1b18),
      {0x00, 0x01, 0x09, 0x10, 0x75, 0x00, 0x2e, 0x00, 0x24, 0x00, 0x00, 0x00, 0x14, 0x80, 0xfe, 0x03, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1b20),
      {0x2d, 0x00}},
    {{0x03, 0x03, 0x02, 0x01, 0x2b},
      CATALOG_TAIL_POINTER(0x1b27),
      {0x02, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x99, 0x00, 0x08, 0x04, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1b31),
      {0x00, 0x00}},
    {{0x03, 0x03, 0x02, 0x01, 0x2b},
      CATALOG_TAIL_POINTER(0x1b3a),
      {0x42, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x9a, 0x00, 0x09, 0x04, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1b4a),
      {0x00, 0x00}},
    {{0x03, 0x03, 0x02, 0x01, 0x2b},
      CATALOG_TAIL_POINTER(0x1b51),
      {0x42, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x9b, 0x00, 0x0a, 0x04, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1b5d),
      {0x00, 0x00}},
    {{0x03, 0x03, 0x02, 0x01, 0x2b},
      CATALOG_TAIL_POINTER(0x1b67),
      {0x02, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x8f, 0x00, 0x00, 0x00, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1b75),
      {0x00, 0x00}},
    {{0x07, 0x07, 0x02, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1b7d),
      {0x00, 0x10, 0x00, 0x00, 0x6f, 0x00, 0x00, 0x00, 0xa3, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x00},
      0,
      {0x00, 0x00}},
    {{0x07, 0x0a, 0x02, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1b8c),
      {0x00, 0x10, 0x00, 0x00, 0x6f, 0x00, 0x00, 0x00, 0x53, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x07, 0x02, 0x01, 0x2b},
      CATALOG_TAIL_POINTER(0x1b99),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x56, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x03, 0x02, 0x01, 0x27},
      CATALOG_TAIL_POINTER(0x1ba4),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x06, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x05, 0x02, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1bb4),
      {0x00, 0x10, 0x09, 0x10, 0x75, 0x00, 0x0e, 0x00, 0x39, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      CATALOG_TAIL_POINTER(0x1bbc),
      {0x00, 0x00}},
    {{0x03, 0x03, 0x02, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1bc5),
      {0x02, 0x01, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x32, 0x00, 0x00, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x1bd4),
      {0x00, 0x00}},
    {{0x03, 0x03, 0x02, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1be5),
      {0x00, 0x11, 0x05, 0x10, 0x88, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x4a, 0x00, 0x14, 0x04, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1beb),
      {0x27, 0x00}},
    {{0x03, 0x04, 0x02, 0x10, 0x23},
      CATALOG_TAIL_POINTER(0x1bf3),
      {0x08, 0x00, 0x05, 0x18, 0x88, 0x00, 0x00, 0x00, 0x12, 0x00, 0x0f, 0x00, 0x13, 0x80, 0x00, 0x00, 0x0a, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x04, 0x02, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1c00),
      {0x00, 0x00, 0x58, 0x06, 0x75, 0x00, 0x00, 0x00, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x03, 0x02, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1c0c),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x03, 0x02, 0x01, 0x70},
      CATALOG_TAIL_POINTER(0x1c18),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x5d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x07, 0x02, 0x01, 0x2b},
      CATALOG_TAIL_POINTER(0x1c25),
      {0x00, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x5e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x05, 0x05, 0x02, 0x01, 0x2b},
      CATALOG_TAIL_POINTER(0x1c32),
      {0x00, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x05, 0x06, 0x03, 0x01, 0x7e},
      CATALOG_TAIL_POINTER(0x1c38),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x05, 0x06, 0x03, 0x01, 0x70},
      CATALOG_TAIL_POINTER(0x1c43),
      {0x00, 0x11, 0x05, 0x10, 0x87, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x4b, 0x00, 0xfe, 0x03, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1c4d),
      {0x03, 0x00}},
    {{0x05, 0x04, 0x03, 0x19, 0x00},
      CATALOG_TAIL_POINTER(0x1c57),
      {0x00, 0x00, 0x88, 0x10, 0x75, 0x00, 0x19, 0x00, 0x00, 0x00, 0x15, 0x00, 0x10, 0x80, 0x00, 0x00, 0xdc, 0x05},
      CATALOG_TAIL_POINTER(0x1c6f),
      {0x00, 0x00}},
    {{0x05, 0x04, 0x03, 0x19, 0x00},
      CATALOG_TAIL_POINTER(0x1c78),
      {0x80, 0x00, 0x48, 0x00, 0x75, 0x00, 0x19, 0x00, 0x00, 0x00, 0x18, 0x00, 0x11, 0x80, 0x00, 0x00, 0xe8, 0x03},
      CATALOG_TAIL_POINTER(0x1c8f),
      {0x00, 0x00}},
    {{0x05, 0x05, 0x03, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1c93),
      {0x00, 0x00, 0x05, 0x10, 0x88, 0x00, 0x2b, 0x00, 0x2a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x05, 0x04, 0x03, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1c9f),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x05, 0x04, 0x03, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1ca7),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x05, 0x06, 0x03, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1cb1),
      {0x00, 0x01, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x39, 0x00, 0x00, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x1cc1),
      {0x00, 0x00}},
    {{0x05, 0x04, 0x03, 0x19, 0x00},
      CATALOG_TAIL_POINTER(0x1cca),
      {0x00, 0x00, 0x0d, 0x18, 0x88, 0x00, 0x00, 0x00, 0x00, 0x00, 0x9c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1cd3),
      {0x00, 0x00}},
    {{0x07, 0x06, 0x04, 0x05, 0x23},
      CATALOG_TAIL_POINTER(0x1cdc),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x13, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x07, 0x06, 0x04, 0x05, 0x23},
      CATALOG_TAIL_POINTER(0x1ce2),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x07, 0x06, 0x04, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1ce9),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x1d, 0x00, 0x48, 0x00, 0x00, 0x00, 0x3e, 0x00, 0x02, 0x04, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x07, 0x06, 0x04, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1cef),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x1d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3d, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x07, 0x07, 0x04, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1cf7),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x21, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x07, 0x06, 0x04, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1cff),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x29, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x07, 0x07, 0x04, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1d08),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x07, 0x07, 0x04, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1d16),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x49, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x09, 0x04, 0x06, 0x7d},
      CATALOG_TAIL_POINTER(0x1d25),
      {0x00, 0x00, 0x0d, 0x18, 0x89, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x41, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x09, 0x04, 0x06, 0x7e},
      CATALOG_TAIL_POINTER(0x1d33),
      {0x00, 0x00, 0x0d, 0x18, 0x89, 0x00, 0x08, 0x00, 0x23, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x09, 0x04, 0x06, 0x27},
      CATALOG_TAIL_POINTER(0x1d41),
      {0x00, 0x00, 0x0d, 0x18, 0x89, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x07, 0x04, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1d54),
      {0x00, 0x00, 0x00, 0x00, 0x59, 0x00, 0x00, 0x00, 0x5a, 0x00, 0x00, 0x00, 0x3a, 0x80, 0x00, 0x00, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1d5c),
      {0x00, 0x00}},
    {{0x09, 0x07, 0x04, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1d61),
      {0x00, 0x00, 0x00, 0x00, 0x59, 0x00, 0x00, 0x00, 0x5a, 0x00, 0x00, 0x00, 0x3b, 0x80, 0x00, 0x00, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1d69),
      {0x00, 0x00}},
    {{0x09, 0x05, 0x04, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1d6e),
      {0x10, 0x00, 0x00, 0x00, 0x89, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x09, 0x05, 0x06, 0x7d},
      CATALOG_TAIL_POINTER(0x1d7a),
      {0x00, 0x00, 0x05, 0x10, 0x88, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x41, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x09, 0x05, 0x06, 0x7e},
      CATALOG_TAIL_POINTER(0x1d89),
      {0x00, 0x00, 0x05, 0x10, 0x88, 0x00, 0x08, 0x00, 0x23, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x09, 0x05, 0x06, 0x27},
      CATALOG_TAIL_POINTER(0x1d98),
      {0x00, 0x00, 0x05, 0x10, 0x88, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x08, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x0a, 0x05, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1dac),
      {0x00, 0x00, 0x58, 0x06, 0x75, 0x00, 0x1b, 0x00, 0x1a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x0a, 0x05, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1dbb),
      {0x00, 0x53, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x5b, 0x00, 0x20, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x1dc9),
      {0x00, 0x00}},
    {{0x09, 0x0a, 0x05, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1dd3),
      {0x00, 0x53, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x5c, 0x00, 0x40, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x1de2),
      {0x00, 0x00}},
    {{0x09, 0x07, 0x05, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1df8),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x5b, 0x00, 0x00, 0x00, 0x9e, 0x00, 0x00, 0x00, 0x0a, 0x00},
      0,
      {0x90, 0x00}},
    {{0x09, 0x07, 0x05, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1e0b),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x5b, 0x00, 0x00, 0x00, 0x9d, 0x00, 0x00, 0x00, 0x0a, 0x00},
      0,
      {0x91, 0x00}},
    {{0x09, 0x07, 0x05, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1e1e),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x66, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0a, 0x0c, 0x06, 0x05, 0x70},
      CATALOG_TAIL_POINTER(0x1e2d),
      {0x00, 0x11, 0x05, 0x10, 0x88, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x4b, 0x00, 0x14, 0x04, 0x0a, 0x00},
      CATALOG_TAIL_POINTER(0x1c4d),
      {0x03, 0x00}},
    {{0x0a, 0x0a, 0x06, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1e3c),
      {0x00, 0x00, 0x0d, 0x18, 0x87, 0x00, 0x00, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      CATALOG_TAIL_POINTER(0x1e42),
      {0x00, 0x00}},
    {{0x0a, 0x0a, 0x06, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1e49),
      {0x00, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0a, 0x0a, 0x06, 0x10, 0x00},
      CATALOG_TAIL_POINTER(0x1e56),
      {0x08, 0x00, 0x05, 0x10, 0x88, 0x00, 0x00, 0x00, 0x13, 0x00, 0x0f, 0x00, 0x2f, 0x80, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0a, 0x0a, 0x06, 0x0f, 0x00},
      CATALOG_TAIL_POINTER(0x1e62),
      {0x08, 0x00, 0x05, 0x10, 0x88, 0x00, 0x00, 0x00, 0x11, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0a, 0x0a, 0x06, 0x0f, 0x00},
      CATALOG_TAIL_POINTER(0x1e6e),
      {0x08, 0x00, 0x05, 0x10, 0x88, 0x00, 0x00, 0x00, 0x13, 0x00, 0x10, 0x00, 0x2f, 0x80, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0a, 0x0a, 0x06, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1e79),
      {0x22, 0x01, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x5b, 0x04, 0x10, 0x04, 0x2c, 0x01},
      CATALOG_TAIL_POINTER(0x1e86),
      {0x00, 0x00}},
    {{0x0a, 0x0a, 0x06, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x1e96),
      {0x00, 0x00, 0xa5, 0x08, 0x47, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0f, 0x0c, 0x07, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1ea9),
      {0x00, 0x10, 0x00, 0x00, 0x87, 0x00, 0x00, 0x00, 0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0f, 0x0c, 0x07, 0x05, 0x7e},
      CATALOG_TAIL_POINTER(0x1eb7),
      {0x00, 0x00, 0x05, 0x10, 0x87, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0f, 0x0c, 0x07, 0x05, 0x27},
      CATALOG_TAIL_POINTER(0x1ec1),
      {0x00, 0x00, 0x05, 0x10, 0x87, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0f, 0x0c, 0x07, 0x05, 0x7d},
      CATALOG_TAIL_POINTER(0x1ed1),
      {0x00, 0x00, 0x05, 0x10, 0x87, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x14, 0x10, 0x07, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1edc),
      {0x00, 0x00, 0x00, 0x00, 0x45, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0f, 0x0a, 0x07, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1eec),
      {0x00, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x14, 0x0c, 0x07, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1efc),
      {0x00, 0x10, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x51, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0f, 0x0a, 0x07, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x1f06),
      {0x00, 0x91, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x8c, 0x00, 0x10, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x1f0b),
      {0x00, 0x00}},
    {{0x0f, 0x09, 0x07, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1f14),
      {0x10, 0x00, 0x09, 0x10, 0x8a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x0f, 0x09, 0x07, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1f22),
      {0x00, 0x91, 0x05, 0x08, 0x87, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x90, 0x00, 0x20, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x1f2c),
      {0x00, 0x00}},
    {{0x0f, 0x0c, 0x07, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1f34),
      {0x00, 0x00, 0x00, 0x00, 0x9d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f44),
      {0x00, 0x00, 0x09, 0x10, 0x0b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f4b),
      {0x00, 0x00, 0x09, 0x10, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f50),
      {0x00, 0x00, 0x09, 0x10, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f55),
      {0x00, 0x00, 0x09, 0x10, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f5b),
      {0x00, 0x00, 0x09, 0x10, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f61),
      {0x00, 0x00, 0x09, 0x10, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f67),
      {0x00, 0x00, 0x09, 0x10, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f70),
      {0x00, 0x00, 0x09, 0x10, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f80),
      {0x00, 0x00, 0xa5, 0x08, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x1f8f),
      {0x00, 0x00, 0xc8, 0x08, 0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1f98),
      {0x02, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x1fa5),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1fb4),
      {0x02, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x41, 0x00, 0x00, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x1fc1),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1fd0),
      {0x02, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x1fe2),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x1ff6),
      {0x02, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x2a, 0x00, 0x00, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x2003),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x200e),
      {0x02, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x62, 0x00, 0x00, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x201c),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2022),
      {0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x202d),
      {0xc2, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x78, 0x00, 0x18, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x2034),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2039),
      {0x42, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x6e, 0x00, 0x06, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x2043),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x204a),
      {0x42, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x6f, 0x00, 0x1e, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x2055),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x205c),
      {0x42, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x71, 0x00, 0x1b, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x206a),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2076),
      {0x42, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x72, 0x00, 0x60, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x207e),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2083),
      {0x42, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x70, 0x00, 0x61, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x2091),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2098),
      {0x42, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x73, 0x00, 0x62, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x20a2),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x20a7),
      {0x42, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xb0, 0x00, 0x18, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x20b1),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x20b6),
      {0xc2, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xaa, 0x00, 0x06, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x20c0),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x20c5),
      {0xc2, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xab, 0x00, 0x1e, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x20d1),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x20d8),
      {0xc2, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xad, 0x00, 0x1b, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x20e3),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x20ea),
      {0xc2, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xae, 0x00, 0x60, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x20f9),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2101),
      {0xc2, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xac, 0x00, 0x61, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x210c),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2112),
      {0xc2, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xaf, 0x00, 0x62, 0x04, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x211c),
      {0x00, 0x00}},
    {{0x01, 0x00, 0x08, 0x1e, 0x00},
      CATALOG_TAIL_POINTER(0x2121),
      {0x00, 0x00, 0x89, 0x80, 0x3d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x01, 0x08, 0x07, 0x00},
      CATALOG_TAIL_POINTER(0x212d),
      {0x00, 0x00, 0xa5, 0x08, 0x87, 0x00, 0x00, 0x00, 0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x213d),
      {0x00, 0x02, 0xa5, 0x08, 0x87, 0x00, 0x00, 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2149),
      {0x00, 0x02, 0xa5, 0x08, 0x87, 0x00, 0x00, 0x00, 0x3f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2154),
      {0x00, 0x02, 0x09, 0x10, 0x87, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x09, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2160),
      {0x00, 0x00, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x216b),
      {0x00, 0x00, 0xa5, 0x08, 0x87, 0x00, 0x00, 0x00, 0x44, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x14, 0x01, 0x08, 0x05, 0x00},
      CATALOG_TAIL_POINTER(0x217a),
      {0x00, 0x00, 0x48, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
      0,
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x2188),
      {0x0a, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x5e, 0x00, 0x00, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x2199),
      {0x00, 0x00}},
    {{0x03, 0x01, 0x08, 0x01, 0x00},
      CATALOG_TAIL_POINTER(0x21ac),
      {0x0a, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x7e, 0x00, 0x00, 0x00, 0x14, 0x00},
      CATALOG_TAIL_POINTER(0x21b9),
      {0x00, 0x00}},
};

/*
 * Remainder of the type-definition segment, with every embedded far
 * pointer expressed as a linker fixup: data pointers are master_variant_table-
 * relative and code pointers name the recovered handler functions.
 */

unsigned char near master_variant_table_end =
    QMAJIK_MASTER_VARIANT_TRAILING_BYTE;
typedef struct recovered_type_catalog {
    unsigned char catalog_bytes_0000[37];
    void far *catalog_pointer_0001;
    unsigned char catalog_bytes_0002[18];
    void far *catalog_pointer_0003;
    unsigned char catalog_bytes_0004[7];
    void far *catalog_pointer_0005;
    unsigned char catalog_bytes_0006[18];
    void far *catalog_pointer_0007;
    unsigned char catalog_bytes_0008[7];
    void far *catalog_pointer_0009;
    unsigned char catalog_bytes_0010[18];
    void far *catalog_pointer_0011;
    unsigned char catalog_bytes_0012[7];
    void far *catalog_pointer_0013;
    unsigned char catalog_bytes_0014[29];
    void far *catalog_pointer_0015;
    unsigned char catalog_bytes_0016[29];
    void far *catalog_pointer_0017;
    unsigned char catalog_bytes_0018[29];
    void far *catalog_pointer_0019;
    unsigned char catalog_bytes_0020[29];
    void far *catalog_pointer_0021;
    unsigned char catalog_bytes_0022[29];
    void far *catalog_pointer_0023;
    unsigned char catalog_bytes_0024[18];
    void far *catalog_pointer_0025;
    unsigned char catalog_bytes_0026[7];
    void far *catalog_pointer_0027;
    unsigned char catalog_bytes_0028[18];
    void far *catalog_pointer_0029;
    unsigned char catalog_bytes_0030[7];
    void far *catalog_pointer_0031;
    unsigned char catalog_bytes_0032[29];
    void far *catalog_pointer_0033;
    unsigned char catalog_bytes_0034[18];
    void far *catalog_pointer_0035;
    unsigned char catalog_bytes_0036[7];
    void far *catalog_pointer_0037;
    unsigned char catalog_bytes_0038[29];
    void far *catalog_pointer_0039;
    unsigned char catalog_bytes_0040[18];
    void far *catalog_pointer_0041;
    unsigned char catalog_bytes_0042[7];
    void far *catalog_pointer_0043;
    unsigned char catalog_bytes_0044[29];
    void far *catalog_pointer_0045;
    unsigned char catalog_bytes_0046[29];
    void far *catalog_pointer_0047;
    unsigned char catalog_bytes_0048[29];
    void far *catalog_pointer_0049;
    unsigned char catalog_bytes_0050[29];
    void far *catalog_pointer_0051;
    unsigned char catalog_bytes_0052[29];
    void far *catalog_pointer_0053;
    unsigned char catalog_bytes_0054[29];
    void far *catalog_pointer_0055;
    unsigned char catalog_bytes_0056[29];
    void far *catalog_pointer_0057;
    unsigned char catalog_bytes_0058[29];
    void far *catalog_pointer_0059;
    unsigned char catalog_bytes_0060[29];
    void far *catalog_pointer_0061;
    unsigned char catalog_bytes_0062[18];
    void far *catalog_pointer_0063;
    unsigned char catalog_bytes_0064[7];
    void far *catalog_pointer_0065;
    unsigned char catalog_bytes_0066[18];
    void far *catalog_pointer_0067;
    unsigned char catalog_bytes_0068[7];
    void far *catalog_pointer_0069;
    unsigned char catalog_bytes_0070[18];
    void far *catalog_pointer_0071;
    unsigned char catalog_bytes_0072[7];
    void far *catalog_pointer_0073;
    unsigned char catalog_bytes_0074[18];
    void far *catalog_pointer_0075;
    unsigned char catalog_bytes_0076[7];
    void far *catalog_pointer_0077;
    unsigned char catalog_bytes_0078[29];
    void far *catalog_pointer_0079;
    unsigned char catalog_bytes_0080[29];
    void far *catalog_pointer_0081;
    unsigned char catalog_bytes_0082[29];
    void far *catalog_pointer_0083;
    unsigned char catalog_bytes_0084[29];
    void far *catalog_pointer_0085;
    unsigned char catalog_bytes_0086[29];
    void far *catalog_pointer_0087;
    unsigned char catalog_bytes_0088[18];
    void far *catalog_pointer_0089;
    unsigned char catalog_bytes_0090[7];
    void far *catalog_pointer_0091;
    unsigned char catalog_bytes_0092[29];
    void far *catalog_pointer_0093;
    unsigned char catalog_bytes_0094[18];
    void far *catalog_pointer_0095;
    unsigned char catalog_bytes_0096[7];
    void far *catalog_pointer_0097;
    unsigned char catalog_bytes_0098[18];
    void far *catalog_pointer_0099;
    unsigned char catalog_bytes_0100[7];
    void far *catalog_pointer_0101;
    unsigned char catalog_bytes_0102[18];
    void far *catalog_pointer_0103;
    unsigned char catalog_bytes_0104[7];
    void far *catalog_pointer_0105;
    unsigned char catalog_bytes_0106[29];
    void far *catalog_pointer_0107;
    unsigned char catalog_bytes_0108[29];
    void far *catalog_pointer_0109;
    unsigned char catalog_bytes_0110[29];
    void far *catalog_pointer_0111;
    unsigned char catalog_bytes_0112[18];
    void far *catalog_pointer_0113;
    unsigned char catalog_bytes_0114[7];
    void far *catalog_pointer_0115;
    unsigned char catalog_bytes_0116[29];
    void far *catalog_pointer_0117;
    unsigned char catalog_bytes_0118[18];
    void far *catalog_pointer_0119;
    unsigned char catalog_bytes_0120[7];
    void far *catalog_pointer_0121;
    unsigned char catalog_bytes_0122[29];
    void far *catalog_pointer_0123;
    unsigned char catalog_bytes_0124[29];
    void far *catalog_pointer_0125;
    unsigned char catalog_bytes_0126[29];
    void far *catalog_pointer_0127;
    unsigned char catalog_bytes_0128[28];
    void far *catalog_pointer_0129;
    void far *catalog_pointer_0130;
    void far *catalog_pointer_0131;
    void far *catalog_pointer_0132;
    void far *catalog_pointer_0133;
    void far *catalog_pointer_0134;
    void far *catalog_pointer_0135;
    void far *catalog_pointer_0136;
    void far *catalog_pointer_0137;
    void far *catalog_pointer_0138;
    void far *catalog_pointer_0139;
    void far *catalog_pointer_0140;
    void far *catalog_pointer_0141;
    void far *catalog_pointer_0142;
    void far *catalog_pointer_0143;
    void far *catalog_pointer_0144;
    void far *catalog_pointer_0145;
    void far *catalog_pointer_0146;
    void far *catalog_pointer_0147;
    void far *catalog_pointer_0148;
    void far *catalog_pointer_0149;
    void far *catalog_pointer_0150;
    void far *catalog_pointer_0151;
    void far *catalog_pointer_0152;
    void far *catalog_pointer_0153;
    void far *catalog_pointer_0154;
    void far *catalog_pointer_0155;
    void far *catalog_pointer_0156;
    void far *catalog_pointer_0157;
    void far *catalog_pointer_0158;
    void far *catalog_pointer_0159;
    void far *catalog_pointer_0160;
    void far *catalog_pointer_0161;
    void far *catalog_pointer_0162;
    void far *catalog_pointer_0163;
    void far *catalog_pointer_0164;
    void far *catalog_pointer_0165;
    void far *catalog_pointer_0166;
    void far *catalog_pointer_0167;
    void far *catalog_pointer_0168;
    void far *catalog_pointer_0169;
    void far *catalog_pointer_0170;
    void far *catalog_pointer_0171;
    void far *catalog_pointer_0172;
    void far *catalog_pointer_0173;
    void far *catalog_pointer_0174;
    void far *catalog_pointer_0175;
    void far *catalog_pointer_0176;
    void far *catalog_pointer_0177;
    void far *catalog_pointer_0178;
    void far *catalog_pointer_0179;
    void far *catalog_pointer_0180;
    void far *catalog_pointer_0181;
    void far *catalog_pointer_0182;
    void far *catalog_pointer_0183;
    void far *catalog_pointer_0184;
    void far *catalog_pointer_0185;
    void far *catalog_pointer_0186;
    void far *catalog_pointer_0187;
    void far *catalog_pointer_0188;
    void far *catalog_pointer_0189;
    void far *catalog_pointer_0190;
    void far *catalog_pointer_0191;
    void far *catalog_pointer_0192;
    void far *catalog_pointer_0193;
    void far *catalog_pointer_0194;
    void far *catalog_pointer_0195;
    void far *catalog_pointer_0196;
    void far *catalog_pointer_0197;
    void far *catalog_pointer_0198;
    void far *catalog_pointer_0199;
    void far *catalog_pointer_0200;
    void far *catalog_pointer_0201;
    void far *catalog_pointer_0202;
    void far *catalog_pointer_0203;
    void far *catalog_pointer_0204;
    void far *catalog_pointer_0205;
    void far *catalog_pointer_0206;
    void far *catalog_pointer_0207;
    void far *catalog_pointer_0208;
    void far *catalog_pointer_0209;
    void far *catalog_pointer_0210;
    void far *catalog_pointer_0211;
    void far *catalog_pointer_0212;
    void far *catalog_pointer_0213;
    void far *catalog_pointer_0214;
    void far *catalog_pointer_0215;
    void far *catalog_pointer_0216;
    void far *catalog_pointer_0217;
    void far *catalog_pointer_0218;
    void far *catalog_pointer_0219;
    void far *catalog_pointer_0220;
    void far *catalog_pointer_0221;
    void far *catalog_pointer_0222;
    void far *catalog_pointer_0223;
    void far *catalog_pointer_0224;
    void far *catalog_pointer_0225;
    void far *catalog_pointer_0226;
    void far *catalog_pointer_0227;
    void far *catalog_pointer_0228;
    void far *catalog_pointer_0229;
    void far *catalog_pointer_0230;
    void far *catalog_pointer_0231;
    void far *catalog_pointer_0232;
    void far *catalog_pointer_0233;
    void far *catalog_pointer_0234;
    void far *catalog_pointer_0235;
    void far *catalog_pointer_0236;
    void far *catalog_pointer_0237;
    void far *catalog_pointer_0238;
    void far *catalog_pointer_0239;
    void far *catalog_pointer_0240;
    void far *catalog_pointer_0241;
    void far *catalog_pointer_0242;
    void far *catalog_pointer_0243;
    void far *catalog_pointer_0244;
    void far *catalog_pointer_0245;
    void far *catalog_pointer_0246;
    void far *catalog_pointer_0247;
    void far *catalog_pointer_0248;
    void far *catalog_pointer_0249;
    void far *catalog_pointer_0250;
    void far *catalog_pointer_0251;
    void far *catalog_pointer_0252;
    void far *catalog_pointer_0253;
    void far *catalog_pointer_0254;
    void far *catalog_pointer_0255;
    void far *catalog_pointer_0256;
    void far *catalog_pointer_0257;
    void far *catalog_pointer_0258;
    void far *catalog_pointer_0259;
    void far *catalog_pointer_0260;
    void far *catalog_pointer_0261;
    void far *catalog_pointer_0262;
    void far *catalog_pointer_0263;
    void far *catalog_pointer_0264;
    void far *catalog_pointer_0265;
    void far *catalog_pointer_0266;
    void far *catalog_pointer_0267;
    void far *catalog_pointer_0268;
    void far *catalog_pointer_0269;
    void far *catalog_pointer_0270;
    void far *catalog_pointer_0271;
    void far *catalog_pointer_0272;
    void far *catalog_pointer_0273;
    void far *catalog_pointer_0274;
    void far *catalog_pointer_0275;
    void far *catalog_pointer_0276;
    void far *catalog_pointer_0277;
    void far *catalog_pointer_0278;
    void far *catalog_pointer_0279;
    void far *catalog_pointer_0280;
    void far *catalog_pointer_0281;
    void far *catalog_pointer_0282;
    void far *catalog_pointer_0283;
    void far *catalog_pointer_0284;
    void far *catalog_pointer_0285;
    void far *catalog_pointer_0286;
    void far *catalog_pointer_0287;
    void far *catalog_pointer_0288;
    void far *catalog_pointer_0289;
    void far *catalog_pointer_0290;
    void far *catalog_pointer_0291;
    void far *catalog_pointer_0292;
    void far *catalog_pointer_0293;
    void far *catalog_pointer_0294;
    void far *catalog_pointer_0295;
    void far *catalog_pointer_0296;
    void far *catalog_pointer_0297;
    void far *catalog_pointer_0298;
    void far *catalog_pointer_0299;
    void far *catalog_pointer_0300;
    void far *catalog_pointer_0301;
    void far *catalog_pointer_0302;
    void far *catalog_pointer_0303;
    void far *catalog_pointer_0304;
    void far *catalog_pointer_0305;
    void far *catalog_pointer_0306;
    void far *catalog_pointer_0307;
    void far *catalog_pointer_0308;
    void far *catalog_pointer_0309;
    void far *catalog_pointer_0310;
    void far *catalog_pointer_0311;
    void far *catalog_pointer_0312;
    void far *catalog_pointer_0313;
    void far *catalog_pointer_0314;
    void far *catalog_pointer_0315;
    void far *catalog_pointer_0316;
    void far *catalog_pointer_0317;
    void far *catalog_pointer_0318;
    unsigned char catalog_bytes_0319[3283];
} recovered_type_catalog;
static recovered_type_catalog recovered_type_catalog_tail = {
    {
        0x01, 0x08, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x03, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x21c8),
    {
        0x00, 0x50, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x85, 0x00, 0x08,
        0x00, 0x14, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x21db),
    {
        0x00, 0x00, 0x01, 0x00, 0x08, 0x1e, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x21e7),
    {
        0x00, 0x10, 0x09, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x86, 0x00, 0xfe,
        0x03, 0x02, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x21f3),
    {
        0x8d, 0x00, 0x03, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x21fe),
    {
        0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x87, 0x00, 0x00,
        0x00, 0x14, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2212),
    {
        0x00, 0x00, 0x03, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x1a08),
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x08, 0x1e, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x221b),
    {
        0x00, 0x00, 0x00, 0x80, 0x4c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x08, 0x05, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2226),
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x08, 0x05, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2231),
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x08, 0x05, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x223c),
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2249),
    {
        0x00, 0x91, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x26, 0x00, 0x80,
        0x00, 0x0a, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2258),
    {
        0x00, 0x00, 0x03, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2260),
    {
        0x00, 0x11, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x89, 0x00, 0x00,
        0x00, 0x0a, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x226b),
    {
        0x00, 0x00, 0x01, 0x00, 0x08, 0x1e, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2274),
    {
        0x00, 0x00, 0xa5, 0x08, 0x4f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2283),
    {
        0x02, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x8a, 0x00, 0x00,
        0x00, 0x28, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2295),
    {
        0x00, 0x00, 0x01, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x22ae),
    {
        0x08, 0x11, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x8b, 0x00, 0xfe,
        0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x50, 0x00, 0x01, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x22bf),
    {
        0x08, 0x10, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x4e, 0x80, 0x17,
        0x04, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x22c8),
    {
        0x87, 0x00, 0x01, 0x00, 0x08, 0x1e, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x22d3),
    {
        0x00, 0x00, 0x00, 0x80, 0x52, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x22e1),
    {
        0x00, 0x00, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x54, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x22e8),
    {
        0x01, 0x00, 0xa5, 0x08, 0x8a, 0x00, 0x00, 0x00, 0x55, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x22f5),
    {
        0x00, 0x00, 0x0d, 0x11, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2301),
    {
        0x00, 0x00, 0xa5, 0x08, 0x87, 0x00, 0x00, 0x00, 0x00, 0x00, 0x58, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2310),
    {
        0x00, 0x00, 0xa5, 0x08, 0x87, 0x00, 0x00, 0x00, 0x57, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x231c),
    {
        0x00, 0x00, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x61, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x232a),
    {
        0x00, 0x00, 0x09, 0x10, 0x75, 0x00, 0x62, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x01, 0x08, 0x07, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2336),
    {
        0x00, 0x00, 0xa5, 0x08, 0x87, 0x00, 0x00, 0x00, 0x00, 0x00, 0x63, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x03, 0x08, 0x01, 0x2b,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2341),
    {
        0x82, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xa1, 0x00, 0x08,
        0x04, 0x14, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x20d1),
    {
        0x00, 0x00, 0x03, 0x03, 0x08, 0x01, 0x2b,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x234f),
    {
        0xc2, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xa2, 0x00, 0x09,
        0x04, 0x14, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x235a),
    {
        0x00, 0x00, 0x03, 0x03, 0x08, 0x01, 0x2b,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2366),
    {
        0xc2, 0x00, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xa3, 0x00, 0x0a,
        0x04, 0x14, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2375),
    {
        0x00, 0x00, 0x03, 0x03, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2380),
    {
        0x40, 0x54, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x96, 0x00, 0x10,
        0x00, 0x14, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x238f),
    {
        0x00, 0x00, 0x0f, 0x0c, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x239b),
    {
        0x00, 0x10, 0x00, 0x00, 0x87, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x0c, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x23b2),
    {
        0x00, 0x10, 0x00, 0x00, 0x87, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14,
        0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x0c, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x23cb),
    {
        0x00, 0x10, 0x00, 0x00, 0x87, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14,
        0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x0c, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x23e4),
    {
        0x00, 0x10, 0x00, 0x00, 0x87, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14,
        0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x0c, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x23fc),
    {
        0x00, 0x00, 0x00, 0x00, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2405),
    {
        0x02, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x5d, 0x00, 0x02,
        0x00, 0x14, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2414),
    {
        0x00, 0x00, 0x0f, 0x0c, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x241f),
    {
        0x00, 0x10, 0x00, 0x00, 0x87, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07,
        0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x03, 0x08, 0x01, 0x2b,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x242e),
    {
        0x40, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0xa2, 0x00, 0x00, 0x00, 0x99, 0x00, 0x08,
        0x04, 0x0a, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x243e),
    {
        0x00, 0x00, 0x03, 0x03, 0x08, 0x01, 0x2b,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2448),
    {
        0x40, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0xa2, 0x00, 0x00, 0x00, 0x9a, 0x00, 0x09,
        0x04, 0x0a, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x243e),
    {
        0x00, 0x00, 0x03, 0x03, 0x08, 0x01, 0x2b,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2458),
    {
        0x40, 0x00, 0x48, 0x00, 0x75, 0x00, 0x00, 0x00, 0xa2, 0x00, 0x00, 0x00, 0x9b, 0x00, 0x0a,
        0x04, 0x0a, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x243e),
    {
        0x00, 0x00, 0x01, 0x00, 0x08, 0x1e, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x246d),
    {
        0x00, 0x00, 0xfd, 0x08, 0xa8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x08, 0x1e, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2479),
    {
        0x00, 0x00, 0x09, 0x00, 0xa9, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2486),
    {
        0x00, 0x00, 0xa5, 0x08, 0x87, 0x00, 0x00, 0x00, 0x00, 0x00, 0xaa, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x2495),
    {
        0x00, 0x11, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0xa8, 0x00, 0x00,
        0x00, 0x0a, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x24a0),
    {
        0x00, 0x00, 0x01, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x24ad),
    {
        0x00, 0x11, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0xab, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x24bd),
    {
        0x00, 0x91, 0x09, 0x10, 0x75, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x83, 0x00, 0x40,
        0x00, 0x28, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x24c9),
    {
        0x00, 0x00, 0x03, 0x04, 0x08, 0x10, 0x23,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x24cf),
    {
        0x08, 0x00, 0x05, 0x18, 0x88, 0x00, 0x00, 0x00, 0xb0, 0x00, 0x0f, 0x00, 0xb1, 0x00, 0x00,
        0x00, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x04, 0x08, 0x10, 0x23,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x24da),
    {
        0x08, 0x00, 0x05, 0x10, 0x88, 0x00, 0x00, 0x00, 0x39, 0x00, 0x0f, 0x00, 0x1d, 0x80, 0x00,
        0x00, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x04, 0x08, 0x10, 0x23,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x24e8),
    {
        0x08, 0x00, 0x05, 0x18, 0x88, 0x00, 0x00, 0x00, 0x14, 0x00, 0x0f, 0x00, 0x30, 0x80, 0x00,
        0x00, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x05, 0x08, 0x01, 0x00,
    },
    (void far *)((unsigned char far *)master_variant_table + 0x24f5),
    {
        0x10, 0x00, 0x00, 0x00, 0x89, 0x00, 0x00, 0x00, 0x00, 0x00, 0xaf, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    },
    (void far *)apply_blessing,
    (void far *)apply_actor_curse,
    (void far *)update_paralyzed_actor,
    (void far *)adjust_scrolling_view,
    (void far *)apply_definition_spell,
    (void far *)process_flinch,
    (void far *)create_map_field,
    (void far *)apply_range_gated_effect,
    (void far *)resolve_actor_cast,
    (void far *)throw_actor_item,
    (void far *)process_target_interaction,
    (void far *)confused_wander_or_pursue_tick,
    (void far *)apply_fear,
    (void far *)create_poison_effects,
    (void far *)generate_map_field,
    (void far *)create_definition_field,
    (void far *)apply_pool_immersion,
    (void far *)update_actor_smoke_damage,
    (void far *)resolve_weapon_impact,
    (void far *)apply_noxious_gas,
    (void far *)apply_scaled_effect_one,
    (void far *)add_cell_light,
    (void far *)subtract_cell_light,
    (void far *)apply_scaled_effect_two,
    (void far *)apply_light,
    (void far *)relocate_actor,
    (void far *)relocate_feature_distant,
    (void far *)reduce_fear,
    (void far *)finish_item_poisoning,
    (void far *)apply_actor_linked_effects,
    (void far *)poison_item,
    (void far *)create_record_effect,
    (void far *)create_actor_touch_effect,
    (void far *)phase_actor_away,
    (void far *)resolve_strike_damage,
    (void far *)apply_definition_effect,
    (void far *)possibly_escape_charm,
    (void far *)apply_poison_damage,
    (void far *)update_actor_revival,
    (void far *)remove_item_curse,
    (void far *)create_curse_effects,
    (void far *)apply_actor_impact,
    (void far *)process_collision_effect,
    (void far *)halve_target_record,
    (void far *)apply_actor_resource_drain,
    (void far *)attach_scheduled_item_effect,
    (void far *)apply_guarded_effect,
    (void far *)update_map_display_cell,
    (void far *)refresh_empty_mapchar,
    (void far *)refresh_object_cell,
    (void far *)choose_retreat_direction,
    (void far *)tame_monster,
    (void far *)feed_actor,
    (void far *)reveal_hidden_hazard,
    (void far *)select_mode_six_and_show_text,
    (void far *)clear_map_hazard,
    (void far *)apply_poison,
    (void far *)split_source_records,
    (void far *)split_source_records,
    (void far *)split_source_records,
    (void far *)choose_random_action,
    (void far *)teleport_actor,
    (void far *)change_focus_glyph_b,
    (void far *)change_focus_glyph_v,
    (void far *)change_focus_glyph_a,
    (void far *)regenerate_focus_actor,
    (void far *)drain_experience_level,
    (void far *)apply_age_displacement,
    (void far *)summon_monster_by_name,
    (void far *)spawn_timed_context_effect,
    (void far *)move_selected_object,
    (void far *)drain_aura_bearer,
    (void far *)identify_item_by_level,
    (void far *)dispatch_acting_item_failure,
    (void far *)apply_pit_trap,
    (void far *)shopkeeper_track_customer,
    (void far *)apply_conditional_damage,
    (void far *)clear_blindness_status,
    (void far *)update_actor_jump,
    (void far *)object_confusion_effect_tick,
    (void far *)remove_spirit,
    (void far *)update_deity_prayer,
    (void far *)craft_item_attachment,
    (void far *)resolve_actor_theft,
    (void far *)wake_on_noise,
    (void far *)apply_actor_boost,
    (void far *)apply_random_focus_action,
    (void far *)apply_source_focus_action,
    (void far *)create_sensitivity,
    (void far *)apply_rank_gated_focus_link,
    (void far *)apply_protection,
    (void far *)trigger_cell_transition,
    (void far *)apply_fleeing_if_vulnerable,
    (void far *)cure_poison,
    (void far *)apply_healing_or_pain,
    (void far *)refresh_object_glyph,
    (void far *)add_scaled_charge,
    (void far *)process_charged_wand,
    (void far *)create_item_in_empty_cell,
    (void far *)apply_effect_if_type_matches,
    (void far *)mix_carried_potions,
    (void far *)consume_eligible_effect,
    (void far *)apply_visible_impact,
    (void far *)apply_probabilistic_actor_damage,
    (void far *)update_actor_directed_walk,
    (void far *)apply_bounded_area,
    (void far *)spread_map_effect,
    (void far *)apply_effect_at_compact_position,
    (void far *)apply_pair_at_compact_position,
    (void far *)execute_position_callbacks,
    (void far *)execute_item_callbacks,
    (void far *)apply_positioned_chain,
    (void far *)execute_cell_position_callbacks,
    (void far *)dispatch_kind_descriptor,
    (void far *)apply_effect_at_actor_position,
    (void far *)apply_pair_at_actor_position,
    (void far *)dispatch_item_action,
    (void far *)hunger_progression_turn,
    (void far *)draw_six_line_panel,
    (void far *)show_wall_collision_message,
    (void far *)show_closed_door_message,
    (void far *)inspect_current_cell,
    (void far *)apply_actor_effect,
    (void far *)show_triggered_trap_message,
    (void far *)show_cursed_item_message,
    (void far *)dispatch_acting_item_success,
    (void far *)apply_current_action_pair,
    (void far *)drain_positioned_actor,
    (void far *)apply_two_operations,
    (void far *)apply_web_to_actor,
    (void far *)record_value_plus,
    (void far *)dispatch_acting_item_success_alt,
    (void far *)apply_entity_pending_command,
    (void far *)clear_food_abuse,
    (void far *)apply_actor_action,
    (void far *)execute_selected_action,
    (void far *)begin_actor_touch,
    (void far *)apply_actor_effect_chain,
    (void far *)report_lingering_status,
    (void far *)update_actor_fleeing,
    (void far *)apply_random_intoxication,
    (void far *)detach_and_free_effect,
    (void far *)decay_record,
    (void far *)add_high_level_value,
    (void far *)add_low_level_value,
    (void far *)report_visible_effect,
    (void far *)release_bound_actor,
    (void far *)tamed_follower_turn,
    (void far *)npc_seek_wander_tick,
    (void far *)clear_other_flags,
    (void far *)decay_position_record,
    (void far *)update_decaying_record,
    (void far *)accumulate_record_value,
    (void far *)update_active_record_value,
    (void far *)deity_favor_tick,
    (void far *)apply_cell_silence,
    (void far *)teleport_group_action,
    (void far *)draw_six_line_panel,
    (void far *)draw_six_line_panel,
    (void far *)show_if_selected_record,
    (void far *)show_rumor_event,
    (void far *)apply_potion_to_held_item,
    (void far *)transfer_selected_item,
    (void far *)apply_action_at_position,
    (void far *)update_actor_wandering,
    (void far *)move_toward_linked_actor,
    (void far *)object_tell_time_effect,
    (void far *)start_flying,
    (void far *)possibly_land,
    (void far *)update_focused_actor,
    (void far *)restore_actor_resources,
    (void far *)draw_six_line_panel,
    (void far *)spawn_random_single_record,
    (void far *)update_timed_effect,
    (void far *)mark_wall_cell,
    (void far *)warn_about_fog,
    (void far *)draw_six_line_panel,
    (void far *)((unsigned char far *)master_variant_table + 0x2500),
    (void far *)((unsigned char far *)master_variant_table + 0x2511),
    (void far *)((unsigned char far *)master_variant_table + 0x2525),
    (void far *)((unsigned char far *)master_variant_table + 0x2538),
    (void far *)((unsigned char far *)master_variant_table + 0x2548),
    (void far *)((unsigned char far *)master_variant_table + 0x2550),
    (void far *)((unsigned char far *)master_variant_table + 0x2558),
    (void far *)((unsigned char far *)master_variant_table + 0x2570),
    (void far *)((unsigned char far *)master_variant_table + 0x2586),
    (void far *)((unsigned char far *)master_variant_table + 0x2598),
    (void far *)((unsigned char far *)master_variant_table + 0x25a2),
    (void far *)((unsigned char far *)master_variant_table + 0x25b4),
    (void far *)((unsigned char far *)master_variant_table + 0x25c4),
    {
        0x00, 0x00, 0x09, 0x00, 0x08, 0x00, 0x07, 0x00, 0x06, 0x00, 0x05, 0x00, 0x04, 0x00, 0x03,
        0x00, 0x02, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x6d, 0x61, 0x67, 0x69, 0x63,
        0x20, 0x6d, 0x61, 0x70, 0x70, 0x69, 0x6e, 0x67, 0x00, 0x20, 0x64, 0x65, 0x74, 0x65, 0x63,
        0x74, 0x20, 0x69, 0x74, 0x65, 0x6d, 0x00, 0x20, 0x64, 0x65, 0x74, 0x65, 0x63, 0x74, 0x20,
        0x66, 0x6f, 0x6f, 0x64, 0x00, 0x20, 0x64, 0x65, 0x74, 0x65, 0x63, 0x74, 0x20, 0x6d, 0x6f,
        0x6e, 0x73, 0x74, 0x65, 0x72, 0x00, 0x20, 0x64, 0x65, 0x74, 0x65, 0x63, 0x74, 0x20, 0x74,
        0x72, 0x61, 0x70, 0x73, 0x00, 0x20, 0x6d, 0x61, 0x67, 0x69, 0x63, 0x20, 0x6d, 0x69, 0x73,
        0x73, 0x6c, 0x65, 0x00, 0x20, 0x62, 0x6c, 0x65, 0x73, 0x73, 0x00, 0x62, 0x6c, 0x65, 0x73,
        0x73, 0x65, 0x64, 0x00, 0x20, 0x63, 0x75, 0x72, 0x73, 0x65, 0x00, 0x63, 0x75, 0x72, 0x73,
        0x65, 0x64, 0x00, 0x20, 0x64, 0x69, 0x65, 0x20, 0x63, 0x6f, 0x6d, 0x6d, 0x61, 0x6e, 0x64,
        0x00, 0x64, 0x65, 0x61, 0x64, 0x00, 0x20, 0x68, 0x61, 0x6c, 0x74, 0x20, 0x63, 0x6f, 0x6d,
        0x6d, 0x61, 0x6e, 0x64, 0x00, 0x68, 0x65, 0x6c, 0x64, 0x00, 0x20, 0x71, 0x75, 0x69, 0x74,
        0x20, 0x63, 0x6f, 0x6d, 0x6d, 0x61, 0x6e, 0x64, 0x00, 0x75, 0x6e, 0x6d, 0x6f, 0x74, 0x69,
        0x76, 0x61, 0x74, 0x65, 0x64, 0x00, 0x20, 0x63, 0x68, 0x61, 0x72, 0x6d, 0x20, 0x6d, 0x6f,
        0x6e, 0x73, 0x74, 0x65, 0x72, 0x00, 0x63, 0x68, 0x61, 0x72, 0x6d, 0x65, 0x64, 0x00, 0x20,
        0x73, 0x70, 0x6c, 0x61, 0x73, 0x68, 0x20, 0x6d, 0x6f, 0x6e, 0x73, 0x74, 0x65, 0x72, 0x73,
        0x00, 0x20, 0x64, 0x72, 0x6f, 0x77, 0x6e, 0x20, 0x6d, 0x6f, 0x6e, 0x73, 0x74, 0x65, 0x72,
        0x00, 0x20, 0x63, 0x72, 0x65, 0x61, 0x74, 0x65, 0x20, 0x77, 0x61, 0x74, 0x65, 0x72, 0x00,
        0x20, 0x63, 0x61, 0x74, 0x63, 0x68, 0x20, 0x66, 0x69, 0x72, 0x65, 0x00, 0x20, 0x6c, 0x69,
        0x67, 0x68, 0x74, 0x20, 0x74, 0x68, 0x69, 0x73, 0x20, 0x6c, 0x6f, 0x63, 0x00, 0x20, 0x64,
        0x61, 0x72, 0x6b, 0x65, 0x6e, 0x20, 0x74, 0x68, 0x69, 0x73, 0x20, 0x6c, 0x6f, 0x63, 0x00,
        0x20, 0x62, 0x75, 0x72, 0x6e, 0x69, 0x6e, 0x67, 0x00, 0x20, 0x73, 0x6d, 0x6f, 0x6b, 0x65,
        0x00, 0x20, 0x66, 0x72, 0x65, 0x65, 0x7a, 0x65, 0x00, 0x66, 0x72, 0x6f, 0x7a, 0x65, 0x6e,
        0x00, 0x20, 0x61, 0x63, 0x63, 0x75, 0x72, 0x61, 0x63, 0x79, 0x00, 0x61, 0x63, 0x63, 0x75,
        0x72, 0x61, 0x74, 0x65, 0x00, 0x20, 0x61, 0x6d, 0x70, 0x6c, 0x69, 0x66, 0x79, 0x20, 0x64,
        0x61, 0x6d, 0x61, 0x67, 0x65, 0x00, 0x6c, 0x65, 0x74, 0x68, 0x61, 0x6c, 0x00, 0x20, 0x70,
        0x72, 0x6f, 0x74, 0x65, 0x63, 0x74, 0x69, 0x6f, 0x6e, 0x00, 0x70, 0x72, 0x6f, 0x74, 0x65,
        0x63, 0x74, 0x65, 0x64, 0x00, 0x20, 0x64, 0x69, 0x73, 0x70, 0x6c, 0x61, 0x63, 0x65, 0x6d,
        0x65, 0x6e, 0x74, 0x00, 0x65, 0x6c, 0x75, 0x73, 0x69, 0x76, 0x65, 0x00, 0x20, 0x74, 0x72,
        0x61, 0x6e, 0x73, 0x63, 0x72, 0x69, 0x70, 0x74, 0x69, 0x6f, 0x6e, 0x00, 0x20, 0x77, 0x65,
        0x61, 0x76, 0x65, 0x20, 0x73, 0x70, 0x65, 0x6c, 0x6c, 0x00, 0x20, 0x6d, 0x65, 0x6e, 0x64,
        0x20, 0x69, 0x74, 0x65, 0x6d, 0x00, 0x20, 0x6c, 0x69, 0x67, 0x68, 0x74, 0x6e, 0x69, 0x6e,
        0x67, 0x20, 0x62, 0x6f, 0x6c, 0x74, 0x00, 0x20, 0x70, 0x6f, 0x69, 0x73, 0x6f, 0x6e, 0x00,
        0x70, 0x6f, 0x69, 0x73, 0x6f, 0x6e, 0x65, 0x64, 0x00, 0x20, 0x72, 0x65, 0x73, 0x69, 0x73,
        0x74, 0x20, 0x70, 0x6f, 0x69, 0x73, 0x6f, 0x6e, 0x00, 0x70, 0x6f, 0x69, 0x73, 0x6f, 0x6e,
        0x20, 0x72, 0x65, 0x73, 0x69, 0x73, 0x74, 0x61, 0x6e, 0x74, 0x00, 0x20, 0x73, 0x74, 0x75,
        0x6e, 0x00, 0x73, 0x74, 0x75, 0x6e, 0x6e, 0x65, 0x64, 0x00, 0x20, 0x73, 0x6d, 0x6f, 0x6b,
        0x65, 0x20, 0x63, 0x6c, 0x6f, 0x75, 0x64, 0x00, 0x20, 0x70, 0x68, 0x61, 0x73, 0x65, 0x20,
        0x64, 0x6f, 0x6f, 0x72, 0x00, 0x20, 0x73, 0x70, 0x6f, 0x69, 0x6c, 0x20, 0x66, 0x6f, 0x6f,
        0x64, 0x00, 0x20, 0x74, 0x75, 0x72, 0x6e, 0x20, 0x75, 0x6e, 0x64, 0x65, 0x61, 0x64, 0x00,
        0x20, 0x63, 0x75, 0x72, 0x65, 0x20, 0x70, 0x6f, 0x69, 0x73, 0x6f, 0x6e, 0x00, 0x20, 0x68,
        0x65, 0x61, 0x6c, 0x00, 0x20, 0x66, 0x69, 0x72, 0x65, 0x20, 0x62, 0x6f, 0x6c, 0x74, 0x00,
        0x20, 0x70, 0x61, 0x72, 0x61, 0x6c, 0x79, 0x7a, 0x65, 0x00, 0x70, 0x61, 0x72, 0x61, 0x6c,
        0x79, 0x7a, 0x65, 0x64, 0x00, 0x20, 0x6d, 0x61, 0x6b, 0x65, 0x20, 0x69, 0x74, 0x65, 0x6d,
        0x20, 0x6c, 0x69, 0x67, 0x68, 0x74, 0x20, 0x73, 0x6f, 0x75, 0x72, 0x63, 0x65, 0x00, 0x69,
        0x6e, 0x63, 0x72, 0x65, 0x61, 0x73, 0x65, 0x00, 0x20, 0x6d, 0x61, 0x6b, 0x65, 0x20, 0x69,
        0x74, 0x65, 0x6d, 0x20, 0x64, 0x61, 0x72, 0x6b, 0x20, 0x73, 0x6f, 0x75, 0x72, 0x63, 0x65,
        0x00, 0x64, 0x69, 0x6d, 0x00, 0x20, 0x63, 0x6f, 0x6e, 0x63, 0x75, 0x73, 0x73, 0x69, 0x6f,
        0x6e, 0x00, 0x20, 0x70, 0x75, 0x72, 0x69, 0x66, 0x79, 0x00, 0x20, 0x75, 0x6e, 0x70, 0x75,
        0x72, 0x69, 0x66, 0x79, 0x00, 0x20, 0x75, 0x6e, 0x6d, 0x61, 0x73, 0x6b, 0x20, 0x6d, 0x6f,
        0x6e, 0x73, 0x74, 0x65, 0x72, 0x00, 0x69, 0x6e, 0x63, 0x69, 0x73, 0x69, 0x76, 0x65, 0x00,
        0x20, 0x73, 0x69, 0x6c, 0x65, 0x6e, 0x63, 0x65, 0x00, 0x73, 0x69, 0x6c, 0x65, 0x6e, 0x63,
        0x65, 0x64, 0x00, 0x20, 0x61, 0x63, 0x69, 0x64, 0x00, 0x20, 0x73, 0x74, 0x69, 0x6e, 0x6b,
        0x00, 0x20, 0x68, 0x6f, 0x6c, 0x79, 0x00, 0x20, 0x75, 0x6e, 0x68, 0x6f, 0x6c, 0x79, 0x00,
        0x20, 0x70, 0x72, 0x61, 0x79, 0x65, 0x72, 0x00, 0x20, 0x63, 0x75, 0x72, 0x73, 0x65, 0x64,
        0x27, 0x00, 0x20, 0x72, 0x65, 0x6d, 0x6f, 0x76, 0x65, 0x20, 0x63, 0x75, 0x72, 0x73, 0x65,
        0x00, 0x20, 0x69, 0x64, 0x65, 0x6e, 0x74, 0x69, 0x66, 0x79, 0x20, 0x69, 0x74, 0x65, 0x6d,
        0x00, 0x20, 0x6c, 0x69, 0x6e, 0x65, 0x20, 0x6f, 0x66, 0x20, 0x63, 0x6f, 0x6c, 0x64, 0x00,
        0x20, 0x6c, 0x69, 0x6e, 0x65, 0x20, 0x6f, 0x66, 0x20, 0x66, 0x69, 0x72, 0x65, 0x00, 0x20,
        0x6c, 0x69, 0x6e, 0x65, 0x20, 0x6f, 0x66, 0x20, 0x6c, 0x69, 0x67, 0x68, 0x74, 0x6e, 0x69,
        0x6e, 0x67, 0x00, 0x20, 0x64, 0x65, 0x74, 0x65, 0x63, 0x74, 0x20, 0x65, 0x76, 0x69, 0x6c,
        0x00, 0x20, 0x64, 0x65, 0x74, 0x65, 0x63, 0x74, 0x20, 0x67, 0x6f, 0x6f, 0x64, 0x00, 0x20,
        0x74, 0x75, 0x6e, 0x6e, 0x65, 0x6c, 0x6c, 0x69, 0x6e, 0x67, 0x00, 0x20, 0x73, 0x68, 0x65,
        0x65, 0x74, 0x20, 0x6f, 0x66, 0x20, 0x63, 0x6f, 0x6c, 0x64, 0x00, 0x20, 0x73, 0x68, 0x65,
        0x65, 0x74, 0x20, 0x6f, 0x66, 0x20, 0x66, 0x69, 0x72, 0x65, 0x00, 0x20, 0x73, 0x68, 0x65,
        0x65, 0x74, 0x20, 0x6f, 0x66, 0x20, 0x6c, 0x69, 0x67, 0x68, 0x74, 0x6e, 0x69, 0x6e, 0x67,
        0x00, 0x20, 0x74, 0x65, 0x6c, 0x65, 0x70, 0x6f, 0x72, 0x74, 0x61, 0x74, 0x69, 0x6f, 0x6e,
        0x00, 0x20, 0x69, 0x6e, 0x76, 0x69, 0x73, 0x69, 0x62, 0x69, 0x6c, 0x69, 0x74, 0x79, 0x00,
        0x69, 0x6e, 0x76, 0x69, 0x73, 0x69, 0x62, 0x6c, 0x65, 0x00, 0x20, 0x73, 0x65, 0x65, 0x20,
        0x69, 0x6e, 0x76, 0x69, 0x73, 0x69, 0x62, 0x6c, 0x65, 0x00, 0x61, 0x62, 0x6c, 0x65, 0x20,
        0x74, 0x6f, 0x20, 0x73, 0x65, 0x65, 0x20, 0x69, 0x6e, 0x76, 0x69, 0x73, 0x69, 0x62, 0x6c,
        0x65, 0x00, 0x20, 0x70, 0x72, 0x6f, 0x74, 0x65, 0x63, 0x74, 0x20, 0x66, 0x72, 0x6f, 0x6d,
        0x20, 0x65, 0x76, 0x69, 0x6c, 0x00, 0x20, 0x70, 0x72, 0x6f, 0x74, 0x65, 0x63, 0x74, 0x20,
        0x66, 0x72, 0x6f, 0x6d, 0x20, 0x67, 0x6f, 0x6f, 0x64, 0x00, 0x20, 0x64, 0x69, 0x73, 0x70,
        0x65, 0x6c, 0x6c, 0x20, 0x6d, 0x61, 0x67, 0x69, 0x63, 0x00, 0x20, 0x70, 0x61, 0x72, 0x61,
        0x6c, 0x79, 0x7a, 0x65, 0x20, 0x61, 0x72, 0x65, 0x61, 0x00, 0x20, 0x66, 0x65, 0x61, 0x72,
        0x00, 0x61, 0x66, 0x72, 0x61, 0x69, 0x64, 0x00, 0x20, 0x72, 0x65, 0x6d, 0x6f, 0x76, 0x65,
        0x20, 0x66, 0x65, 0x61, 0x72, 0x00, 0x20, 0x61, 0x63, 0x69, 0x64, 0x20, 0x63, 0x6c, 0x6f,
        0x75, 0x64, 0x00, 0x20, 0x77, 0x61, 0x74, 0x65, 0x72, 0x20, 0x70, 0x6f, 0x6f, 0x6c, 0x00,
        0x20, 0x61, 0x63, 0x69, 0x64, 0x20, 0x70, 0x6f, 0x6f, 0x6c, 0x00, 0x20, 0x73, 0x65, 0x65,
        0x20, 0x69, 0x6e, 0x20, 0x64, 0x61, 0x72, 0x6b, 0x00, 0x69, 0x6e, 0x66, 0x72, 0x61, 0x2d,
        0x73, 0x65, 0x6e, 0x73, 0x69, 0x74, 0x69, 0x76, 0x65, 0x00, 0x20, 0x74, 0x65, 0x6c, 0x65,
        0x6b, 0x69, 0x6e, 0x65, 0x73, 0x65, 0x20, 0x6f, 0x62, 0x6a, 0x65, 0x63, 0x74, 0x00, 0x20,
        0x74, 0x61, 0x6d, 0x65, 0x20, 0x6d, 0x6f, 0x6e, 0x73, 0x74, 0x65, 0x72, 0x00, 0x20, 0x66,
        0x69, 0x72, 0x65, 0x62, 0x61, 0x6c, 0x6c, 0x00, 0x20, 0x6c, 0x69, 0x67, 0x68, 0x74, 0x6e,
        0x69, 0x6e, 0x67, 0x20, 0x62, 0x61, 0x6c, 0x6c, 0x00, 0x20, 0x63, 0x6f, 0x6c, 0x64, 0x20,
        0x62, 0x61, 0x6c, 0x6c, 0x00, 0x20, 0x73, 0x75, 0x6d, 0x6d, 0x6f, 0x6e, 0x20, 0x6d, 0x6f,
        0x6e, 0x73, 0x74, 0x65, 0x72, 0x00, 0x20, 0x63, 0x75, 0x72, 0x65, 0x20, 0x62, 0x6c, 0x69,
        0x6e, 0x64, 0x6e, 0x65, 0x73, 0x73, 0x00, 0x20, 0x65, 0x78, 0x6f, 0x72, 0x63, 0x69, 0x73,
        0x65, 0x00, 0x20, 0x66, 0x6c, 0x79, 0x00, 0x61, 0x69, 0x72, 0x62, 0x6f, 0x72, 0x6e, 0x65,
        0x00, 0x20, 0x64, 0x65, 0x74, 0x65, 0x63, 0x74, 0x20, 0x6d, 0x61, 0x67, 0x69, 0x63, 0x00,
        0x20, 0x6c, 0x65, 0x76, 0x69, 0x74, 0x61, 0x74, 0x65, 0x00, 0x62, 0x75, 0x6f, 0x79, 0x61,
        0x6e, 0x74, 0x00, 0x20, 0x74, 0x65, 0x6c, 0x65, 0x70, 0x6f, 0x72, 0x74, 0x20, 0x67, 0x72,
        0x6f, 0x75, 0x70, 0x00, 0x73, 0x74, 0x72, 0x69, 0x6b, 0x65, 0x00, 0x63, 0x6c, 0x61, 0x77,
        0x00, 0x62, 0x69, 0x74, 0x65, 0x00, 0x73, 0x74, 0x69, 0x6e, 0x67, 0x00, 0x73, 0x6c, 0x69,
        0x6d, 0x65, 0x00, 0x63, 0x72, 0x75, 0x73, 0x68, 0x00, 0x65, 0x6e, 0x74, 0x61, 0x6e, 0x67,
        0x6c, 0x65, 0x00, 0x74, 0x65, 0x6e, 0x74, 0x61, 0x63, 0x6c, 0x65, 0x20, 0x73, 0x74, 0x72,
        0x69, 0x6b, 0x65, 0x00, 0x6d, 0x6f, 0x76, 0x65, 0x20, 0x74, 0x6f, 0x20, 0x74, 0x61, 0x72,
        0x67, 0x65, 0x74, 0x00, 0x72, 0x75, 0x6e, 0x20, 0x61, 0x77, 0x61, 0x79, 0x00, 0x20, 0x72,
        0x65, 0x73, 0x69, 0x73, 0x74, 0x20, 0x68, 0x65, 0x61, 0x74, 0x00, 0x66, 0x69, 0x72, 0x65,
        0x20, 0x72, 0x65, 0x73, 0x69, 0x73, 0x74, 0x61, 0x6e, 0x74, 0x00, 0x20, 0x72, 0x65, 0x73,
        0x69, 0x73, 0x74, 0x20, 0x63, 0x6f, 0x6c, 0x64, 0x00, 0x63, 0x6f, 0x6c, 0x64, 0x20, 0x72,
        0x65, 0x73, 0x69, 0x73, 0x74, 0x61, 0x6e, 0x74, 0x00, 0x20, 0x72, 0x65, 0x73, 0x69, 0x73,
        0x74, 0x20, 0x6c, 0x69, 0x67, 0x68, 0x74, 0x6e, 0x69, 0x6e, 0x67, 0x00, 0x6c, 0x69, 0x67,
        0x68, 0x74, 0x6e, 0x69, 0x6e, 0x67, 0x20, 0x72, 0x65, 0x73, 0x69, 0x73, 0x74, 0x61, 0x6e,
        0x74, 0x00, 0x20, 0x72, 0x65, 0x73, 0x69, 0x73, 0x74, 0x20, 0x66, 0x65, 0x61, 0x72, 0x00,
        0x63, 0x6f, 0x75, 0x72, 0x61, 0x67, 0x65, 0x6f, 0x75, 0x73, 0x00, 0x20, 0x72, 0x65, 0x73,
        0x69, 0x73, 0x74, 0x20, 0x73, 0x6c, 0x65, 0x65, 0x70, 0x00, 0x61, 0x6c, 0x65, 0x72, 0x74,
        0x00, 0x20, 0x74, 0x72, 0x61, 0x70, 0x20, 0x64, 0x6f, 0x6f, 0x72, 0x00, 0x20, 0x73, 0x70,
        0x65, 0x65, 0x64, 0x00, 0x66, 0x61, 0x73, 0x74, 0x00, 0x20, 0x73, 0x74, 0x72, 0x65, 0x6e,
        0x67, 0x74, 0x68, 0x00, 0x73, 0x74, 0x72, 0x6f, 0x6e, 0x67, 0x00, 0x20, 0x64, 0x65, 0x78,
        0x74, 0x65, 0x72, 0x69, 0x74, 0x79, 0x00, 0x6e, 0x69, 0x6d, 0x62, 0x6c, 0x65, 0x00, 0x20,
        0x69, 0x6e, 0x74, 0x65, 0x6c, 0x6c, 0x69, 0x67, 0x65, 0x6e, 0x63, 0x65, 0x00, 0x69, 0x6e,
        0x74, 0x65, 0x6c, 0x6c, 0x69, 0x67, 0x65, 0x6e, 0x74, 0x00, 0x20, 0x77, 0x69, 0x73, 0x64,
        0x6f, 0x6d, 0x00, 0x77, 0x69, 0x73, 0x65, 0x00, 0x20, 0x63, 0x6f, 0x6e, 0x73, 0x74, 0x69,
        0x74, 0x75, 0x74, 0x69, 0x6f, 0x6e, 0x00, 0x73, 0x74, 0x75, 0x72, 0x64, 0x79, 0x00, 0x20,
        0x63, 0x68, 0x61, 0x72, 0x69, 0x73, 0x6d, 0x61, 0x00, 0x63, 0x75, 0x74, 0x65, 0x00, 0x20,
        0x73, 0x6c, 0x6f, 0x77, 0x6e, 0x65, 0x73, 0x73, 0x00, 0x73, 0x6c, 0x6f, 0x77, 0x00, 0x20,
        0x77, 0x65, 0x61, 0x6b, 0x6e, 0x65, 0x73, 0x73, 0x00, 0x77, 0x65, 0x61, 0x6b, 0x00, 0x20,
        0x63, 0x6c, 0x75, 0x6d, 0x73, 0x69, 0x6e, 0x65, 0x73, 0x73, 0x00, 0x63, 0x6c, 0x75, 0x6d,
        0x73, 0x79, 0x00, 0x20, 0x73, 0x74, 0x75, 0x70, 0x69, 0x64, 0x69, 0x74, 0x79, 0x00, 0x73,
        0x74, 0x75, 0x70, 0x69, 0x64, 0x00, 0x20, 0x69, 0x72, 0x72, 0x61, 0x74, 0x69, 0x6f, 0x6e,
        0x61, 0x6c, 0x69, 0x74, 0x79, 0x00, 0x66, 0x6f, 0x6f, 0x6c, 0x69, 0x73, 0x68, 0x00, 0x20,
        0x73, 0x75, 0x63, 0x63, 0x75, 0x6d, 0x69, 0x6e, 0x67, 0x00, 0x66, 0x72, 0x61, 0x69, 0x6c,
        0x00, 0x20, 0x75, 0x67, 0x6c, 0x69, 0x6e, 0x65, 0x73, 0x73, 0x00, 0x75, 0x67, 0x6c, 0x79,
        0x00, 0x72, 0x61, 0x6e, 0x64, 0x6f, 0x6d, 0x20, 0x6d, 0x6f, 0x76, 0x65, 0x00, 0x20, 0x74,
        0x65, 0x6c, 0x65, 0x70, 0x6f, 0x72, 0x74, 0x20, 0x74, 0x6f, 0x20, 0x6d, 0x65, 0x00, 0x20,
        0x76, 0x61, 0x6d, 0x70, 0x74, 0x6f, 0x77, 0x6f, 0x6c, 0x66, 0x00, 0x20, 0x76, 0x61, 0x6d,
        0x70, 0x74, 0x6f, 0x62, 0x61, 0x74, 0x00, 0x20, 0x76, 0x61, 0x6d, 0x70, 0x72, 0x65, 0x67,
        0x61, 0x69, 0x6e, 0x00, 0x20, 0x6c, 0x69, 0x66, 0x65, 0x20, 0x73, 0x75, 0x63, 0x6b, 0x00,
        0x20, 0x74, 0x68, 0x72, 0x6f, 0x77, 0x20, 0x6d, 0x6f, 0x6e, 0x73, 0x74, 0x65, 0x72, 0x00,
        0x20, 0x73, 0x75, 0x6d, 0x6d, 0x6f, 0x6e, 0x20, 0x64, 0x65, 0x6d, 0x6f, 0x6e, 0x00, 0x20,
        0x72, 0x65, 0x73, 0x69, 0x73, 0x74, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6c, 0x79, 0x7a, 0x65,
        0x00, 0x70, 0x61, 0x72, 0x61, 0x6c, 0x79, 0x7a, 0x65, 0x20, 0x72, 0x65, 0x73, 0x69, 0x73,
        0x74, 0x61, 0x6e, 0x74, 0x00, 0x20, 0x72, 0x65, 0x73, 0x69, 0x73, 0x74, 0x20, 0x73, 0x74,
        0x75, 0x6e, 0x00, 0x73, 0x74, 0x75, 0x6e, 0x20, 0x72, 0x65, 0x73, 0x69, 0x73, 0x74, 0x61,
        0x6e, 0x74, 0x00, 0x20, 0x73, 0x65, 0x65, 0x20, 0x74, 0x68, 0x72, 0x6f, 0x75, 0x67, 0x68,
        0x20, 0x77, 0x61, 0x6c, 0x6c, 0x73, 0x00, 0x63, 0x6c, 0x61, 0x69, 0x72, 0x76, 0x6f, 0x79,
        0x61, 0x6e, 0x74, 0x00, 0x73, 0x74, 0x6f, 0x6e, 0x65, 0x20, 0x74, 0x6f, 0x75, 0x63, 0x68,
        0x00, 0x66, 0x6f, 0x73, 0x73, 0x69, 0x6c, 0x69, 0x7a, 0x65, 0x64, 0x00, 0x20, 0x77, 0x61,
        0x6c, 0x6b, 0x20, 0x74, 0x68, 0x72, 0x6f, 0x75, 0x67, 0x68, 0x20, 0x77, 0x61, 0x6c, 0x6c,
        0x73, 0x00, 0x65, 0x74, 0x68, 0x65, 0x72, 0x69, 0x61, 0x6c, 0x00, 0x73, 0x68, 0x6f, 0x70,
        0x6b, 0x65, 0x65, 0x70, 0x65, 0x72, 0x00, 0x20, 0x73, 0x6c, 0x61, 0x79, 0x20, 0x65, 0x76,
        0x69, 0x6c, 0x00, 0x20, 0x73, 0x6c, 0x61, 0x79, 0x20, 0x67, 0x6f, 0x6f, 0x64, 0x00, 0x20,
        0x73, 0x6c, 0x61, 0x79, 0x20, 0x64, 0x72, 0x61, 0x67, 0x6f, 0x6e, 0x00, 0x20, 0x62, 0x6c,
        0x69, 0x6e, 0x64, 0x20, 0x6d, 0x6f, 0x6e, 0x73, 0x74, 0x65, 0x72, 0x00, 0x62, 0x6c, 0x69,
        0x6e, 0x64, 0x65, 0x64, 0x00, 0x20, 0x63, 0x6f, 0x6e, 0x66, 0x75, 0x73, 0x69, 0x6f, 0x6e,
        0x00, 0x63, 0x6f, 0x6e, 0x66, 0x75, 0x73, 0x65, 0x64, 0x00, 0x6a, 0x75, 0x6d, 0x70, 0x20,
        0x74, 0x6f, 0x20, 0x74, 0x61, 0x72, 0x67, 0x65, 0x74, 0x00, 0x20, 0x74, 0x65, 0x6c, 0x65,
        0x70, 0x6f, 0x72, 0x74, 0x20, 0x63, 0x6f, 0x6e, 0x74, 0x72, 0x6f, 0x6c, 0x00, 0x61, 0x62,
        0x6c, 0x65, 0x20, 0x74, 0x6f, 0x20, 0x63, 0x6f, 0x6e, 0x74, 0x72, 0x6f, 0x6c, 0x20, 0x74,
        0x65, 0x6c, 0x65, 0x70, 0x6f, 0x72, 0x74, 0x00, 0x20, 0x70, 0x6f, 0x73, 0x73, 0x65, 0x73,
        0x73, 0x20, 0x6d, 0x6f, 0x6e, 0x73, 0x74, 0x65, 0x72, 0x00, 0x20, 0x6d, 0x61, 0x73, 0x74,
        0x65, 0x72, 0x79, 0x00, 0x64, 0x6f, 0x6d, 0x69, 0x6e, 0x61, 0x74, 0x69, 0x6e, 0x67, 0x00,
        0x20, 0x6d, 0x6f, 0x6e, 0x73, 0x74, 0x65, 0x72, 0x20, 0x70, 0x72, 0x61, 0x79, 0x00, 0x20,
        0x73, 0x74, 0x65, 0x61, 0x6c, 0x00, 0x20, 0x77, 0x61, 0x6b, 0x65, 0x75, 0x70, 0x20, 0x61,
        0x72, 0x65, 0x61, 0x00, 0x20, 0x74, 0x68, 0x72, 0x6f, 0x77, 0x20, 0x69, 0x74, 0x65, 0x6d,
        0x00, 0x20, 0x73, 0x75, 0x6d, 0x6d, 0x6f, 0x6e, 0x20, 0x75, 0x6e, 0x64, 0x65, 0x61, 0x64,
        0x00, 0x20, 0x63, 0x6c, 0x6f, 0x6e, 0x65, 0x20, 0x73, 0x65, 0x6c, 0x66, 0x00, 0x20, 0x72,
        0x65, 0x73, 0x74, 0x6f, 0x72, 0x65, 0x20, 0x6d, 0x61, 0x6e, 0x61, 0x00, 0x20, 0x72, 0x65,
        0x63, 0x68, 0x61, 0x72, 0x67, 0x69, 0x6e, 0x67, 0x00, 0x20, 0x73, 0x70, 0x72, 0x61, 0x79,
        0x20, 0x77, 0x65, 0x62, 0x00, 0x20, 0x73, 0x68, 0x69, 0x65, 0x6c, 0x64, 0x20, 0x65, 0x6e,
        0x65, 0x6d, 0x79, 0x00, 0x20, 0x61, 0x69, 0x64, 0x20, 0x65, 0x6e, 0x65, 0x6d, 0x79, 0x00,
        0x69, 0x6e, 0x65, 0x66, 0x66, 0x65, 0x63, 0x74, 0x69, 0x76, 0x65, 0x00, 0x20, 0x76, 0x75,
        0x6c, 0x6e, 0x65, 0x72, 0x61, 0x62, 0x69, 0x6c, 0x69, 0x74, 0x79, 0x00, 0x76, 0x75, 0x6c,
        0x6e, 0x65, 0x72, 0x61, 0x62, 0x6c, 0x65, 0x00, 0x20, 0x68, 0x61, 0x6c, 0x6c, 0x75, 0x63,
        0x69, 0x6e, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x00, 0x66, 0x72, 0x65, 0x61, 0x6b, 0x65, 0x64,
        0x20, 0x6f, 0x75, 0x74, 0x00, 0x20, 0x61, 0x69, 0x72, 0x20, 0x65, 0x6c, 0x65, 0x6d, 0x65,
        0x6e, 0x74, 0x61, 0x6c, 0x20, 0x63, 0x6f, 0x6e, 0x74, 0x72, 0x6f, 0x6c, 0x00, 0x20, 0x77,
        0x61, 0x74, 0x65, 0x72, 0x20, 0x65, 0x6c, 0x65, 0x6d, 0x65, 0x6e, 0x74, 0x61, 0x6c, 0x20,
        0x63, 0x6f, 0x6e, 0x74, 0x72, 0x6f, 0x6c, 0x00, 0x20, 0x65, 0x61, 0x72, 0x74, 0x68, 0x20,
        0x65, 0x6c, 0x65, 0x6d, 0x65, 0x6e, 0x74, 0x61, 0x6c, 0x20, 0x63, 0x6f, 0x6e, 0x74, 0x72,
        0x6f, 0x6c, 0x00, 0x20, 0x66, 0x69, 0x72, 0x65, 0x20, 0x65, 0x6c, 0x65, 0x6d, 0x65, 0x6e,
        0x74, 0x61, 0x6c, 0x20, 0x63, 0x6f, 0x6e, 0x74, 0x72, 0x6f, 0x6c, 0x00, 0x20, 0x61, 0x6c,
        0x63, 0x68, 0x65, 0x6d, 0x79, 0x00, 0x20, 0x62, 0x72, 0x65, 0x61, 0x74, 0x68, 0x65, 0x20,
        0x77, 0x61, 0x74, 0x65, 0x72, 0x00, 0x61, 0x6d, 0x70, 0x68, 0x69, 0x62, 0x69, 0x6f, 0x75,
        0x73, 0x00, 0x20, 0x64, 0x65, 0x6d, 0x6f, 0x6e, 0x20, 0x63, 0x6f, 0x6e, 0x74, 0x72, 0x6f,
        0x6c, 0x00, 0x20, 0x65, 0x6e, 0x63, 0x68, 0x61, 0x6e, 0x74, 0x20, 0x74, 0x6f, 0x20, 0x68,
        0x69, 0x74, 0x00, 0x65, 0x6e, 0x63, 0x68, 0x61, 0x6e, 0x74, 0x65, 0x64, 0x00, 0x20, 0x65,
        0x6e, 0x63, 0x68, 0x61, 0x6e, 0x74, 0x20, 0x74, 0x6f, 0x20, 0x64, 0x61, 0x6d, 0x00, 0x20,
        0x65, 0x6e, 0x63, 0x68, 0x61, 0x6e, 0x74, 0x20, 0x61, 0x72, 0x6d, 0x6f, 0x72, 0x20, 0x63,
        0x6c, 0x61, 0x73, 0x73, 0x00, 0x6d, 0x6f, 0x6e, 0x73, 0x74, 0x65, 0x72, 0x20, 0x66, 0x6c,
        0x79, 0x00, 0x6d, 0x6f, 0x6e, 0x73, 0x74, 0x65, 0x72, 0x20, 0x6c, 0x61, 0x6e, 0x64, 0x00,
        0x20, 0x73, 0x75, 0x6d, 0x6d, 0x6f, 0x6e, 0x20, 0x61, 0x6e, 0x69, 0x6d, 0x61, 0x6c, 0x00,
        0x20, 0x6b, 0x6e, 0x6f, 0x77, 0x6c, 0x65, 0x64, 0x67, 0x65, 0x00, 0x6b, 0x6e, 0x6f, 0x77,
        0x6c, 0x65, 0x64, 0x67, 0x61, 0x62, 0x6c, 0x65, 0x00, 0x20, 0x73, 0x74, 0x6f, 0x6e, 0x65,
        0x20, 0x74, 0x6f, 0x20, 0x66, 0x6c, 0x65, 0x73, 0x68, 0x00, 0x20, 0x73, 0x74, 0x75, 0x63,
        0x6b, 0x20, 0x74, 0x72, 0x61, 0x70, 0x00, 0x73, 0x74, 0x75, 0x63, 0x6b, 0x00, 0x20, 0x66,
        0x6f, 0x67, 0x20, 0x63, 0x6c, 0x6f, 0x75, 0x64, 0x00, 0x20, 0x70, 0x6f, 0x69, 0x73, 0x6f,
        0x6e, 0x20, 0x63, 0x6c, 0x6f, 0x75, 0x64, 0x00, 0x20, 0x73, 0x74, 0x69, 0x6e, 0x6b, 0x20,
        0x63, 0x6c, 0x6f, 0x75, 0x64, 0x00, 0x20, 0x6d, 0x61, 0x6b, 0x65, 0x20, 0x77, 0x61, 0x6c,
        0x6c, 0x00, 0x20, 0x73, 0x63, 0x72, 0x65, 0x61, 0x6d, 0x73, 0x20, 0x69, 0x6e, 0x20, 0x70,
        0x61, 0x69, 0x6e, 0x00, 0x20, 0x6a, 0x65, 0x72, 0x6b, 0x73, 0x20, 0x61, 0x6e, 0x64, 0x20,
        0x74, 0x77, 0x69, 0x74, 0x63, 0x68, 0x65, 0x73, 0x00, 0x20, 0x73, 0x70, 0x69, 0x6e, 0x73,
        0x20, 0x61, 0x6e, 0x64, 0x20, 0x73, 0x68, 0x72, 0x69, 0x65, 0x6b, 0x73, 0x00, 0x20, 0x6a,
        0x75, 0x6d, 0x70, 0x73, 0x20, 0x69, 0x6e, 0x20, 0x61, 0x6e, 0x67, 0x65, 0x72, 0x00, 0x20,
        0x68, 0x69, 0x73, 0x73, 0x65, 0x73, 0x00, 0x20, 0x67, 0x72, 0x6f, 0x77, 0x6c, 0x73, 0x00,
        0x20, 0x63, 0x6f, 0x6e, 0x73, 0x69, 0x64, 0x65, 0x72, 0x73, 0x20, 0x72, 0x75, 0x6e, 0x6e,
        0x69, 0x6e, 0x67, 0x20, 0x61, 0x77, 0x61, 0x79, 0x00, 0x20, 0x73, 0x77, 0x61, 0x79, 0x73,
        0x20, 0x62, 0x61, 0x63, 0x6b, 0x20, 0x61, 0x6e, 0x64, 0x20, 0x66, 0x6f, 0x72, 0x74, 0x68,
        0x00, 0x20, 0x6c, 0x6f, 0x6f, 0x6b, 0x73, 0x20, 0x61, 0x67, 0x67, 0x72, 0x65, 0x73, 0x73,
        0x69, 0x76, 0x65, 0x00, 0x20, 0x66, 0x6c, 0x69, 0x6e, 0x63, 0x68, 0x65, 0x73, 0x00, 0x20,
        0x74, 0x68, 0x72, 0x6f, 0x77, 0x73, 0x20, 0x61, 0x20, 0x74, 0x61, 0x6e, 0x74, 0x72, 0x75,
        0x6d, 0x00, 0x20, 0x6d, 0x6f, 0x61, 0x6e, 0x73, 0x20, 0x69, 0x6e, 0x20, 0x61, 0x67, 0x6f,
        0x6e, 0x79, 0x00, 0x20, 0x63, 0x68, 0x61, 0x72, 0x67, 0x65, 0x73, 0x00, 0x54, 0x68, 0x65,
        0x20, 0x48, 0x75, 0x6d, 0x61, 0x6e, 0x00, 0x49, 0x74, 0x00, 0x54, 0x68, 0x65, 0x20, 0x00,
        0x74, 0x61, 0x6f, 0x65, 0x31, 0x00, 0x74, 0x6f, 0x75, 0x63, 0x68, 0x20, 0x77, 0x68, 0x61,
        0x74, 0x3f, 0x00, 0x61, 0x62, 0x6f, 0x72, 0x74, 0x65, 0x64, 0x00, 0x74, 0x61, 0x72, 0x67,
        0x65, 0x74, 0x20, 0x69, 0x73, 0x20, 0x74, 0x6f, 0x6f, 0x20, 0x66, 0x61, 0x72, 0x20, 0x61,
        0x77, 0x61, 0x79, 0x21, 0x00, 0x74, 0x6f, 0x75, 0x63, 0x68, 0x20, 0x69, 0x74, 0x65, 0x6d,
        0x20, 0x6f, 0x6e, 0x20, 0x28, 0x66, 0x29, 0x6c, 0x6f, 0x6f, 0x72, 0x20, 0x6f, 0x72, 0x20,
        0x69, 0x6e, 0x20, 0x79, 0x6f, 0x75, 0x72, 0x20, 0x28, 0x65, 0x29, 0x71, 0x75, 0x69, 0x70,
        0x6d, 0x65, 0x6e, 0x74, 0x3f, 0x20, 0x3c, 0x65, 0x73, 0x63, 0x3e, 0x00, 0x79, 0x6f, 0x75,
        0x20, 0x61, 0x72, 0x65, 0x20, 0x6c, 0x65, 0x76, 0x69, 0x74, 0x61, 0x74, 0x65, 0x64, 0x20,
        0x61, 0x6e, 0x64, 0x20, 0x63, 0x61, 0x6e, 0x6e, 0x6f, 0x74, 0x20, 0x74, 0x6f, 0x75, 0x63,
        0x68, 0x20, 0x74, 0x68, 0x65, 0x20, 0x67, 0x72, 0x6f, 0x75, 0x6e, 0x64, 0x00, 0x6e, 0x6f,
        0x74, 0x68, 0x69, 0x6e, 0x67, 0x20, 0x74, 0x6f, 0x20, 0x74, 0x6f, 0x75, 0x63, 0x68, 0x20,
        0x68, 0x65, 0x72, 0x65, 0x21, 0x00, 0x6e, 0x6f, 0x6e, 0x65, 0x00, 0x6e, 0x6f, 0x74, 0x20,
        0x77, 0x65, 0x61, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x61, 0x6e, 0x79, 0x74, 0x68,
    },
};
/* ===== End inlined source: typedata.c ===== */

/*
 * These names belonged to separate source-local namespaces in the recovered
 * fragments.  Keep their declarations distinct while letting the linker
 * resolve each external back to the same historical symbol.
 */
#define byte path_byte
#define item_handler path_item_handler
/* ===== Begin inlined source: pathall.c ===== */
/* Original actor path-selection and item-dispatch translation unit. */


/* ===== Begin inlined source: tablink.c ===== */
#include "qapi.h"
#include "actors.h"
#include "bestdata.h"

/* Count the piles on an item chain: records whose flag word has the
   low bit set belong to the pile started by the record before them. */
int count_link_groups(qmajik_item far *record)
{
    int count;

    count = 0;
    while (record != 0) {
        ++count;
        while (record != 0 &&
               (record->flags & QMAJIK_ITEM_CHAINED) != 0)
            record = record->next;
        if (record != 0)
            record = record->next;
    }
    return count;
}
/* ===== End inlined source: tablink.c ===== */
/* ===== Begin inlined source: reactrnd.c ===== */
#include "qapi.h"
#include "bestaddr.h"
#include "gstate.h"
/* Random visible-actor reaction recovered from MAJIK.EXE. */

/*
 * Twelve-byte bestiary kind entry (bestiary_data+0x313e); the far pointer at the
 * head of each stride is the kind's display name.
 */
struct reaction_actor_definition {
    char far *description;                /* the kind's display name */
    char stride_tail[8];                  /* remainder of the twelve-byte stride */
};

extern struct reaction_actor_definition far reaction_actor_definitions[];

#define reaction_definition_base \
    ((unsigned char far *)&bestiary_data + \
     QMAJIK_BESTIARY_KIND_TABLE_OFFSET - \
     QMAJIK_CREATURE_KIND_METADATA_BYTES)
extern char far shared_message_buffer[];
#define reaction_actor_definitions \
    ((struct reaction_actor_definition far *)reaction_definition_base)

#include "typeview.h"
#define reaction_scream \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_SCREAM_OFFSET))
#define reaction_twitch \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_TWITCH_OFFSET))
#define reaction_spin \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_SPIN_OFFSET))
#define reaction_jump \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_JUMP_OFFSET))
#define reaction_hiss \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_HISS_OFFSET))
#define reaction_growl \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_GROWL_OFFSET))
#define reaction_run \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_RUN_OFFSET))
#define reaction_sway \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_SWAY_OFFSET))
#define reaction_aggressive \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_AGGRESSIVE_OFFSET))
#define reaction_flinch \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_FLINCH_OFFSET))
#define reaction_tantrum \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_TANTRUM_OFFSET))
#define reaction_moan \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_MOAN_OFFSET))
#define reaction_charge \
    ((char far *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_REACTION_CHARGE_OFFSET))
#define reaction_messages \
    ((char far * near *)(QMAJIK_TYPE_BYTES + \
                         QMAJIK_TYPE_REACTION_POINTER_TABLE_OFFSET))
#define reaction_blocked_message \
    ((char near *)QMAJIK_TYPE_REACTION_BLOCKED_MESSAGE_ADDRESS)
#define reaction_distant_message \
    ((char near *)QMAJIK_TYPE_REACTION_DISTANT_MESSAGE_ADDRESS)
#define reaction_near_message \
    ((char near *)QMAJIK_TYPE_REACTION_NEAR_MESSAGE_ADDRESS)
#define reaction_message_buffer shared_message_buffer


/* Report a random reaction of a creature the hero's sight path reaches
   (never the hero itself).  The subject reads "The Human" when the
   creature carries a kind-0x43d effect and the hero has no kind-0x39
   effect, "It" when no unblocked line of sight exists, otherwise
   "The <kind name>".  One of thirteen reaction lines is appended; the
   scream / spin / growl / moan reactions (indexes 0, 2, 5, 11) also
   broadcast a position record around the creature. */
int visible_actor_reaction(qmajik_actor far *actor)
{
    register int choice;

    if (shared_game_state.hero != actor &&
        can_see_coordinate(shared_game_state.hero,
                                actor->row, actor->column) != 0) {
        if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CREATURE_DISGUISE) != 0 &&
            find_record_by_kind(shared_game_state.hero->effects,
                                QMAJIK_EFFECT_TRUE_SIGHT) == 0) {
            strcpy(shared_message_buffer, reaction_blocked_message);
        } else {
            if (find_visible_actor(
                    shared_game_state.hero->row,
                    shared_game_state.hero->column,
                    actor->row, actor->column) == 0) {
                strcpy(shared_message_buffer,
                       reaction_distant_message);
            } else {
                strcpy(shared_message_buffer, reaction_near_message);
                strcat(
                    shared_message_buffer,
                    reaction_actor_definitions[actor->kind_index].description);
            }
        }

        choice = random_below(13) - 1;
        strcat(shared_message_buffer, reaction_messages[choice]);
        if (choice == 0 || choice == 2 || choice == 5 || choice == 11)
            create_actor_position_record(actor);
        write_message_line(shared_message_buffer);
    }
    return 0;
}
/* ===== End inlined source: reactrnd.c ===== */
#undef reaction_actor_definitions
#undef shared_reaction_state

#define actor_record positioned_actor_record
/* ===== Begin inlined source: spawnpos.c ===== */
#include "qapi.h"
#include "actors.h"
/* Positioned temporary-record creation recovered from MAJIK.EXE. */


/* Broadcast a short-lived kind-0x8092 record (top bit set: the low bits
   index the master variant table) over a radius-12 area around the
   actor's square, then free it again; plays sound-effect mode 0x10
   first.  Called for the noisy visible-actor reactions. */
int create_actor_position_record(qmajik_actor far *actor)
{
    void far *record;

    play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
    record = make_record(QMAJIK_NOISE_EFFECT_KIND, 0,
                         QMAJIK_NOISE_EFFECT_MAGNITUDE, 0, 0);
    apply_bounded_area(record, QMAJIK_NOISE_EFFECT_RADIUS,
                       actor->row, actor->column);
    free_record_chain(record);
    return 0;
}
/* ===== End inlined source: spawnpos.c ===== */
#undef actor_record

#define actor_record walking_actor_record
#define action_record walking_action_record
#define shared_actor_state_record walking_shared_actor_state_record
/* ===== Begin inlined source: dirwalk.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor directed-walk update recovered from MAJIK.EXE. */

enum directed_walk_rule {
    QMAJIK_DIRECTED_WALK_ESCAPE_KEY = 27,
    QMAJIK_DIRECTED_WALK_DIRECTION_FACES = 9,
    QMAJIK_DIRECTED_WALK_DIRECTION_CENTER = 5,
    QMAJIK_DIRECTED_WALK_SCROLL_MODE = 4
};

/* Advance a directed walk (the running command) by one step.  Escape
   aborts it (removing the walk record and banking one move); confusion
   effect on the walker randomises the heading.  After a successful step
   the hero's view edges are refreshed and the view scrolled; the corridor
   logic in select_terrain_direction then stops the walk or turns it.
   Returns 0 only when the step itself failed. */
int update_actor_directed_walk(qmajik_actor far *actor,
                               qmajik_effect_record far *action)
{
    int move_result;
    int key;
    int adjustment;
    register int direction;

    if ((key = kbhit()) != 0 &&
        (key = getch()) == QMAJIK_DIRECTED_WALK_ESCAPE_KEY) {
        detach_and_free_effect(actor, action);
        ++actor->stored_moves;
        return 1;
    }

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        while ((direction = random_below(
                    QMAJIK_DIRECTED_WALK_DIRECTION_FACES)) ==
               QMAJIK_DIRECTED_WALK_DIRECTION_CENTER)
            ;
    } else {
        direction = action->magnitude;
    }

    move_result = object_attempt_step(actor, direction);
    if (move_result != 0) {
        if (shared_game_state.hero == actor)
            refresh_actor_view_edges(actor);
        adjustment = adjust_scrolling_view(actor->row, actor->column,
                                           direction,
                                           QMAJIK_DIRECTED_WALK_SCROLL_MODE,
                                           actor->glyph);
        if (adjustment != 0) {
            detach_and_free_effect(actor, action);
            return 1;
        }
    }

    if (move_result == 0) {
        detach_and_free_effect(actor, action);
        adjust_scrolling_view(actor->row, actor->column,
                              direction, QMAJIK_DIRECTED_WALK_SCROLL_MODE,
                              actor->glyph);
    } else {
        if ((adjustment =
                 select_terrain_direction(actor, action->magnitude)) < 0)
            detach_and_free_effect(actor, action);
        if (adjustment > 0)
            action->magnitude = adjustment;
        if (move_result != 0)
            return 1;
    }
    return 0;
}
/* ===== End inlined source: dirwalk.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef action_record
#undef actor_record

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_TYPE_SYSTEM
/* ===== Begin inlined source: gridcalc.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Grid-neighbourhood counts and the noticing roll recovered from MAJIK.EXE. */

enum grid_topology_rule {
    QMAJIK_FIRST_RING_DIRECTION = 1,
    QMAJIK_DIRECTION_RING_END = 9,
    QMAJIK_REQUIRED_KIND_TRANSITIONS = 4,
    QMAJIK_NOTICE_FIRST_DEPTH_BAND = 7,
    QMAJIK_NOTICE_SECOND_DEPTH_BAND = 12,
    QMAJIK_NOTICE_THIRD_DEPTH_BAND = 17,
    QMAJIK_NOTICE_FIRST_DEPTH_SCORE = 100,
    QMAJIK_NOTICE_SECOND_DEPTH_SCORE = 75,
    QMAJIK_NOTICE_THIRD_DEPTH_SCORE = 50,
    QMAJIK_NOTICE_DEEPEST_SCORE = 25
};

extern unsigned char floor_list_table;
/* The topology code treats the canonical grid's list indexes as unsigned. */
#define grid_cells ((qmajik_index_row far *)shared_game_state.grid)

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Count the neighbours of a kind-2 square whose own kind word is 2,
   walking the eight directions in ring order. */
int count_adjacent_kind_two(int row, int column)
{
    register int direction;
    register int count;
    int index;

    if (grid_cells[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED)
        return 0;
    direction = QMAJIK_FIRST_RING_DIRECTION;
    count = 0;
    for (index = QMAJIK_FIRST_RING_DIRECTION;
         index < QMAJIK_DIRECTION_RING_END; ++index) {
        if (grid_cells[shared_game_state.row_steps[direction] + row]
                [shared_game_state.column_steps[direction] + column].terrain ==
            QMAJIK_TERRAIN_OCCUPIED)
            ++count;
        direction = shared_game_state.direction_turns[direction].left_turn;
    }
    return count;
}

/* True when walking the ring around a kind-2 square crosses between
   kind 2 and kind 3-or-8 exactly four times. */
int has_four_kind_transitions(int row, int column)
{
    register int direction;
    register int count;
    int index;
    int second_kind;
    int first_kind;

    if (grid_cells[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED) {
        direction = QMAJIK_FIRST_RING_DIRECTION;
        count = 0;
        for (index = QMAJIK_FIRST_RING_DIRECTION;
             index < QMAJIK_DIRECTION_RING_END; ++index) {
            first_kind = grid_cells[
                             shared_game_state.row_steps[direction] + row]
                             [shared_game_state.column_steps[direction] +
                              column].terrain;
            second_kind =
                grid_cells[shared_game_state.row_steps[
                               shared_game_state.direction_turns[direction]
                                   .left_turn] + row]
                    [shared_game_state.column_steps[
                         shared_game_state.direction_turns[direction]
                             .left_turn] + column].terrain;
            if (first_kind == QMAJIK_TERRAIN_OCCUPIED &&
                (second_kind == QMAJIK_TERRAIN_WALLED ||
                 second_kind == QMAJIK_TERRAIN_WALL))
                ++count;
            if (second_kind == QMAJIK_TERRAIN_OCCUPIED &&
                (first_kind == QMAJIK_TERRAIN_WALLED ||
                 first_kind == QMAJIK_TERRAIN_WALL))
                ++count;
            direction = shared_game_state.direction_turns[direction].left_turn;
        }
        if (count == QMAJIK_REQUIRED_KIND_TRANSITIONS)
            return 1;
    }
    return 0;
}
#endif

/* The record-list table pointer at 0x40AD2 (floor_list_table + 8). */
#define item_groups \
    (*(qmajik_effect_record far * far * near *)(&floor_list_table + 8U))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
/* The noticing roll (image 0x23760, catalog 17 NOTICING_ROLL): the
   magnitude of a kind-0x25 (light) record on the square's record list,
   plus a base that falls with depth (100/75/50/25 at levels
   <7/<12/<17/deeper). */
int noticing_roll(int row, int column)
{
    qmajik_effect_record far *node;
    register int notice_score;

    node = item_groups[grid_cells[row][column].record_list];
    notice_score = 0;
    while (node != 0) {
        if (node->kind == QMAJIK_EFFECT_CELL_LIGHT) {
            notice_score += node->magnitude;
            break;
        }
        node = node->next;
    }
    if (shared_game_state.dungeon_level < QMAJIK_NOTICE_FIRST_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_FIRST_DEPTH_SCORE;
    else if (shared_game_state.dungeon_level <
             QMAJIK_NOTICE_SECOND_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_SECOND_DEPTH_SCORE;
    else if (shared_game_state.dungeon_level <
             QMAJIK_NOTICE_THIRD_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_THIRD_DEPTH_SCORE;
    else
        notice_score += QMAJIK_NOTICE_DEEPEST_SCORE;
    return notice_score;
}
#endif
/* ===== End inlined source: gridcalc.c ===== */
#undef current_level
#undef item_groups
#undef direction_links
#undef direction_rows
#undef direction_columns
#undef grid_cells
#undef QMAJIK_SEGMENT

/* ===== Begin inlined source: openadj.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Three-direction open-cell predicate recovered from MAJIK.EXE. */

extern int far direction_columns[];
extern int far direction_rows[];

/* Per-direction step tables in the game-state block: +0x10 column steps,
   +0x24 row steps (catalog 11). */
#define direction_columns ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
#define direction_rows ((int far *)(QMAJIK_GAME_DATA_BASE + 36U))
#define cell_is_open has_four_kind_transitions

#include "typeview.h"
/* Numpad-direction opposites (10 - direction), at type bytes +6605. */
#define opposite_directions \
    ((int near *)(QMAJIK_TYPE_BYTES + \
                  QMAJIK_TYPE_OPPOSITE_DIRECTION_TABLE_OFFSET))

/* Return 1 when at least two of three cells pass the open test: the
   cell itself and its neighbours toward `direction` and its opposite.
   One original dirpath caller omits `direction`; under the Turbo C calling
   convention this reads the adjacent caller-stack word. Pushing an explicit
   value changes the executable, so the recovered K&R ABI remains visible. */
int has_two_open_directions(row, column, direction)
int row;
int column;
int direction;
{
    register int count;
    register int test_direction;

    test_direction = direction;
    count = 0;
    count += cell_is_open(row, column);
    count += cell_is_open(
        row + direction_rows[test_direction],
        column + direction_columns[test_direction]);
    count += cell_is_open(
        row + direction_rows[opposite_directions[test_direction]],
        column + direction_columns[opposite_directions[test_direction]]);
    count = count < 2 ? 0 : 1;
    return count;
}
/* ===== End inlined source: openadj.c ===== */
#undef direction_rows
#undef direction_columns
/* ===== Begin inlined source: dirpath.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Directional terrain-path selection recovered from MAJIK.EXE. */

enum terrain_direction_result {
    TERRAIN_DIRECTION_STOP = -1,
    TERRAIN_DIRECTION_NONE = 0,
    TERRAIN_CLASS_TWO_WAY = 2,
    TERRAIN_CLASS_THREE_WAY = 3
};

extern unsigned char floor_list_table;
#define dirpath_shared shared_game_state
#define dirpath_object_groups \
    (*(qmajik_pool_record far * far * near *)&floor_list_table)
#define dirpath_actor_groups \
    (*(void far * far * near *)(&floor_list_table + 4U))
#define classify_direction_terrain count_adjacent_kind_two
#define direction_position_is_valid has_four_kind_transitions
#define direction_path_flag has_two_open_directions

#include "typeview.h"
/* Numpad-direction opposites (10 - direction), at type bytes +6605. */
#define direction_roots \
    ((int near *)(QMAJIK_TYPE_BYTES + \
                  QMAJIK_TYPE_OPPOSITE_DIRECTION_TABLE_OFFSET))

/* Steer a directed walk standing at the actor's square and heading in
   `direction`.  Returns -1 to stop the walk: something lies on the
   current square whose chain has no concealed-item marker, a creature holds
   the square ahead, or the corridor/terrain rules refuse the move.
   Returns a positive direction to continue in — possibly a turn found
   by chaining through the turn-direction nodes when a wall or doorway
   (walled or wall terrain) is ahead.  The middle classify call on the square
   behind is made and its result discarded, as in the original. */
int select_terrain_direction(qmajik_actor far *actor,
                             register int direction)
{
    int terrain;
    int current_class;
    int forward_class;
    int path_flag;
    int second_direction;
    register int first_direction;

    if (dirpath_object_groups[
            dirpath_shared.grid[actor->row][actor->column].floor_list] != 0) {
        if (find_record_by_kind(
                dirpath_object_groups[
                    dirpath_shared.grid[actor->row][actor->column].floor_list]
                    ->contents,
                QMAJIK_EFFECT_CONCEALED_ITEM) == 0)
            return TERRAIN_DIRECTION_STOP;
    }

    if (dirpath_actor_groups[
            dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[direction]]
                [actor->column + dirpath_shared.column_steps[direction]]
                .creature] != 0)
        return TERRAIN_DIRECTION_STOP;

    terrain = dirpath_shared.grid[
        actor->row + dirpath_shared.row_steps[direction]]
        [actor->column + dirpath_shared.column_steps[direction]].terrain;
    path_flag = direction_path_flag(actor->row, actor->column, direction);

    if (terrain == QMAJIK_TERRAIN_WALLED || terrain == QMAJIK_TERRAIN_WALL) {
        if (path_flag == 0)
            return TERRAIN_DIRECTION_STOP;

        first_direction = dirpath_shared.direction_turns[
            dirpath_shared.direction_turns[direction_roots[direction]].left_turn]
            .left_turn;
        if (dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[first_direction]]
                [actor->column + dirpath_shared.column_steps[first_direction]]
                .terrain != QMAJIK_TERRAIN_OCCUPIED)
            first_direction = TERRAIN_DIRECTION_NONE;

        if (first_direction == TERRAIN_DIRECTION_NONE) {
            first_direction = dirpath_shared.direction_turns[
                dirpath_shared.direction_turns[
                    dirpath_shared.direction_turns[direction_roots[direction]]
                        .left_turn]
                    .left_turn]
                .left_turn;
            if (dirpath_shared.grid[
                    actor->row + dirpath_shared.row_steps[first_direction]]
                    [actor->column +
                     dirpath_shared.column_steps[first_direction]]
                    .terrain != QMAJIK_TERRAIN_OCCUPIED)
                first_direction = TERRAIN_DIRECTION_NONE;
        }

        second_direction = dirpath_shared.direction_turns[
            dirpath_shared.direction_turns[direction_roots[direction]].right_turn]
            .right_turn;
        if (dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[second_direction]]
                [actor->column + dirpath_shared.column_steps[second_direction]]
                .terrain == QMAJIK_TERRAIN_OCCUPIED)
            goto second_direction_found;

        second_direction = dirpath_shared.direction_turns[
            dirpath_shared.direction_turns[
                dirpath_shared.direction_turns[direction_roots[direction]].right_turn]
                .right_turn]
            .right_turn;
        if (dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[second_direction]]
                [actor->column + dirpath_shared.column_steps[second_direction]]
                .terrain != QMAJIK_TERRAIN_OCCUPIED)
            goto second_direction_missing;

second_direction_found:
        if (first_direction != TERRAIN_DIRECTION_NONE)
            return TERRAIN_DIRECTION_STOP;
        return second_direction;

second_direction_missing:
        if (first_direction == TERRAIN_DIRECTION_NONE)
            return TERRAIN_DIRECTION_STOP;
        return first_direction;
    }

    current_class = classify_direction_terrain(actor->row, actor->column);
    classify_direction_terrain(
        actor->row - dirpath_shared.row_steps[direction],
        actor->column - dirpath_shared.column_steps[direction]);
    forward_class = classify_direction_terrain(
        actor->row + dirpath_shared.row_steps[direction],
        actor->column + dirpath_shared.column_steps[direction]);

    if (path_flag != 0) {
        if (current_class == TERRAIN_CLASS_TWO_WAY)
            return direction;
        if (current_class == TERRAIN_CLASS_THREE_WAY &&
            forward_class == TERRAIN_CLASS_TWO_WAY)
            return direction;
        if (direction_position_is_valid(
                actor->row + dirpath_shared.row_steps[direction],
                actor->column + dirpath_shared.column_steps[direction]) == 0)
            return TERRAIN_DIRECTION_STOP;
        if (current_class < forward_class)
            return TERRAIN_DIRECTION_STOP;
    }
    if (path_flag != 0)
        return direction;
    if (direction_path_flag(
            actor->row + dirpath_shared.row_steps[direction],
            actor->column + dirpath_shared.column_steps[direction]) != 0)
        return TERRAIN_DIRECTION_STOP;
    return direction;
}
/* ===== End inlined source: dirpath.c ===== */
#undef dirpath_actor_groups
#undef dirpath_object_groups
#undef dirpath_shared

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_TYPE_SYSTEM
/* ===== Begin inlined source: useitem.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
#include "events.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x1E9F1 (25F8:0B71).
 *
 * Selects an adjacent target and dispatches an item's actor, ground-object,
 * or empty-cell action through the game's definition-driven handler table.
 */

#define atol qmajik_unused_atol
#include <stdlib.h>
#undef atol

typedef int (far *item_handler)();
typedef int (far *pending_handler)();

enum item_action_layout {
    ITEM_ACTION_RECORD_KIND_OFFSET = 8,
    ITEM_ACTION_RECORD_HANDLER_OFFSET = 10,
    ITEM_ACTION_RECORD_SUBJECT_OFFSET = 14,
    ITEM_ACTION_RECORD_FLAGS_OFFSET = 16,
    ITEM_ACTION_RECORD_MAGNITUDE_OFFSET = 18,
    ITEM_ACTION_RECORD_CONTENTS_OFFSET = 20,
    ITEM_ACTION_COMMAND_OFFSET = 32,
    ITEM_ACTION_STORED_MOVES_OFFSET = 36,
    ITEM_ACTION_ACTOR_ROW_OFFSET = 43,
    ITEM_ACTION_ACTOR_COLUMN_OFFSET = 44,
    ITEM_ACTION_ACTOR_STATE_OFFSET = 45,
    ITEM_ACTION_ACTOR_GLYPH_OFFSET = 46,
    ITEM_ACTION_ACTOR_MODES_OFFSET = 48,
    ITEM_ACTION_OBJECT_ROW_OFFSET = 13,
    ITEM_ACTION_OBJECT_COLUMN_OFFSET = 14,
    ITEM_ACTION_OBJECT_FLAGS_OFFSET = 16,
    ITEM_ACTION_COMMAND_MAGNITUDE_OFFSET = 26,
    ITEM_ACTION_VARIANT_NAME_OFFSET = 5,
    ITEM_ACTION_ACTOR_HANDLER_OFFSET = 17,
    ITEM_ACTION_OBJECT_HANDLER_OFFSET = 15,
    ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET = 19
};

enum item_action_grid_part {
    ITEM_ACTION_FLOOR_GRID_PART = 0,
    ITEM_ACTION_ACTOR_GRID_PART = 2
};

enum item_action_rule {
    ITEM_ACTION_ADJACENT_DISTANCE = 1,
    ITEM_ACTION_ESCAPE_KEY = 27,
    ITEM_ACTION_TARGETING_MODE = 4,
    ITEM_ACTION_RECORD_HUNTING_STATE = 1,
    ITEM_ACTION_MENU_COUNT_OFFSET = 3780,
    ITEM_ACTION_PENDING_COMMAND_MESSAGE_OFFSET = 455,
    ITEM_ACTION_PENDING_SUBJECT_MESSAGE_OFFSET = 460,
    ITEM_ACTION_INVALID_ACTOR_MESSAGE = 9695,
    ITEM_ACTION_CURRENT_ACTOR_MESSAGE = 9701,
    ITEM_ACTION_SELECTION_FAILED_MESSAGE = 9713,
    ITEM_ACTION_INVALID_TARGET_MESSAGE = 9721,
    ITEM_ACTION_BLOCKED_MESSAGE = 9745,
    ITEM_ACTION_MISSING_HANDLER_MESSAGE = 9797,
    ITEM_ACTION_NO_OBJECT_MESSAGE = 9843,
    ITEM_ACTION_ALLOCATION_MESSAGE = 9866,
    ITEM_ACTION_CLONE_MESSAGE = 9871
};

#define ITEM_ACTIONS_BLOCKED_MODE 0x20

#define LONG_AT(pointer, offset) \
    (*(volatile long far *)((char far *)(pointer) + (offset)))
/* Word of the 33-byte master variant entry (table at 0x4CA50). */
#define DEF_WORD(index, offset) \
    (*(int near *)((char near *)dispatch_item_definitions + \
                   (unsigned)(index) * QMAJIK_ITEM_VARIANT_BYTES + (offset)))
/* List head stored for the square's slot: grid entry part 0 = floor
   list, part 2 = creature list (row stride 400, entry 8 bytes). */
#define CELL_ADDRESS(table, row, column, part) \
    LONG_AT((table), (unsigned)QMAJIK_WORD_AT( \
        (char far *)world_grid + (unsigned)(row) * QMAJIK_GRID_ROW_BYTES + \
        (unsigned)(column) * QMAJIK_GRID_ENTRY_BYTES, (part)) * \
            QMAJIK_FAR_POINTER_BYTES)
#define CELL_POINTER(table, row, column, part) \
    QMAJIK_FAR_AT((table), (unsigned)QMAJIK_WORD_AT( \
        (char far *)world_grid + (unsigned)(row) * QMAJIK_GRID_ROW_BYTES + \
        (unsigned)(column) * QMAJIK_GRID_ENTRY_BYTES, (part)) * \
            QMAJIK_FAR_POINTER_BYTES)

extern int object_selection_state;
extern unsigned char far menu_display_data;
#define object_selection_state (*(int far *)(&menu_display_data + ITEM_ACTION_MENU_COUNT_OFFSET))

extern unsigned char floor_list_table;
/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define current_actor \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The 100x50 grid pointer (DGROUP+0x108, 0x40678). */
#define world_grid \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* Floor-list table pointer (0x40ACA) and creature-list table pointer
   (0x40ACE). */
#define map_object_heads (*(char far * near *)&floor_list_table)
#define map_actor_heads \
    (*(char far * near *)(&floor_list_table + QMAJIK_FAR_POINTER_BYTES))


typedef qmajik_actor pending_entity;

/* Contextual name for the canonical effect/item subject record. */
typedef qmajik_effect_record pending_subject;

/* Pool-record view: the queued command; its tag/strength words at
   +0x0e hold the subject pointer, +0x1a the magnitude to run with. */
typedef qmajik_event_record pending_command;

/* Game-state block view; only the hero pointer is read. */

extern unsigned char master_variant_table_end;
#define pending_hero \
    (*(pending_entity far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The master variant table at 0x4CA50 (stride 0x21; +5 holds the
   variant's display-name pointer) and the handler table at 0x4E121. */
#define pending_definitions \
    ((char far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define pending_handlers \
    ((pending_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

union pending_pointer {
    unsigned long address;
    char far *pointer;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM

/* Run a creature's queued command: announce the subject's variant name,
   swap the command's magnitude into the subject, call the subject's
   handler, restore the magnitude, and -- unless the creature is gone --
   advance its banked credit, set it hunting, and recycle the command. */
int apply_entity_pending_command(pending_entity far *entity)
{
    union pending_pointer subject;
    union pending_pointer command;
    register int saved_magnitude;

    if ((command.address = LONG_AT(entity, ITEM_ACTION_COMMAND_OFFSET)) == 0)
        report_cell_group_failure(cmd_pending_missing_command);

    if ((subject.address = LONG_AT(
             command.pointer, ITEM_ACTION_RECORD_SUBJECT_OFFSET)) == 0)
        report_cell_group_failure(cmd_pending_missing_subject);

    saved_magnitude = QMAJIK_WORD_AT(subject.pointer,
                              ITEM_ACTION_RECORD_MAGNITUDE_OFFSET);
    if (QMAJIK_WORD_AT(subject.pointer, ITEM_ACTION_RECORD_HANDLER_OFFSET) != 0) {
        refresh_actor_view_edges(pending_hero);
        play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
        write_message_line(*(char far * far *)(pending_definitions +
            (unsigned)(QMAJIK_WORD_AT(subject.pointer,
                               ITEM_ACTION_RECORD_KIND_OFFSET) &
                       QMAJIK_MASTER_VARIANT_INDEX_MASK) *
                QMAJIK_ITEM_VARIANT_BYTES + ITEM_ACTION_VARIANT_NAME_OFFSET));
        QMAJIK_WORD_AT(subject.pointer, ITEM_ACTION_RECORD_MAGNITUDE_OFFSET) =
            QMAJIK_WORD_AT(command.pointer, ITEM_ACTION_COMMAND_MAGNITUDE_OFFSET);
        pending_handlers[QMAJIK_WORD_AT(subject.pointer,
                                 ITEM_ACTION_RECORD_HANDLER_OFFSET)](
            entity, subject.pointer);
        QMAJIK_WORD_AT(subject.pointer, ITEM_ACTION_RECORD_MAGNITUDE_OFFSET) =
            saved_magnitude;
    }

    if ((entity->state_flags & QMAJIK_CREATURE_GONE) == 0) {
        refresh_creature_panel(pending_hero);
        entity->stored_moves++;
        set_record_state(entity, ITEM_ACTION_RECORD_HUNTING_STATE);
        entity->pending_action.record = 0;
        free_event((pending_command far *)command.pointer);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
#include "typeview.h"
#define dispatch_item_definitions ((char near *)QMAJIK_TYPE_BYTES)
#define dispatch_item_handlers ((item_handler near *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_HANDLER_TABLE_OFFSET))
#define invalid_actor_message ((char near *)ITEM_ACTION_INVALID_ACTOR_MESSAGE)
#define current_actor_message ((char near *)ITEM_ACTION_CURRENT_ACTOR_MESSAGE)
#define invalid_target_message ((char near *)ITEM_ACTION_INVALID_TARGET_MESSAGE)
#define retry_action_message ((char near *)ITEM_ACTION_CURRENT_ACTOR_MESSAGE)
#define selection_failed_message ((char near *)ITEM_ACTION_SELECTION_FAILED_MESSAGE)
#define blocked_action_message ((char near *)ITEM_ACTION_BLOCKED_MESSAGE)
#define missing_action_message ((char near *)ITEM_ACTION_MISSING_HANDLER_MESSAGE)
#define no_object_message ((char near *)ITEM_ACTION_NO_OBJECT_MESSAGE)
#define allocation_message ((char near *)ITEM_ACTION_ALLOCATION_MESSAGE)
#define clone_message ((char near *)ITEM_ACTION_CLONE_MESSAGE)
#define selection_prompt ((char near *)ITEM_ACTION_CURRENT_ACTOR_MESSAGE)


/* Aim an item at an adjacent square and run its master-variant handlers
   (entry words +0x11 on the creature there, +0x0f on what lies there,
   +0x13 for the square itself); the hero gets a floor-or-equipment
   prompt ('f'/'e', escape cancels) and pile/inventory selection menus.
   Non-hero actors are charged a move's banked credit on success. */
int dispatch_item_action(char far *actor, char far *item)
{
    char far *cell_object;
    long cell_actor;
    int far *row_address;
    int far *column_address;
    int row;
    int column;
    int action;
    register int variant_index;
    register int handler_result;

    if (actor == 0) {
        write_message_line(invalid_actor_message);
        goto failed;
    }

    handler_result = 0;
choose_target:
    if (actor == current_actor)
        write_message_line(current_actor_message);
    row = 0;
    column = 0;
    row_address = &row;
    column_address = &column;
    if (actor == current_actor)
        adjust_scrolling_view(QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_ROW_OFFSET),
                              QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET),
                              0, ITEM_ACTION_TARGETING_MODE,
                              QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_GLYPH_OFFSET));
    if (!resolve_record_position(actor, row_address, column_address)) {
        if (actor != current_actor)
            goto failed;
selection_failure:
        write_message_line(selection_failed_message);
        goto failed;
    }

    if (actor != current_actor) {
        if (abs(row - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_ROW_OFFSET)) >
                ITEM_ACTION_ADJACENT_DISTANCE) {
            write_message_line(invalid_target_message);
            goto failed;
        }
        if (abs(column - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET)) >
                ITEM_ACTION_ADJACENT_DISTANCE) {
            write_message_line(invalid_target_message);
            goto failed;
        }
    }
    if (abs(row - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_ROW_OFFSET)) >
            ITEM_ACTION_ADJACENT_DISTANCE)
        goto choose_target;
    if (abs(column - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET)) >
            ITEM_ACTION_ADJACENT_DISTANCE)
        goto choose_target;

    variant_index = QMAJIK_WORD_AT(item, ITEM_ACTION_RECORD_KIND_OFFSET) &
        QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (DEF_WORD(variant_index, ITEM_ACTION_ACTOR_HANDLER_OFFSET) != 0) {
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, row, column,
                                       ITEM_ACTION_ACTOR_GRID_PART)) == 0)
            goto no_actor_handler;
        handler_result = dispatch_item_handlers[
            DEF_WORD(variant_index, ITEM_ACTION_ACTOR_HANDLER_OFFSET)](
                cell_actor, item);
        if (actor == current_actor)
            goto succeeded;
        if (handler_result != 0)
            QMAJIK_WORD_AT(actor, ITEM_ACTION_STORED_MOVES_OFFSET) +=
                pace_after_effects(actor);
        goto return_result;
    }

no_actor_handler:
    if (DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET) != 0) {
      if (actor != current_actor) {
        if ((cell_object = (char far *)CELL_ADDRESS(
                 map_object_heads, row, column,
                 ITEM_ACTION_FLOOR_GRID_PART)) != 0)
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET)](
                    cell_object, item);
        else if (DEF_WORD(variant_index,
                          ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index,
                         ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                    item, row, column);
        if (handler_result == 0)
            goto failed;
        goto charge_turn;
      } else {
        action = 0;
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, row, column,
                                       ITEM_ACTION_ACTOR_GRID_PART)) !=
            (long)current_actor)
            action = 'f';

prompt_action:
        while (action != 'f' && action != 'e') {
            write_message_line(blocked_action_message);
            action = getch();
            if (action == ITEM_ACTION_ESCAPE_KEY)
                goto failed;
        }

        if (action == 'f') {
            if (QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_MODES_OFFSET) &
                    ITEM_ACTIONS_BLOCKED_MODE)
                goto blocked;
            cell_object = CELL_POINTER(map_object_heads, row, column,
                                       ITEM_ACTION_FLOOR_GRID_PART);
            if (cell_object == 0) {
                if (DEF_WORD(variant_index,
                             ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
                    handler_result = dispatch_item_handlers[
                        DEF_WORD(variant_index,
                                 ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                            item, row, column);
                if (handler_result != 0)
                    goto failed;
                goto no_object;
            }

            if (count_link_groups((struct flagged_link far *)cell_object) != 1) {
                clear_screen_entries();
                while (cell_object != 0) {
                    if (!(QMAJIK_WORD_AT(cell_object, ITEM_ACTION_OBJECT_FLAGS_OFFSET) &
                          QMAJIK_ITEM_IN_PILE)) {
                        if (find_record_by_kind(
                                *(long far *)((char far *)cell_object +
                                    ITEM_ACTION_RECORD_CONTENTS_OFFSET),
                                QMAJIK_EFFECT_CONCEALED_ITEM) == 0)
                            add_text_list_entry(cell_object, (char far *)0);
                    }
                    while (cell_object != 0 &&
                           (QMAJIK_WORD_AT(cell_object,
                                    ITEM_ACTION_OBJECT_FLAGS_OFFSET) &
                            QMAJIK_ITEM_CHAINED))
                        cell_object = QMAJIK_FAR_AT(cell_object, 0);
                    if (cell_object != 0)
                        cell_object = QMAJIK_FAR_AT(cell_object, 0);
                }
                if (object_selection_state == 0 &&
                    DEF_WORD(variant_index,
                             ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) == 0)
                    goto no_object;
                goto acquire_object;
no_object:
                write_message_line(no_object_message);
                goto failed;
acquire_object:
                cell_object = select_menu_list_record(selection_prompt, 0);
                if (cell_object == 0) {
                    write_message_line(allocation_message);
                    goto failed;
                }
            }
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET)](
                    cell_object, item);
return_result:
            return handler_result;
        }

        clear_screen_entries();
        draw_actor_inventory((char far *)cell_actor, 0);
        cell_object = select_menu_list_record(selection_prompt, 0);
        if (object_selection_state == 0) {
            write_message_line(clone_message);
        } else if (cell_object == 0) {
            if (DEF_WORD(variant_index,
                         ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
                handler_result = dispatch_item_handlers[
                    DEF_WORD(variant_index,
                             ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                        item, row, column);
            if (handler_result != 0)
                goto failed;
            goto selection_failure;
        } else {
            QMAJIK_BYTE_AT(cell_object, ITEM_ACTION_OBJECT_ROW_OFFSET) =
                QMAJIK_BYTE_AT(cell_actor, ITEM_ACTION_ACTOR_ROW_OFFSET);
            QMAJIK_BYTE_AT(cell_object, ITEM_ACTION_OBJECT_COLUMN_OFFSET) =
                QMAJIK_BYTE_AT(cell_actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET);
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET)](
                    cell_object, item);
            goto succeeded;
        }
        goto failed;
      }
    }

    if ((QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_MODES_OFFSET) &
         ITEM_ACTIONS_BLOCKED_MODE) && actor == current_actor) {
blocked:
        write_message_line(missing_action_message);
failed:
        return 0;
    }
    if (DEF_WORD(variant_index, ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
        dispatch_item_handlers[
            DEF_WORD(variant_index, ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                item, row, column);
    if (actor == current_actor)
        goto succeeded;

charge_turn:
    QMAJIK_WORD_AT(actor, ITEM_ACTION_STORED_MOVES_OFFSET) +=
        pace_after_effects(actor);
succeeded:
    return 1;
}
#endif

#undef object_selection_state
#undef pending_handlers
#undef pending_definitions
#undef pending_hero
#undef map_actor_heads
#undef map_object_heads
#undef world_grid
#undef current_actor
/* ===== End inlined source: useitem.c ===== */
#undef object_selection_state
#undef map_actor_heads
#undef map_object_heads
#undef world_grid
#undef current_actor
#undef QMAJIK_SEGMENT

/* ===== End inlined source: pathall.c ===== */
#undef item_handler
#undef byte

/* ===== Begin inlined source: actapply.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Definition-dispatched actor action application recovered from MAJIK.EXE. */

typedef qmajik_effect_record apply_action;

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
#define apply_map ((qmajik_index_row far *)shared_game_state.grid)

typedef int (far *apply_handler)();

#include "typeview.h"
#define apply_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define apply_handlers \
    ((apply_handler near *)(QMAJIK_TYPE_BYTES + \
                            QMAJIK_TYPE_HANDLER_TABLE_OFFSET))

extern unsigned long far *apply_object_groups;
extern unsigned long far *apply_actor_groups;
extern unsigned char floor_list_table;
#define apply_object_groups \
    (*(unsigned long far * near *)&floor_list_table)
#define apply_actor_groups \
    (*(unsigned long far * near *)(&floor_list_table + 4U))

#define unavailable_apply_message \
    ((char near *)QMAJIK_TYPE_ACTION_ABORTED_MESSAGE_ADDRESS)

/* Apply a definition-dispatched action: resolve the target square, walk
   the visible line toward it with strength 10 * effect-adjusted stat
   + 5 * level (at least 10), then run the definition's on-creature,
   on-lying, and always handlers at the square reached.  A non-hero
   actor that is still there banks the action's cost and reports 1. */
int apply_actor_action(qmajik_actor far *actor,
                       apply_action far *action)
{
    unsigned long lying_record;
    unsigned long creature_record;
    int destination_row;
    int destination_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int adjusted_stat;
    int strength;
    int row;
    int column;
    int glyph;
    int handler_result;
    register unsigned int definition;
    register int actor_row;

    row = 0;
    column = 0;
    row_address = &row;
    column_address = &column;
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (shared_game_state.hero == actor)
            write_message_line(unavailable_apply_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(actor, QMAJIK_TAG_INTELLIGENCE,
                                       actor->stats->base_stats[
                                           QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]);
    strength = adjusted_stat * 10 + actor->level * 5;
    strength = strength < 10 ? 10 : strength;
    glyph = apply_definitions[action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    actor_row = actor->row;
    destination_row = *row_address;
    actor_column = actor->column;
    destination_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (shared_game_state.hero != actor) {
        if (walk_visible_coordinate_line(row_address, column_address,
                                         destination_row, destination_column,
                                         strength, glyph, 0) == 0)
            return 0;
    }
    else {
        walk_visible_coordinate_line(row_address, column_address,
                                     destination_row, destination_column,
                                     strength, glyph, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    handler_result = 0;
    if (apply_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = apply_actor_groups[
                 apply_map[actor_row][actor_column].creature]) != 0)
            handler_result = apply_handlers[
                apply_definitions[definition].on_creature_handler](
                    creature_record, action);
    }
    if (apply_definitions[definition].on_lying_handler != 0) {
        if ((lying_record = apply_object_groups[
                 apply_map[actor_row][actor_column].floor_list]) != 0)
            handler_result = apply_handlers[
                apply_definitions[definition].on_lying_handler](
                    lying_record, action);
    }
    if (apply_definitions[definition].always_handler != 0)
        handler_result = apply_handlers[
            apply_definitions[definition].always_handler](
                action, actor_row, actor_column);

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        shared_game_state.hero != actor) {
        actor->stored_moves += pace_after_effects(actor);
        return 1;
    }
    return handler_result;
}
/* ===== End inlined source: actapply.c ===== */
#undef apply_actor_groups
#undef apply_object_groups
#undef apply_shared

/* ===== Begin inlined source: touch.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Actor touch-action setup recovered from MAJIK.EXE. */

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the travelling glyph is read here. */
#include "typeview.h"
#define target_kinds ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)

#define aborted_message \
    ((char near *)QMAJIK_TYPE_ACTION_ABORTED_MESSAGE_ADDRESS)

/* Begin a touch action: resolve the target square, then trace the grid
   effect from the actor's square toward it with strength 10 * effect-
   adjusted stat + 5 * level (at least 10), drawing the variant's glyph
   and ignoring blocking terrain.  A non-hero actor that is still there
   banks the action's cost and reports 1. */
int begin_actor_touch(qmajik_actor far *actor,
                      qmajik_effect_record far *target)
{
    unsigned destination_column;
    unsigned actor_row;
    unsigned actor_column;
    unsigned far *row_pointer;
    unsigned far *column_pointer;
    int adjusted_stat;
    unsigned position[2];
    unsigned char glyph;
    int trace_result;
    register int strength;
    register unsigned destination_row;

    position[0] = 0;
    position[1] = 0;
    row_pointer = &position[0];
    column_pointer = &position[1];
    if (resolve_record_position(actor, row_pointer, column_pointer) == 0) {
        if (shared_game_state.hero == actor)
            write_message_line(aborted_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(actor, QMAJIK_TAG_INTELLIGENCE,
        actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]);
    strength = adjusted_stat * QMAJIK_TOUCH_STAT_MULTIPLIER +
               (unsigned)actor->level * QMAJIK_TOUCH_LEVEL_MULTIPLIER;
    strength = strength < QMAJIK_TOUCH_MINIMUM_STRENGTH
                   ? QMAJIK_TOUCH_MINIMUM_STRENGTH : strength;

    glyph = target_kinds[target->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    actor_row = actor->row;
    destination_row = *row_pointer;
    actor_column = actor->column;
    destination_column = *column_pointer;
    *row_pointer = actor_row;
    *column_pointer = actor_column;
    trace_result = trace_grid_effect(target, row_pointer, column_pointer,
                               destination_row, destination_column, strength,
                               glyph, QMAJIK_TRACE_IGNORES_TERRAIN);

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        shared_game_state.hero != actor) {
        actor->stored_moves += pace_after_effects(actor);
        return 1;
    }
    return trace_result;
}
/* ===== End inlined source: touch.c ===== */
#undef shared_actor_state

/* ===== Begin inlined source: tracefx.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Grid-line effect tracing and callback dispatch recovered from MAJIK.EXE. */


typedef int (far *trace_handler)();

#include "typeview.h"
#define trace_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define trace_handlers \
    ((trace_handler near *)(QMAJIK_TYPE_BYTES + \
                            QMAJIK_TYPE_HANDLER_TABLE_OFFSET))
extern qmajik_display_runtime far trace_graphics;
extern unsigned long far * far trace_object_table;
extern unsigned long far * far trace_actor_table;

extern unsigned char floor_list_table;
extern unsigned char video_class;
#define trace_shared shared_game_state
#define trace_graphics                                             \
    (*(qmajik_display_runtime far *)                                \
         ((unsigned char far *)&video_class - \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define trace_object_table \
    (*(unsigned long far * near *)&floor_list_table)
#define trace_actor_table \
    (*(unsigned long far * near *)(&floor_list_table + 4U))


/* Trace the effect line from *row/*column toward the target square:
   at every square reached, draw the glyph when the square is in view
   and the hero's sight path reaches it, then run the definition's
   on-creature, on-lying, and always handlers.  Blocking terrain (kind
   3 or 8) ends the trace unless ignore_terrain is set; each square
   costs 10 of remaining_range.  Returns the last handler handler_result. */
int trace_grid_effect(qmajik_pool_record far *source,
                      int far *row, int far *column,
                      int target_row, int target_column,
                      int remaining_range, int glyph,
                      int ignore_terrain)
{
    int row_difference;
    int column_difference;
    int row_step;
    int column_step;
    int terrain;
    int handler_result;
    unsigned int definition;
    int intercept;
    int direction;
    unsigned long lying_record;
    unsigned long creature_record;
    register int row_magnitude;
    register int column_magnitude;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    row_difference = target_row - *row;
    column_difference = target_column - *column;
    row_magnitude = __abs__(row_difference);
    column_magnitude = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    handler_result = 0;
    intercept = (*row * column_difference * -1) +
                (*column * row_difference);

    /* Line shapes: 1 diagonal, 2 vertical, 4 horizontal,
       8 mostly-vertical, 0x10 mostly-horizontal. */
    if (row_magnitude == column_magnitude)
        direction = QMAJIK_LINE_DIAGONAL;
    if (column_magnitude > row_magnitude)
        direction = QMAJIK_LINE_COLUMN_MAJOR;
    if (row_magnitude > column_magnitude)
        direction = QMAJIK_LINE_ROW_MAJOR;
    if (row_magnitude == 0)
        direction = QMAJIK_LINE_VERTICAL;
    if (column_magnitude == 0)
        direction = QMAJIK_LINE_HORIZONTAL;

    row_magnitude = row_difference;
    column_magnitude = column_difference;
    while (row_difference != 0 || column_difference != 0) {
        switch (direction) {
        case QMAJIK_LINE_DIAGONAL:
            *row += row_step;
        case QMAJIK_LINE_VERTICAL:
            *column += column_step;
            break;
        case QMAJIK_LINE_HORIZONTAL:
            *row += row_step;
            break;
        case QMAJIK_LINE_COLUMN_MAJOR:
            *column += column_step;
            *row = (intercept - (*column * row_magnitude)) /
                   (column_magnitude * -1);
            break;
        case QMAJIK_LINE_ROW_MAJOR:
            *row += row_step;
            *column = ((*row * column_magnitude) + intercept) / row_magnitude;
            break;
        }

        if (position_is_in_view(*row, *column) == 0)
            goto trace_callbacks;
        if (can_see_coordinate(trace_shared.hero,
                                    *row, *column) == 0)
            goto trace_callbacks;

        if (glyph != 0) {
            moveto(
                (*row - trace_shared.view_top + 1) *
                    trace_graphics.cell_width,
                (*column - trace_shared.view_left + 1) *
                    trace_graphics.cell_height);
            trace_shared.glyph_echo.bytes[0] = (char)glyph;
            draw_game_text(trace_graphics.effect_glyph_colour,
                           &trace_shared.glyph_echo.bytes[0]);
            trace_shared.screen_cells[*row][*column].glyph = (char)glyph;
            trace_shared.screen_cells[*row][*column].flags |=
                QMAJIK_TERRAIN_CHANGED;
        }

trace_callbacks:
        if (trace_definitions[definition].on_creature_handler != 0) {
            if ((creature_record = trace_actor_table[
                     trace_shared.grid[*row][*column].creature]) != 0)
                handler_result = trace_handlers[
                    trace_definitions[definition].on_creature_handler](
                        creature_record, source);
        }

        if (trace_definitions[definition].on_lying_handler != 0) {
            if ((lying_record = trace_object_table[
                     trace_shared.grid[*row][*column].floor_list]) != 0)
                handler_result = trace_handlers[
                    trace_definitions[definition].on_lying_handler](
                        lying_record, source);
        }

        if (trace_definitions[definition].always_handler != 0)
            handler_result = trace_handlers[
                trace_definitions[definition].always_handler](source,
                                                              *row,
                                                              *column);

        if (ignore_terrain == 0) {
            terrain = trace_shared.grid[*row][*column].terrain;
            if (terrain == QMAJIK_TERRAIN_WALLED ||
                terrain == QMAJIK_TERRAIN_WALL)
                break;
        }

        if ((remaining_range -= QMAJIK_TRACE_RANGE_COST_PER_SQUARE) <= 0)
            break;
        row_difference = target_row - *row;
        column_difference = target_column - *column;
    }
    return handler_result;
}
/* ===== End inlined source: tracefx.c ===== */
#undef trace_actor_table
#undef trace_object_table
#undef trace_graphics
#undef trace_shared
/* ===== Begin inlined source: effall.c ===== */
/* Original positioned and area-effect translation unit. */


/* ===== Begin inlined source: pathmark.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Straight-line map-square marking recovered from MAJIK.EXE. */
int cdecl __abs__(int operand);

enum line_path_shape {
    LINE_PATH_DIAGONAL = 1,
    LINE_PATH_VERTICAL = 2,
    LINE_PATH_HORIZONTAL = 4,
    LINE_PATH_MOSTLY_VERTICAL = 8,
    LINE_PATH_MOSTLY_HORIZONTAL = 16
};

/* +0x13b screen/terrain grid pointer and +0x108 grid pointer in the
   game-state block (catalog 11). */
#define map_marks \
    (*(qmajik_display_grid_row far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define grid_cells \
    (*(qmajik_map_grid_row far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Mark bit 2 of every screen-grid square along the line from the start
   toward the target, stopping at blocking terrain: kinds 3 and 8, or
   kind 8 only when pass_kind_three is set.  The area and spread passes
   later process and clear the marked squares. */
int mark_line_path(int start_row, int start_column,
                   int target_row, int target_column,
                   int pass_kind_three)
{
    register int row;
    register int column;
    int row_difference;
    int column_difference;
    int row_magnitude;
    int column_magnitude;
    int cell_kind;
    int intercept;
    int direction;
    int row_step;
    int column_step;

    column = start_column;
    row = start_row;
    map_marks[row].cells[column].flags |= QMAJIK_TERRAIN_SEEN;

    row_difference = target_row - row;
    column_difference = target_column - column;
    row_magnitude = __abs__(row_difference);
    column_magnitude = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    intercept = column_difference * row * -1 +
                row_difference * column;

    /* Select the exact stepping formula for the line's slope. */
    if (row_magnitude == column_magnitude)
        direction = LINE_PATH_DIAGONAL;
    if (column_magnitude > row_magnitude)
        direction = LINE_PATH_MOSTLY_VERTICAL;
    if (row_magnitude > column_magnitude)
        direction = LINE_PATH_MOSTLY_HORIZONTAL;
    if (row_magnitude == 0)
        direction = LINE_PATH_VERTICAL;
    if (column_magnitude == 0)
        direction = LINE_PATH_HORIZONTAL;

    row_magnitude = row_difference;
    column_magnitude = column_difference;
    while (row_difference != 0 || column_difference != 0) {
        switch (direction) {
        case LINE_PATH_DIAGONAL:
            row += row_step;
        case LINE_PATH_VERTICAL:
            column += column_step;
            break;
        case LINE_PATH_HORIZONTAL:
            row += row_step;
            break;
        case LINE_PATH_MOSTLY_VERTICAL:
            column += column_step;
            row = (intercept - row_magnitude * column) /
                  (column_magnitude * -1);
            break;
        case LINE_PATH_MOSTLY_HORIZONTAL:
            row += row_step;
            column = (column_magnitude * row + intercept) /
                     row_magnitude;
            break;
        }

        row_difference = target_row - row;
        column_difference = target_column - column;
        map_marks[row].cells[column].flags |= QMAJIK_TERRAIN_SEEN;
        cell_kind = grid_cells[row].cells[column].terrain;

        if (pass_kind_three == 0) {
            if (cell_kind == QMAJIK_TERRAIN_WALLED ||
                cell_kind == QMAJIK_TERRAIN_WALL)
                break;
        } else if (cell_kind == QMAJIK_TERRAIN_WALL) {
            break;
        }
    }
    return 0;
}
/* ===== End inlined source: pathmark.c ===== */
#undef grid_cells
#undef map_marks

#define compact_position chain_compact_position
#define effect_record chain_effect_record
#define type_definition chain_type_definition
/* ===== Begin inlined source: poschain.c ===== */
#include "qapi.h"
#include "records.h"
#include "effects.h"
#include "items.h"
/* Positioned record-chain application recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
#include "typeview.h"

/* The shared "where the chain landed" words at type bytes +6625/+6627. */
#define positioned_row (*(int near *)QMAJIK_TYPE_SHARED_ROW_OFFSET)
#define positioned_column (*(int near *)QMAJIK_TYPE_SHARED_COLUMN_OFFSET)

/* Apply every record of a chain at the position's square: each is
   spread over a radius of its amount divided by its variant's divisor;
   the run continues while flag bit 1 chains records together.  The
   square is parked in the shared positioned row/column words first. */
int apply_positioned_chain(qmajik_item far *position,
                           qmajik_pool_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = position->row;
    column = position->column;
    positioned_row = row;
    positioned_column = column;

    while (record != 0) {
        scaled_amount = record->magnitude /
            ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
                [record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & QMAJIK_RECORD_HAS_AUXILIARY) == 0)
            break;
        record = record->next;
    }
    return 0;
}
/* ===== End inlined source: poschain.c ===== */
#undef type_definition
#undef effect_record
#undef compact_position

#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: posexec.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Positioned-record callback execution recovered from MAJIK.EXE. */

#include "posexec.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Run an action's handlers at a positioned record's own square: draw
   the definition's glyph when the square is in the hero's view and
   sight, then run the on-creature, on-lying, and always handlers.
   A freed record (flags 0x80) is skipped.  The position parameter is
   reused to hold the lying record, as in the original. */
int execute_position_callbacks(qmajik_item far *position,
                               qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    int handler_result;
    register unsigned definition;
    register int row;
    int column;

    if (position->flags == QMAJIK_RECORD_FREED)
        return 0;

    row = position->row;
    column = position->column;
    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    handler_result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        can_see_coordinate(position_shared.hero,
                                row, column) != 0) {
        moveto(
            (position->row - position_shared.view_top + 1) *
                position_screen.cell_width,
            (position->column - position_shared.view_left + 1) *
                position_screen.cell_height);
        position_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(0, &position_shared.glyph_echo.bytes[0]);
        position_shared.screen_cells[position->row][position->column].glyph =
            position_shared.glyph_echo.bytes[0];
        position_shared.screen_cells[position->row][position->column].flags |= 1;
    }

    if (position_action_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = position_actor_groups[
                 position_shared.grid[row][column].creature]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_creature_handler](
                    creature_record, action);
    }

    if (position_action_definitions[definition].on_lying_handler != 0) {
        if ((position = position_object_groups[
                 position_shared.grid[row][column].floor_list]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_lying_handler](
                    position, action);
    }

    if (position_action_definitions[definition].always_handler != 0)
        handler_result = position_handlers[
            position_action_definitions[definition].always_handler](
                action, row, column);
    return handler_result;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Run an action's handlers at one marked map square (bit 2 of the
   screen-grid attribute): draw the definition's glyph when the square
   is in the hero's view and sight, run the on-creature, on-lying, and
   always handlers, then clear the mark. */
int execute_cell_position_callbacks(register int row, register int column,
                                    qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    void far *lying_record;
    int handler_result;

    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    if ((position_shared.screen_cells[row][column].flags & 2) != 0) {
        if (glyph != 0 &&
            position_is_in_view(row, column) != 0 &&
            can_see_coordinate(position_shared.hero,
                                    row, column) != 0) {
            moveto(
                (row - position_shared.view_top + 1) *
                    position_screen.cell_width,
                (column - position_shared.view_left + 1) *
                    position_screen.cell_height);
            position_shared.glyph_echo.bytes[0] = glyph;
            draw_game_text(position_screen.effect_glyph_colour,
                           &position_shared.glyph_echo.bytes[0]);
            position_shared.screen_cells[row][column].glyph =
                position_shared.glyph_echo.bytes[0];
            position_shared.screen_cells[row][column].flags |= 1;
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler != 0) {
            if ((creature_record = position_actor_groups[
                     position_shared.grid[row][column].creature]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler](
                        creature_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler != 0) {
            if ((lying_record = position_object_groups[
                     position_shared.grid[row][column].floor_list]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler](
                        lying_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler != 0)
            handler_result = position_handlers[position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler](
                    action, row, column);

        position_shared.screen_cells[row][column].flags &=
            QMAJIK_CLEAR_BYTE_BIT_1_MASK;
    }
    return handler_result;
}
#endif
/* ===== End inlined source: posexec.c ===== */
#undef QMAJIK_PART

/* ===== Begin inlined source: itemexec.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Item-definition callback execution recovered from MAJIK.EXE. */

typedef int (far *item_handler)();

#include "typeview.h"
#define item_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define item_handlers \
    ((item_handler near *)(QMAJIK_TYPE_BYTES + \
                           QMAJIK_TYPE_HANDLER_TABLE_OFFSET))

extern unsigned char floor_list_table;
extern unsigned char video_class;
#define item_shared shared_game_state
#define item_screen                                                \
    (*(qmajik_display_runtime far *)                                \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define item_cell_groups \
    (*(void far * far * near *)&floor_list_table)

/* Run an item's handlers at the actor's own square: draw the
   definition's glyph when the square is in the hero's view and sight,
   then run the on-creature handler on the actor itself, the on-lying
   handler on the square's floor chain, and the always handler.  An
   actor no longer there (state bit 0x80) is skipped. */
int execute_item_callbacks(qmajik_actor far *actor,
                           qmajik_pool_record far *item)
{
    unsigned char glyph;
    void far *lying_record;
    int handler_result;
    unsigned int definition;
    register int row;
    register int column;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 0;

    row = actor->row;
    column = actor->column;
    glyph = item_definitions[item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    handler_result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        can_see_coordinate(item_shared.hero, row, column) != 0) {
        moveto(
            (row - item_shared.view_top + 1) * item_screen.cell_width,
            (column - item_shared.view_left + 1) *
                item_screen.cell_height);
        item_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(item_screen.effect_glyph_colour,
                       &item_shared.glyph_echo.bytes[0]);
        item_shared.screen_cells[row][column].glyph =
            item_shared.glyph_echo.bytes[0];
        item_shared.screen_cells[row][column].flags |= 1;
    }

    if (item_definitions[definition].on_creature_handler != 0)
        handler_result = item_handlers[
            item_definitions[definition].on_creature_handler](actor, item);

    if (item_definitions[definition].on_lying_handler != 0) {
        if ((lying_record = item_cell_groups[
                 item_shared.grid[row][column].floor_list]) != 0)
            handler_result = item_handlers[
                item_definitions[definition].on_lying_handler](lying_record,
                                                               item);
    }

    if (item_definitions[definition].always_handler != 0)
        handler_result = item_handlers[
            item_definitions[definition].always_handler](item, row,
                                                         column);
    return handler_result;
}
/* ===== End inlined source: itemexec.c ===== */
#undef item_cell_groups
#undef item_screen
#undef item_shared

#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: posexec.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Positioned-record callback execution recovered from MAJIK.EXE. */

#include "posexec.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Run an action's handlers at a positioned record's own square: draw
   the definition's glyph when the square is in the hero's view and
   sight, then run the on-creature, on-lying, and always handlers.
   A freed record (flags 0x80) is skipped.  The position parameter is
   reused to hold the lying record, as in the original. */
int execute_position_callbacks(qmajik_item far *position,
                               qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    int handler_result;
    register unsigned definition;
    register int row;
    int column;

    if (position->flags == QMAJIK_RECORD_FREED)
        return 0;

    row = position->row;
    column = position->column;
    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    handler_result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        can_see_coordinate(position_shared.hero,
                                row, column) != 0) {
        moveto(
            (position->row - position_shared.view_top + 1) *
                position_screen.cell_width,
            (position->column - position_shared.view_left + 1) *
                position_screen.cell_height);
        position_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(0, &position_shared.glyph_echo.bytes[0]);
        position_shared.screen_cells[position->row][position->column].glyph =
            position_shared.glyph_echo.bytes[0];
        position_shared.screen_cells[position->row][position->column].flags |= 1;
    }

    if (position_action_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = position_actor_groups[
                 position_shared.grid[row][column].creature]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_creature_handler](
                    creature_record, action);
    }

    if (position_action_definitions[definition].on_lying_handler != 0) {
        if ((position = position_object_groups[
                 position_shared.grid[row][column].floor_list]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_lying_handler](
                    position, action);
    }

    if (position_action_definitions[definition].always_handler != 0)
        handler_result = position_handlers[
            position_action_definitions[definition].always_handler](
                action, row, column);
    return handler_result;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Run an action's handlers at one marked map square (bit 2 of the
   screen-grid attribute): draw the definition's glyph when the square
   is in the hero's view and sight, run the on-creature, on-lying, and
   always handlers, then clear the mark. */
int execute_cell_position_callbacks(register int row, register int column,
                                    qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    void far *lying_record;
    int handler_result;

    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    if ((position_shared.screen_cells[row][column].flags & 2) != 0) {
        if (glyph != 0 &&
            position_is_in_view(row, column) != 0 &&
            can_see_coordinate(position_shared.hero,
                                    row, column) != 0) {
            moveto(
                (row - position_shared.view_top + 1) *
                    position_screen.cell_width,
                (column - position_shared.view_left + 1) *
                    position_screen.cell_height);
            position_shared.glyph_echo.bytes[0] = glyph;
            draw_game_text(position_screen.effect_glyph_colour,
                           &position_shared.glyph_echo.bytes[0]);
            position_shared.screen_cells[row][column].glyph =
                position_shared.glyph_echo.bytes[0];
            position_shared.screen_cells[row][column].flags |= 1;
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler != 0) {
            if ((creature_record = position_actor_groups[
                     position_shared.grid[row][column].creature]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler](
                        creature_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler != 0) {
            if ((lying_record = position_object_groups[
                     position_shared.grid[row][column].floor_list]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler](
                        lying_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler != 0)
            handler_result = position_handlers[position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler](
                    action, row, column);

        position_shared.screen_cells[row][column].flags &=
            QMAJIK_CLEAR_BYTE_BIT_1_MASK;
    }
    return handler_result;
}
#endif
/* ===== End inlined source: posexec.c ===== */
#undef QMAJIK_PART
#undef position_actor_groups
#undef position_object_groups
#undef position_screen
#undef position_shared

#define effect_record dispatch_effect_record
#define effect_owner dispatch_effect_owner
#define kind_node dispatch_kind_node
#define kind_descriptor dispatch_kind_descriptor_record
#define dispatch_shared_state dispatch_kind_shared_state
/* ===== Begin inlined source: dispkind.c ===== */
/* Kind-descriptor half of the dispatch module, for the effect TU. */
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: dispatch.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Linked effect-handler dispatch recovered from MAJIK.EXE. */

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the handler word is read here. */
typedef int (far *effect_handler)(void far *record,
                                  qmajik_pool_record far *effect,
                                  int running_to_hit);

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define effect_handlers \
    ((effect_handler far *)(&master_variant_table_end + \
                            QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
#endif
typedef int (far *kind_handler)(void far *context,
                                qmajik_pool_record far *node);
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#include "typeview.h"
#define kind_descriptors ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define kind_handlers \
    ((kind_handler near *)(QMAJIK_TYPE_BYTES + \
                           QMAJIK_TYPE_HANDLER_TABLE_OFFSET))
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Dispatch a record to its variant's handler (+0x0d of the 33-byte
   entry its kind selects), passing the acting creature in place of the
   caller's first argument. */
int dispatch_kind_descriptor(void far *source_context,
                             qmajik_pool_record far *node)
{
    kind_handlers[kind_descriptors[
        node->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].handler](
        shared_game_state.focus_actor, node);
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Walk the owner's effect chain for kind-0x408 (to-hit family) records,
   letting each one's handler adjust the running value; the record pointer
   passes through untouched.
   Plays sound-effect mode 4 first and adds a final 1d2 to the total. */
int run_to_hit_handlers(void far *record, qmajik_item far *owner,
                        int base_to_hit)
{
    qmajik_pool_record far *effect;
    register int adjusted_to_hit;

    adjusted_to_hit = base_to_hit;
    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
    effect = owner->effects;
    while (effect != 0) {
        effect = find_record_by_kind(effect, QMAJIK_TAG_TO_HIT_BONUS);
        if (effect == 0)
            break;
        if (effect->handler != 0)
            adjusted_to_hit = effect_handlers[effect->handler](
                record, effect, adjusted_to_hit);
        if (effect != 0)
            effect = effect->next;
    }
    return QMAJIK_TO_HIT_BONUS_COMPLEMENT -
           random_below(QMAJIK_TO_HIT_BONUS_ROLL_FACES) +
           adjusted_to_hit;
}
#endif
/* ===== End inlined source: dispatch.c ===== */
/* ===== End inlined source: dispkind.c ===== */
#undef dispatch_shared
#undef dispatch_shared_state
#undef kind_descriptor
#undef kind_node
#undef effect_owner
#undef effect_record

/* ===== Begin inlined source: sight.c ===== */
#include "qapi.h"
#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x20357 (25F8:24D7).
 *
 * The function boundary, arguments, data offsets, calls, and control-flow
 * behavior are recovered from the executable.  This unit contains ordinary C
 * only and reproduces all 2,112 bytes after linker-selected fields are
 * accounted for.
 */

#include "majik.h"

/* Game-state slots (catalog 11): hero +0x143, screen grid +0x13b, view
   corner +0x114/+0x116, wipe image +0x110, parked glyph +0x60; the two
   pixel steps live in the display setup block (catalog 12). */
extern unsigned char video_class;
#define hero \
    (*(qmajik_actor far * near *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define terrain_table \
    (*(unsigned char far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define view_top (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_left (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
#define step_across (*(int far *)(&video_class + 26U))
#define step_down (*(int far *)(&video_class + 50U))
#define wipe_image \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 272U))
#define parked_glyph (*(char far *)(QMAJIK_GAME_DATA_BASE + 96U))


enum sight_ray_shape {
    SIGHT_RAY_DIAGONAL = 1,
    SIGHT_RAY_VERTICAL = 2,
    SIGHT_RAY_HORIZONTAL = 4,
    SIGHT_RAY_MOSTLY_VERTICAL = 8,
    SIGHT_RAY_MOSTLY_HORIZONTAL = 16
};

#define SQUARE (terrain_table + row * QMAJIK_TERRAIN_ROW_BYTES + \
                column * QMAJIK_TERRAIN_CELL_BYTES)


#define WIPE_SQUARE()                                                       \
    putimage((row - view_top + 1) * step_across,                           \
             (column - view_left + 1) * step_down, wipe_image, 0)

#define KEEP_SQUARE_CURRENT()                                               \
    do {                                                                    \
        known = SQUARE[0];                                                  \
        if (noticed && known == ' ')                                         \
            SQUARE[1] |= QMAJIK_TERRAIN_CHANGED;                            \
        if (SQUARE[1] & QMAJIK_TERRAIN_CHANGED) {                           \
            if (noticed) {                                                   \
                glyph = map_cell_glyph(row, column);                        \
                if (position_is_in_view(row, column)) {                     \
                    if (glyph != ' ') {                                     \
                        parked_glyph = glyph;                               \
                        if (known != glyph) {                               \
                            WIPE_SQUARE();                                  \
                            draw_game_text_at(                              \
                                0, (row - view_top + 1) * step_across,       \
                                (column - view_left + 1) * step_down,        \
                                &parked_glyph);                              \
                            SQUARE[0] = glyph;                              \
                        }                                                   \
                        SQUARE[1] &= ~QMAJIK_TERRAIN_CHANGED;               \
                    } else {                                                \
                        WIPE_SQUARE();                                      \
                    }                                                       \
                } else {                                                    \
                    SQUARE[0] = glyph;                                      \
                    SQUARE[1] &= ~QMAJIK_TERRAIN_CHANGED;                   \
                }                                                           \
            } else {                                                        \
                if (position_is_in_view(row, column)) {                     \
                    if (known != QMAJIK_WALL_GLYPH)                         \
                        WIPE_SQUARE();                                      \
                    SQUARE[1] &= ~QMAJIK_TERRAIN_CHANGED;                   \
                }                                                           \
                if (known != QMAJIK_WALL_GLYPH)                             \
                    SQUARE[0] = ' ';                                        \
                noticed = 1;                                                 \
            }                                                               \
        }                                                                   \
        if (!noticed) {                                                      \
            known = SQUARE[0];                                              \
            if (known != ' ' && known != QMAJIK_WALL_GLYPH &&              \
                position_is_in_view(row, column)) {                         \
                SQUARE[0] = ' ';                                            \
                WIPE_SQUARE();                                              \
            }                                                               \
        }                                                                   \
    } while (0)

/* Keep the screen grid current along one sight ray from the given
   square out to the ring square: each square is redrawn, wiped, or
   remembered as its visibility changes (noticed squares show their map
   glyph; squares back in the open are blanked).  A square is noticed
   when its noticing roll beats 100 minus the hero's stealth score; a
   blind hero (flag 0x80) notices nothing.  The ray stops at a square
   that blocks sight unless the hero sees through walls. */
int keep_sight_line_current(int row, int column,
                            int ring_row, int ring_column)
{
    int across;
    int down;
    int across_abs;
    int down_abs;
    int step_row;
    int step_column;
    int known;
    int cross;
    int shape;
    int noticed;
    int glyph;
    int blind;
    int through_walls;
    int notice_threshold;

    through_walls = blind = 0;
    if (hero->state_flags & QMAJIK_CREATURE_SEES_THROUGH_WALLS)
        through_walls = 1;
    if (hero->modes & QMAJIK_CREATURE_CANNOT_SEE)
        blind = 1;
    notice_threshold = effective_seeing(hero);
    notice_threshold = QMAJIK_PERCENT_ROLL_FACES - notice_threshold;

    noticed = 0;
    if (noticing_roll(row, column) > notice_threshold && !blind)
        noticed = 1;
    KEEP_SQUARE_CURRENT();

    across = ring_row - row;
    down = ring_column - column;
    across_abs = __abs__(across);
    down_abs = __abs__(down);
    step_row = across > 0 ? 1 : -1;
    step_column = down > 0 ? 1 : -1;
    cross = down * row * -1 + across * column;
    if (across_abs == down_abs)
        shape = SIGHT_RAY_DIAGONAL;
    if (down_abs > across_abs)
        shape = SIGHT_RAY_MOSTLY_VERTICAL;
    if (across_abs > down_abs)
        shape = SIGHT_RAY_MOSTLY_HORIZONTAL;
    if (across_abs == 0)
        shape = SIGHT_RAY_VERTICAL;
    if (down_abs == 0)
        shape = SIGHT_RAY_HORIZONTAL;
    across_abs = across;
    down_abs = down;

    while (across != 0 || down != 0) {
        switch (shape) {
        case SIGHT_RAY_DIAGONAL:
            row += step_row;
            column += step_column;
            break;
        case SIGHT_RAY_VERTICAL:
            column += step_column;
            break;
        case SIGHT_RAY_HORIZONTAL:
            row += step_row;
            break;
        case SIGHT_RAY_MOSTLY_VERTICAL:
            column += step_column;
            row = (cross - across_abs * column) / (down_abs * -1);
            break;
        case SIGHT_RAY_MOSTLY_HORIZONTAL:
            row += step_row;
            column = (down_abs * row + cross) / across_abs;
            break;
        }

        noticed = 0;
        if (noticing_roll(row, column) > notice_threshold && !blind)
            noticed = 1;
        KEEP_SQUARE_CURRENT();
        if (!through_walls && !cell_transmits_sight(row, column))
            break;
        across = ring_row - row;
        down = ring_column - column;
    }
    return 0;
}
/* ===== End inlined source: sight.c ===== */
#undef parked_glyph
#undef wipe_image
#undef step_down
#undef step_across
#undef view_left
#undef view_top
#undef terrain_table
#undef hero

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_TYPE_SYSTEM
/* ===== Begin inlined source: coreutil.c ===== */
#if !defined(QMAJIK_SEGMENT) || \
        QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
#define QMAJIK_FAR_STRING_IMPLEMENTATION 1
#endif
#include "qapi.h"
#include "gstate.h"
#include "records.h"
/* Small game-owned leaf routines recovered directly from MAJIK.EXE. */

#include "coredef.h"

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clamp a panel coordinate to the 0..34 band (shims: 0x56B0). */
int clamp_panel_row(int panel_row)
{
    panel_row = panel_row < 0 ? 0 : panel_row;
    panel_row = panel_row > CORE_PANEL_ROW_MAXIMUM
        ? CORE_PANEL_ROW_MAXIMUM
        : panel_row;
    return panel_row;
}

/* Clamp a panel coordinate to the 0..76 band (shims: 0x56DD). */
int clamp_panel_column(int panel_column)
{
    panel_column = panel_column < 0 ? 0 : panel_column;
    panel_column = panel_column > CORE_PANEL_COLUMN_MAXIMUM
        ? CORE_PANEL_COLUMN_MAXIMUM
        : panel_column;
    return panel_column;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* The item factory's byte clear (image 0xD5D1; catalog 17). */
int clear_bytes(char far *where, int count)
{
    int index;

    for (index = 0; index < count; ++index) {
        *where = 0;
        ++where;
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Clamp a map row to the 0..99 grid. */
int clamp_map_row(int map_row)
{
    map_row = map_row < 0 ? 0 : map_row;
    map_row = map_row > QMAJIK_LAST_MAP_ROW ? QMAJIK_LAST_MAP_ROW : map_row;
    return map_row;
}

/* Clamp a map column to the 0..49 grid. */
int clamp_map_column(int map_column)
{
    map_column = map_column < 0 ? 0 : map_column;
    map_column = map_column > QMAJIK_LAST_MAP_COLUMN
                     ? QMAJIK_LAST_MAP_COLUMN : map_column;
    return map_column;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* The runtime's own far string copy (image 0x1D058; catalog COPY_TO). */
int strcpy(char far *destination, char far *source)
{
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}

/* Far string append (image 0x1D08A; catalog APPEND_TO). */
int strcat(char far *destination, char far *source)
{
    while (*destination != 0)
        ++destination;
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Effect-total callback (image 0x21C84): add the record's magnitude to
   the running total.  The candidate the total is being computed for
   arrives as a far-pointer word pair and is not read. */
int record_value_plus(int candidate_offset, int candidate_segment,
                      qmajik_pool_record far *record, int amount)
{
    return record->magnitude + amount;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* Far string length (image 0x1D0CA; catalog MEASURE_STRING). */
int strlen(char far *text)
{
    int length;

    length = 0;
    while (*text != 0) {
        ++length;
        ++text;
    }
    return length;
}

/* Far string comparison: zero when equal, one otherwise. */
int text_different(char far *left, char far *right)
{
    while (*left != 0) {
        if (*left != *right)
            goto different;
        ++left;
        ++right;
    }
    if (*right == 0)
        return 0;
different:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
/* True inside the playable map area, rows 1..98 and columns 1..48
   (image 0x9854; catalog IN_BOUNDS). */
int position_in_bounds(int row, int column)
{
    return column <= CORE_INTERIOR_COLUMN_MAXIMUM && column >= 1 &&
           row <= CORE_INTERIOR_ROW_MAXIMUM && row >= 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_CELL_LISTS
#define core_map_grid \
    (*(qmajik_map_grid_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Set a square's kind word to 2 (image 0xB980; catalog MARK_SQUARE).  Every
   recovered caller also supplies a level/context word, which this operation
   does not need. */
int mark_square(int row, int column, int ignored_level)
{
    core_map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
    return 0;
}

#undef core_map_grid
#endif

/* Creature-record view (catalog 3). */
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Clear mode bits on a creature, unless it is no longer there. */
int clear_other_flags(qmajik_actor far *record, unsigned char mask)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) == 0)
        record->modes &= ~mask;
    return 1;
}
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Roll `rolls` dice of `sides` faces onto a base (image 0x5923;
   catalog ROLL_DICE_POOL); zero faces returns the base alone. */
int roll_dice_total(int base, int rolls, int sides)
{
    int index;
    int total;

    total = 0;
    if (sides == 0)
        return base;
    for (index = 0; index < rolls; ++index)
        total += random_below(sides);
    return base + total;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_DISPLAY
/* Sweep the speaker from one frequency toward another in fixed steps. */
int play_tone_sweep(qmajik_speaker_frequency frequency,
                    qmajik_speaker_frequency end,
                    qmajik_tone_delay duration, int step)
{
    for (; frequency < end; frequency = frequency + step) {
        sound(frequency);
        delay(duration);
    }
    nosound();
    return 0;
}

/* Alternate two speaker tones a fixed number of times. */
int play_alternating_tones(qmajik_speaker_frequency first_frequency,
                           qmajik_speaker_frequency second_frequency,
                           qmajik_tone_delay duration, int repeats)
{
    int index;

    for (index = 0; index < repeats; ++index) {
        sound(first_frequency);
        delay(duration);
        sound(second_frequency);
        delay(duration);
    }
    nosound();
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Replace every character of a string with a random one from the
   58-character run starting at '@' (image 0xDECF). */
int randomize_text(char far *text)
{
    int index;

    for (index = 0; text[index] != 0; ++index) {
        text[index] = (char)random_below(CORE_RANDOM_TEXT_CHARACTER_COUNT) +
            '@';
    }
    return 0;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Decay a record's magnitude by a tenth each tick; unlink and recycle
   it from its square once the magnitude runs out. */
int decay_record(qmajik_pool_record far *owner,
                 qmajik_pool_record far *record)
{
    record->magnitude -= record->magnitude / CORE_RECORD_DECAY_DIVISOR;
    if (record->magnitude <= 0)
        unlink_and_recycle_record(owner);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* A record holding three far pointers and a trailing word from +0x0e
   on; not matched to a catalog family, so it remains private here. */
struct pointer_flags {
    char before_pointers[CORE_POINTER_RECORD_PREFIX_BYTES];
    void far *large;           /* +0x0e */
    void far *medium;          /* +0x12 */
    void far *small;           /* +0x16 */
    int extra;                 /* +0x1a */
};

/* Build a nibble-spaced mask of which of the record's three pointers
   and trailing word are set. */
unsigned pointer_flag_mask(struct pointer_flags far *record)
{
    unsigned pointer_mask;

    pointer_mask = 0;
    if (record->small != 0)
        pointer_mask |= CORE_POINTER_SMALL_PRESENT;
    if (record->medium != 0)
        pointer_mask |= CORE_POINTER_MEDIUM_PRESENT;
    if (record->large != 0)
        pointer_mask |= CORE_POINTER_LARGE_PRESENT;
    if (record->extra != 0)
        pointer_mask |= CORE_POINTER_EXTRA_PRESENT;
    return pointer_mask;
}
#endif
#endif
/* ===== End inlined source: coreutil.c ===== */
#undef QMAJIK_SEGMENT

#define actor_record view_edge_actor_record
/* ===== Begin inlined source: viewedge.c ===== */
#include "qapi.h"
#include "actors.h"
/* Actor-centered map-edge refresh recovered from MAJIK.EXE. */

#define refresh_map_edge keep_sight_line_current

/* Refresh the actor's sight ring: run one sight ray from the actor to
   every edge square of the clamped 25-by-25 box around it (12 is the
   sight limit), keeping the screen grid current along each ray. */
int refresh_actor_view_edges(qmajik_actor far *actor)
{
    int top;
    int bottom;
    int left;
    int right;
    register int row;
    register int column;

    top = actor->row - QMAJIK_ACTOR_SIGHT_RADIUS;
    top = clamp_map_row(top);
    bottom = actor->row + QMAJIK_ACTOR_SIGHT_RADIUS;
    bottom = clamp_map_row(bottom);
    left = actor->column - QMAJIK_ACTOR_SIGHT_RADIUS;
    left = clamp_map_column(left);
    right = actor->column + QMAJIK_ACTOR_SIGHT_RADIUS;
    right = clamp_map_column(right);

    for (row = top; row <= bottom; ++row) {
        refresh_map_edge(actor->row, actor->column, row, left);
        refresh_map_edge(actor->row, actor->column, row, right);
    }
    for (column = left; column <= right; ++column) {
        refresh_map_edge(actor->row, actor->column, top, column);
        refresh_map_edge(actor->row, actor->column, bottom, column);
    }
    return 0;
}
/* ===== End inlined source: viewedge.c ===== */
#undef actor_record

/* ===== Begin inlined source: areafx.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Bounded radial action application recovered from MAJIK.EXE. */

typedef qmajik_effect_record area_action;

#define AREA_DEFINITION_DRAWS_BOUNDARY 0x10U

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the flag word is read here. */
/* Screen/terrain grid cell: glyph plus attribute bits; bit 2 is the
   scratch mark the boundary pass leaves and this pass consumes. */
/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */

#include "typeview.h"
#define area_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)

#define clamp_area_row clamp_map_row
#define clamp_area_column clamp_map_column
#define prepare_area_boundary mark_line_path
#define apply_area_cell execute_cell_position_callbacks

/* Apply an action over a square area around the centre: mark every
   line from the centre to the clamped box edges (the marks stop at
   blocking terrain), then visit the marked squares ring by ring from
   the centre outward, running the action's cell callbacks and clearing
   each mark.  The radius is capped at 5 for definitions past 5. */
int apply_bounded_area(area_action far *action, int radius,
                       int center_row, int center_column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int draw_boundary;
    int scan_column;
    register int distance;
    register int scan_row;

    minimum_row = center_row - radius;
    minimum_row = clamp_area_row(minimum_row);
    maximum_row = center_row + radius;
    maximum_row = clamp_area_row(maximum_row);
    minimum_column = center_column - radius;
    minimum_column = clamp_area_column(minimum_column);
    maximum_column = center_column + radius;
    maximum_column = clamp_area_column(maximum_column);

    if (radius > 4 && ((int)action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK) > 5)
        radius = 5;

    if ((area_definitions[
             (int)action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].flags &
         AREA_DEFINITION_DRAWS_BOUNDARY) == 0)
        draw_boundary = 0;
    else
        draw_boundary = 1;

    scan_row = minimum_row;
    while (scan_row <= maximum_row) {
        prepare_area_boundary(center_row, center_column, scan_row,
                              minimum_column, draw_boundary);
        prepare_area_boundary(center_row, center_column, scan_row,
                              maximum_column, draw_boundary);
        scan_row++;
    }
    scan_column = minimum_column;
    while (scan_column <= maximum_column) {
        prepare_area_boundary(center_row, center_column, minimum_row,
                              scan_column, draw_boundary);
        prepare_area_boundary(center_row, center_column, maximum_row,
                              scan_column, draw_boundary);
        scan_column++;
    }

    distance = 0;
    while (distance <= radius) {
        scan_row = center_row - distance;
        while (scan_row <= center_row + distance) {
            if (scan_row >= minimum_row && scan_row <= maximum_row) {
                if (center_column - distance >= minimum_column &&
                    (shared_game_state.screen_cells[scan_row]
                        [center_column - distance].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(scan_row, center_column - distance,
                                    action);
                    shared_game_state.screen_cells[scan_row]
                        [center_column - distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (center_column + distance <= maximum_column &&
                    (shared_game_state.screen_cells[scan_row]
                        [center_column + distance].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(scan_row, center_column + distance,
                                    action);
                    shared_game_state.screen_cells[scan_row]
                        [center_column + distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
            scan_row++;
        }

        scan_column = center_column - distance;
        while (scan_column <= center_column + distance) {
            if (scan_column >= minimum_column &&
                scan_column <= maximum_column) {
                if (center_row - distance >= minimum_row &&
                    (shared_game_state.screen_cells[center_row - distance]
                        [scan_column].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(center_row - distance, scan_column,
                                    action);
                    shared_game_state.screen_cells[center_row - distance]
                        [scan_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (center_row + distance <= maximum_row &&
                    (shared_game_state.screen_cells[center_row + distance]
                        [scan_column].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(center_row + distance, scan_column,
                                    action);
                    shared_game_state.screen_cells[center_row + distance]
                        [scan_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
            scan_column++;
        }
        distance++;
    }
    return 0;
}
/* ===== End inlined source: areafx.c ===== */
#undef area_shared
/* ===== Begin inlined source: efsprd.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Definition-scaled map-effect spreading recovered from MAJIK.EXE. */

/* Contextual name for the canonical effect record being spread. */
typedef qmajik_effect_record spread_source;

#define SPREAD_DEFINITION_REVERSES_AMOUNT 0x80U
#define SPREAD_DEFINITION_DRAWS_BOUNDARY 0x10U

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
/* Screen/terrain grid cell: glyph plus attribute bits; bit 2 is the
   scratch mark the edge pass leaves and this pass consumes. */
typedef struct qmajik_display_cell spread_row[QMAJIK_MAP_COLUMNS];

#include "typeview.h"
#define spread_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)

/* +0x13b screen/terrain grid pointer in the game-state block. */
#define spread_map \
    (*(spread_row far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define clamp_spread_row clamp_map_row
#define clamp_spread_column clamp_map_column
#define trace_spread_edge mark_line_path

/* Spread a map effect around a square: the radius is the source amount
   over the variant's divisor plus one (capped at 5 past definition 5),
   the polarity comes from flag 0x80.  Every line from the centre to the
   clamped box edges is marked (stopping at blocking terrain), then each
   marked square's kind record is adjusted by the amount and the mark
   cleared, ring by ring from the centre outward. */
int spread_map_effect(spread_source far *source, int row, int column)
{
    int radius;
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int effect_kind;
    int blocked;
    int definition;
    int polarity;
    int test_column;
    register int distance;
    register int test_row;

    radius = source->magnitude /
             spread_definitions[(int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor + 1;
    effect_kind =
        spread_definitions[(int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].effect_kind;
    definition = (int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (radius > 4 && ((int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK) > 5)
        radius = 5;

    if ((spread_definitions[definition].flags &
         SPREAD_DEFINITION_REVERSES_AMOUNT) != 0)
        polarity = 1;
    else
        polarity = -1;

    minimum_row = row - radius;
    minimum_row = clamp_spread_row(minimum_row);
    maximum_row = row + radius;
    maximum_row = clamp_spread_row(maximum_row);
    minimum_column = column - radius;
    minimum_column = clamp_spread_column(minimum_column);
    maximum_column = column + radius;
    maximum_column = clamp_spread_column(maximum_column);
    if ((spread_definitions[
             (int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].flags &
         SPREAD_DEFINITION_DRAWS_BOUNDARY) == 0)
        blocked = 0;
    else
        blocked = 1;

    for (test_row = minimum_row; test_row <= maximum_row; ++test_row) {
        trace_spread_edge(row, column, test_row, minimum_column, blocked);
        trace_spread_edge(row, column, test_row, maximum_column, blocked);
    }
    for (test_column = minimum_column;
         test_column <= maximum_column; ++test_column) {
        trace_spread_edge(row, column, minimum_row, test_column, blocked);
        trace_spread_edge(row, column, maximum_row, test_column, blocked);
    }

    for (distance = 0; distance <= radius; ++distance) {
        for (test_row = row - distance;
             test_row <= row + distance; ++test_row) {
            if (test_row >= minimum_row && test_row <= maximum_row) {
                if (column - distance >= minimum_column &&
                    (spread_map[test_row][column - distance].flags & 2) != 0) {
                    update_cell_record_amount(test_row, column - distance,
                                              effect_kind, source->magnitude,
                                              polarity);
                    spread_map[test_row][column - distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (column + distance <= maximum_column &&
                    (spread_map[test_row][column + distance].flags & 2) != 0) {
                    update_cell_record_amount(test_row, column + distance,
                                              effect_kind, source->magnitude,
                                              polarity);
                    spread_map[test_row][column + distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
        }

        for (test_column = column - distance;
             test_column <= column + distance; ++test_column) {
            if (test_column >= minimum_column &&
                test_column <= maximum_column) {
                if (row - distance >= minimum_row &&
                    (spread_map[row - distance][test_column].flags & 2) != 0) {
                    update_cell_record_amount(row - distance, test_column,
                                              effect_kind, source->magnitude,
                                              polarity);
                    spread_map[row - distance][test_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (row + distance <= maximum_row &&
                    (spread_map[row + distance][test_column].flags & 2) != 0) {
                    update_cell_record_amount(row + distance, test_column,
                                              effect_kind, source->magnitude,
                                              polarity);
                    spread_map[row + distance][test_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
        }
    }
    return 0;
}
/* ===== End inlined source: efsprd.c ===== */
#undef spread_map

#define map_cell amount_map_cell
#define map_row amount_map_row
#define display_cell amount_display_cell
#define display_row amount_display_row
#define shared_map_state_record amount_shared_map_state_record
/* ===== Begin inlined source: cellupd.c ===== */
#include "qapi.h"
#include "gstate.h"
/* General map-cell record amount update recovered from MAJIK.EXE. */

/* The amount operation wraps as an unsigned word; the record itself is the
   canonical effect layout. */
typedef qmajik_effect_record unsigned_amount_record;

extern unsigned char floor_list_table;
#define object_table \
    (*(void far * far * near *)(&floor_list_table + 8U))

/* Adjust the kind record hanging on a square's record list: find it
   (creating and attaching a fresh one when missing), add amount times
   polarity (plus or minus one, passed as unsigned) to its magnitude,
   detach it when the total reaches zero, and mark the square changed. */
int update_cell_record_amount(int row, int column, int kind,
                              unsigned int amount, unsigned int polarity)
{
    unsigned_amount_record far *record;

    if (position_in_bounds(row, column) != 0) {
        record = find_record_by_kind(
            object_table[
                shared_game_state.grid[row][column].record_list],
            kind);
        if (record == 0) {
            record = make_record(kind, 0, 0, 0, 0);
            add_node_chain_to_cell(row, column, record);
        }
        if (record != 0) {
            QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(record) += amount * polarity;
            if (QMAJIK_EFFECT_UNSIGNED_MAGNITUDE(record) == 0)
                remove_cell_link(row, column, record);
        }
        shared_game_state.screen_cells[row][column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }
    return 0;
}
/* ===== End inlined source: cellupd.c ===== */
#undef object_table
#undef shared_map_state
#undef shared_map_state_record
#undef display_row
#undef display_cell
#undef map_row
#undef map_cell

#define compact_position wrapper_compact_position
#define actor_position wrapper_actor_position
#define effect_record wrapper_effect_record
#define type_definition wrapper_type_definition
/* ===== Begin inlined source: poswrap.c ===== */
#include "qapi.h"
#include "records.h"
#include "effects.h"
#include "gstate.h"
/* Adjacent coordinate/effect wrappers recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
#include "typeview.h"

/* Spread the effect around the item's square with radius amount over
   the variant's divisor, plus one. */
int apply_effect_at_compact_position(qmajik_item far *position,
                                     qmajik_pool_record far *effect)
{
    apply_bounded_area(
        effect,
        effect->magnitude /
                ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
                    [effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor +
            1,
        position->row, position->column);
    return 0;
}

/* Spread a map effect at the creature's square. */
int apply_pair_at_actor_position(qmajik_actor far *actor,
                                 qmajik_effect_record far *source)
{
    spread_map_effect(source, actor->row, actor->column);
    return 1;
}

/* Spread the effect around the creature's square with radius amount
   over the variant's divisor, plus one. */
int apply_effect_at_actor_position(qmajik_actor far *actor,
                                   qmajik_pool_record far *effect)
{
    apply_bounded_area(
        effect,
        effect->magnitude /
                ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
                    [effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor +
            1,
        actor->row, actor->column);
    return 1;
}

/* Spread a map effect at the item's square. */
int apply_pair_at_compact_position(qmajik_item far *position,
                                   qmajik_effect_record far *source)
{
    spread_map_effect(source, position->row, position->column);
    return 0;
}
/* ===== End inlined source: poswrap.c ===== */
#undef type_definition
#undef effect_record
#undef actor_position
#undef compact_position

/* ===== Begin inlined source: actexec.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Actor-selected action execution recovered from MAJIK.EXE. */

/* Contextual name for the canonical effect record used as an action. */
typedef qmajik_effect_record action_item;

/* Head of the master variant-table entry (33 bytes, image 0x4CA50;
   catalog 7); the divisor and the travelling glyph are read here. */
#include "typeview.h"
#define action_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define action_aborted_message \
    ((char near *)QMAJIK_TYPE_ACTION_ABORTED_MESSAGE_ADDRESS)

/* The shared "where the action landed" words at type bytes
   +6625/+6627. */
#define action_destination_row \
    (*(int near *)QMAJIK_TYPE_SHARED_ROW_OFFSET)
#define action_destination_column \
    (*(int near *)QMAJIK_TYPE_SHARED_COLUMN_OFFSET)

/* The hero pointer at game-state +0x143 (catalog 11). */
#define action_focus_actor \
    (*(qmajik_actor far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define apply_action_item apply_bounded_area

/* Execute a selected action: resolve the target square, walk the
   visible line toward it with strength 10 * effect-adjusted stat
   + 5 * level (at least 10), park the reached square in the shared
   destination words, then apply each record of the action chain there
   (amount over its variant's divisor) while flag bit 1 chains the run
   on.  A non-hero actor banks the action's cost. */
int execute_selected_action(qmajik_actor far *actor,
                            action_item far *item)
{
    int destination_row;
    int destination_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int adjusted_stat;
    int item_amount;
    int walk_row;
    int walk_column;
    unsigned char glyph;
    register int strength;
    register int actor_row;

    walk_row = 0;
    walk_column = 0;
    row_address = &walk_row;
    column_address = &walk_column;
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (action_focus_actor == actor)
            write_message_line(action_aborted_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(
        actor, QMAJIK_TAG_INTELLIGENCE,
        actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]);
    strength = adjusted_stat * 10 + actor->level * 5;
    strength = strength < 10 ? 10 : strength;
    glyph =
        action_definitions[item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;

    actor_row = actor->row;
    destination_row = *row_address;
    actor_column = actor->column;
    destination_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (action_focus_actor != actor) {
        if (walk_visible_coordinate_line(
                row_address, column_address,
                destination_row, destination_column, strength,
                glyph, 0) == 0)
            return 0;
    } else {
        walk_visible_coordinate_line(row_address, column_address,
                                     destination_row, destination_column,
                                     strength, glyph, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    action_destination_row = actor_row;
    action_destination_column = actor_column;
    while (item != 0) {
        item_amount =
            item->magnitude /
            action_definitions[item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor;
        apply_action_item(item, item_amount, actor_row, actor_column);
        if ((item->flags & 2) == 0)
            break;
        item = item->next;
    }

    if (action_focus_actor != actor)
        actor->stored_moves += pace_after_effects(actor);
    return 1;
}
/* ===== End inlined source: actexec.c ===== */
#undef action_focus_actor
/* ===== Begin inlined source: linewalk.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Bounded visible coordinate-line walk recovered from MAJIK.EXE. */

extern unsigned char video_class;
#define line_shared shared_game_state
#define line_screen                                                \
    (*(qmajik_display_runtime far *)                                \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define refresh_line_actor_edges refresh_actor_view_edges

enum visible_line_rule {
    VISIBLE_LINE_STEP_COST = 10
};

/* Walk *row_pointer/*column_pointer along the line toward the target
   square, drawing the glyph on squares in the hero's view and sight;
   each square costs 10 of the budget.  Returns 0 when blocking terrain
   (kind 3 or 8) ends the walk, 1 otherwise; refreshes the hero's view
   edges when the hero is the acting creature. */
int walk_visible_coordinate_line(int far *row_pointer,
                                 int far *column_pointer,
                                 int target_row, int target_column,
                                 int budget, int glyph,
                                 int ignore_blocking_terrain)
{
    int delta_row;
    int delta_column;
    int row_step;
    int column_step;
    int line_constant;
    int direction;
    int terrain_kind;
    register int row_magnitude;
    register int column_magnitude;

    delta_row = target_row - *row_pointer;
    delta_column = target_column - *column_pointer;
    row_magnitude = __abs__(delta_row);
    column_magnitude = __abs__(delta_column);
    row_step = delta_row > 0 ? 1 : -1;
    column_step = delta_column > 0 ? 1 : -1;
    line_constant = *row_pointer * delta_column * -1 +
                    *column_pointer * delta_row;

    /* Line-shape bits record which coordinate dominates the walk. */
    if (row_magnitude == column_magnitude)
        direction = QMAJIK_LINE_SHAPE_DIAGONAL;
    if (column_magnitude > row_magnitude)
        direction = QMAJIK_LINE_SHAPE_COLUMN_MAJOR;
    if (row_magnitude > column_magnitude)
        direction = QMAJIK_LINE_SHAPE_ROW_MAJOR;
    if (row_magnitude == 0)
        direction = QMAJIK_LINE_SHAPE_SINGLE_ROW;
    if (column_magnitude == 0)
        direction = QMAJIK_LINE_SHAPE_SINGLE_COLUMN;

    row_magnitude = delta_row;
    column_magnitude = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        switch (direction) {
        case QMAJIK_LINE_SHAPE_DIAGONAL:
            *row_pointer += row_step;
        case QMAJIK_LINE_SHAPE_SINGLE_ROW:
            *column_pointer += column_step;
            break;
        case QMAJIK_LINE_SHAPE_SINGLE_COLUMN:
            *row_pointer += row_step;
            break;
        case QMAJIK_LINE_SHAPE_COLUMN_MAJOR:
            *column_pointer += column_step;
            *row_pointer =
                (line_constant - row_magnitude * *column_pointer) /
                (column_magnitude * -1);
            break;
        case QMAJIK_LINE_SHAPE_ROW_MAJOR:
            *row_pointer += row_step;
            *column_pointer =
                (column_magnitude * *row_pointer + line_constant) /
                row_magnitude;
            break;
        }

        if (position_is_in_view(*row_pointer, *column_pointer) != 0 &&
            can_see_coordinate(line_shared.hero,
                                    *row_pointer, *column_pointer) != 0 &&
            glyph != 0) {
            moveto(
                (*row_pointer - line_shared.view_top + 1) *
                    line_screen.cell_width,
                (*column_pointer - line_shared.view_left + 1) *
                    line_screen.cell_height);
            line_shared.glyph_echo.bytes[0] = glyph;
            line_shared.screen_cells[*row_pointer][*column_pointer].glyph =
                line_shared.glyph_echo.bytes[0];
            draw_game_text(line_screen.effect_glyph_colour,
                           &line_shared.glyph_echo.bytes[0]);
            line_shared.screen_cells[*row_pointer][*column_pointer].flags |=
                QMAJIK_DISPLAY_CELL_CHANGED;
        }

        if (ignore_blocking_terrain == 0) {
            terrain_kind =
                line_shared.grid[*row_pointer][*column_pointer].terrain;
            if (terrain_kind == QMAJIK_TERRAIN_WALLED ||
                terrain_kind == QMAJIK_TERRAIN_WALL)
                return 0;
        }

        if ((budget -= VISIBLE_LINE_STEP_COST) <= 0)
            break;
        delta_row = target_row - *row_pointer;
        delta_column = target_column - *column_pointer;
    }

    if (line_shared.focus_actor == line_shared.hero)
        refresh_line_actor_edges(line_shared.hero);
    return 1;
}
/* ===== End inlined source: linewalk.c ===== */
#undef line_screen
#undef line_shared

#define actor_record chain_actor_record
#define effect_record actor_chain_effect_record
#define type_definition actor_chain_type_definition
#define actor_state_record actor_chain_state_record
/* ===== Begin inlined source: acteff.c ===== */
#include "qapi.h"
#include "records.h"
#include "effects.h"
#include "gstate.h"
/* Positioned actor-effect chain application recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
#include "typeview.h"

/* The shared "where the chain landed" words at type bytes +6625/+6627. */
#define positioned_actor_row \
    (*(int near *)QMAJIK_TYPE_SHARED_ROW_OFFSET)
#define positioned_actor_column \
    (*(int near *)QMAJIK_TYPE_SHARED_COLUMN_OFFSET)

/* Apply every record of a chain at the actor's own square: each is
   spread over a radius of its amount divided by its variant's divisor;
   the run continues while flag bit 1 chains records together.  The
   square is parked in the shared positioned row/column words, and a
   non-hero actor banks the action's cost. */
int apply_actor_effect_chain(qmajik_actor far *actor,
                             qmajik_pool_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    positioned_actor_row = row;
    positioned_actor_column = column;

    while (record != 0) {
        scaled_amount = record->magnitude /
            ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
                [record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & QMAJIK_RECORD_HAS_AUXILIARY) == 0)
            break;
        record = record->next;
    }
    if (shared_game_state.hero != actor)
        actor->stored_moves += pace_after_effects(actor);
    return 1;
}
/* ===== End inlined source: acteff.c ===== */
#undef actor_state
#undef apply_positioned_amount
#undef actor_state_record
#undef type_definition
#undef effect_record
#undef actor_record

/* ===== End inlined source: effall.c ===== */
