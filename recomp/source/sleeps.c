#include "gstate.h"
/* Nightfall/morning sleep transition pass recovered from MAJIK.EXE. */

/* Creature-record view (recomp/NAMING.md); the calendar's day/night
   passes below only touch the quarry, kind and state fields. */
struct actor_record {
    struct actor_record far *next;      /* +0x00 chain link */
    char before_quarry[0x0c];           /* +0x04 backward link, effects, owner */
    void far *quarry;                   /* +0x10 what it has fixed on */
    char before_kind_index[0x13];       /* +0x14 stats through variant — unread here */
    unsigned char kind_index;           /* +0x27 creature-kind index; kind 5 is nocturnal */
    char before_row[3];                 /* +0x28 level, armour, shield */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d bit 2 = asleep */
};

/* Game-state block view: the creature list and the hero. */
struct shared_actor_state_record {
    char before_creatures[0x13f];       /* the game-state block head — unread here */
    struct actor_record far *creatures; /* +0x13f head of the creature list */
    struct actor_record far *hero;      /* +0x143 the hero pointer */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record *)QMAJIK_GAME_DATA_BASE)
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern char far *describe_related_owner();
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern int sprintf();
extern int write_message_line();
extern void select_record_mode();

static char opens_eyes_format[] = "the %s opens his eyes!";
static char falls_asleep_format[] = "the %s falls asleep!";

/* Nightfall: every sleeping kind-5 creature wakes, fixes its quarry
   on the hero and goes to mode 1 (hunting); announced when the hero
   can see it. */
int wake_matching_actors(void)
{
    struct actor_record far *actor;

    actor = shared_actor_state.creatures;
    while (actor != 0) {
        if (actor->kind_index == 5) {
            if (shared_actor_state.hero != actor) {
                if ((actor->state_flags & 2) != 0) {
                    if (find_visible_actor(
                            shared_actor_state.hero->row,
                            shared_actor_state.hero->column,
                            actor->row, actor->column) != 0) {
                        sprintf(message_buffer, opens_eyes_format,
                                describe_related_owner(actor));
                        write_message_line(message_buffer);
                    }
                    actor->quarry = shared_actor_state.hero;
                    select_record_mode(actor, 1);
                }
            }
        }
        actor = actor->next;
    }
    return 0;
}

/* Morning: every kind-5 creature drops its quarry and goes to mode 2
   (asleep); announced when the hero can see it. */
int put_matching_actors_to_sleep(void)
{
    struct actor_record far *actor;

    actor = shared_actor_state.creatures;
    while (actor != 0) {
        if (actor->kind_index == 5) {
            if (shared_actor_state.hero != actor) {
                if (find_visible_actor(
                        shared_actor_state.hero->row,
                        shared_actor_state.hero->column,
                        actor->row, actor->column) != 0) {
                    sprintf(message_buffer, falls_asleep_format,
                            describe_related_owner(actor));
                    write_message_line(message_buffer);
                }
                actor->quarry = 0;
                select_record_mode(actor, 2);
            }
        }
        actor = actor->next;
    }
    return 0;
}
