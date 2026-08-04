#include "gstate.h"
/* Definition-driven actor-effect application recovered from MAJIK.EXE. */

/* Effect record already sitting on the actor. */
struct apply_record {
    struct apply_record far *next;        /* +0x00 chain link */
    struct apply_record far *previous;    /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low 15 bits index the definitions */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags; bit 0 groups it with the next record */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Creature record (49 bytes, see recomp/NAMING.md). */
struct apply_actor {
    struct apply_actor far *next;         /* +0x00 chain link */
    struct apply_actor far *previous;     /* +0x04 backward link */
    struct apply_record far *records;     /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 the 28-byte stats block */
    void far *inventory;                  /* +0x18 carried-item list */
    void far *slots;                      /* +0x1c equipment-slot pointers */
    char before_stored_moves[4];          /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                     /* +0x24 banked turn credit */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d 0x80 = no longer there */
    unsigned char glyph;                  /* +0x2e display code */
    unsigned char temperament;            /* +0x2f chase-ladder rank */
    unsigned char modes;                  /* +0x30 second flags byte */
};

/* The incoming effect record being applied. */
struct apply_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low 15 bits index the definitions */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags; 0x80 marks a freed record */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Master variant table entry (33 bytes, table at image 0x4CA50). */
struct apply_definition {
    char before_glyph[4];                 /* +0x00 leading bytes, unread here */
    unsigned char glyph;                  /* +0x04 display glyph */
    char far *name;                       /* +0x05 the definition's name */
    unsigned int flags;                   /* +0x09 behaviour flags (0x4000 sets state bits, 0x8000 mode bits) */
    int strength;                         /* +0x0b strength stored into created records */
    unsigned int handler;                 /* +0x0d handler number */
    int map_object_handler;               /* +0x0f run while lying on the map */
    int actor_handler;                    /* +0x11 run while on a creature */
    int direct_handler;                   /* +0x13 always run */
    int record_kind;                      /* +0x15 effect kind it creates */
    int record_tag;                       /* +0x17 tag for created records; doubles as the flag mask */
    int duration_scale;                   /* +0x19 event delay per point of amount */
    char far *message;                    /* +0x1b condition text ("you are ...") */
    int record_handler;                   /* +0x1f handler stored into created records */
};

struct apply_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct apply_display_cell apply_display_row[50];

extern unsigned char master_variant_table_end;
#define apply_definitions \
    ((struct apply_definition far *)(&master_variant_table_end - 4257U))
#define apply_display_map \
    (*(apply_display_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
#define apply_actor_head \
    (*(struct apply_actor far * far *)(QMAJIK_GAME_DATA_BASE + 319U))
#define hero \
    (*(struct apply_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#ifndef apply_message_buffer
extern char far shared_message_buffer[];
#define apply_message_buffer shared_message_buffer
#endif

#ifndef apply_observer_prefix
char apply_observer_prefix[] = "the ";
#endif
char apply_player_prefix[] = "you are ";
char apply_observer_suffix[] = " is ";

/* Apply an effect definition to a creature: stack the amount onto an
   existing record of the same kind, or create a fresh one (with a
   kind-0x49 companion carrying the definition index) — flag-style
   definitions (0x4000/0x8000) set state or mode bits instead of a
   magnitude.  Unless suppressed (bit 8), an expiry event is scheduled
   at duration_scale * amount ticks (0xae repeats, 0x8e removes), and
   the condition text is reported to whoever can see it. */
int apply_definition_effect(struct apply_actor far *actor,
                            struct apply_source far *source)
{
    struct apply_actor far *cursor;
    struct apply_record far *record;
    struct apply_record far *secondary;
    int record_strength;
    int tag_value;
    register unsigned int definition;
    register int amount;

    if ((actor->state_flags & 0x80) != 0 || source->flags == 0x80)
        return 1;

    definition = source->definition & 0x7fff;
    record = 0;

    if ((apply_definitions[definition].flags & 0x1000) != 0) {
        record = find_record_by_kind(
            actor->records, apply_definitions[definition].record_kind);
        if (record != 0)
            return 0;
    }

    if ((apply_definitions[definition].flags & 0x200) != 0) {
        cursor = apply_actor_head;
        while (cursor != 0) {
            apply_display_map[cursor->row][cursor->column].flags |= 1;
            cursor = cursor->next;
        }
    }

    if ((apply_definitions[definition].flags & 2) != 0)
        record = find_record_by_kind(
            actor->records, apply_definitions[definition].record_kind);

    amount = source->amount;
    amount = (apply_definitions[definition].flags & 0x40) != 0
                 ? amount / 10 + 1
                 : amount;
    amount = (apply_definitions[definition].flags & 0x20) != 0
                 ? amount * 4
                 : amount;
    amount = (apply_definitions[definition].flags & 0x80) != 0
                 ? amount * -1
                 : amount;

    if (record != 0) {
        record->amount += amount;
    } else {
        if ((apply_definitions[definition].flags & 0x4000) != 0) {
            actor->state_flags |= apply_definitions[definition].record_tag;
            tag_value = 0;
        } else if ((apply_definitions[definition].flags & 0x8000) != 0) {
            actor->modes |= apply_definitions[definition].record_tag;
            tag_value = 0;
        } else {
            tag_value = apply_definitions[definition].record_tag;
        }

        record_strength =
            (apply_definitions[definition].flags & 0x100) == 0
                ? apply_definitions[definition].strength
                : 0;

        record = prepend_effect_record(
            actor, apply_definitions[definition].record_kind,
            record_strength, amount, tag_value,
            apply_definitions[definition].record_handler);
        secondary = make_record(0x49, 0, definition, 0, 0);
        insert_node_after(record, secondary);
        record->flags |= 1;
    }

    if ((source->flags & 8) == 0 &&
        (apply_definitions[definition].flags & 8) == 0) {
        if ((apply_definitions[definition].flags & 2) != 0) {
            create_event_record(
                0, actor, 0, 0, record,
                apply_definitions[definition].duration_scale *
                    source->amount,
                0xae, amount);
        } else {
            create_event_record(
                0, actor, 0, 0, record,
                apply_definitions[definition].duration_scale *
                    source->amount,
                0x8e, 0);
        }
    }

    if (hero == actor) {
        if (apply_definitions[definition].message != 0) {
            strcpy(apply_message_buffer, apply_player_prefix);
            strcat(apply_message_buffer,
                   apply_definitions[definition].message);
            write_message_line(apply_message_buffer);
        }
    } else if (apply_definitions[definition].message != 0 &&
               find_visible_actor(
                   hero->row, hero->column,
                   actor->row, actor->column) != 0) {
        strcpy(apply_message_buffer, apply_observer_prefix);
        strcat(apply_message_buffer, describe_related_owner(actor));
        strcat(apply_message_buffer, apply_observer_suffix);
        strcat(apply_message_buffer,
               apply_definitions[definition].message);
        write_message_line(apply_message_buffer);
    }
    return 0;
}

#undef hero
#undef apply_actor_head
#undef apply_display_map
#undef apply_definitions
