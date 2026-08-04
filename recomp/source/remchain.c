/* Creature effect-chain removal and expiry repair recovered from MAJIK.EXE (MAJIK+0x6BF2). */

/* Effect record view: kind 0x49 is a timed hero effect whose magnitude
   word names its master-variant entry. */
struct removal_node {
    struct removal_node far *next;
    struct removal_node far *previous;
    int kind;                        /* +0x08: 0x49 = timed hero effect */
    unsigned int handler;            /* +0x0a */
    unsigned int flags;              /* +0x0c: bit 1 chains a run on; 0x80 = freed */
    unsigned int tag;                /* +0x0e */
    unsigned int strength;           /* +0x10 */
    unsigned int variant;            /* +0x12: indexes the master variant table */
};

/* Creature record, 49 bytes (recomp/NAMING.md). Expiry clears bits in
   the state flags (+0x2d) and modes (+0x30) bytes. */
struct removal_actor {
    struct removal_actor far *next;
    struct removal_actor far *previous;
    struct removal_node far *effects;  /* +0x08: its own effect chain */
    unsigned int flags_word;           /* +0x0c: generic record flags */
    unsigned int tag;                  /* +0x0e */
    void far *quarry;                  /* +0x10 */
    void far *stats;                   /* +0x14 */
    int cleared_on_reuse[2];           /* +0x18: cleared by the pool; no reader recovered */
    void far *slots;                   /* +0x1c */
    void far *pending_action;          /* +0x20 */
    int stored_moves;                  /* +0x24 */
    unsigned char variant;             /* +0x26 */
    unsigned char kind_index;          /* +0x27 */
    unsigned char level;               /* +0x28 */
    unsigned char armour;              /* +0x29 */
    unsigned char shield;              /* +0x2a */
    unsigned char row;                 /* +0x2b */
    unsigned char column;              /* +0x2c */
    unsigned char state_flags;         /* +0x2d: 0x80 = no longer there */
    unsigned char glyph;               /* +0x2e */
    unsigned char temperament;         /* +0x2f */
    unsigned char modes;               /* +0x30 */
};

/* One terrain cell: the drawn glyph and its change/seen flags. */
struct removal_display_cell {
    unsigned char glyph;
    unsigned char flags;               /* bit 1 = changed, redraw it */
};

typedef struct removal_display_cell removal_display_row[50];

/* Partial view of the game-state block at flat 0x40570
   (recomp/NAMING.md section "Game-state block"). */
struct removal_shared_state {
    unsigned char data_group_head[10]; /* 0x40570: bytes ahead of the first C object */
    int chosen_rubble_glyph;           /* 0x4057A */
    int view_columns;                  /* 0x4057C */
    int view_rows;                     /* 0x4057E */
    int column_steps[10];              /* 0x40580 */
    int row_steps[10];                 /* 0x40594 */
    char direction_pairs[40];          /* 0x405A8: rest of nd000a's direction words */
    unsigned char glyph_text;          /* 0x405D0 */
    char help_and_messages[0x9f];      /* 0x405D1 */
    void far *run_image;               /* 0x40670 */
    void far *region_buffer;           /* 0x40674 */
    void far *grid;                    /* 0x40678 */
    void far *untraced_pointer;        /* 0x4067C: no reader recovered */
    int wipe_image_offset;             /* 0x40680 */
    int wipe_image_segment;            /* 0x40682 */
    int view_top;                      /* 0x40684 */
    int view_left;                     /* 0x40686 */
    char untraced_words[4];            /* 0x40688 */
    int scroll_margin;                 /* 0x4068C */
    int game_clock;                    /* 0x4068E */
    int dungeon_level;                 /* 0x40690 */
    unsigned char untraced_byte;       /* 0x40692 */
    long spare_event_head;             /* 0x40693 */
    int untraced_word;                 /* 0x40697 */
    int shown_top;                     /* 0x40699 */
    int shown_left;                    /* 0x4069B */
    char untraced_tail[4];             /* 0x4069D */
    long event_queue;                  /* 0x406A1 */
    long active_actor;                 /* 0x406A5 */
    int message_line;                  /* 0x406A9 */
    removal_display_row far *terrain;  /* 0x406AB: the glyph/flags terrain grid */
    struct removal_actor far *creature_list;  /* 0x406AF: live-creature list head */
    struct removal_actor far *hero;    /* 0x406B3 */
};

/* Master variant entry, 33 bytes at image 0x4CA50 (recomp/NAMING-catalog.md
   section 7: the expiry fields of the ring/expiry variant table). */
struct removal_definition {
    char untraced_lead[4];             /* +0x00: not read here */
    unsigned char glyph;               /* +0x04 */
    char untraced_gap[4];              /* +0x05: not read here */
    unsigned int expiry_flags;         /* +0x09: 0x4000 clears state bits, 0x8000 clears
                                          mode bits, 0x200 redraws creatures,
                                          0x400 extra hero redraw */
    unsigned int strength;             /* +0x0b */
    unsigned int handler;              /* +0x0d */
    unsigned int on_lying;             /* +0x0f */
    unsigned int on_creature;          /* +0x11 */
    unsigned int always;               /* +0x13 */
    unsigned int untraced_word;        /* +0x15 */
    unsigned char clear_mask;          /* +0x17: the flag bits the expiry clears */
    char untraced_tail[3];             /* +0x18 */
    char far *gone_text;               /* +0x1b: "you are no longer as ..." suffix */
    char untraced_end[2];              /* +0x1f */
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define removal_shared (*(struct removal_shared_state near *)QMAJIK_ND000_ADDRESS(0))
#else
struct removal_shared_state removal_shared;
#endif
extern unsigned char master_variant_table_end;
/* The master variant table at image 0x4CA50, 33 bytes an entry. */
#define removal_definitions \
    ((struct removal_definition far *)(&master_variant_table_end - 4257U))
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern int write_message_line(char far *text);
#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
#define rebuild_removal_display mark_terrain_grid
#else
extern void rebuild_removal_display(void);
#endif
extern void free_record_chain();
extern int refresh_creature_panel();

#ifdef QMAJIK_NATIVE_DATA_C041
#define removal_message_prefix ((char near *)QMAJIK_ND000_ADDRESS(1125))
extern char far shared_message_buffer[];
#define removal_message_buffer shared_message_buffer
#else
char removal_message_prefix[] = "you are no longer as ";
char removal_message_buffer[157];
#endif

/* MAJIK+0x6BF2: removes a run of effect records (flag bit 1 chains it)
   from a creature's chain and recycles it. When the creature is the
   hero and a record is a timed hero effect (kind 0x49), its master
   variant entry says what expires: which state or mode bits to clear,
   the "you are no longer as ..." text, whether every creature must be
   redrawn (0x200) and whether the whole view is rebuilt (0x400).
   Answers 1 when the creature is gone or the chain is already freed. */
int detach_and_free_effect(struct removal_actor far *actor,
                              struct removal_node far *node)
{
    struct removal_node far *original;
    struct removal_actor far *actor_cursor;

    if ((actor->state_flags & 0x80) != 0 ||
        node == 0 || node->flags == 0x80)
        return 1;

    original = node;
    while (node != 0) {
            if (actor == removal_shared.hero && node->kind == 0x49) {
                if ((removal_definitions[node->variant].expiry_flags &
                     0x4000) != 0)
                    actor->state_flags &=
                        ~removal_definitions[node->variant]
                             .clear_mask;
                if ((removal_definitions[node->variant].expiry_flags &
                     0x8000) != 0)
                    actor->modes &=
                        ~removal_definitions[node->variant]
                             .clear_mask;
                if (removal_definitions[node->variant].gone_text != 0) {
                    strcpy(removal_message_buffer,
                           removal_message_prefix);
                    strcat(
                        removal_message_buffer,
                        removal_definitions[node->variant].gone_text);
                    write_message_line(removal_message_buffer);
                    if ((removal_definitions[node->variant].expiry_flags &
                         0x200) != 0) {
                        actor_cursor = removal_shared.creature_list;
                        while (actor_cursor != 0) {
                            removal_shared.terrain[actor_cursor->row]
                                                  [actor_cursor->column]
                                                      .flags |= 1;
                            actor_cursor = actor_cursor->next;
                        }
                    }
                    if (actor == removal_shared.hero &&
                        (removal_definitions[node->variant].expiry_flags &
                         0x400) != 0)
                        rebuild_removal_display();
                }
            }
        if ((node->flags & 1) == 0)
            break;
        node = node->next;
    }

    if (original->previous != 0)
        original->previous->next = node->next;
    if (node->next != 0)
        node->next->previous = original->previous;
    if (actor->effects == original)
        actor->effects = node->next;
    node->next = 0;
    original->previous = 0;
    free_record_chain(original);
    if (actor == removal_shared.hero)
        refresh_creature_panel(actor);
    return 0;
}
