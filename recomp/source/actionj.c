/* Player jump keyboard action recovered from MAJIK.EXE. */

struct action_j_stats {
    char unused_0000[6];
    unsigned char strength;
    unsigned char resistance;
};

struct action_j_actor {
    char unused_0000[8];
    void far *effects;
    char unused_000c[8];
    struct action_j_stats far *stats;
    char unused_0018[0x0c];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct action_j_record {
    struct action_j_record far *next;
    struct action_j_record far *previous;
    int kind;
    char unused_000a[2];
    unsigned int flags;
};

extern int write_message_line(char far *text);
extern struct action_j_record far *find_record_by_key_8(
    void far *records, int kind);
extern int random_below(int upper);
extern int choose_actor_direction(struct action_j_actor far *actor);
extern int play_sound_effect(int effect);
extern struct action_j_record far *create_at_head_8(
    struct action_j_actor far *actor, int kind, int first,
    int second, int third, int fourth);
extern int total_actor_effect(struct action_j_actor far *actor,
                              int kind, int statistic);
extern int total_actor_inventory_value(struct action_j_actor far *actor);
extern int offset_position(int row, int column,
                           int far *destination_row,
                           int far *destination_column,
                           int distance, int direction);
extern struct action_j_record far *create_word_record(
    int kind, int first, int second, int third, int fourth);
extern int insert_node_after(struct action_j_record far *record,
                             struct action_j_record far *secondary);
extern int move_actor_along_line(struct action_j_actor far *actor,
                                 struct action_j_record far *record);
extern int refresh_actor_view_edges(struct action_j_actor far *actor);
extern int actor_minimum_value(struct action_j_actor far *actor);

static char jump_flying[] = "you are flying and can't jump";
static char jump_levitated[] = "can't jump while levitated!";
static char jump_whoosh[] = "Whoosh!!!";
static char jump_tired[] = "you are tired, better wait";
static char jump_heavy[] = "too heavy to jump!";
static char jump_short[] = "you don't jump very far";
static char jump_far[] = "you leap some distance!";

int action_j(struct action_j_actor far *actor)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    struct action_j_record far *record;
    struct action_j_record far *secondary;
    int direction;
    int burden;
    register int displacement;
    register int resistance;

    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(jump_flying);
    } else if ((actor->state_flags & 0x20) != 0) {
        write_message_line(jump_levitated);
    } else {
        if (find_record_by_key_8(actor->effects, 0x89) != 0) {
            do {
                direction = random_below(9);
            } while (direction == 5);
        } else {
            direction = choose_actor_direction(actor);
        }

        if (direction != 0) {
            play_sound_effect(6);
            if (random_below(20) < 11)
                write_message_line(jump_whoosh);
            if (random_below(20) < 3) {
                create_at_head_8(actor, 0x97, 0, -1, 0x406, 0);
                write_message_line(jump_tired);
            }

            resistance = total_actor_effect(
                             actor, 0x406,
                             actor->stats->strength) / 3;
            if (random_below(100) >
                total_actor_effect(actor, 0x41e,
                                   actor->stats->resistance) * 2) {
                if (random_below(100) < 51)
                    --resistance;
                else
                    resistance -= 2;
            }

            burden = total_actor_inventory_value(actor);
            if (burden < 20)
                displacement = resistance * 20 + 20;
            else if (burden < 50)
                displacement = resistance * 20;
            else if (burden < 100)
                displacement = resistance * 20 - 20;
            else if (burden < 175)
                displacement = resistance * 20 - 40;
            else if (burden < 250)
                displacement = resistance * 20 - 60;
            else
                displacement = 0;

            if (displacement > 0)
                goto jump_ready;
            write_message_line(jump_heavy);
        }
    }
failed:
    return 0;

jump_ready:
    record = create_at_head_8(actor, 0x0b, 0, displacement, 0, 0);
    record->flags |= 1;
    row_pointer = &destination_row;
    column_pointer = &destination_column;
    offset_position(actor->row, actor->column,
                    row_pointer, column_pointer,
                    displacement / 40, direction);
    secondary = create_word_record(
        0x3f, 0, (destination_row << 8) | destination_column, 0, 0);
    insert_node_after(record, secondary);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, record);
    refresh_actor_view_edges(actor);
    if (actor->row == destination_row &&
        actor->column == destination_column)
        write_message_line(jump_short);
    else
        write_message_line(jump_far);
    actor->action_count += actor_minimum_value(actor);
    return 1;
}
