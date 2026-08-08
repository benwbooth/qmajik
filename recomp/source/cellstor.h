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
qmajik_item far * far *floor_item_lists = 0;
qmajik_actor far * far *cell_actor_lists = 0;
qmajik_cell_record_table cell_record_lists = {0};
/* ===== End inlined source: CELLDATA.C ===== */
