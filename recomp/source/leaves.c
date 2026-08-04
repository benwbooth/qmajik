#include "gstate.h"
/* Small game-owned leaf routines recovered directly from MAJIK.EXE. */

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x041d
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
/* Clamp a panel coordinate to the 0..34 band (shims: 0x56B0). */
int clamp_panel_row(int value)
{
    value = value < 0 ? 0 : value;
    value = value > 34 ? 34 : value;
    return value;
}

/* Clamp a panel coordinate to the 0..76 band (shims: 0x56DD). */
int clamp_panel_column(int value)
{
    value = value < 0 ? 0 : value;
    value = value > 76 ? 76 : value;
    return value;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x0d01
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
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

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1de8
/* Clamp a map row to the 0..99 grid. */
int clamp_map_row(int value)
{
    value = value < 0 ? 0 : value;
    value = value > 99 ? 99 : value;
    return value;
}

/* Clamp a map column to the 0..49 grid. */
int clamp_map_column(int value)
{
    value = value < 0 ? 0 : value;
    value = value > 49 ? 49 : value;
    return value;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1bbc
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

/* Pool-record header view (catalog 1); only the magnitude word at
   +0x12 is touched here. */
struct value_record {
    struct value_record far *next;     /* +0x00 chain link */
    struct value_record far *previous; /* +0x04 backward link */
    unsigned int kind;                 /* +0x08 record kind word */
    unsigned int handler;              /* +0x0a handler-table index (0x4E121) */
    unsigned int flags;                /* +0x0c flags word */
    unsigned int tag;                  /* +0x0e second identifier */
    unsigned int strength;             /* +0x10 strength word */
    int magnitude;                     /* +0x12 magnitude word */
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x21b3
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
/* Effect-total callback (image 0x21C84): add the record's magnitude to
   the running total.  The candidate the total is being computed for
   arrives as a far-pointer word pair and is not read. */
int record_value_plus(int candidate_offset, int candidate_segment,
                      struct value_record far *record, int amount)
{
    return record->magnitude + amount;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1bbc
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

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x074e
/* True inside the playable map area, rows 1..98 and columns 1..48
   (image 0x9854; catalog IN_BOUNDS). */
int position_in_bounds(int row, int column)
{
    return column <= 48 && column >= 1 && row <= 98 && row >= 1;
}
#endif

/* Eight-byte grid entry (catalog 9).  The kind word keeps its recovered
   name `state` here: wander.c reaches it through movall.c's
   `#define kind state` bridge, so the field name is load-bearing. */
struct map_cell {
    unsigned int floor_list;   /* +0x00 slot in the floor-list table (0x40ACA) */
    unsigned int creature;     /* +0x02 slot in the creature-list table (0x40ACE) */
    unsigned int record_list;  /* +0x04 slot in the record-list table (0x40AD2) */
    int state;                 /* +0x06 the square's kind word (2/3/6/8) */
};

struct map_row {
    struct map_cell cells[50];
};

#define map_grid \
    (*(struct map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x0af5
/* Set a square's kind word to 2 (image 0xB980; catalog MARK_SQUARE). */
int set_cell_state(int row, int column)
{
    map_grid[row].cells[column].state = 2;
    return 0;
}
#endif

/* Creature-record view (catalog 3). */
struct flag_record {
    struct flag_record far *next;      /* +0x00 chain link */
    struct flag_record far *previous;  /* +0x04 backward link */
    void far *effects;                 /* +0x08 the creature's effect chain */
    void far *leader;                  /* +0x0c band leader, when following one */
    void far *quarry;                  /* +0x10 what it has fixed on */
    void far *stats;                   /* +0x14 28-byte stats/kind block */
    void far *inventory;               /* +0x18 pack chain */
    void far *slots;                   /* +0x1c sixteen equipment-slot pointers */
    int spare_words[2];                /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                  /* +0x24 turn credit banked instead of acting */
    unsigned char variant;             /* +0x26 variant template it was made from */
    unsigned char kind_index;          /* +0x27 creature-kind index */
    unsigned char level;               /* +0x28 level */
    unsigned char armour;              /* +0x29 armour byte */
    unsigned char shield;              /* +0x2a shield byte */
    unsigned char row;                 /* +0x2b the square it stands on */
    unsigned char column;              /* +0x2c */
    unsigned char state_flags;         /* +0x2d state bits; 0x80 = no longer there */
    unsigned char glyph;               /* +0x2e display code */
    unsigned char temperament;         /* +0x2f chase-ladder rank (0 timid .. 6 wary) */
    unsigned char modes;               /* +0x30 0x01 never notices, 0x10 treads softly,
                                          0x80 cannot see */
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2f51
/* Clear mode bits on a creature, unless it is no longer there. */
int clear_other_flags(struct flag_record far *record, unsigned char mask)
{
    if ((record->state_flags & 0x80) == 0)
        record->modes &= ~mask;
    return 1;
}
#endif

extern int random_below();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x041d
#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Roll `rolls` dice of `sides` faces onto a base (image 0x5923;
   catalog ROLL_DICE_POOL); zero faces returns the base alone. */
int add_random_rolls(int base, int rolls, int sides)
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

extern void sound(int frequency);
extern void delay(int milliseconds);
extern void nosound(void);

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x3625
/* Sweep the speaker from one frequency toward another in fixed steps. */
int play_tone_sweep(int frequency, int end, int duration, int step)
{
    for (; frequency < end; frequency = frequency + step) {
        sound(frequency);
        delay(duration);
    }
    nosound();
    return 0;
}

/* Alternate two speaker tones a fixed number of times. */
int play_alternating_tones(int first, int second, int duration, int repeats)
{
    int index;

    for (index = 0; index < repeats; ++index) {
        sound(first);
        delay(duration);
        sound(second);
        delay(duration);
    }
    nosound();
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x0d01
#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Replace every character of a string with a random one from the
   58-character run starting at '@' (image 0xDECF). */
int randomize_text(char far *text)
{
    int index;

    for (index = 0; text[index] != 0; ++index) {
        text[index] = (char)random_below(58) + '@';
    }
    return 0;
}
#endif
#endif

extern void unlink_and_recycle_record(int row, int column);

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x21b3
#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Decay a record's magnitude by a tenth each tick; unlink and recycle
   it from its square once the magnitude runs out. */
int decay_record(int row, int column, struct value_record far *record)
{
    record->magnitude -= record->magnitude / 10;
    if (record->magnitude <= 0)
        unlink_and_recycle_record(row, column);
    return 1;
}
#endif
#endif

/* A record holding three far pointers and a trailing word from +0x0e
   on; not matched to a catalog family. */
struct pointer_flags {
    char before_pointers[0x0e];
    void far *large;           /* +0x0e */
    void far *medium;          /* +0x12 */
    void far *small;           /* +0x16 */
    int extra;                 /* +0x1a */
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x041d
#if !defined(QMAJIK_PART) || QMAJIK_PART == 3
/* Build a nibble-spaced mask of which of the record's three pointers
   and trailing word are set. */
unsigned pointer_flag_mask(struct pointer_flags far *record)
{
    unsigned answer;

    answer = 0;
    if (record->small != 0)
        answer |= 0x001;
    if (record->medium != 0)
        answer |= 0x010;
    if (record->large != 0)
        answer |= 0x100;
    if (record->extra != 0)
        answer |= 0x200;
    return answer;
}
#endif
#endif
