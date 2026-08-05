#include "gstate.h"
/* Escalating pool-immersion wound handling recovered from MAJIK.EXE. */

/* Stats-block view (catalog section 4). */
struct wound_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];     /* +0x00: working copies of the six base stats */
    unsigned char first_base_stat;  /* +0x06: stats_base[0], unread here */
    unsigned char resistance;       /* +0x07: stats_base[1]; the slip roll (tag 0x41e) */
    unsigned char stats_base_tail[4];/* +0x08: stats_base[2..5], unread here */
    unsigned char to_hit;           /* +0x0c: seventh stat (to-hit in combat) */
    unsigned char damage;           /* +0x0d: eighth stat (damage in combat) */
    int maximum_health;             /* +0x0e: maximum of the hit-point pair */
    int health;                     /* +0x10: current hit points; drowning drains it */
};

/* Partial view of a creature record (catalog section 3). */
struct wound_actor {
    struct wound_actor far *next;   /* +0x00: pool-record chain */
    struct wound_actor far *previous;/* +0x04 */
    void far *effects;              /* +0x08: effect chain; kind 0x5d = breathes liquids */
    void far *owner;                /* +0x0c: the creature it serves, when recruited */
    void far *quarry;               /* +0x10: what it has fixed on */
    struct wound_stats far *stats;  /* +0x14: the 28-byte stats block */
    void far *inventory;            /* +0x18: carried-item list */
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

/* Pool-record view of the pool field: only its magnitude - the depth -
   is read (catalog section 1). */
struct wound_source {
    struct wound_source far *next;      /* +0x00 */
    struct wound_source far *previous;  /* +0x04 */
    int kind;                           /* +0x08 */
    int handler;                        /* +0x0a */
    int flags;                          /* +0x0c */
    int tag;                            /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: pool depth; thirds pick the message tier */
};

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
/* +0x143 is the hero pointer (0x4_06B3, catalog section 11). */
#define current_actor \
    (*(struct wound_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define wound_message_buffer ((char far *)shared_message_buffer)
#else
extern struct wound_actor far * far current_actor;
extern char far wound_message_buffer[];
#endif
extern int write_message_line();
extern int play_sound_effect();
extern int random_below(int upper);
extern int strcat();
extern int strcpy();
extern void destroy_actor(struct wound_actor far *actor);

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#define wound_subject_prefix ((char near *)293)
#else
char wound_subject_prefix[] = "the ";
#endif
char wound_start_message[] = "you are in a pool!";
char wound_zero_message[] = "your feet get wet";
char wound_one_message[] = "your knees get wet";
char wound_two_message[] = "you wade through the pool";
char wound_two_player_message[] = "your feet slip out from under you!";
char wound_two_observer_message[] = " slips from sight in the pool";
char wound_large_player_message[] = "you are completely immersed, you try to breathe!";
char wound_large_observer_message[] = " is completely immersed";
char wound_death_player_message[] = "you drown!";
char wound_death_observer_message[] = " drowns!";
char wound_blocked_player_message[] = "fortunately you can breathe liquids!";

/* Standing in a pool: the depth in thirds picks the tier - wet feet,
   wet knees, wading (with a slip roll against stats_base[1], tag
   0x41e, that costs extra time), or full immersion.  Immersion drains
   hit points unless a kind-0x5d effect lets the actor breathe liquids,
   and going below zero drowns it.  Observer messages are shown when
   the hero has a straight path to the victim. */
int apply_pool_immersion(struct wound_actor far *actor,
                           struct wound_source far *source)
{
    if (current_actor == actor) {
        write_message_line(wound_start_message);
        play_sound_effect(QMAJIK_SOUND_HISS_TIMED);
    }

    switch (source->magnitude / 3) {
    case 0:
        if (current_actor == actor)
            write_message_line(wound_zero_message);
        break;

    case 1:
        if (current_actor == actor)
            write_message_line(wound_one_message);
        break;

    case 2:
        if (current_actor == actor)
            write_message_line(wound_two_message);

        actor->stored_moves += pace_after_effects(actor) / 2 + 1;
        if (random_below(100) >
            total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                               actor->stats->resistance) * 2) {
            if (current_actor == actor) {
                write_message_line(wound_two_player_message);
            } else if (can_see_coordinate(current_actor, actor->row,
                                               actor->column) != 0) {
                strcpy(wound_message_buffer,
                       (char far *)wound_subject_prefix);
                strcat(wound_message_buffer,
                       describe_related_owner(actor));
                strcat(wound_message_buffer,
                       wound_two_observer_message);
                write_message_line(wound_message_buffer);
            }
        }
        break;

    default:
        if (current_actor == actor) {
            write_message_line(wound_large_player_message);
        } else if (can_see_coordinate(current_actor, actor->row,
                                           actor->column) != 0) {
            strcpy(wound_message_buffer,
                   (char far *)wound_subject_prefix);
            strcat(wound_message_buffer, describe_related_owner(actor));
            strcat(wound_message_buffer, wound_large_observer_message);
            write_message_line(wound_message_buffer);
        }

        actor->stored_moves += pace_after_effects(actor);
        if (find_record_by_kind(actor->effects, 0x5d) == 0) {
            actor->stats->health -= source->magnitude / 3 + 1;
            if (actor->stats->health < 0) {
                if (current_actor == actor) {
                    write_message_line(wound_death_player_message);
                } else if (can_see_coordinate(current_actor, actor->row,
                                                   actor->column) != 0) {
                    strcpy(wound_message_buffer,
                           (char far *)wound_subject_prefix);
                    strcat(wound_message_buffer,
                           describe_related_owner(actor));
                    strcat(wound_message_buffer,
                           wound_death_observer_message);
                    write_message_line(wound_message_buffer);
                }
                destroy_actor(actor);
                return 1;
            }
        } else if (current_actor == actor) {
            write_message_line(wound_blocked_player_message);
        }
        break;
    }
    return 0;
}

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#undef wound_message_buffer
#undef current_actor
#endif
