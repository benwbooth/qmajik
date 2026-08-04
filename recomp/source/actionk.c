#include "gstate.h"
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

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
#define kick_column_delta ((int far *)(&nd000a - 20))
#define kick_row_delta ((int far *)(&nd000a))
#define kick_map \
    (*(kick_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define kick_display_map \
    (*(kick_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 315U))
#define kick_current_actor \
    (*(struct kick_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define special_object_lists \
    (*(struct kick_record far * far * far *)&actor_detach_error)
#define special_actor_lists \
    (*(struct kick_actor far * far * far *) \
         (&actor_detach_error + 4U))
extern char far *action_blocked_message;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))

extern int write_message_line(char far *message);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int choose_actor_direction(struct kick_actor far *actor);
extern int resolve_actor_attack(struct kick_actor far *actor,
                                struct kick_actor far *target);
#endif
extern int play_sound_effect(int effect);
extern int random_below(int upper);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *destroy_actor(void far *actor);
extern int actor_minimum_value(void far *actor);
#endif
extern int clear_screen_entries(void);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
extern int detach_object_chain(void far *record);
extern int position_in_bounds(int row, int column);
extern int create_effect406(void far *actor, void far *source, int row, int column);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *remove_actor_record(void far *actor, void far *source);
extern int detach_and_free_object_run(void far *owner, void far *record);
#endif
extern int visit_chained_owner_actions(void far *owner, int kind);

#ifdef QMAJIK_NATIVE_DATA_C172
#define kick_flying ((char near *)&nd006 + 1163)
#define kick_monster ((char near *)&nd006 + 1193)
#define kick_off_balance ((char near *)&nd006 + 1214)
#define kick_nothing ((char near *)&nd006 + 1234)
#define kick_what ((char near *)&nd006 + 1250)
#define kick_object ((char near *)&nd006 + 1261)
#define kick_ouch ((char near *)&nd006 + 1274)
#define kick_self_death ((char near *)&nd006 + 1283)
#define kick_explodes ((char near *)&nd006 + 1117)
#define kick_break_lock ((char near *)&nd006 + 1143)
#else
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
#endif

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

    if (actor == kick_current_actor &&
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
    target_row = actor->row + kick_row_delta[direction];
    target_column =
        actor->column + kick_column_delta[direction];

    if ((target = special_actor_lists[
             kick_map[target_row][target_column].actors]) != 0) {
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
        kick_map[target_row][target_column].objects];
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
    detach_object_chain(selected);
    selected->row = (unsigned char)target_row;
    selected->column = (unsigned char)target_column;
    direction = 0;
    while (position_in_bounds(target_row, target_column) != 0) {
        target_row += kick_row_delta[saved_direction];
        target_column +=
            kick_column_delta[saved_direction];
    }
    create_effect406(actor, selected, target_row, target_column);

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
        kick_display_map[selected->row][selected->column]
            .flags |= 1;
        remove_actor_record(selected, (void far *)1L);
        goto succeeded;
    }

    if ((found = find_record_by_key_8(selected->records, 0x57)) != 0 &&
        random_below(20) < 5) {
        play_sound_effect(9);
        write_message_line(kick_break_lock);
        detach_and_free_object_run(selected, found);
    }
    visit_chained_owner_actions(selected, 0x3ed);

succeeded:
    actor->action_count += actor_minimum_value(actor) / 3 + 1;

action_done:
    return 1;
}

#undef action_blocked_message
#undef special_actor_lists
#undef special_object_lists
#undef kick_current_actor
#undef kick_display_map
#undef kick_map
#undef kick_row_delta
#undef kick_column_delta
