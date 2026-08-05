#include "qapi.h"
#include "gstate.h"
/* Actor-appraisal command. Recovered from MAJIK.EXE. */
/* Uppercase-W actor appraisal action recovered from MAJIK.EXE. */

#define action_wu_map ((qmajik_index_row far *)shared_game_state.grid)

extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define sight_actor_lists \
    (*(qmajik_actor far * far * far *) \
          (&floor_list_table + 4U))
#define hero shared_game_state.hero
#define message_buffer shared_message_buffer

#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
#ifndef __clang__
extern int pick_map_target(qmajik_actor far *actor,
                           unsigned int far *row,
                           unsigned int far *column);
#endif
#endif
#ifndef __clang__
extern int find_visible_actor(int start_row, int start_column,
                              int target_row, int target_column);
#endif
#ifndef __clang__
extern int actor_weight(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int total_actor_effect(qmajik_actor far *actor,
                              int tag, int base);
#endif
#ifndef __clang__
extern int sprintf(char far *destination, char far *format, ...);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif

#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define action_wu_no_monster ((char near *)&item_command_data + 785)
#define action_wu_weight ((char near *)&item_command_data + 812)
#define action_wu_capacity ((char near *)&item_command_data + 829)
#else
static char action_wu_no_monster[] = "can't see a monster there!";
static char action_wu_weight[] = "he weighs %d lbs";
static char action_wu_capacity[] = "he can carry %d lbs";
#endif

/* The W command: pick a square with the map cursor and appraise the
   creature standing there. Nothing there, or no line of sight from the
   hero, complains; otherwise its weight is reported, then a carrying
   capacity of ten pounds per point of strength (tag-0x406 effects over
   the first base stat) plus fifty. Never costs a turn. */
int appraise_actor(qmajik_actor far *actor)
{
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;
    qmajik_actor far *target;
    register int displayed_measurement;

    row_pointer = &row;
    column_pointer = &column;
    row = actor->row;
    column = actor->column;
    if (pick_map_target(actor, row_pointer, column_pointer) != 0) {
        target = sight_actor_lists[
            action_wu_map[*row_pointer][*column_pointer].creature];
        if (target == 0 ||
            find_visible_actor(hero->row, hero->column,
                               target->row, target->column) == 0) {
            write_message_line(action_wu_no_monster);
        } else {
            displayed_measurement = actor_weight(target);
            sprintf(message_buffer, action_wu_weight, displayed_measurement);
            write_message_line(message_buffer);
            displayed_measurement = total_actor_effect(target, QMAJIK_TAG_STRENGTH,
                                       target->stats->base_stats[
                                           QMAJIK_STRENGTH_BASE_STAT_INDEX]) *
                                    10 + 50;
            sprintf(message_buffer, action_wu_capacity, displayed_measurement);
            write_message_line(message_buffer);
        }
    }
    return 0;
}

#undef message_buffer
#undef hero
#undef sight_actor_lists
#undef action_wu_map
