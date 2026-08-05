#include "gstate.h"
/* Actor theft resolution recovered from MAJIK.EXE. */

/* Stats-block view (catalog section 4). */
struct theft_statistics {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];     /* +0x00: working copies of the six base stats */
    unsigned char first_base_stat;  /* +0x06: stats_base[0], unread here */
    unsigned char perception;       /* +0x07: stats_base[1]; feels the tug (tag 0x41e) */
};

/* Partial view of a creature record (catalog section 3). */
struct theft_actor {
    struct theft_actor far *next;   /* +0x00: pool-record chain */
    struct theft_actor far *previous;/* +0x04 */
    void far *effects;              /* +0x08: the creature's effect chain */
    void far *owner;                /* +0x0c: the creature it serves, when recruited */
    void far *quarry;               /* +0x10: what it has fixed on */
    struct theft_statistics far *statistics; /* +0x14: the 28-byte stats block */
    void far *inventory;            /* +0x18: carried items; the head is what gets stolen */
    void far *slots;                /* +0x1c: sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];          /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;               /* +0x24: banked turn credit */
    unsigned char variant;          /* +0x26: variant template index */
    unsigned char kind_index;       /* +0x27: creature-kind index */
    unsigned char level;            /* +0x28 */
    unsigned char armour;           /* +0x29 */
    unsigned char shield;           /* +0x2a */
    unsigned char row;              /* +0x2b: the square it stands on */
    unsigned char column;           /* +0x2c */
};

/* Game-state view (catalog section 11). */
struct theft_shared_state {
    char game_state_head[QMAJIK_ACTIVE_ACTOR_OFFSET];
    struct theft_actor far *thief;  /* +0x135: the acting creature - here, the thief */
    int message_line;               /* +0x139: which message line is next (0x4_06A9) */
    void far *screen_grid;          /* +0x13b: glyph/attribute grid pointer (0x4_06AB) */
    void far *creature_list;        /* +0x13f: live-creature chain head (0x4_06AF) */
    struct theft_actor far *hero;   /* +0x143: the hero pointer (0x4_06B3) */
};

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#define theft_shared \
    (*(struct theft_shared_state far *)QMAJIK_GAME_DATA_BASE)
/* This call ABI carries the shared DGROUP buffer as a near offset. */
extern char far shared_message_buffer[];
#define theft_message_buffer shared_message_buffer
#else
extern struct theft_shared_state theft_shared;
extern char far theft_message_buffer[];
#endif
extern int random_below(int upper);
extern int resolve_actor_attack();
extern char far *format_item_display_name();
extern void detach_actor_from_cell();
extern void place_cell_payload();

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#define theft_actor_prefix ((char near *)293)
#else
char theft_message_buffer[157];
#endif
char theft_tug_message[] = "you feel a tug on your pack!";
char theft_attempt_message[] = "you attempt to steal!";
char theft_success_prefix[] = "you steal a";
#ifndef QMAJIK_NAVIGATION_TRANSLATION_UNIT
char theft_actor_prefix[] = "the ";
#endif
char theft_disappears_suffix[] = " disappears!!!";

/* Resolve the acting thief's pickpocket attempt on the victim.  A roll
   against the victim's perception (tag 0x41e) lets the victim feel the
   tug (or announces the hero's own attempt).  A successful attack roll
   moves the head of the victim's inventory into the thief's pack; a
   monster thief then vanishes - detached from its square and replaced
   elsewhere - with a message when the robbed hero can still reach it.
   The thief pays a full action either way. */
int resolve_actor_theft(struct theft_actor far *victim)
{
    void far *item;

    if (random_below(100) <
        total_actor_effect(victim, QMAJIK_TAG_DEXTERITY,
                           victim->statistics->perception)) {
        if (theft_shared.hero == victim)
            write_message_line(theft_tug_message);
        else if (theft_shared.thief == theft_shared.hero)
            write_message_line(theft_attempt_message);
    }

    if (resolve_actor_attack(theft_shared.thief, victim) != 0) {
        if ((item = victim->inventory) != 0) {
            unlink_actor_node(victim, item);
            insert_inventory_chain(theft_shared.thief, item);

            if (theft_shared.thief == theft_shared.hero) {
                strcpy(theft_message_buffer, theft_success_prefix);
                strcat(theft_message_buffer,
                       format_item_display_name(item));
                write_message_line(theft_message_buffer);
            }

            if (can_see_coordinate(victim,
                                        theft_shared.thief->row,
                                        theft_shared.thief->column) != 0 &&
                theft_shared.hero == victim) {
                play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
                strcpy(theft_message_buffer,
                       (char far *)theft_actor_prefix);
                strcat(theft_message_buffer,
                       describe_related_owner(theft_shared.thief));
                strcat(theft_message_buffer,
                       theft_disappears_suffix);
                write_message_line(theft_message_buffer);
            }

            if (theft_shared.thief != theft_shared.hero) {
                detach_actor_from_cell(theft_shared.thief);
                place_cell_payload(0, 0, theft_shared.thief);
            }
        }
    }

    theft_shared.thief->stored_moves +=
        pace_after_effects(theft_shared.thief);
    return 1;
}

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#undef theft_message_buffer
#undef theft_shared
#endif
