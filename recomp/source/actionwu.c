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

extern struct action_wu_shared sight_shared;
extern struct action_wu_actor far * far *sight_actor_lists;
extern struct action_wu_actor far *current_actor;
extern char far message_buffer[];

extern int pick_map_target(struct action_wu_actor far *actor,
                           unsigned int far *row,
                           unsigned int far *column);
extern int find_visible_actor(int start_row, int start_column,
                              int target_row, int target_column);
extern int total_actor_inventory_value(struct action_wu_actor far *actor);
extern int total_actor_effect(struct action_wu_actor far *actor,
                              int kind, int value);
extern int format_message(char far *destination, char far *format, ...);
extern int write_message_line(char far *message);

static char action_wu_no_monster[] = "can't see a monster there!";
static char action_wu_weight[] = "he weighs %d lbs";
static char action_wu_capacity[] = "he can carry %d lbs";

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
            format_message(message_buffer, action_wu_weight, value);
            write_message_line(message_buffer);
            value = total_actor_effect(target, 0x406,
                                       target->stats->strength) * 10 + 50;
            format_message(message_buffer, action_wu_capacity, value);
            write_message_line(message_buffer);
        }
    }
    return 0;
}
