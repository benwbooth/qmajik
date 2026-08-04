/* Shared view predicates, table counts, and state selection recovered
   from MAJIK.EXE. */
#ifndef QMAJIK_OMIT_VIEW_PREDICATES
/* Creature-record view (catalog 3); only the square bytes are read. */
struct view_record {
    struct view_record far *next;      /* +0x00 chain link */
    struct view_record far *previous;  /* +0x04 backward link */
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
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define view_row (*(int near *)QMAJIK_ND000_ADDRESS(276))
#define view_height (*(int near *)QMAJIK_ND000_ADDRESS(14))
#define view_column (*(int near *)QMAJIK_ND000_ADDRESS(278))
#define view_width (*(int near *)QMAJIK_ND000_ADDRESS(12))
#else
int view_row;      /* 0x40684: first map row the view shows */
int view_height;   /* 0x4057E: rows the view shows */
int view_column;   /* 0x40686: first map column shown */
int view_width;    /* 0x4057C: columns the view shows */
#endif

/* True when the record's square lies inside the shown view rectangle
   (image 0x5BB1; catalog WITHIN_VIEW). */
int record_is_in_view(struct view_record far *record)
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
struct threshold_record {
    char before_armour_dice[4];  /* +0x00 no reader recovered here */
    int armour_count;            /* +0x04 armour dice count */
    int armour_faces;            /* +0x06 armour dice faces */
    int armour_base;             /* +0x08 armour dice base */
    char before_rank[8];         /* +0x0a no reader recovered here */
    unsigned char rank;          /* +0x12 rank gate */
    unsigned char grade;         /* +0x13 copied onto made items */
    unsigned char appearance;    /* +0x14 copied onto made items */
    void far *enchantments;      /* +0x15 enchantment list, or null */
    void far *properties;        /* +0x19 property list; zero word ends it */
    unsigned int categories;     /* +0x1d category bits */
    unsigned int flags;          /* +0x1f descriptor flag word */
};

/* Count leading descriptors whose rank passes the gate, up to a cap
   (image 0xE22D; the factory's count_entries_within_rank). */
int count_threshold_records(struct threshold_record far *record,
                            int threshold, int maximum)
{
    int count;

    for (count = 0; record->rank <= threshold && count < maximum; ++count)
        ++record;
    return count;
}
#endif

#ifndef QMAJIK_OMIT_MODE_SELECTION
/* Creature-record view (catalog 3); only the state byte is written. */
struct mode_record {
    struct mode_record far *next;      /* +0x00 chain link */
    struct mode_record far *previous;  /* +0x04 backward link */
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
    unsigned char state_flags;         /* +0x2d state bits (low three mutually
                                          exclusive: 1 hunting, 2 asleep/banked, 4) */
};

/* Select one of the three mutually exclusive low state bits, clearing
   the other two (image 0x33709; catalog SET_STATE). */
int select_record_mode(struct mode_record far *record, int mode)
{
    switch (mode) {
    case 1:
        record->state_flags |= 1;
        record->state_flags &= 0xfb;
        record->state_flags &= 0xfd;
        break;
    case 2:
        record->state_flags |= 2;
        record->state_flags &= 0xfb;
        record->state_flags &= 0xfe;
        break;
    case 4:
        record->state_flags |= 4;
        record->state_flags &= 0xfd;
        record->state_flags &= 0xfe;
        break;
    default:
        return 0;
    }
    return 0;
}
#endif

#ifndef QMAJIK_OMIT_POSITION_OFFSET
extern unsigned char nd000a;
#define direction_columns ((int far *)(&nd000a - 20))
#define direction_rows ((int far *)(&nd000a))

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
