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

extern struct paralyzation_shared_state shared_paralyzation_state;
extern void initialize_paralyzed_actor(struct paralyzed_actor far *actor,
                                       int mode);
extern void display_paralyzation_message(char far *message);
extern long paralyzation_position_difference(int first_row, int first_column,
                                             int second_row,
                                             int second_column);
extern int random_paralyzation_below(int limit);
extern void far *find_paralyzation_record(void far *records, int kind);
extern void apply_paralyzation_source(
    struct paralyzed_actor far *actor,
    struct paralyzation_source far *source);
extern int paralyzed_actor_cost(struct paralyzed_actor far *actor);
extern int current_actor_is_busy(struct paralyzed_actor far *actor);
extern void apply_paralyzation_cell(int row, int column, int amount,
                                    int mode, unsigned char appearance);
extern void refresh_paralyzed_actor(struct paralyzed_actor far *actor);

char paralyzation_player_message[] = "you are still paralyzed";
char paralyzation_actor_message[] = "it is still paralyzed";
char paralyzation_resist_player[] = "you resist paralyzation!";
char paralyzation_resist_actor[] = "it resists paralyzation!";

int update_paralyzed_actor(struct paralyzed_actor far *actor,
                           struct paralyzation_source far *source)
{
    initialize_paralyzed_actor(actor, 1);
    if (shared_paralyzation_state.current_actor == actor) {
        display_paralyzation_message(paralyzation_player_message);
    } else if (paralyzation_position_difference(
                   shared_paralyzation_state.current_actor->row,
                   shared_paralyzation_state.current_actor->column,
                   actor->row, actor->column) != 0L &&
               random_paralyzation_below(20) < 6) {
        display_paralyzation_message(paralyzation_actor_message);
    }

    if (find_paralyzation_record(actor->records, 0x5e) != 0 &&
        random_paralyzation_below(10) < 6) {
        if (shared_paralyzation_state.current_actor == actor) {
            display_paralyzation_message(paralyzation_resist_player);
        } else if (paralyzation_position_difference(
                       shared_paralyzation_state.current_actor->row,
                       shared_paralyzation_state.current_actor->column,
                       actor->row, actor->column) != 0L) {
            display_paralyzation_message(paralyzation_resist_actor);
        }
        apply_paralyzation_source(actor, source);
    }

    actor->action_cost += paralyzed_actor_cost(actor);
    if (shared_paralyzation_state.current_actor == actor) {
        if (current_actor_is_busy(shared_paralyzation_state.current_actor) ==
            0) {
            apply_paralyzation_cell(actor->row, actor->column,
                                    source->amount, 4,
                                    actor->appearance);
        }
        refresh_paralyzed_actor(shared_paralyzation_state.current_actor);
    }
    return 1;
}
