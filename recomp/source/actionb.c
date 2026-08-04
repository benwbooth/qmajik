#include "gstate.h"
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

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
#define bash_column_delta ((int far *)(&nd000a - 20))
#define bash_row_delta ((int far *)(&nd000a))
#define bash_map \
    (*(bash_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define bash_display_map \
    (*(bash_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 315U))
#define special_object_lists \
    (*(struct bash_record far * far * far *)&actor_detach_error)
#define special_actor_lists \
    (*(struct bash_actor far * far * far *) \
         (&actor_detach_error + 4U))

extern int write_message_line(char far *message);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int choose_actor_direction(struct bash_actor far *actor);
#endif
extern int resolve_actor_attack(struct bash_actor far *actor,
                                struct bash_actor far *target);
extern int play_sound_effect(int effect);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
#endif
extern int random_below(int upper);
extern int intercept_damage_with_shield();
extern void far *create_word_record(int first, int second, int third, int fourth, int fifth);
extern int apply_definition_effect(struct bash_actor far *actor,
                                   struct bash_record far *effect);
extern int recycle_node_chain(void far *record);
extern void far *destroy_actor(void far *actor);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record(char far *prompt, int silent);
extern void far *remove_actor_record(void far *actor, void far *source);
extern int detach_and_free_object_run(void far *owner, void far *record);
extern int visit_chained_owner_actions(void far *owner, int kind);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int actor_minimum_value(void far *actor);
#endif

#ifdef QMAJIK_NATIVE_DATA_C172
#define bash_flying ((char near *)&nd006 + 926)
#define bash_levitated ((char near *)&nd006 + 951)
#define bash_target_with_shield ((char near *)&nd006 + 979)
#define bash_target ((char near *)&nd006 + 1009)
#define bash_nothing ((char near *)&nd006 + 1022)
#define bash_what ((char near *)&nd006 + 1038)
#define bash_with_shield ((char near *)&nd006 + 1049)
#define bash_ouch ((char near *)&nd006 + 1076)
#define bash_self_death ((char near *)&nd006 + 1088)
#define bash_explodes ((char near *)&nd006 + 1117)
#define bash_break_lock ((char near *)&nd006 + 1143)
#else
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
#endif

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

    target_row = actor->row + bash_row_delta[direction];
    target_column =
        actor->column + bash_column_delta[direction];

    if ((target = special_actor_lists[
             bash_map[target_row][target_column].actors]) != 0) {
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
        bash_map[target_row][target_column].objects];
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
        bash_display_map[selected->row][selected->column]
            .flags |= 1;
        remove_actor_record(selected, (void far *)1L);
    }

    if ((found = find_record_by_key_8(selected->records, 0x57)) != 0 &&
        random_below(20) < 5) {
        play_sound_effect(9);
        write_message_line(bash_break_lock);
        detach_and_free_object_run(selected, found);
    }
    visit_chained_owner_actions(selected, 0x3ed);

succeeded:
    actor->action_count += actor_minimum_value(actor) / 3 + 1;

action_done:
    return 1;
}

#undef special_actor_lists
#undef special_object_lists
#undef bash_display_map
#undef bash_map
#undef bash_row_delta
#undef bash_column_delta
