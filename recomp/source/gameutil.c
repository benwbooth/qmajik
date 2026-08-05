#include "qapi.h"
#include "actors.h"
/* Shared view predicates, table counts, and state selection recovered
   from MAJIK.EXE. */
#ifndef QMAJIK_OMIT_VIEW_PREDICATES
#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define view_row (*(int near *)QMAJIK_GAME_DATA_ADDRESS(276))
#define view_height (*(int near *)QMAJIK_GAME_DATA_ADDRESS(14))
#define view_column (*(int near *)QMAJIK_GAME_DATA_ADDRESS(278))
#define view_width (*(int near *)QMAJIK_GAME_DATA_ADDRESS(12))
#else
int view_row;      /* 0x40684: first map row the view shows */
int view_height;   /* 0x4057E: rows the view shows */
int view_column;   /* 0x40686: first map column shown */
int view_width;    /* 0x4057C: columns the view shows */
#endif

/* True when the record's square lies inside the shown view rectangle
   (image 0x5BB1; catalog WITHIN_VIEW). */
int record_is_in_view(qmajik_actor far *record)
{
    return record->row >= view_row &&
           record->row < view_row + view_height &&
           record->column >= view_column &&
           record->column < view_column + view_width;
}

/* True when a square lies inside the shown view rectangle (image
   0x5C03; catalog SQUARE_WITHIN_VIEW). */
int position_is_in_view(int row, int column)
{
    return row >= view_row &&
           row < view_row + view_height &&
           column >= view_column &&
           column < view_column + view_width;
}
#endif

#ifndef QMAJIK_OMIT_THRESHOLD_COUNT
/* 33-byte variant descriptor of a kind's variant table (catalog 7). */
/* Count leading descriptors whose rank passes the gate, up to a cap
   (image 0xE22D; the factory's count_entries_within_rank). */
int count_rank_entries_within(qmajik_item_variant far *record,
                            int threshold, int maximum)
{
    int count;

    for (count = 0; record->rank <= threshold && count < maximum; ++count)
        ++record;
    return count;
}
#endif

#ifndef QMAJIK_OMIT_MODE_SELECTION
/* Select one of the three mutually exclusive low state bits, clearing
   the other two (image 0x33709; catalog SET_STATE). */
int set_record_state(qmajik_actor far *record, int mode)
{
    switch (mode) {
    case 1:
        record->state_flags |= 1;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
        break;
    case 2:
        record->state_flags |= 2;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
        break;
    case 4:
        record->state_flags |= 4;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
        break;
    default:
        return 0;
    }
    return 0;
}
#endif

#ifndef QMAJIK_OMIT_POSITION_OFFSET
extern unsigned char movement_and_startup_data;
#define direction_columns ((int far *)(&movement_and_startup_data - 20))
#define direction_rows ((int far *)(&movement_and_startup_data))

/* Step a square `distance` cells along a direction and clamp the result
   toward the playable area.  (Sic: the original writes the row cell
   when the column overflows high, and re-checks the row instead of the
   column on the low side.) */
int offset_position(int row, int column, int far *answer_row,
                    int far *answer_column, int distance, int direction)
{
    *answer_row = direction_rows[direction] * distance + row;
    *answer_column = direction_columns[direction] * distance + column;
    if (*answer_row >= 99)
        *answer_row = 98;
    if (*answer_row <= 0)
        *answer_row = 1;
    if (*answer_column >= 49)
        *answer_row = 48;
    if (*answer_row <= 0)
        *answer_row = 1;
    return 0;
}
#endif
