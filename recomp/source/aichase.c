#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Tamed-follower pursuit and standoff-keeping recovered from MAJIK.EXE. */

#ifndef __clang__
extern int __abs__(int operand);
#endif

/* The kind-0x58 standing order (see tame.c): handler 0x94 attacks or
   follows, 0x95 walks to a square; its magnitude holds the standoff
   distance. */
typedef qmajik_effect_record chase_order;

/* Grid entry (catalog 9): word indexes into the list tables. */
#ifndef __clang__
extern int object_ai_turn();
#endif
#ifdef QMAJIK_FREE_ACTOR_TRANSLATION_UNIT
#define release_strayed_follower(actor, order)                              \
    release_bound_actor((struct actor_record far *)(actor),             \
                        (struct effect_record far *)(order))
#else
#ifndef __clang__
extern void release_strayed_follower(qmajik_actor far *actor,
                                  chase_order far *order);
#endif
#endif
#ifndef __clang__
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
#endif
#ifndef __clang__
extern char far *describe_related_owner(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int refresh_actor_view_edges();
#endif
#ifndef __clang__
extern int direction_from_delta(int row_difference,
                                int column_difference);
#endif

#define current_actor \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define chase_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
typedef qmajik_actor far *chase_actor_pointer;
typedef chase_actor_pointer far *chase_actor_table;
extern unsigned char floor_list_table;
#define chase_actor_groups \
    (*(chase_actor_table *)(&floor_list_table + 4U))
extern char far shared_message_buffer[];
#define chase_message shared_message_buffer

char chase_flinch_format[] = "the %s yells that he needs a target!";
char chase_missing_actor[] = "can't see 'em boss!";

/* One turn of a tamed follower: break the bond when it has strayed
   more than fifteen squares from its owner (release_strayed_follower is
   release_bound_actor in this translation unit); a hunting follower
   fights its quarry, asking the player for a new one when the quarry
   is gone and its base intelligence reaches ten; otherwise it steps to
   keep the order's standoff distance from its owner. Confusion (a
   confusion effect) can replace all of that with a random stumble. */
int tamed_follower_turn(qmajik_actor far *actor,
                        chase_order far *order)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    qmajik_actor far *selected;
    register int direction;

    row_pointer = &row;
    column_pointer = &column;
    row = column = 0;

    if (find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_CONFUSION) == 0 ||
        choose_random_action(actor, order) != 0) {
        if ((actor->row - actor->leader->row) *
                (actor->row - actor->leader->row) +
            (actor->column - actor->leader->column) *
                (actor->column - actor->leader->column) > 225) {
            release_strayed_follower(actor, order);
            goto default_action;
        }
        if ((actor->state_flags & QMAJIK_CREATURE_HUNTING) != 0) {
                if ((selected = actor->quarry) != 0) {
                    object_ai_turn(actor);
                    if ((selected->state_flags & QMAJIK_CREATURE_GONE) != 0)
                        actor->quarry = 0;
                    if (actor->quarry != 0)
                        goto finished;
                    if (find_visible_actor(
                            current_actor->row, current_actor->column,
                            actor->row, actor->column) == 0)
                        goto finished;
                    if (actor->stats->base_stats[
                            QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] < 10)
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
                                .creature];
                        if (selected == 0) {
                            write_message_line(chase_missing_actor);
                            goto finished;
                        }
                        if (selected != current_actor && selected != actor)
                            actor->quarry = selected;
                        else
                            actor->quarry = 0;
                    } else {
                        actor->quarry = 0;
                    }
                    goto finished;
                }

                if (__abs__(actor->leader->row - actor->row) > order->magnitude ||
                    __abs__(actor->leader->column - actor->column) >
                        order->magnitude) {
                    direction = direction_from_delta(
                        actor->leader->row - actor->row,
                        actor->leader->column - actor->column);
                } else {
                    if (__abs__(actor->leader->row - actor->row) >=
                            order->magnitude &&
                        __abs__(actor->leader->column - actor->column) >=
                            order->magnitude)
                        goto default_action;
                    direction = direction_from_delta(
                        actor->row - actor->leader->row,
                        actor->column - actor->leader->column);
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
