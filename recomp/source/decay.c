#include "qapi.h"
#include "gstate.h"
/* Positioned field-record decay tick recovered from MAJIK.EXE. */

/*
 * Partial pool-record view: the decaying field record itself, and (via
 * find-by-kind) its position child, whose magnitude packs the
 * square as row<<8|column.
 */
typedef qmajik_effect_record decaying_record;

/* One screen cell: glyph plus change/seen flag bits. */
/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the screen grid pointer at
 * +0x13b is read here.
 */

#ifndef __clang__
extern int random_below();
#endif
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#else
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#endif
#ifndef __clang__
extern int unlink_cell_link();
#endif
#ifndef __clang__
extern int free_record_chain();
#endif
#ifndef __clang__
extern int write_message_line();
#endif

/* "rda": a leftover debug marker shown if the position child is missing. */
static char missing_position_message[] = "rda";

/* One decay tick for a positioned field record: on most rolls it loses a
   third of its magnitude; fallen under five, it is unlinked from its
   square, recycled, and the square's screen cell marked changed.  Answers
   1 when the record is gone (or was already freed / mispositioned). */
int decay_position_record(decaying_record far *record)
{
    decaying_record far *position;
    int row;
    int column;

    if (record->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(20) >= 3) {
        record->magnitude = record->magnitude - record->magnitude / 3;
        if ((position = find_record_by_kind(
                 record, QMAJIK_EFFECT_FIELD_POSITION)) == 0) {
            write_message_line(missing_position_message);
            return 1;
        }
        row = position->magnitude >> 8;
        column = position->magnitude & QMAJIK_LOW_BYTE_MASK;
        if (record->magnitude < 5) {
            unlink_cell_link(record, row, column);
            free_record_chain(record);
            shared_game_state.screen_cells[row][column].flags |=
                QMAJIK_DISPLAY_CELL_CHANGED;
            return 1;
        }
    }
    return 0;
}
