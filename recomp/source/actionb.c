/* B bash action recovered from MAJIK.EXE. */

struct bash_record {
    struct bash_record far *next;
    struct bash_record far *previous;
    unsigned int definition;
    unsigned char durability;
    char unused_000b[2];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int chain_flags;
    unsigned char kind;
    unsigned char group;
    struct bash_record far *records;
};

struct bash_stats {
    char unused_0000[0x10];
    int hit_points;
};

struct bash_slot {
    char unused_0000[8];
    struct bash_record far *item;
};

struct bash_actor {
    char unused_0000[0x14];
    struct bash_stats far *stats;
    char unused_0018[4];
    struct bash_slot far *shield_slot;
    char unused_0020[4];
    int action_count;
    char unused_0026[2];
    unsigned char level;
    char unused_0029[2];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct bash_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct bash_cell bash_map_row[50];

struct bash_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct bash_display_cell bash_display_row[50];

struct bash_shared_state {
    char unused_0000[0x10];
    int direction_columns[10];
    int direction_rows[10];
    char unused_0038[0xd0];
    bash_map_row far *map;
    char unused_010c[0x2f];
    bash_display_row far *display_map;
};

extern struct bash_shared_state special_shared;
extern struct bash_record far * far *special_object_lists;
extern struct bash_actor far * far *special_actor_lists;

extern int write_message_line(char far *message);
extern int choose_actor_direction(struct bash_actor far *actor);
extern int resolve_actor_attack(struct bash_actor far *actor,
                                struct bash_actor far *target);
extern int play_sound_effect(int effect);
extern struct bash_record far *find_record_by_key_8(
    struct bash_record far *records, int kind);
extern int random_below(int upper);
extern int intercept_damage_with_shield(struct bash_actor far *actor,
                                        int amount);
extern struct bash_record far *create_word_record(
    int value_4, int value_8, int value_9, int value_7, int value_5);
extern int apply_definition_effect(struct bash_actor far *actor,
                                   struct bash_record far *effect);
extern int recycle_node_chain(struct bash_record far *effect);
extern void far *destroy_actor(struct bash_actor far *actor);
extern int clear_screen_entries(void);
extern int add_text_list_entry(struct bash_record far *record,
                               char far *suffix);
extern struct bash_record far *select_menu_list_record(
    char far *prompt, int silent);
extern void far *remove_actor_record(struct bash_record far *record,
                                     void far *announce_source);
extern int remove_owned_record(struct bash_record far *owner,
                               struct bash_record far *record);
extern int visit_bash_actions(struct bash_record far *record,
                              int wanted_kind);
extern int actor_minimum_value(struct bash_actor far *actor);

static char bash_flying[] = "can't bash while flying!";
static char bash_levitated[] = "can't bash while levitated!";
static char bash_target_with_shield[] =
    "you bash it with your shield!";
static char bash_target[] = "you bash it!";
static char bash_nothing[] = "nothing to bash";
static char bash_what[] = "Bash what?";
static char bash_with_shield[] = "you bash with your shield!";
static char bash_ouch[] = "owwwwwwwch!";
static char bash_self_death[] = "you bashed yourself to death";
static char bash_explodes[] = "it explodes in your face!";
static char bash_break_lock[] = "you break the lock!";

int action_b(struct bash_actor far *actor)
{
    int target_column;
    struct bash_record far *selected;
    struct bash_record far *cursor;
    struct bash_record far *found;
    struct bash_record far *effect;
    struct bash_actor far *target;
    register int direction;
    register int target_row;

    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(bash_flying);
        goto failed;
    }
    if ((actor->state_flags & 0x20) != 0) {
        write_message_line(bash_levitated);
        goto failed;
    }
    direction = choose_actor_direction(actor);
    if (direction == 0)
        goto failed;

    target_row = actor->row + special_shared.direction_rows[direction];
    target_column =
        actor->column + special_shared.direction_columns[direction];

    if ((target = special_actor_lists[
             special_shared.map[target_row][target_column].actors]) != 0) {
        if (resolve_actor_attack(actor, target) == 0)
            goto succeeded;
        play_sound_effect(5);
        if (actor->shield_slot != 0 &&
            (selected = actor->shield_slot->item) != 0 &&
            find_record_by_key_8(selected->records, 0x8e) == 0) {
            write_message_line(bash_target_with_shield);
            intercept_damage_with_shield(actor, random_below(8));
            target->stats->hit_points -= random_below(8);
        } else {
            write_message_line(bash_target);
            target->stats->hit_points -= random_below(4);
            if (random_below(20) < 3) {
                effect = create_word_record(
                    0x801f, 0, actor->level / 3 + 1, 0, 0);
                apply_definition_effect(actor, effect);
                recycle_node_chain(effect);
            }
        }
        if (random_below(20) < 3) {
            effect = create_word_record(
                0x801f, 0, actor->level / 3 + 1, 0, 0);
            apply_definition_effect(target, effect);
            recycle_node_chain(effect);
        }
        if (target->stats->hit_points < 0)
            destroy_actor(target);
        goto succeeded;
    }

    selected = special_object_lists[
        special_shared.map[target_row][target_column].objects];
    if (selected == 0)
        goto nothing_to_bash;

    direction = 0;
    clear_screen_entries();
    cursor = selected;
    goto scan_condition;

scan_body:
    if ((effect = find_record_by_key_8(cursor->records, 0x55)) == 0 &&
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

    cursor = selected;
    if (direction == 1)
        goto object_selected;
    selected = select_menu_list_record(bash_what, 0);
    if (selected != 0)
        goto selected_object;

nothing_to_bash:
    write_message_line(bash_nothing);

failed:
    return 0;

selected_object:
    cursor = selected;

object_selected:
    play_sound_effect(5);
    if (actor->shield_slot != 0 &&
        (cursor = actor->shield_slot->item) != 0 &&
        find_record_by_key_8(cursor->records, 0x8e) == 0) {
        write_message_line(bash_with_shield);
        intercept_damage_with_shield(actor, random_below(8));
        selected->durability -= random_below(8);
    } else {
        write_message_line(bash_target);
        selected->durability -= random_below(4);
        if (random_below(20) < 2) {
            effect = create_word_record(
                0x801f, 0, actor->level / 3 + 1, 0, 0);
            apply_definition_effect(actor, effect);
            recycle_node_chain(effect);
        }
        if (random_below(20) < 4) {
            write_message_line(bash_ouch);
            actor->stats->hit_points -= random_below(3);
            if (actor->stats->hit_points < 0) {
                write_message_line(bash_self_death);
                destroy_actor(actor);
                goto action_done;
            }
        }
    }

    if (selected->durability < 0) {
        play_sound_effect(14);
        write_message_line(bash_explodes);
        special_shared.display_map[selected->row][selected->column]
            .flags |= 1;
        remove_actor_record(selected, (void far *)1L);
    }

    if ((found = find_record_by_key_8(selected->records, 0x57)) != 0 &&
        random_below(20) < 5) {
        play_sound_effect(9);
        write_message_line(bash_break_lock);
        remove_owned_record(selected, found);
    }
    visit_bash_actions(selected, 0x3ed);

succeeded:
    actor->action_count += actor_minimum_value(actor) / 3 + 1;

action_done:
    return 1;
}
