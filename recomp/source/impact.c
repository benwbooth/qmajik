/* Actor-impact damage and displacement recovered from MAJIK.EXE. */

struct impact_stats {
    char unused_00[0x10];
    int health;
};

struct impact_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[8];
    struct impact_stats far *stats;
    char unused_18[0x0c];
    int accumulated;
    char unused_26[4];
    unsigned char level;
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct impact_source {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int amount;
};

struct impact_record {
    char unused_00[0x0c];
    unsigned int flags;
};

extern struct impact_actor far * far current_actor;
extern int calculate_impact_mitigation(struct impact_actor far *actor,
                                       int kind);
extern void copy_impact_text(char far *destination, char far *source);
extern void append_impact_text(char far *destination, char far *source);
extern void select_impact_mode(int mode);
extern void display_impact_message(char far *message);
extern char far *describe_impact_actor(struct impact_actor far *actor);
extern int random_below(int upper);
extern long impact_tracking_distance(int first_row, int first_column,
                                     int second_row, int second_column);
extern void kill_impact_actor(struct impact_actor far *actor);
extern struct impact_record far *create_impact_record(
    struct impact_actor far *actor, int kind, int first, int second,
    int third, int fourth);
extern void choose_impact_destination(int row, int column,
                                      int far *destination_row,
                                      int far *destination_column,
                                      int distance, int direction);
extern struct impact_record far *create_impact_secondary(
    int kind, int first, int second, int third, int fourth);
extern void attach_impact_secondary(struct impact_record far *record,
                                    struct impact_record far *secondary);
extern void apply_impact_record(struct impact_actor far *actor,
                                struct impact_record far *record);
extern void repair_impact_display(struct impact_actor far *actor,
                                  int enabled);
extern char far impact_message_buffer[];

extern char impact_suffix_one[];
extern char impact_suffix_two[];
extern char impact_suffix_three[];
extern char impact_suffix_four[];
extern char impact_suffix_five[];

char far *impact_suffixes[5] = {
    impact_suffix_one,
    impact_suffix_two,
    impact_suffix_three,
    impact_suffix_four,
    impact_suffix_five
};

char impact_suffix_one[1] = {0};
char impact_suffix_two[1] = {0};
char impact_suffix_three[1] = {0};
char impact_suffix_four[1] = {0};
char impact_suffix_five[1] = {0};
char impact_subject_prefix[1] = {0};
char impact_initial_message[1] = {0};
char impact_player_message[1] = {0};
char impact_player_suffix[1] = {0};
char impact_subject_suffix[1] = {0};
char impact_unseen_message[1] = {0};
char impact_moved_message[1] = {0};
char impact_stationary_message[1] = {0};

int apply_actor_impact(struct impact_actor far *actor,
                       struct impact_source far *source)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    int scaled_amount;
    struct impact_record far *status_record;
    struct impact_record far *secondary_record;
    int direction;
    int mitigation;
    register int displacement;
    register int damage;

    if ((actor->flags & 0x80) != 0)
        return 1;
    if (source->kind == 0x80)
        return 1;

    damage = source->amount;
    mitigation = calculate_impact_mitigation(actor, 0x1d);
    if (actor != current_actor)
        mitigation = mitigation * 3;
    mitigation = mitigation > 90 ? 90 : mitigation;
    damage -= damage * mitigation / 100;
    damage = damage < 0 ? 0 : damage;
    actor->stats->health -= damage;

    copy_impact_text(impact_message_buffer, impact_initial_message);
    if (actor == current_actor) {
        select_impact_mode(14);
        display_impact_message(impact_player_message);
        append_impact_text(impact_message_buffer, impact_player_suffix);
    } else {
        append_impact_text(impact_message_buffer, impact_subject_prefix);
        append_impact_text(impact_message_buffer,
                           describe_impact_actor(actor));
        append_impact_text(impact_message_buffer, impact_subject_suffix);
    }

    if (random_below(50) < 26 && damage >= 13) {
        append_impact_text(impact_message_buffer,
                           impact_suffixes[random_below(5) - 1]);
        if (impact_tracking_distance(current_actor->row,
                                     current_actor->column,
                                     actor->row, actor->column) != 0)
            display_impact_message(impact_message_buffer);
        else
            display_impact_message(impact_unseen_message);
    }

    if (actor->stats->health < 0) {
        kill_impact_actor(actor);
        return 1;
    }

    scaled_amount = source->amount / 7;
    if (actor->level < 20)
        displacement = scaled_amount * 20 + 20;
    else if (actor->level < 50)
        displacement = scaled_amount * 20;
    else if (actor->level < 100)
        displacement = scaled_amount * 20 - 20;
    else if (actor->level < 175)
        displacement = scaled_amount * 20 - 40;
    else if (actor->level < 250)
        displacement = scaled_amount * 20 - 60;
    else
        displacement = 0;

    if (displacement <= 0)
        return 0;

    status_record = create_impact_record(actor, 0x0b, 0,
                                         displacement, 0, 0);
    status_record->flags |= 1;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    do {
        direction = random_below(9);
    } while (direction == 5);

    choose_impact_destination(actor->row, actor->column,
                              row_pointer, column_pointer,
                              displacement / 10, direction);
    secondary_record = create_impact_secondary(
        0x3f, 0, (destination_row << 8) | destination_column, 0, 0);
    attach_impact_secondary(status_record, secondary_record);

    destination_row = actor->row;
    destination_column = actor->column;
    apply_impact_record(actor, status_record);

    if (actor == current_actor) {
        if ((actor->flags & 4) != 0)
            repair_impact_display(actor, 1);
        if (actor->row != destination_row &&
            actor->column != destination_column)
            display_impact_message(impact_moved_message);
        else
            display_impact_message(impact_stationary_message);
    }
    return 0;
}
