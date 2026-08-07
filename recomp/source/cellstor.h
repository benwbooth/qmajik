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
/* Per-square record-list anchors recovered from MAJIK.EXE. */
typedef struct cell_list_data_layout cell_list_data_layout;
extern cell_list_data_layout cell_list_data;
struct cell_list_data_layout {
    /* Initial list-table anchor: two little-endian words from the data image. */
    unsigned char cell_list_prefix[4];
};
cell_list_data_layout cell_list_data = {
    {
        0x73, 0x31, 0x00, 0x00,
    },
};
unsigned char floor_list_table = 0;
static unsigned char floor_list_table_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
unsigned char creature_list_table = 0;
static unsigned char creature_list_table_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
unsigned char field_groups_anchor = 0;
static unsigned char field_group_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
/* ===== End inlined source: CELLDATA.C ===== */
