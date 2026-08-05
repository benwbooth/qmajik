/* Weaving class per master-variant spell (0 = not weavable, 1 = paired
   0x3ec/0x3eb records, 2 = single 0x417 record), recovered from MAJIK.EXE. */
#ifndef QMAJIK_CRAFT_KIND_DATA
#define QMAJIK_CRAFT_KIND_DATA

enum qmajik_craft_kind {
    QMAJIK_CRAFT_NOT_WEAVABLE = 0,
    QMAJIK_CRAFT_PAIRED_ATTACHMENT = 1,
    QMAJIK_CRAFT_SINGLE_ATTACHMENT = 2,
    QMAJIK_CRAFT_KIND_COUNT = 89
};

#define QMAJIK_CRAFT_KIND_INITIALIZER {                              \
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0,              \
    0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 2, 2, 2, 1, 2,              \
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 0,              \
    0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,              \
    2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2,              \
    2, 2, 1, 2, 2, 1, 2, 2, 0                                   \
}

extern int craft_kind_types[QMAJIK_CRAFT_KIND_COUNT];

#endif
