#include "gstate.h"
/* Actor jump action recovered from MAJIK.EXE. */

struct jump_stats {
    char unused_00[6];
    unsigned char strength;
    unsigned char resistance;
};

struct jump_actor {
    char unused_00[8];
    void far *effects;
    char unused_0c[4];
    struct jump_actor far *target;
    struct jump_stats far *stats;
    char unused_18[0x0c];
    int accumulated_value;
    char unused_26[4];
    unsigned char level;
    unsigned char row;
    unsigned char column;
    char unused_2d[3];
    unsigned char flags;
};

struct jump_record {
    char unused_00[0x0c];
    unsigned int flags;
};

struct jump_cell {
    unsigned int object_group;
    unsigned int actor_group;
    unsigned int field_group;
    unsigned int terrain_definition;
};

typedef struct jump_cell jump_row[50];

struct jump_shared_state {
    char unused_0000[0x10];
    int column_delta[10];
    int row_delta[10];
    char unused_0038[0xd0];
    jump_row far *map;
    char unused_010c[0x37];
    struct jump_actor far *current_actor;
};

#define jump_shared (*(struct jump_shared_state far *)QMAJIK_GAME_DATA_BASE)
typedef struct jump_actor far *jump_actor_pointer;
typedef jump_actor_pointer far *jump_actor_table;
extern unsigned char actor_detach_error;
#define jump_actor_groups \
    (*(jump_actor_table *)(&actor_detach_error + 4U))
#ifndef QMAJIK_NAV_TRANSLATION_UNIT
extern void update_actor_rest(struct jump_actor far *actor);
#endif
extern int random_below(int upper);
extern int direction_from_delta(int row_delta, int column_delta);
extern int total_actor_effect(struct jump_actor far *actor, int kind,
                              int statistic);
extern void offset_position(int row, int column,
                            int far *destination_row,
                            int far *destination_column,
                            int distance, int direction);
extern void far *create_word_record();
extern int insert_node_after();
extern void move_actor_along_line(struct jump_actor far *actor,
                                  struct jump_record far *record);
#ifndef QMAJIK_NAV_TRANSLATION_UNIT
extern int actor_minimum_value(struct jump_actor far *actor);
#endif
extern char far shared_message_buffer[];
#define jump_message_buffer shared_message_buffer

#ifdef QMAJIK_C2844_SHARED_DATA
char jump_prefix[5];
char jump_towards_player[19];
char jump_suffix[7];
#else
static char jump_prefix[] = "the ";
static char jump_towards_player[] = " jumps towards you";
static char jump_suffix[] = " jumps";
#endif

int update_actor_jump(struct jump_actor far *actor)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    struct jump_record far *record;
    struct jump_record far *secondary;
    int direction;
    register int displacement, resistance;

    /* Preserve Turbo C's original SI/DI allocation without emitted code. */
    (void)sizeof(displacement = 0);

    if ((actor->flags & 0x20) != 0)
        return 0;
    if ((actor->flags & 0x10) != 0)
        return 0;

    if (find_record_by_key_8(actor->effects, 0x97) != 0) {
        update_actor_rest(actor);
        return 1;
    }

    if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        do {
            direction = random_below(9);
        } while (direction == 5);
    } else {
        direction = direction_from_delta(
            (int)actor->target->row - (int)actor->row,
            (int)actor->target->column - (int)actor->column);
    }

    if (jump_actor_groups[
            jump_shared.map[(unsigned)actor->row +
                            jump_shared.row_delta[direction]]
                [(unsigned)actor->column +
                 jump_shared.column_delta[direction]].actor_group] != 0 &&
        jump_actor_groups[
            jump_shared.map[(unsigned)actor->row +
                            jump_shared.row_delta[direction]]
                [(unsigned)actor->column +
                 jump_shared.column_delta[direction]].actor_group] !=
            jump_shared.current_actor)
        return 0;

    if (find_visible_actor(
            jump_shared.current_actor->row,
            jump_shared.current_actor->column,
            actor->row, actor->column) != 0) {
        strcpy(jump_message_buffer, jump_prefix);
        strcat(jump_message_buffer, describe_related_owner(actor));
        if (actor->target == jump_shared.current_actor)
            strcat(jump_message_buffer, jump_towards_player);
        else
            strcat(jump_message_buffer, jump_suffix);
        play_sound_effect(6);
        write_message_line(jump_message_buffer);
    }

    resistance = total_actor_effect(actor, 0x406,
                                    actor->stats->strength) / 3;
    if (random_below(20) < 3)
        create_at_head_8(actor, 0x97, 0, -1, 0x406, 0);

    if (random_below(100) >
        total_actor_effect(actor, 0x41e,
                           actor->stats->resistance) * 2) {
        if (random_below(100) < 51)
            --resistance;
        else
            resistance -= 2;
    }

    if (actor->level < 20)
        displacement = resistance * 20 + 20;
    else if (actor->level < 50)
        displacement = resistance * 20;
    else if (actor->level < 100)
        displacement = resistance * 20 - 20;
    else if (actor->level < 175)
        displacement = resistance * 20 - 40;
    else if (actor->level < 250)
        displacement = resistance * 20 - 60;
    else
        displacement = 0;

    record = create_at_head_8(actor, 0x0b, 0, displacement, 0, 0);
    record->flags |= 1;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    offset_position(actor->row, actor->column,
                    row_pointer, column_pointer,
                    displacement / 40, direction);
    secondary = (struct jump_record far *)create_word_record(
        0x3f, 0, (destination_row << 8) | destination_column, 0, 0);
    insert_node_after(record, secondary);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, record);
    actor->accumulated_value += actor_minimum_value(actor);
    return 1;
}
