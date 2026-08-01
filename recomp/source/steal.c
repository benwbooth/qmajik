/* Actor theft resolution recovered from MAJIK.EXE. */

struct theft_statistics {
    char unused_00[7];
    unsigned char perception;
};

struct theft_actor {
    char unused_00[0x14];
    struct theft_statistics far *statistics;
    void far *stealable_item;
    char unused_1c[8];
    int progress;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct theft_shared_state {
    char unused_0000[0x135];
    struct theft_actor far *thief;
    char unused_0139[0x0a];
    struct theft_actor far *focus_actor;
};

extern struct theft_shared_state theft_shared;
extern int random_below(int upper);
extern int theft_notice_threshold(struct theft_actor far *victim,
                                  int kind, int perception);
extern void show_theft_message(char far *message);
extern int theft_is_possible(struct theft_actor far *thief,
                             struct theft_actor far *victim);
extern void remove_stolen_item(struct theft_actor far *victim,
                               void far *item);
extern void give_stolen_item(struct theft_actor far *thief, void far *item);
extern void start_theft_message(int channel, char near *buffer,
                                char far *fragment);
extern void append_theft_message(int channel, char near *buffer,
                                 char far *fragment);
extern void finish_theft_message(int channel, char near *buffer);
extern char far *theft_item_name(void far *item);
extern char far *theft_actor_name(struct theft_actor far *actor);
extern int theft_actor_can_see(struct theft_actor far *victim,
                               int row, int column);
extern void select_theft_mode(int mode);
extern void remove_thief_from_map(struct theft_actor far *thief);
extern void place_thief(int row, int column,
                        struct theft_actor far *thief);
extern int theft_progress_reward(struct theft_actor far *thief);

char theft_message_buffer[157];
char theft_tug_message[] = "you feel a tug on your pack!";
char theft_attempt_message[] = "you attempt to steal!";
char theft_success_prefix[] = "you steal a";
char theft_actor_prefix[] = "the ";
char theft_disappears_suffix[] = " disappears!!!";

int resolve_actor_theft(struct theft_actor far *victim)
{
    void far *item;

    if (random_below(100) <
        theft_notice_threshold(victim, 0x41e,
                               victim->statistics->perception)) {
        if (theft_shared.focus_actor == victim)
            show_theft_message(theft_tug_message);
        else if (theft_shared.thief == theft_shared.focus_actor)
            show_theft_message(theft_attempt_message);
    }

    if (theft_is_possible(theft_shared.thief, victim) != 0) {
        if ((item = victim->stealable_item) != 0) {
            remove_stolen_item(victim, item);
            give_stolen_item(theft_shared.thief, item);

            if (theft_shared.thief == theft_shared.focus_actor) {
                start_theft_message(6, theft_message_buffer,
                                    theft_success_prefix);
                append_theft_message(6, theft_message_buffer,
                                     theft_item_name(item));
                finish_theft_message(6, theft_message_buffer);
            }

            if (theft_actor_can_see(victim,
                                    theft_shared.thief->row,
                                    theft_shared.thief->column) != 0 &&
                theft_shared.focus_actor == victim) {
                select_theft_mode(13);
                start_theft_message(6, theft_message_buffer,
                                    theft_actor_prefix);
                append_theft_message(
                    6, theft_message_buffer,
                    theft_actor_name(theft_shared.thief));
                append_theft_message(6, theft_message_buffer,
                                     theft_disappears_suffix);
                finish_theft_message(6, theft_message_buffer);
            }

            if (theft_shared.thief != theft_shared.focus_actor) {
                remove_thief_from_map(theft_shared.thief);
                place_thief(0, 0, theft_shared.thief);
            }
        }
    }

    theft_shared.thief->progress +=
        theft_progress_reward(theft_shared.thief);
    return 1;
}
