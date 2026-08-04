#include "gstate.h"
/* Continuing paralyzation update recovered from MAJIK.EXE. */

struct paralyzed_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[0x18];
    int action_cost;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char unused_2d;
    unsigned char appearance;
};

struct paralyzation_source {
    char unused_00[0x12];
    int amount;
};

struct paralyzation_shared_state {
    char unused_0000[0x143];
    struct paralyzed_actor far *current_actor;
};

#define shared_paralyzation_state \
    (*(struct paralyzation_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int select_record_mode();
extern int write_message_line();
extern long find_visible_actor();
extern int random_below();
extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();
extern int actor_minimum_value();
extern int record_is_in_view();
extern int adjust_scrolling_view(int row, int column, int direction,
                                 int mode, unsigned char variant);
extern int refresh_actor_view_edges();

#ifndef QMAJIK_NATIVE_DATA_STAT
char paralyzation_player_message[] = "you are still paralyzed";
char paralyzation_actor_message[] = "it is still paralyzed";
char paralyzation_resist_player[] = "you resist paralyzation!";
char paralyzation_resist_actor[] = "it resists paralyzation!";
#endif

int update_paralyzed_actor(struct paralyzed_actor far *actor,
                           struct paralyzation_source far *source)
{
    select_record_mode(actor, 1);
    if (shared_paralyzation_state.current_actor == actor) {
        write_message_line(paralyzation_player_message);
    } else if (find_visible_actor(
                   shared_paralyzation_state.current_actor->row,
                   shared_paralyzation_state.current_actor->column,
                   actor->row, actor->column) != 0L &&
               random_below(20) < 6) {
        write_message_line(paralyzation_actor_message);
    }

    if (find_record_by_key_8(actor->records, 0x5e) != 0 &&
        random_below(10) < 6) {
        if (shared_paralyzation_state.current_actor == actor) {
            write_message_line(paralyzation_resist_player);
        } else if (find_visible_actor(
                       shared_paralyzation_state.current_actor->row,
                       shared_paralyzation_state.current_actor->column,
                       actor->row, actor->column) != 0L) {
            write_message_line(paralyzation_resist_actor);
        }
        remove_actor_effect_chain(actor, source);
    }

    actor->action_cost += actor_minimum_value(actor);
    if (shared_paralyzation_state.current_actor == actor) {
        if (record_is_in_view(shared_paralyzation_state.current_actor) ==
            0) {
            adjust_scrolling_view(actor->row, actor->column,
                                    source->amount, 4,
                                    actor->appearance);
        }
        refresh_actor_view_edges(shared_paralyzation_state.current_actor);
    }
    return 1;
}
