#include "gstate.h"
/* Open-a-closed-object action (locks want a held key or picklock)
   recovered from MAJIK.EXE. */

/* Eleven-byte kind entry from a class table (catalog 7); only compared
   by address here. */
struct fountain_definition {
    char bytes[11];
};

/*
 * Item record. Reached two ways: actor->hands points at the first two
 * equipment slots, so right_hand/left_hand overlay the chain links of
 * whatever record the block is read as; once a held item is found its
 * own fields (+0x08 on) are read normally.
 */
struct fountain_part {
    struct fountain_part far *right_hand;   /* +0x00 (chain next on a real item) */
    struct fountain_part far *left_hand;    /* +0x04 (chain previous) */
    int level;                  /* +0x08: added to the picking roll */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f: 0 is the key, 4 the picklock */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
};

/* Stats block at creature+0x14 (catalog 4). */
struct fountain_stats {
    unsigned char stat_copy[6]; /* +0x00: working copies of the six stats */
    unsigned char strength;     /* +0x06 */
    unsigned char dexterity;    /* +0x07: rolled with tag 0x41e to unlock */
};

/* Creature record (catalog 3). */
struct fountain_actor {
    struct fountain_actor far *next;        /* +0x00 */
    struct fountain_actor far *previous;    /* +0x04 */
    void far *effects;                      /* +0x08: its effect chain */
    unsigned int flags;                     /* +0x0c */
    unsigned int tag;                       /* +0x0e */
    void far *quarry;                       /* +0x10 */
    struct fountain_stats far *stats;       /* +0x14 */
    void far *pack;                         /* +0x18: pack chain */
    struct fountain_part far *hands;        /* +0x1c: equipment-slot pointers */
    void far *pending_cast;                 /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                       /* +0x24: banked turn credit */
    unsigned char variant;                  /* +0x26: 5/0x0b/0x0d/0x13 may pick locks */
    unsigned char kind_index;               /* +0x27 */
    unsigned char level;                    /* +0x28 */
    unsigned char armour;                   /* +0x29 */
    unsigned char shield;                   /* +0x2a */
    unsigned char row;                      /* +0x2b */
    unsigned char column;                   /* +0x2c */
    unsigned char state_flags;              /* +0x2d: 0x80 no longer there */
};

/* Item record for the object being opened. */
struct fountain_object {
    struct fountain_object far *next;   /* +0x00 */
    struct fountain_object far *previous; /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10 */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
    void far *effects;                  /* +0x14: the object's effect chain */
};

/* One screen cell: glyph plus change/seen flag bits. */
struct fountain_map_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1: changed, redraw picks it up */
};

struct fountain_map_row {
    struct fountain_map_cell cells[50];
};

extern unsigned char nd003a;
extern char far shared_message_buffer[];
/* +0x143: the hero far pointer (0x4_06B3). */
#define fountain_hero \
    (*(struct fountain_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
/* +0x13b: the screen cell grid. */
#define fountain_display \
    (*(struct fountain_map_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 315U))
#define fountain_definitions \
    ((struct fountain_definition far * far *) \
         (&nd003a + 16765U))
/* The key/picklock kind entry (nd003a+16226): an item unlocks when its
   own kind entry is this one. */
#define fountain_required_definition \
    (*(struct fountain_definition far *)(&nd003a + 16226U))
#define fountain_message_buffer shared_message_buffer

extern int play_sound_effect(int effect);
extern void far *find_record_by_kind(void far *records, int kind);
extern int write_message_line(char far *message);
extern int any_effect_handles(void far *records, int kind, void far *owner);
extern int total_actor_effect(void far *actor, int kind, int value);
extern int random_below(int upper);
extern int detach_and_free_object_run(void far *owner, void far *record);
extern void far *prepend_contents_record(void far *owner, int kind, int strength, int magnitude, int tag, int handler);
extern int strcpy(char far *destination, char far *source);
extern char far *format_item_display_name(void far *item);
extern int strcat(char far *destination, char far *source);
extern int pace_after_effects(void far *actor);

#ifdef QMAJIK_NATIVE_DATA_C172
#define fountain_missing_record ((char near *)&nd006 + 699)
#define fountain_duplicate_record ((char near *)&nd006 + 703)
#define fountain_unexpected_record ((char near *)&nd006 + 717)
#define fountain_state_zero ((char near *)&nd006 + 730)
#define fountain_state_four ((char near *)&nd006 + 794)
#define fountain_success ((char near *)&nd006 + 759)
#define fountain_failure ((char near *)&nd006 + 774)
#define fountain_wrong_actor ((char near *)&nd006 + 828)
#define fountain_player_message ((char near *)&nd006 + 864)
#else
char fountain_missing_record[] = "od1";
char fountain_duplicate_record[] = "operate what?";
char fountain_unexpected_record[] = "it is locked";
char fountain_state_zero[] = "you use the key in your hand";
char fountain_state_four[] = "you use the picklock in your hand";
char fountain_success[] = "you unlock it!";
char fountain_failure[] = "it will not unlock!";
char fountain_wrong_actor[] = "not being a Thief, you have no luck";
char fountain_player_message[1] = {0};
#endif

/* Open an adjacent closed object (the function name survives from an
   early misreading; the strings are the operate/unlock set). A hidden
   object (kind 0x55) only earns "operate what?". A lock (kind 0x57)
   wants the key kind in either hand: variant 0 is the key, variant 4
   the picklock -- the picklock is class-limited (variants 5, 0x0b,
   0x0d, 0x13) -- and dexterity (tag 0x41e) plus the item's level must
   beat d100. Success removes the lock; opening swaps the closed marker
   (kind 0x54) for an open one (0x53), drops any companion 0x91 record
   and flags the square for redraw. */
int open_locked_object(struct fountain_actor far *actor,
                           struct fountain_object far *object)
{
    void far *record;
    void far *other;
    struct fountain_part far *part;

    play_sound_effect(0);
    record = find_record_by_kind(object->effects, 0x54);
    if (record == 0) {
        write_message_line(fountain_missing_record);
        goto finish;
    }

    other = find_record_by_kind(object->effects, 0x55);
    if (other != 0) {
        write_message_line(fountain_duplicate_record);
        goto finish;
    }

    any_effect_handles(object->effects, 0x45f, actor);
    if ((actor->state_flags & 0x80) != 0)
        return 1;

    other = find_record_by_kind(object->effects, 0x57);
    if (other != 0) {
        write_message_line(fountain_unexpected_record);

        part = actor->hands->left_hand;
        if (part != 0) {
            if (fountain_definitions[part->item_class] + part->kind !=
                    &fountain_required_definition ||
                part->variant != 0)
                part = 0;
        }
        if (part == 0) {
            part = actor->hands->right_hand;
            if (part != 0) {
                if (fountain_definitions[part->item_class] + part->kind !=
                        &fountain_required_definition ||
                    part->variant != 0)
                    part = 0;
            }
        }
        if (part != 0) {
            write_message_line(fountain_state_zero);
            goto calculate;
        }

        part = actor->hands->left_hand;
        if (part != 0) {
            if (fountain_definitions[part->item_class] + part->kind !=
                    &fountain_required_definition ||
                part->variant != 4)
                part = 0;
        }
        if (part == 0) {
            part = actor->hands->right_hand;
            if (part != 0) {
                if (fountain_definitions[part->item_class] + part->kind !=
                        &fountain_required_definition ||
                    part->variant != 4)
                    part = 0;
            }
        }
        if (part == 0)
            goto finish;

        write_message_line(fountain_state_four);
special:
        if (actor->variant == 0x0b || actor->variant == 0x0d ||
            actor->variant == 0x13 || actor->variant == 5) {
calculate:
            if (total_actor_effect(
                    actor, 0x41e, actor->stats->dexterity) +
                    part->level > random_below(100)) {
                play_sound_effect(9);
                write_message_line(fountain_success);
                detach_and_free_object_run(object, other);
                goto apply;
            }
            play_sound_effect(1);
            write_message_line(fountain_failure);
        } else {
            write_message_line(fountain_wrong_actor);
        }
        goto finish;
    }

apply:
    if (fountain_hero == actor) {
        strcpy(fountain_message_buffer,
                           fountain_player_message);
        strcat(fountain_message_buffer,
                             format_item_display_name(object));
        write_message_line(fountain_message_buffer);
    }
    detach_and_free_object_run(object, record);
    record = prepend_contents_record(object, 0x53, 0, 1, 0, 0);
    other = find_record_by_kind(object->effects, 0x91);
    if (other != 0)
        detach_and_free_object_run(object, other);
    fountain_display[object->row].cells[object->column].flags |= 1;

finish:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef fountain_message_buffer
#undef fountain_required_definition
#undef fountain_definitions
#undef fountain_display
#undef fountain_hero
