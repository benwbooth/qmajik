#include "gstate.h"
/* Escalating actor-wound handling recovered from MAJIK.EXE. */

struct wound_stats {
    char unused_00[7];
    unsigned char resistance;
    char unused_08[8];
    int health;
};

struct wound_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[8];
    struct wound_stats far *stats;
    char unused_18[0x0c];
    int accumulated;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct wound_source {
    char unused_00[0x12];
    int amount;
};

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define current_actor \
    (*(struct wound_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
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

#ifdef QMAJIK_C284_TRANSLATION_UNIT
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

int apply_escalating_wound(struct wound_actor far *actor,
                           struct wound_source far *source)
{
    if (current_actor == actor) {
        write_message_line(wound_start_message);
        play_sound_effect(11);
    }

    switch (source->amount / 3) {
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

        actor->accumulated += actor_minimum_value(actor) / 2 + 1;
        if (random_below(100) >
            total_actor_effect(actor, 0x41e,
                               actor->stats->resistance) * 2) {
            if (current_actor == actor) {
                write_message_line(wound_two_player_message);
            } else if (path_reaches_coordinate(current_actor, actor->row,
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
        } else if (path_reaches_coordinate(current_actor, actor->row,
                                           actor->column) != 0) {
            strcpy(wound_message_buffer,
                   (char far *)wound_subject_prefix);
            strcat(wound_message_buffer, describe_related_owner(actor));
            strcat(wound_message_buffer, wound_large_observer_message);
            write_message_line(wound_message_buffer);
        }

        actor->accumulated += actor_minimum_value(actor);
        if (find_record_by_key_8(actor->records, 0x5d) == 0) {
            actor->stats->health -= source->amount / 3 + 1;
            if (actor->stats->health < 0) {
                if (current_actor == actor) {
                    write_message_line(wound_death_player_message);
                } else if (path_reaches_coordinate(current_actor, actor->row,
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

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#undef wound_message_buffer
#undef current_actor
#endif
