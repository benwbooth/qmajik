#include "gstate.h"
/* Noise-driven waking and retargeting recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3). */
struct follow_actor {
    struct follow_actor far *next;      /* +0x00: pool-record chain */
    struct follow_actor far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's effect chain */
    struct follow_actor far *owner;     /* +0x0c: the creature it serves, when recruited */
    struct follow_actor far *quarry;    /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: the 28-byte stats block */
    void far *inventory;                /* +0x18: carried-item list */
    void far *slots;                    /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;              /* +0x20: cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: bit 2 = asleep/banked */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: bit 1 = never notices */
};

/* Grid entry, 8 bytes per map square (catalog section 9). */
struct follow_cell {
    unsigned int floor_list;    /* +0x00: indexes the floor lists (0x4_0ACA) */
    unsigned int creature;      /* +0x02: indexes the creature lists (0x4_0ACE) */
    unsigned int field_group;   /* +0x04: indexes the record lists (0x4_0AD2) */
    unsigned int terrain;       /* +0x06: the position's kind word */
};

typedef struct follow_cell follow_row[50];

/* Game-state view (catalog section 11). */
struct follow_shared_state {
    char game_state_head[0x108];
    follow_row far *map;                /* +0x108: grid pointer (0x4_0678) */
    char view_and_event_state[0x29];    /* +0x10c: view corner, clock, event queue ... */
    struct follow_actor far *acting_creature; /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next (0x4_06A9) */
    void far *screen_grid;              /* +0x13b: glyph/attribute grid pointer (0x4_06AB) */
    void far *creature_list;            /* +0x13f: live-creature chain head (0x4_06AF) */
    struct follow_actor far *hero;      /* +0x143: the hero pointer (0x4_06B3) */
};

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define follow_shared \
    (*(struct follow_shared_state far *)QMAJIK_GAME_DATA_BASE)
/* +8 is the record/field list table at 0x4_0AD2 (catalog section 9). */
#define follow_field_groups \
    (*(unsigned long far * far *)(&actor_detach_error + 8U))
#define follow_message_buffer ((char far *)shared_message_buffer)
#else
extern struct follow_shared_state follow_shared;
extern unsigned long far *follow_field_groups;
extern char far follow_message_buffer[];
#endif

static char active_follow_prefix[] = "you hear a ";
static char active_follow_suffix[] = " bellow!";
#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define actor_follow_prefix ((char near *)293)
#else
static char actor_follow_prefix[] = "the ";
#endif
static char actor_follow_suffix[] = " wakes up!!";

/* The acting creature's noise reaches this actor.  Only masterless
   acting creatures carry, 9 times in 20, and a kind-0x98 muffling
   field on the actor's square silences it.  The hero hears a bellow
   when he is the one it happens to; a sleeping actor (state bit 2)
   wakes, with "wakes up!!" if the hero can see it.  An awake actor
   that notices things (mode bit 1 clear) and is not already involved
   picks up the acting creature's quarry - or fixes on the hero when
   the hero made the noise.  The acting creature banks a third of its
   action cost for the disturbance. */
int update_actor_following(struct follow_actor far *actor)
{
    if (follow_shared.acting_creature->owner != 0 ||
        random_below(20) < 11)
        return 0;

    if (find_record_by_key_8(
            follow_field_groups[follow_shared.map[actor->row]
                [actor->column].field_group], 0x98) != 0)
        return 0;

    if (follow_shared.hero == actor &&
        follow_shared.acting_creature != follow_shared.hero) {
        play_sound_effect(0x10);
        strcpy(follow_message_buffer, active_follow_prefix);
        strcat(follow_message_buffer,
               describe_related_owner(follow_shared.acting_creature));
        strcat(follow_message_buffer, active_follow_suffix);
        write_message_line(follow_message_buffer);
    }

    if ((actor->state_flags & 2) != 0) {
        select_record_mode(actor, 1);
        if (find_visible_actor(follow_shared.hero->row,
                               follow_shared.hero->column,
                               actor->row, actor->column) != 0) {
            sprintf(follow_message_buffer,
                    (char far *)actor_follow_prefix);
            strcat(follow_message_buffer,
                   describe_related_owner(actor));
            strcat(follow_message_buffer, actor_follow_suffix);
            write_message_line(follow_message_buffer);
        }
        if (follow_shared.acting_creature == follow_shared.hero)
            return 1;
    }

    if ((actor->modes & 1) == 0 &&
        follow_shared.hero != actor &&
        actor->owner != follow_shared.hero &&
        follow_shared.acting_creature->quarry != actor) {
        if (follow_shared.acting_creature != follow_shared.hero)
            actor->quarry = follow_shared.acting_creature->quarry;
        else {
            actor->quarry = follow_shared.hero;
            return 1;
        }
    }

    if (follow_shared.acting_creature != follow_shared.hero)
        follow_shared.acting_creature->stored_moves +=
            actor_minimum_value(follow_shared.acting_creature) / 3 + 1;
    return 1;
}

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#undef follow_message_buffer
#undef follow_field_groups
#undef follow_shared
#endif
