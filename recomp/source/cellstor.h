/*
 * Private storage definitions for cellrm.c: cell-list state and cell-list pointer tables.
 *
 * This file is included exactly once, at the original declaration
 * position in its owning translation unit.  Keeping the definitions
 * there preserves Turbo C data order and linker relocations.  Raw bytes
 * remain only where the executable image has not yet been decoded into
 * trustworthy field-level semantics.  Do not include this file elsewhere.
 */
/* ===== Begin inlined source: CELLDATA.C ===== */
#include "qconst.h"
#include "celldata.h"
#ifdef QMAJIK_MODERN
enum {
    QMAJIK_NATIVE_CELL_LIST_ANCHOR_BYTES = 16384
};
#endif
/* Per-square record-list anchors recovered from MAJIK.EXE. */
typedef struct cell_list_data_layout cell_list_data_layout;
extern cell_list_data_layout cell_list_data;
struct cell_list_data_layout {
    /* The compiler's list-table tag is the ASCII pair "s1".  The following
       word is zero in the recovered image and separates the tag from the
       three independently relocated list anchors below. */
    char list_table_tag[2];
    unsigned char list_table_tag_padding[2];
};
cell_list_data_layout cell_list_data = {
    {
        's', '1',
    },
    {
        0, 0,
    },
};
#ifdef QMAJIK_MODERN
/* Native pointers are wider than Turbo C far pointers.  Keep the historical
   anchor backed by a real byte region so its relocated table views do not
   overwrite adjacent globals during host startup. */
static unsigned char qmajik_modern_floor_list_storage[
    QMAJIK_NATIVE_CELL_LIST_ANCHOR_BYTES] = {0};
extern unsigned char floor_list_table
    __attribute__((alias("qmajik_modern_floor_list_storage")));
#else
unsigned char floor_list_table = 0;
#endif
static unsigned char floor_list_table_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
#ifdef QMAJIK_MODERN
static unsigned char qmajik_modern_creature_list_storage[
    QMAJIK_NATIVE_CELL_LIST_ANCHOR_BYTES] = {0};
extern unsigned char creature_list_table
    __attribute__((alias("qmajik_modern_creature_list_storage")));
#else
unsigned char creature_list_table = 0;
#endif
static unsigned char creature_list_table_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
#ifdef QMAJIK_MODERN
static unsigned char qmajik_modern_field_groups_storage[
    QMAJIK_NATIVE_CELL_LIST_ANCHOR_BYTES] = {0};
extern unsigned char field_groups_anchor
    __attribute__((alias("qmajik_modern_field_groups_storage")));
#else
unsigned char field_groups_anchor = 0;
#endif
static unsigned char field_group_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
/* ===== End inlined source: CELLDATA.C ===== */
