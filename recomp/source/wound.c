/* Escalating actor-wound handling recovered from MAJIK.EXE. */

struct wound_stats {
    char unused_00[7];
    unsigned char resistance;
    char unused_08[8];
    int health;
};

struct wound_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[8];
    struct wound_stats far *stats;
    char unused_18[0x0c];
    int accumulated;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct wound_source {
    char unused_00[0x12];
    int amount;
};

extern struct wound_actor far * far current_actor;
extern void display_wound_message(char far *message);
extern void select_wound_mode(int mode);
extern int calculate_wound_value(struct wound_actor far *actor);
extern int random_below(int upper);
extern int calculate_wound_resistance(struct wound_actor far *actor,
                                      int kind, int value);
extern int observer_can_see(struct wound_actor far *observer,
                            int row, int column);
extern void append_text(char far *buffer, char far *text);
extern void copy_text(char far *buffer, char far *text);
extern char far *describe_wound_actor(struct wound_actor far *actor);
extern void far *find_wound_record(void far *records, int kind);
extern void kill_wound_actor(struct wound_actor far *actor);
extern char far wound_message_buffer[];

char wound_subject_prefix[1] = {0};
char wound_start_message[1] = {0};
char wound_zero_message[1] = {0};
char wound_one_message[1] = {0};
char wound_two_message[1] = {0};
char wound_two_player_message[1] = {0};
char wound_two_observer_message[1] = {0};
char wound_large_player_message[1] = {0};
char wound_large_observer_message[1] = {0};
char wound_death_player_message[1] = {0};
char wound_death_observer_message[1] = {0};
char wound_blocked_player_message[1] = {0};

int apply_escalating_wound(struct wound_actor far *actor,
                           struct wound_source far *source)
{
    if (current_actor == actor) {
        display_wound_message(wound_start_message);
        select_wound_mode(11);
    }

    switch (source->amount / 3) {
    case 0:
        if (current_actor == actor)
            display_wound_message(wound_zero_message);
        break;

    case 1:
        if (current_actor == actor)
            display_wound_message(wound_one_message);
        break;

    case 2:
        if (current_actor == actor)
            display_wound_message(wound_two_message);

        actor->accumulated += calculate_wound_value(actor) / 2 + 1;
        if (random_below(100) >
            calculate_wound_resistance(actor, 0x41e,
                                       actor->stats->resistance) * 2) {
            if (current_actor == actor) {
                display_wound_message(wound_two_player_message);
            } else if (observer_can_see(current_actor, actor->row,
                                        actor->column) != 0) {
                copy_text(wound_message_buffer, wound_subject_prefix);
                append_text(wound_message_buffer,
                            describe_wound_actor(actor));
                append_text(wound_message_buffer,
                            wound_two_observer_message);
                display_wound_message(wound_message_buffer);
            }
        }
        break;

    default:
        if (current_actor == actor) {
            display_wound_message(wound_large_player_message);
        } else if (observer_can_see(current_actor, actor->row,
                                    actor->column) != 0) {
            copy_text(wound_message_buffer, wound_subject_prefix);
            append_text(wound_message_buffer, describe_wound_actor(actor));
            append_text(wound_message_buffer, wound_large_observer_message);
            display_wound_message(wound_message_buffer);
        }

        actor->accumulated += calculate_wound_value(actor);
        if (find_wound_record(actor->records, 0x5d) == 0) {
            actor->stats->health -= source->amount / 3 + 1;
            if (actor->stats->health < 0) {
                if (current_actor == actor) {
                    display_wound_message(wound_death_player_message);
                } else if (observer_can_see(current_actor, actor->row,
                                            actor->column) != 0) {
                    copy_text(wound_message_buffer, wound_subject_prefix);
                    append_text(wound_message_buffer,
                                describe_wound_actor(actor));
                    append_text(wound_message_buffer,
                                wound_death_observer_message);
                    display_wound_message(wound_message_buffer);
                }
                kill_wound_actor(actor);
                return 1;
            }
        } else if (current_actor == actor) {
            display_wound_message(wound_blocked_player_message);
        }
        break;
    }
    return 0;
}
