#include "gstate.h"
/* Poison application, cure, damage, and item finishing recovered from MAJIK.EXE. */

/* Effect record whose magnitude carries the poison strength. */
struct source_record {
    struct source_record far *next;     /* +0x00: pool-record chain */
    struct source_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude - the poison strength */
};

/* Head of a created effect record up to the flags word it arms. */
struct effect_record {
    struct effect_record far *next;     /* +0x00: pool-record chain */
    struct effect_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int enabled;                        /* +0x0c: set to 1 as the record is armed */
};

/* Partial view of the record naming a square (item family, catalog
   section 6); only its coordinates are read. */
struct compact_position {
    struct compact_position far *next;     /* +0x00: pool-record chain */
    struct compact_position far *previous; /* +0x04 */
    int level;                             /* +0x08: the clamped level the factory fills */
    unsigned char quality;                 /* +0x0a */
    unsigned char appearance;              /* +0x0b: copied from the descriptor */
    unsigned char grade;                   /* +0x0c: copied from the descriptor */
    unsigned char row;                     /* +0x0d: the square it lies on */
    unsigned char column;                  /* +0x0e */
};

/* One 8-byte grid entry (catalog section 9). */
struct map_cell {
    int floor_index;      /* +0x00: slot in the owner/floor list table */
    int creature_index;   /* +0x02: slot in the creature list table at 0x40ace */
    int record_index;     /* +0x04: slot in the record list table */
    int terrain;          /* +0x06: the position's kind word */
};

typedef struct map_cell map_row[50];

struct record_owner;

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct shared_map_state {
    unsigned char dgroup_head[10];      /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;   /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                     /* +0x0c: map-view squares across */
    int view_height;                    /* +0x0e: map-view squares down */
    int column_steps[10];               /* +0x10: per-direction column deltas */
    int row_steps[10];                  /* +0x24: per-direction row deltas */
    int direction_pairs[20];            /* +0x38: direction-walk word pairs (see gridcalc.c) */
    char glyph_echo[2];                 /* +0x60: one-character string glyphs are drawn through */
    int spare_view_words[5];            /* +0x62: role unrecorded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    char far *state_texts[36];          /* +0x6e: far pointers into the state string block */
    int spare_text_word;                /* +0xfe: role unrecorded */
    void far *run_image;                /* +0x100: run image / wipe tile */
    void far *region_buffer;            /* +0x104 */
    map_row far *cells;                 /* +0x108: the 100x50 grid of 8-byte entries */
    void far *spare_pointer;            /* +0x10c: role unrecorded */
    void far *wipe_image;               /* +0x110: saved square image the view is repaired with */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char spare_clock_bytes[6];          /* +0x118: role unrecorded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    char spare_level_bytes[7];          /* +0x122: role unrecorded */
    int shown_top;                      /* +0x129: last-drawn view corner */
    int shown_left;                     /* +0x12b */
    char spare_shown_bytes[4];          /* +0x12d: role unrecorded */
    void far *event_queue;              /* +0x131: event/holder list head */
    void far *focus_actor;              /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen_cells;             /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct record_owner far *hero;      /* +0x143: the hero (player) pointer */
};

/* Full pool-record header as words (catalog section 1). */
struct record_words {
    struct record_words far *next;      /* +0x00: pool-record chain */
    struct record_words far *previous;  /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude */
};

/* Partial view of the 28-byte stats block at creature+0x14 (catalog
   section 4). */
struct actor_status {
    unsigned char stat_copy[6];        /* +0x00: working copies of the six base stats */
    unsigned char stats_base[6];       /* +0x06: the six base stats */
    unsigned char to_hit;              /* +0x0c: seventh stat (to-hit in combat) */
    unsigned char damage;              /* +0x0d: eighth stat (damage in combat) */
    int maximum_hit_points;            /* +0x0e */
    int hit_points;                    /* +0x10: current hit points */
};

/* One 33-byte master variant entry (table at 0x4ca50, catalog section 7);
   the three effect words drive the created record. */
struct item_definition {
    char variant_head[4];              /* +0x00: role unrecorded */
    int glyph;                         /* +0x04: the variant's glyph word */
    char glyph_tail[3];                /* +0x06: role unrecorded */
    int expiry_flags;                  /* +0x09 */
    int strength;                      /* +0x0b */
    int variant_handler;               /* +0x0d */
    int on_lying_kind;                 /* +0x0f: effect run while lying on the ground */
    int effect_type;                   /* +0x11: trailing word of the created effect */
    int always_kind;                   /* +0x13: effect run either way */
    int effect_kind;                   /* +0x15: the effect kind this variant applies */
    int effect_class;                  /* +0x17: tag word of the created effect */
    int duration;                      /* +0x19: base duration of the effect */
    char far *gone_text;               /* +0x1b: expiry/status text */
    int variant_tail;                  /* +0x1f: role unrecorded */
};

/* Effect record on an item; its kind indexes the master variant table. */
struct poison_item_record {
    struct poison_item_record far *next;     /* +0x00: pool-record chain */
    struct poison_item_record far *previous; /* +0x04 */
    unsigned int kind;                       /* +0x08: record kind / master-variant index */
    int handler;                             /* +0x0a: handler-table index */
    int flags;                               /* +0x0c: word the event pump dispatches on */
    int tag;                                 /* +0x0e: second identifier */
    int strength;                            /* +0x10 */
    int amount;                              /* +0x12: magnitude */
};

/* Record head of the poisoned item; its effect chain hangs at +0x14. */
struct poison_item_owner {
    struct poison_item_owner far *next;     /* +0x00: pool-record chain */
    struct poison_item_owner far *previous; /* +0x04 */
    int kind;                               /* +0x08: record kind */
    int handler;                            /* +0x0a: handler-table index */
    int flags;                              /* +0x0c: word the event pump dispatches on */
    int tag;                                /* +0x0e: second identifier */
    int strength;                           /* +0x10 */
    int magnitude;                          /* +0x12 */
    struct record_words far *effects;       /* +0x14: the item's effect chain */
};

/* Partial view of a creature record (catalog section 3). */
struct record_owner {
    struct record_owner far *next;     /* +0x00: pool-record chain */
    struct record_owner far *previous; /* +0x04 */
    struct record_words far *effects;  /* +0x08: the creature's effect chain */
    void far *target;                  /* +0x0c: actor link (chase target) */
    void far *quarry;                  /* +0x10: what it has fixed on */
    struct actor_status far *status;   /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;             /* +0x18: role unrecorded */
    void far *slots;                   /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;             /* +0x20: role unrecorded */
    int stored_moves;                  /* +0x24: banked turn credit */
    unsigned char variant;             /* +0x26: variant template index */
    unsigned char kind_index;          /* +0x27: creature-kind index */
    unsigned char level;               /* +0x28 */
    unsigned char armour;              /* +0x29 */
    unsigned char shield;              /* +0x2a */
    unsigned char row;                 /* +0x2b: the square it stands on */
    unsigned char column;              /* +0x2c */
    unsigned char state_flags;         /* +0x2d: 0x80 = no longer there */
};

extern void far *attach_item_effect();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern struct effect_record far *create_effect_record(
    int kind, int strength, int magnitude, int tag, int handler);
extern void link_effect_records(struct effect_record far *first,
                                struct effect_record far *second);
#endif
extern int write_message_line();
#define shared_map_state \
    (*(struct shared_map_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char floor_list_table;
/* The creature list table at 0x40ace (the anchor public sits at 0x40aca). */
#define cell_creature_lists \
    (*(void far * far * far *)(&floor_list_table + 4U))
extern int apply_poison_damage();
extern void far *find_record_by_kind();
extern void far *prepend_effect_record();
extern int create_event_record();
extern int detach_and_free_effect();
extern long find_visible_actor();
extern int count_effect_amount();
extern int roll_dice_total(int count, int sides, int bonus);
extern int random_below();
extern int play_sound_effect();
extern void far *destroy_actor();
extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define item_definitions \
    ((struct item_definition far *)(&master_variant_table_end - 4257U))

#ifndef QMAJIK_NATIVE_DATA_STAT
static char poisoned_message[] = "it is poisoned";
static char missing_object_message[] = "ap1";
static char you_are_poisoned_message[] = "you are poisoned";
static char you_resist_poison_message[] = "you resist the poison";
static char it_resists_poison_message[] = "it resists the poison";
static char you_are_cured_message[] = "you are cured!";
static char it_is_cured_message[] = "it is cured";
static char poison_reduced_message[] = "the poison is reduced";
static char still_poisoned_message[] = "you are still poisoned!";
static char you_die_message[] = "you die due to poison";
static char it_dies_message[] = "it dies due to poison";
#endif

/* Attach a poison pair to the owner: a kind-0x4c effect on tag 0x3ff and
   a linked piece on tag 0x402, both of the source's strength. */
int create_poison_effects(void far *owner, struct source_record far *source)
{
    struct effect_record far *first;
    struct effect_record far *second;

    first = attach_item_effect(owner, 0x4c, 0, source->amount,
                                0x3ff, 0xa4);
    first->enabled = 1;
    second = create_effect_record(0x4c, 0, source->amount, 0x402, 0x39);
    link_effect_records(first, second);
    write_message_line(poisoned_message);
    return 0;
}

/* Run the poison damage against whatever creature stands on the record's
   square; "ap1" is the debug marker for an empty square. */
int apply_action_at_position(struct compact_position far *position,
                             int first, int second)
{
    void far *object;
    int result;

    object = cell_creature_lists[
        shared_map_state.cells[position->row][position->column].creature_index];
    if (object == 0) {
        write_message_line(missing_object_message);
        return 0;
    }
    result = apply_poison_damage(object, first, second);
    return result;
}

/* Poison the owner unless a kind-0x32 resistance effect blocks it; the
   attached kind-0x4c poison record holds amount/3 + 1 on tag 0x3fe and
   expires after ten times its strength (event kind 0x8e). */
int apply_poison(struct record_owner far *owner,
                 struct source_record far *source)
{
    struct record_words far *poison;

    if (shared_map_state.hero == owner) {
        write_message_line(you_are_poisoned_message);
        if (find_record_by_kind(owner->effects, 0x32) != 0) {
            write_message_line(you_resist_poison_message);
            return 1;
        }
    } else {
        write_message_line(poisoned_message);
        if (find_record_by_kind(owner->effects, 0x32) != 0) {
            write_message_line(it_resists_poison_message);
            return 1;
        }
    }

    poison = prepend_effect_record(owner, 0x4c, 0, source->amount / 3 + 1,
                              0x3fe, 0x26);
    create_event_record(0, owner, 0, 0, poison,
                        poison->amount * 10, 0x8e, 0);
    return 1;
}

/* Consume the source's amount against the owner's poison records (kind
   0x4c): exhausted records are removed with a cure message (shown when
   visible), a partly-drained one is reduced instead. */
int cure_poison(struct record_owner far *owner,
                struct source_record far *source)
{
    struct record_words far *poison;
    register int remaining;

    remaining = source->amount;
    goto find_next;

consume_record:
    if (poison->amount - remaining <= 0)
        goto remove_record;
    goto reduce_record;

remove_record:
    remaining = remaining - poison->amount;
    detach_and_free_effect(owner, poison);
    if (shared_map_state.hero == owner) {
        write_message_line(you_are_cured_message);
    } else if (find_visible_actor(
                       shared_map_state.hero->row,
                       shared_map_state.hero->column,
                       owner->row, owner->column) != 0) {
        write_message_line(it_is_cured_message);
    }

find_next:
    poison = find_record_by_kind(owner->effects, 0x4c);
    goto test_record;

reduce_record:
    write_message_line(poison_reduced_message);
    poison->amount -= remaining;
    poison = 0;

test_record:
    if (poison != 0 && remaining > 0)
        goto consume_record;
    return 1;
}

/* One poison tick: a kind-0x32 resistance total (tripled for monsters,
   capped at 100) may shrug it off, otherwise lose d(amount/5 + 1)*3 hit
   points scaled by the unresisted fraction, with a 7-in-20 reminder for
   the hero, dying below zero (reported when visible). */
int apply_poison_damage(struct record_owner far *owner,
                        struct source_record far *source)
{
    int resistance;

    if ((owner->state_flags & 0x80) != 0)
        return 1;

    if ((resistance = count_effect_amount(owner, 0x32)) == 0)
        goto apply_damage;
    if (shared_map_state.hero != owner)
        resistance = resistance * 3;
    resistance = resistance > 100 ? 100 : resistance;
    if (random_below(100) < resistance) {
        if (shared_map_state.hero == owner)
            write_message_line(you_resist_poison_message);
        return 0;
    }

apply_damage:
    owner->status->hit_points -=
        roll_dice_total(1, source->amount / 5 + 1, 3) *
        (100 - resistance) / 100;

    if (shared_map_state.hero == owner && random_below(20) < 7) {
        play_sound_effect(0x13);
        write_message_line(still_poisoned_message);
    }

    if (owner->status->hit_points < 0) {
        if (shared_map_state.hero == owner) {
            write_message_line(you_die_message);
        } else if (find_visible_actor(
                       shared_map_state.hero->row,
                       shared_map_state.hero->column,
                       owner->row, owner->column) != 0) {
            write_message_line(it_dies_message);
        }
        destroy_actor(owner);
        return 1;
    }
    return 0;
}

/* Finish poisoning an item: unless the item already carries the
   variant's effect kind, attach it (kind, class, and type words from the
   33-byte master variant entry) plus a linked kind-0x1c marker naming
   the variant. */
int finish_item_poisoning(struct poison_item_owner far *owner,
                          struct poison_item_record far *item)
{
    struct effect_record far *first;
    struct effect_record far *second;
    register unsigned int kind;

    kind = item->kind & 0x7fff;
    if (find_record_by_kind(owner->effects,
                             item_definitions[kind].effect_kind) != 0)
        return 0;

    first = attach_item_effect(owner, item_definitions[kind].effect_kind,
                                0, item->amount,
                                item_definitions[kind].effect_class,
                                item_definitions[kind].effect_type);
    first->enabled = 1;
    second = create_effect_record(0x1c, 0, 1, kind, 0);
    link_effect_records(first, second);
    return 1;
}
