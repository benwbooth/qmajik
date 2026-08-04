#include "gstate.h"
/* Targeted actor pursuit and retreat choice recovered from MAJIK.EXE. */

extern int __abs__(int value);

struct chase_actor {
    char unused_00[8];
    void far *records;
    struct chase_actor far *target;
    struct chase_actor far *threat;
    void far *definition;
    char unused_18[19];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct chase_definition {
    char unused_00[9];
    unsigned char courage;
};

struct chase_mode {
    char unused_00[18];
    int distance;
};

struct chase_cell {
    int object_group;
    int actor_group;
    char unused_04[4];
};

struct chase_row {
    struct chase_cell cells[50];
};

extern int object_ai_turn();
#ifdef QMAJIK_FREE_ACTOR_TRANSLATION_UNIT
#define perform_distant_chase(actor, mode)                              \
    release_bound_actor((struct actor_record far *)(actor),             \
                        (struct effect_record far *)(mode))
#else
extern void perform_distant_chase(struct chase_actor far *actor,
                                  struct chase_mode far *mode);
#endif
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern char far *describe_related_owner(struct chase_actor far *actor);
extern int sprintf();
extern int refresh_actor_view_edges();
extern int direction_from_delta(int row_difference,
                                int column_difference);

#define current_actor \
    (*(struct chase_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define chase_grid \
    (*(struct chase_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
typedef struct chase_actor far *chase_actor_pointer;
typedef chase_actor_pointer far *chase_actor_table;
extern unsigned char actor_detach_error;
#define chase_actor_groups \
    (*(chase_actor_table *)(&actor_detach_error + 4U))
extern char far shared_message_buffer[];
#define chase_message shared_message_buffer

char chase_flinch_format[] = "the %s yells that he needs a target!";
char chase_missing_actor[] = "can't see 'em boss!";

int choose_chase_action(struct chase_actor far *actor,
                        struct chase_mode far *mode)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    struct chase_actor far *selected;
    register int direction;

    row_pointer = &row;
    column_pointer = &column;
    row = column = 0;

    if (find_record_by_key_8(actor->records, 0x89) == 0 ||
        choose_random_action(actor, mode) != 0) {
        if ((actor->row - actor->target->row) *
                (actor->row - actor->target->row) +
            (actor->column - actor->target->column) *
                (actor->column - actor->target->column) > 225) {
            perform_distant_chase(actor, mode);
            goto default_action;
        }
        if ((actor->flags & 1) != 0) {
                if ((selected = actor->threat) != 0) {
                    object_ai_turn(actor);
                    if ((selected->flags & 0x80) != 0)
                        actor->threat = 0;
                    if (actor->threat != 0)
                        goto finished;
                    if (find_visible_actor(
                            current_actor->row, current_actor->column,
                            actor->row, actor->column) == 0)
                        goto finished;
                    if (((struct chase_definition far *)actor->definition)
                            ->courage < 10)
                        goto finished;

                    sprintf(chase_message, chase_flinch_format,
                            describe_related_owner(actor));
                    write_message_line(chase_message);
                    refresh_actor_view_edges(current_actor);

                    if (pick_map_target(current_actor, row_pointer,
                                        column_pointer) != 0) {
                        selected = chase_actor_groups[
                            chase_grid[*row_pointer]
                                .cells[*column_pointer]
                                .actor_group];
                        if (selected == 0) {
                            write_message_line(chase_missing_actor);
                            goto finished;
                        }
                        if (selected != current_actor && selected != actor)
                            actor->threat = selected;
                        else
                            actor->threat = 0;
                    } else {
                        actor->threat = 0;
                    }
                    goto finished;
                }

                if (__abs__(actor->target->row - actor->row) > mode->distance ||
                    __abs__(actor->target->column - actor->column) >
                        mode->distance) {
                    direction = direction_from_delta(
                        actor->target->row - actor->row,
                        actor->target->column - actor->column);
                } else {
                    if (__abs__(actor->target->row - actor->row) >=
                            mode->distance &&
                        __abs__(actor->target->column - actor->column) >=
                            mode->distance)
                        goto default_action;
                    direction = direction_from_delta(
                        actor->row - actor->target->row,
                        actor->column - actor->target->column);
                }
                try_actor_direction_fallbacks(actor, direction);
                goto finished;
        }
    }

default_action:
    update_actor_rest(actor);

finished:
    return 1;
}
