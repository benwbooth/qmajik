/* K kick action recovered from MAJIK.EXE. */

struct kick_record {
    struct kick_record far *next;
    struct kick_record far *previous;
    unsigned int definition;
    unsigned char durability;
    char unused_000b[2];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int chain_flags;
    unsigned char kind;
    unsigned char group;
    struct kick_record far *records;
};

struct kick_stats {
    char unused_0000[0x10];
    int hit_points;
};

struct kick_actor {
    char unused_0000[0x14];
    struct kick_stats far *stats;
    char unused_0018[0x0c];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct kick_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct kick_cell kick_map_row[50];

struct kick_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct kick_display_cell kick_display_row[50];

struct kick_shared_state {
    char unused_0000[0x10];
    int direction_columns[10];
    int direction_rows[10];
    char unused_0038[0xd0];
    kick_map_row far *map;
    char unused_010c[0x2f];
    kick_display_row far *display_map;
    char unused_013f[4];
    struct kick_actor far *current_actor;
};

extern struct kick_shared_state special_shared;
extern struct kick_record far * far *special_object_lists;
extern struct kick_actor far * far *special_actor_lists;
extern char far *action_blocked_message;

extern int write_message_line(char far *message);
extern int choose_actor_direction(struct kick_actor far *actor);
extern int resolve_actor_attack(struct kick_actor far *actor,
                                struct kick_actor far *target);
extern int play_sound_effect(int effect);
extern int random_below(int upper);
extern void far *destroy_actor(struct kick_actor far *actor);
extern int actor_minimum_value(struct kick_actor far *actor);
extern int clear_screen_entries(void);
extern struct kick_record far *find_record_by_key_8(
    struct kick_record far *records, int kind);
extern int add_text_list_entry(struct kick_record far *record,
                               char far *suffix);
extern struct kick_record far *select_menu_list_record(
    char far *prompt, int silent);
extern int remove_movable_record(struct kick_record far *record);
extern int position_in_bounds(int row, int column);
extern int place_thrown_item(struct kick_actor far *actor,
                             struct kick_record far *record,
                             int row, int column);
extern void far *remove_actor_record(struct kick_record far *record,
                                     void far *announce_source);
extern int remove_owned_record(struct kick_record far *owner,
                               struct kick_record far *record);
extern int visit_kick_actions(struct kick_record far *record,
                              int wanted_kind);

static char kick_flying[] = "you are flying and can't kick";
static char kick_monster[] = "you kick the monster";
static char kick_off_balance[] = "you are off balance";
static char kick_nothing[] = "nothing to kick";
static char kick_what[] = "Kick what?";
static char kick_object[] = "you kick it!";
static char kick_ouch[] = "Yoweeeee!";
static char kick_self_death[] = "you kicked yourself to death";
static char kick_explodes[] = "it explodes in your face!";
static char kick_break_lock[] = "you break the lock!";

int action_k(struct kick_actor far *actor)
{
    int target_row;
    int target_column;
    struct kick_record far *selected;
    struct kick_record far *cursor;
    struct kick_record far *found;
    struct kick_actor far *target;
    register int direction;
    register int saved_direction;

    if (actor == special_shared.current_actor &&
        (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(kick_flying);
        goto failed;
    }

    direction = choose_actor_direction(actor);
    saved_direction = direction;
    if (direction == 0)
        goto failed;
    target_row = actor->row + special_shared.direction_rows[direction];
    target_column =
        actor->column + special_shared.direction_columns[direction];

    if ((target = special_actor_lists[
             special_shared.map[target_row][target_column].actors]) != 0) {
        if (resolve_actor_attack(actor, target) == 0)
            goto succeeded;
        write_message_line(kick_monster);
        play_sound_effect(5);
        target->stats->hit_points -= random_below(4);
        if (target->stats->hit_points < 0)
            destroy_actor(target);
        if (random_below(20) < 2) {
            write_message_line(kick_off_balance);
            actor->action_count += actor_minimum_value(actor);
        }
        goto succeeded;
    }

    selected = special_object_lists[
        special_shared.map[target_row][target_column].objects];
    if (selected == 0)
        goto nothing_to_kick;

    direction = 0;
    clear_screen_entries();
    cursor = selected;
    goto scan_condition;

scan_body:
    if (find_record_by_key_8(cursor->records, 0x55) == 0 &&
        (cursor->chain_flags & 0x10) == 0) {
        ++direction;
        add_text_list_entry(cursor, 0);
    }
    while (cursor != 0 && (cursor->chain_flags & 1) != 0)
        cursor = cursor->next;
    if (cursor != 0)
        cursor = cursor->next;

scan_condition:
    if (cursor != 0)
        goto scan_body;

    if (direction == 1)
        goto object_selected;
    selected = select_menu_list_record(kick_what, 0);
    if (selected != 0)
        goto object_selected;

nothing_to_kick:
    write_message_line(kick_nothing);

failed:
    return 0;

object_selected:
    play_sound_effect(5);
    write_message_line(kick_object);
    remove_movable_record(selected);
    selected->row = (unsigned char)target_row;
    selected->column = (unsigned char)target_column;
    direction = 0;
    while (position_in_bounds(target_row, target_column) != 0) {
        target_row += special_shared.direction_rows[saved_direction];
        target_column +=
            special_shared.direction_columns[saved_direction];
    }
    place_thrown_item(actor, selected, target_row, target_column);

    if (random_below(20) < 3) {
        write_message_line(kick_off_balance);
        actor->action_count += actor_minimum_value(actor);
    }
    if (random_below(20) < 4) {
        write_message_line(kick_ouch);
        actor->stats->hit_points -= random_below(3);
        if (actor->stats->hit_points < 0) {
            write_message_line(kick_self_death);
            destroy_actor(actor);
            goto action_done;
        }
    }

    selected->durability -= random_below(4);
    if (selected->durability < 0) {
        play_sound_effect(14);
        write_message_line(kick_explodes);
        special_shared.display_map[selected->row][selected->column]
            .flags |= 1;
        remove_actor_record(selected, (void far *)1L);
        goto succeeded;
    }

    if ((found = find_record_by_key_8(selected->records, 0x57)) != 0 &&
        random_below(20) < 5) {
        play_sound_effect(9);
        write_message_line(kick_break_lock);
        remove_owned_record(selected, found);
    }
    visit_kick_actions(selected, 0x3ed);

succeeded:
    actor->action_count += actor_minimum_value(actor) / 3 + 1;

action_done:
    return 1;
}
