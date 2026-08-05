#include "qapi.h"
#include "gstate.h"
#include "records.h"
/* Small game-owned leaf routines recovered directly from MAJIK.EXE. */

#ifndef QMAJIK_CORE_UTILITY_CONSTANTS_DEFINED
#define QMAJIK_CORE_UTILITY_CONSTANTS_DEFINED
enum core_utility_rule {
    CORE_PANEL_ROW_MAXIMUM = 34,
    CORE_PANEL_COLUMN_MAXIMUM = 76,
    CORE_INTERIOR_ROW_MAXIMUM = 98,
    CORE_INTERIOR_COLUMN_MAXIMUM = 48,
    CORE_RECORD_DECAY_DIVISOR = 10,
    CORE_RANDOM_TEXT_CHARACTER_COUNT = 58,
    CORE_POINTER_RECORD_PREFIX_BYTES = 14
};

#define CORE_POINTER_SMALL_PRESENT 0x001
#define CORE_POINTER_MEDIUM_PRESENT 0x010
#define CORE_POINTER_LARGE_PRESENT 0x100
#define CORE_POINTER_EXTRA_PRESENT 0x200
#endif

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

/* Set a square's kind word to 2 (image 0xB980; catalog MARK_SQUARE). */
int mark_square(int row, int column)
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

#ifndef __clang__
extern int random_below();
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

#ifndef __clang__
extern void sound(qmajik_speaker_frequency frequency);
#endif
#ifndef __clang__
extern void delay(qmajik_tone_delay milliseconds);
#endif
#ifndef __clang__
extern void nosound(void);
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

#ifndef __clang__
extern void unlink_and_recycle_record(int row, int column);
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Decay a record's magnitude by a tenth each tick; unlink and recycle
   it from its square once the magnitude runs out. */
int decay_record(int row, int column, qmajik_pool_record far *record)
{
    record->magnitude -= record->magnitude / CORE_RECORD_DECAY_DIVISOR;
    if (record->magnitude <= 0)
        unlink_and_recycle_record(row, column);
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
