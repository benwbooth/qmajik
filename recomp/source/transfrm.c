#include "gstate.h"
/* Probabilistic actor transformation recovered from MAJIK.EXE. */

struct transformation_stats {
    char unused_00[6];
    unsigned char strength;
    char unused_07[5];
    unsigned char endurance;
    unsigned char agility;
    char unused_0e[0x0b];
    unsigned char speed;
};

struct transformation_actor {
    struct transformation_actor far *next;
    char unused_04[4];
    void far *records;
    char unused_0c[4];
    struct transformation_actor far *controller;
    struct transformation_stats far *stats;
    char unused_18[0x0f];
    unsigned char state;
    char unused_28[3];
    unsigned char row;
    unsigned char column;
    char unused_2d;
    unsigned char appearance;
};

struct transformation_record {
    char unused_00[0x12];
    int amount;
};

struct transformation_shared_state {
    char unused_0000[0x120];
    int transformation_chance;
    char unused_0122[0x1d];
    struct transformation_actor far *actor_head;
    struct transformation_actor far *current_actor;
};

#define shared_transformation_state \
    (*(struct transformation_shared_state *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define transformation_message_buffer shared_message_buffer
extern void far *find_record_by_key_8(void far *records, int kind);
extern int random_below(int limit);
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern char far *describe_related_owner();
extern int sprintf();
extern int write_message_line();
extern void create_at_head_8();
extern void select_record_mode();

char transformation_format[] =
    "the %s gets hairier, faster and stronger!";

int transform_random_actors(void)
{
    struct transformation_actor far *actor;
    struct transformation_record far *record;

    if (shared_transformation_state.transformation_chance >= 10) {
        actor = shared_transformation_state.actor_head;
        while (actor != 0) {
            if (((record = (struct transformation_record far *)
                     find_record_by_key_8(actor->records, 0x1c))
                     == 0 || record->amount != 0x1b) &&
                (actor->state == 0 || actor->state == 2 ||
                 actor->state == 13 || actor->state == 14) &&
                shared_transformation_state.current_actor != actor &&
                random_below(100) <=
                    shared_transformation_state.transformation_chance) {
                if (find_visible_actor(
                        shared_transformation_state.current_actor->row,
                        shared_transformation_state.current_actor->column,
                        actor->row, actor->column) != 0L) {
                    sprintf(
                        transformation_message_buffer,
                        transformation_format,
                        describe_related_owner(actor));
                    write_message_line(
                        transformation_message_buffer);
                }

                actor->appearance = 0x61;
                create_at_head_8(actor, 0x1c, 0, 0x1b, 0, 0);
                create_at_head_8(actor, 0x9c, 0, 1, 0, 0);
                actor->stats->speed = actor->stats->speed / 3 + 1;
                actor->stats->agility = actor->stats->agility << 1;
                actor->stats->strength = actor->stats->strength << 1;
                actor->stats->endurance = actor->stats->endurance << 1;
                actor->controller =
                    shared_transformation_state.current_actor;
                select_record_mode(actor, 1);
            }
            actor = actor->next;
        }
    }
    return 0;
}
