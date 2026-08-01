/* Uppercase-D trap-disarming action recovered from MAJIK.EXE. */

struct disarm_record {
    struct disarm_record far *next;
    struct disarm_record far *linked;
    int kind;
    char unused_000a[2];
    unsigned int flags;
    char unused_000e[4];
    int amount;
};

struct disarm_item {
    struct disarm_item far *next;
    struct disarm_item far *previous;
    int kind;
    char unused_000a[6];
    unsigned int flags;
    unsigned char type;
    unsigned char category;
    struct disarm_record far *records;
};

struct disarm_stats {
    char unused_0000[7];
    unsigned char resistance;
};

struct disarm_actor {
    char unused_0000[8];
    struct disarm_record far *effects;
    char unused_000c[8];
    struct disarm_stats far *stats;
    char unused_0018[0x0c];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    unsigned char actor_flags;
    char unused_002e[2];
    unsigned char state_flags;
};

struct disarm_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct disarm_map_cell disarm_map_row[50];

struct disarm_shared_state {
    char unused_0000[0x10];
    int direction_columns[10];
    int direction_rows[10];
    char unused_0038[0xd0];
    disarm_map_row far *map;
    char unused_010c[0x37];
    struct disarm_actor far *current_actor;
};

extern struct disarm_shared_state special_shared;
extern struct disarm_item far * far *special_object_lists;
extern char far *action_blocked_message;

extern int write_message_line(char far *text);
extern struct disarm_record far *find_record_by_key_8(
    struct disarm_record far *records, int kind);
extern int choose_actor_direction(struct disarm_actor far *actor);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record(char far *prompt, int silent);
extern int play_sound_effect(int effect);
extern int random_below(int upper);
extern int total_actor_effect(struct disarm_actor far *actor,
                              int kind, int value);
extern int detach_and_free_object_run(struct disarm_item far *item,
                                      struct disarm_record far *record);
extern int visit_action_nodes(struct disarm_record far *records,
                              int wanted_kind, void far *context);
extern int actor_minimum_value(struct disarm_actor far *actor);

static char disarm_flying[] = "can't disarm traps while flying!";
static char disarm_confused[] = "too confused to disarm!";
static char disarm_nothing_available[] = "nothing to disarm";
static char disarm_prompt[] = "disarm what trap?";
static char disarm_nothing_chosen[] = "disarm nothing";
static char disarm_attempt[] = "you attempt to disarm it!";
static char disarm_success[] = "you disarm it!";

int action_d_upper(struct disarm_actor far *actor)
{
    int target_column;
    struct disarm_item far *selected;
    struct disarm_item far *item;
    struct disarm_record far *record;
    register int direction;
    register int target_row;

    if (special_shared.current_actor == actor &&
        (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
    } else if ((actor->state_flags & 0x10) != 0) {
        write_message_line(disarm_flying);
    } else if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        write_message_line(disarm_confused);
    } else {
        direction = choose_actor_direction(actor);
        if (direction != 0) {
            target_row = actor->row +
                         special_shared.direction_rows[direction];
            target_column = actor->column +
                            special_shared.direction_columns[direction];
            direction = 0;
            item = special_object_lists[
                special_shared.map[target_row][target_column].object_list];
            clear_screen_entries();
            while (item != 0) {
                if ((record = find_record_by_key_8(
                         item->records, 0x56)) != 0) {
                    if ((record = find_record_by_key_8(
                             item->records, 0x55)) == 0) {
                        ++direction;
                        add_text_list_entry(item, 0);
                    }
                }
                item = item->next;
            }
            if (direction == 0) {
                write_message_line(disarm_nothing_available);
            } else {
                selected = select_menu_list_record(disarm_prompt, 0);
                if (selected == 0) {
                    write_message_line(disarm_nothing_chosen);
                    goto failed;
                }
                goto selected_trap;
            }
        }
    }
failed:
    return 0;

selected_trap:
    play_sound_effect(0);
    write_message_line(disarm_attempt);
    if (random_below(100) <
        total_actor_effect(actor, 0x41e,
                           actor->stats->resistance) * 2) {
        play_sound_effect(9);
        write_message_line(disarm_success);
        record = find_record_by_key_8(selected->records, 0x56);
        while (record->linked != 0 &&
               (record->linked->flags & 1) != 0)
            record = record->linked;
        detach_and_free_object_run(selected, record);
    } else {
        visit_action_nodes(selected->records, 0x45e, actor);
        if ((actor->actor_flags & 0x80) == 0)
            visit_action_nodes(selected->records, 0x45f, actor);
    }
    if ((actor->actor_flags & 0x80) == 0)
        actor->action_count += actor_minimum_value(actor) * 2;
    return 1;
}
