#include "gstate.h"
/* Uppercase-W actor appraisal action recovered from MAJIK.EXE. */

struct action_wu_stats {
    char unused_0000[6];
    unsigned char strength;
};

struct action_wu_actor {
    char unused_0000[0x14];
    struct action_wu_stats far *stats;
    char unused_0018[0x13];
    unsigned char row;
    unsigned char column;
};

struct action_wu_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct action_wu_cell action_wu_map_row[50];

struct action_wu_shared {
    char unused_0000[0x108];
    action_wu_map_row far *map;
};

extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
#define sight_shared \
    (*(struct action_wu_shared far *)QMAJIK_GAME_DATA_BASE)
#define sight_actor_lists \
    (*(struct action_wu_actor far * far * far *) \
          (&actor_detach_error + 4U))
#define current_actor \
    (*(struct action_wu_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define message_buffer shared_message_buffer

#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
extern int pick_map_target(struct action_wu_actor far *actor,
                           unsigned int far *row,
                           unsigned int far *column);
#endif
extern int find_visible_actor(int start_row, int start_column,
                              int target_row, int target_column);
extern int total_actor_inventory_value(struct action_wu_actor far *actor);
extern int total_actor_effect(struct action_wu_actor far *actor,
                              int kind, int value);
extern int sprintf(char far *destination, char far *format, ...);
extern int write_message_line(char far *message);

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define action_wu_no_monster ((char near *)&nd007 + 785)
#define action_wu_weight ((char near *)&nd007 + 812)
#define action_wu_capacity ((char near *)&nd007 + 829)
#else
static char action_wu_no_monster[] = "can't see a monster there!";
static char action_wu_weight[] = "he weighs %d lbs";
static char action_wu_capacity[] = "he can carry %d lbs";
#endif

int action_w_upper(struct action_wu_actor far *actor)
{
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;
    struct action_wu_actor far *target;
    register int value;

    row_pointer = &row;
    column_pointer = &column;
    row = actor->row;
    column = actor->column;
    if (pick_map_target(actor, row_pointer, column_pointer) != 0) {
        target = sight_actor_lists[
            sight_shared.map[*row_pointer][*column_pointer].actors];
        if (target == 0 ||
            find_visible_actor(current_actor->row, current_actor->column,
                               target->row, target->column) == 0) {
            write_message_line(action_wu_no_monster);
        } else {
            value = total_actor_inventory_value(target);
            sprintf(message_buffer, action_wu_weight, value);
            write_message_line(message_buffer);
            value = total_actor_effect(target, 0x406,
                                       target->stats->strength) * 10 + 50;
            sprintf(message_buffer, action_wu_capacity, value);
            write_message_line(message_buffer);
        }
    }
    return 0;
}

#undef message_buffer
#undef current_actor
#undef sight_actor_lists
#undef sight_shared
