#include "gstate.h"
/* Definition-driven actor effect removal recovered from MAJIK.EXE. */

/* Effect record already sitting on the actor. */
struct applied_effect {
    struct applied_effect far *next;      /* +0x00 chain link */
    struct applied_effect far *linked;    /* +0x04 backward link; grouped records (flag 1) walk it */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags; bit 0 groups it with its neighbour */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Creature record (49 bytes, see recomp/NAMING.md). */
struct effect_actor {
    struct effect_actor far *next;        /* +0x00 chain link */
    struct effect_actor far *previous;    /* +0x04 backward link */
    struct applied_effect far *effects;   /* +0x08 the creature's effect chain */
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
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d 0x80 = no longer there */
    unsigned char glyph;                  /* +0x2e display code */
    unsigned char temperament;            /* +0x2f chase-ladder rank */
    unsigned char modes;                  /* +0x30 second flags byte */
};

/* Item record naming the square being acted on. */
struct effect_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d the square it lies on */
    unsigned char column;                 /* +0x0e */
};

/* The triggering effect record; its kind word indexes the definitions. */
struct effect_action {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low 15 bits index the definitions */
    unsigned int handler;                 /* +0x0a handler table index */
    int flags;                            /* +0x0c attach flags; 0x80 marks a freed record */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Master variant table entry (33 bytes, table at image 0x4CA50). */
struct effect_definition {
    char before_glyph[4];                 /* +0x00 leading bytes, unread here */
    unsigned char glyph;                  /* +0x04 display glyph */
    char far *name;                       /* +0x05 the definition's name */
    unsigned int flags;                   /* +0x09 behaviour flags */
    unsigned int strength;                /* +0x0b */
    unsigned int handler;                 /* +0x0d handler number */
    unsigned int map_object_handler;      /* +0x0f run while lying on the map */
    unsigned int actor_handler;           /* +0x11 run while on a creature */
    unsigned int direct_handler;          /* +0x13 always run */
    int effect_kind;                      /* +0x15 effect kind it created */
    unsigned char actor_flag_mask;        /* +0x17 state/mode bits its expiry clears */
    char clear_mask_high;                 /* +0x18 high byte of the clear mask */
    int duration_scale;                   /* +0x19 */
    char far *description;                /* +0x1b condition text */
    unsigned int record_handler;          /* +0x1f handler stored into created records */
};

/* Grid entry (8 bytes per map square). */
struct effect_map_cell {
    unsigned int object_group;            /* +0x00 floor-list table index */
    unsigned int actor_group;             /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

typedef struct effect_map_cell effect_map_row[50];

struct effect_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct effect_display_cell effect_display_row[50];

/* Game-state block view (DGROUP, flat 0x40570). */
struct effect_shared_state {
    char before_map[0x108];               /* view metrics, tables, pointers — unread here */
    effect_map_row far *map;              /* +0x108 the grid pointer */
    char before_display[0x2f];            /* images, view corners, clock, acting creature */
    effect_display_row far *display;      /* +0x13b screen/terrain grid pointer */
    struct effect_actor far *actors;      /* +0x13f head of the creature list */
    struct effect_actor far *hero;        /* +0x143 the hero pointer */
};

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
#define effect_shared \
    (*(struct effect_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define effect_actor_groups \
    (*(struct effect_actor far * far * far *)(&floor_list_table + 4U))
#define effect_definitions \
    ((struct effect_definition far *)(&master_variant_table_end - 4257U))
extern int effect_random(int limit);

#ifndef effect_no_longer
char effect_no_longer[] = "you are no longer as ";
#endif
#ifndef effect_message_buffer
char effect_message_buffer[536];
#endif

/* Unwind an applied definition from the creature standing on the
   source's square: countdown definitions (flag 2) pay the amount off
   and report the fading condition; exact-match effects are removed
   along with their flagged group.  Once no record of the kind remains,
   flag 0x4000 definitions repair the state byte and flag 0x8000 ones
   the mode byte through the actor flag mask. */
int apply_actor_effect(struct effect_source far *source,
                       struct effect_action far *action)
{
    struct applied_effect far *effect;
    struct effect_actor far *actor;
    struct effect_actor far *cursor;
    register unsigned int definition;
    register int amount;

    if (action->flags == 0x80)
        return 1;

    actor = effect_actor_groups[
        effect_shared.map[source->row][source->column].actor_group];
    if (actor == 0)
        return 1;
    if ((actor->state_flags & 0x80) != 0)
        return 1;

    definition = action->definition & 0x7fff;
    amount = action->amount;
    amount = (effect_definitions[definition].flags & 0x40) != 0
                 ? amount / 10 + 1
                 : amount;
    amount = (effect_definitions[definition].flags & 0x20) != 0
                 ? amount << 2
                 : amount;
    amount = (effect_definitions[definition].flags & 0x80) != 0
                 ? amount * -1
                 : amount;

    if ((effect_definitions[definition].flags & 0x200) != 0) {
        cursor = effect_shared.actors;
        while (cursor != 0) {
            effect_shared.display[cursor->row][cursor->column].flags |= 1;
            cursor = cursor->next;
        }
    }
    if ((effect_definitions[definition].flags & 0x400) != 0)
        mark_terrain_grid();

    effect = find_record_by_kind(
        actor->effects, effect_definitions[definition].effect_kind);
    while (effect != 0) {
        if ((effect_definitions[definition].flags & 2) != 0) {
            effect->amount -= amount;
            if (effect->amount == 0)
                goto remove_effect;
            if (effect_shared.hero == actor) {
                strcpy(shared_message_buffer, effect_no_longer);
                strcat(shared_message_buffer,
                       effect_definitions[definition].description);
                write_message_line(shared_message_buffer);
            }
            goto repair_actor_flags;
        }

        if (effect->amount == amount) {
            while (effect->linked != 0 &&
                   (effect->linked->flags & 1) != 0)
                effect = effect->linked;
remove_effect:
            detach_and_free_effect(actor, effect);
            goto repair_actor_flags;
        }
        effect = find_record_by_kind(
            effect->next, effect_definitions[definition].effect_kind);
    }
    return 0;

repair_actor_flags:
    if ((effect_definitions[definition].flags & 0x4000) != 0 &&
        find_record_by_kind(
            actor->effects,
            effect_definitions[definition].effect_kind) == 0)
        actor->state_flags &=
            ~effect_definitions[definition].actor_flag_mask;

    if ((effect_definitions[definition].flags & 0x8000) != 0 &&
        find_record_by_kind(
            actor->effects,
            effect_definitions[definition].effect_kind) == 0)
        actor->modes &=
            ~effect_definitions[definition].actor_flag_mask;
    return 0;
}


#undef effect_definitions
#undef effect_actor_groups
#undef effect_shared
