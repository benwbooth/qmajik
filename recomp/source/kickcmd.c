#include "qapi.h"
#include "gstate.h"
/* Directional kick command. Recovered from MAJIK.EXE. */

enum kick_layout {
    KICK_STATE_PREFIX_BYTES = 16,
    KICK_IMAGE_STATE_BYTES = 208,
    KICK_VIEW_EVENT_BYTES = 47
};

#define KICK_COLUMN_DELTA_BYTES 20
#define KICK_ACTOR_LIST_POINTER_OFFSET 4U
#define KICK_DESTROY_SOURCE ((void far *)1L)

enum kick_message_offset {
    KICK_ACTION_BLOCKED_MENU_OFFSET = 20,
    KICK_EXPLODES_TEXT_OFFSET = 1117,
    KICK_BREAK_LOCK_TEXT_OFFSET = 1143,
    KICK_FLYING_TEXT_OFFSET = 1163,
    KICK_MONSTER_TEXT_OFFSET = 1193,
    KICK_OFF_BALANCE_TEXT_OFFSET = 1214,
    KICK_NOTHING_TEXT_OFFSET = 1234,
    KICK_PROMPT_OFFSET = 1250,
    KICK_OBJECT_TEXT_OFFSET = 1261,
    KICK_OUCH_TEXT_OFFSET = 1274,
    KICK_SELF_DEATH_TEXT_OFFSET = 1283
};

enum kick_rule {
    KICK_DAMAGE_ROLL_FACES = 4,
    KICK_MONSTER_BALANCE_ROLL_FACES = 20,
    KICK_MONSTER_BALANCE_ROLL_UNDER = 2,
    KICK_MOVE_BALANCE_ROLL_FACES = 20,
    KICK_MOVE_BALANCE_ROLL_UNDER = 3,
    KICK_SELF_HIT_ROLL_FACES = 20,
    KICK_SELF_HIT_ROLL_UNDER = 4,
    KICK_SELF_DAMAGE_ROLL_FACES = 3,
    KICK_ITEM_DAMAGE_ROLL_FACES = 4,
    KICK_LOCK_EFFECT_KIND = 87,
    KICK_LOCK_BREAK_ROLL_FACES = 20,
    KICK_LOCK_BREAK_ROLL_UNDER = 5,
    KICK_ACTION_COST_DIVISOR = 3,
    KICK_ACTION_COST_BASE = 1,
    KICK_SINGLE_CANDIDATE = 1
};

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define kick_column_delta \
    ((int far *)(&movement_and_startup_data - KICK_COLUMN_DELTA_BYTES))
#define kick_row_delta ((int far *)(&movement_and_startup_data))
#define kick_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define kick_display_map \
    (*(qmajik_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define kick_hero shared_game_state.hero
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define special_actor_lists \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + KICK_ACTOR_LIST_POINTER_OFFSET))
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define action_blocked_message \
    (*(char far * far *)(&menu_display_data + \
                         KICK_ACTION_BLOCKED_MENU_OFFSET))

#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int choose_actor_direction(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int resolve_actor_attack(qmajik_actor far *actor,
                                qmajik_actor far *target);
#endif
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern void far *destroy_actor(void far *actor);
#endif
#ifndef __clang__
extern int pace_after_effects(void far *actor);
#endif
#endif
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
#endif
#ifndef __clang__
extern int detach_object_chain(void far *record);
#endif
#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef __clang__
extern int start_item_flight(void far *actor, void far *item,
                             int row, int column);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern void far *remove_actor_record(void far *actor, void far *source);
#endif
#ifndef __clang__
extern int detach_and_free_object_run(void far *owner, void far *record);
#endif
#endif
#ifndef __clang__
extern int run_tag_items(void far *owner, int kind);
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define kick_flying \
    ((char near *)&command_message_data + KICK_FLYING_TEXT_OFFSET)
#define kick_monster \
    ((char near *)&command_message_data + KICK_MONSTER_TEXT_OFFSET)
#define kick_off_balance \
    ((char near *)&command_message_data + KICK_OFF_BALANCE_TEXT_OFFSET)
#define kick_nothing \
    ((char near *)&command_message_data + KICK_NOTHING_TEXT_OFFSET)
#define kick_what \
    ((char near *)&command_message_data + KICK_PROMPT_OFFSET)
#define kick_object \
    ((char near *)&command_message_data + KICK_OBJECT_TEXT_OFFSET)
#define kick_ouch \
    ((char near *)&command_message_data + KICK_OUCH_TEXT_OFFSET)
#define kick_self_death \
    ((char near *)&command_message_data + KICK_SELF_DEATH_TEXT_OFFSET)
#define kick_explodes \
    ((char near *)&command_message_data + KICK_EXPLODES_TEXT_OFFSET)
#define kick_break_lock \
    ((char near *)&command_message_data + KICK_BREAK_LOCK_TEXT_OFFSET)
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

/* The 'K' command: kick the chosen direction. A creature there takes
   d4 and may die; otherwise a visible, uncontained object is chosen,
   detached from its square and sent sliding along the kick direction
   (start_item_flight carries it toward the map edge). The kicker
   may lose his balance or hurt himself, the object loses d4 quality
   (gone when negative, with an explosion), a lock (kind 0x57) may
   break, and tag 0x3ed handlers run afterwards. */
int kick_direction(qmajik_actor far *actor)
{
    int target_row;
    int target_column;
    qmajik_item far *kicked_item;
    qmajik_item far *item_cursor;
    qmajik_pool_record far *lock_record;
    qmajik_actor far *target_actor;
    register int direction_or_candidate_count; /* direction, then menu candidate count */
    register int kick_direction_index;

    if (actor == kick_hero &&
        (actor->modes & QMAJIK_CREATURE_CASTING) != 0) {
        write_message_line(action_blocked_message);
        goto kick_failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(kick_flying);
        goto kick_failed;
    }

    direction_or_candidate_count = choose_actor_direction(actor);
    kick_direction_index = direction_or_candidate_count;
    if (direction_or_candidate_count == 0)
        goto kick_failed;
    target_row = actor->row + kick_row_delta[direction_or_candidate_count];
    target_column =
        actor->column + kick_column_delta[direction_or_candidate_count];

    if ((target_actor = special_actor_lists[
             kick_map[target_row][target_column].creature]) != 0) {
        if (resolve_actor_attack(actor, target_actor) == 0)
            goto kick_succeeded;
        write_message_line(kick_monster);
        play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
        target_actor->stats->hit_points -=
            random_below(KICK_DAMAGE_ROLL_FACES);
        if (target_actor->stats->hit_points < 0)
            destroy_actor(target_actor);
        if (random_below(KICK_MONSTER_BALANCE_ROLL_FACES) <
            KICK_MONSTER_BALANCE_ROLL_UNDER) {
            write_message_line(kick_off_balance);
            actor->stored_moves += pace_after_effects(actor);
        }
        goto kick_succeeded;
    }

    kicked_item = special_object_lists[
        kick_map[target_row][target_column].floor_list];
    if (kicked_item == 0)
        goto nothing_to_kick;

    direction_or_candidate_count = 0;
    clear_screen_entries();
    item_cursor = kicked_item;
    goto continue_item_scan;

scan_item_candidate:
    if (find_record_by_kind(item_cursor->effects,
                            QMAJIK_EFFECT_CONCEALED_ITEM) == 0 &&
        (item_cursor->flags & QMAJIK_ITEM_IN_PILE) == 0) {
        ++direction_or_candidate_count;
        add_text_list_entry(item_cursor, 0);
    }
    while (item_cursor != 0 &&
           (item_cursor->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
        item_cursor = item_cursor->next;
    if (item_cursor != 0)
        item_cursor = item_cursor->next;

continue_item_scan:
    if (item_cursor != 0)
        goto scan_item_candidate;

    if (direction_or_candidate_count == KICK_SINGLE_CANDIDATE)
        goto kick_selected_item;
    kicked_item = select_menu_list_record(kick_what, 0);
    if (kicked_item != 0)
        goto kick_selected_item;

nothing_to_kick:
    write_message_line(kick_nothing);

kick_failed:
    return 0;

kick_selected_item:
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
    write_message_line(kick_object);
    detach_object_chain(kicked_item);
    kicked_item->row = (unsigned char)target_row;
    kicked_item->column = (unsigned char)target_column;
    direction_or_candidate_count = 0;
    while (position_in_bounds(target_row, target_column) != 0) {
        target_row += kick_row_delta[kick_direction_index];
        target_column +=
            kick_column_delta[kick_direction_index];
    }
    start_item_flight(actor, kicked_item, target_row, target_column);

    if (random_below(KICK_MOVE_BALANCE_ROLL_FACES) <
        KICK_MOVE_BALANCE_ROLL_UNDER) {
        write_message_line(kick_off_balance);
        actor->stored_moves += pace_after_effects(actor);
    }
    if (random_below(KICK_SELF_HIT_ROLL_FACES) <
        KICK_SELF_HIT_ROLL_UNDER) {
        write_message_line(kick_ouch);
        actor->stats->hit_points -= random_below(KICK_SELF_DAMAGE_ROLL_FACES);
        if (actor->stats->hit_points < 0) {
            write_message_line(kick_self_death);
            destroy_actor(actor);
            goto action_done;
        }
    }

    kicked_item->quality -= random_below(KICK_ITEM_DAMAGE_ROLL_FACES);
    if (kicked_item->quality < 0) {
        play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
        write_message_line(kick_explodes);
        kick_display_map[kicked_item->row][kicked_item->column]
            .flags |= QMAJIK_TERRAIN_CHANGED;
        remove_actor_record(kicked_item, KICK_DESTROY_SOURCE);
        goto kick_succeeded;
    }

    if ((lock_record = find_record_by_kind(
             kicked_item->effects, KICK_LOCK_EFFECT_KIND)) != 0 &&
        random_below(KICK_LOCK_BREAK_ROLL_FACES) <
            KICK_LOCK_BREAK_ROLL_UNDER) {
        play_sound_effect(QMAJIK_SOUND_PULSES_RANDOM);
        write_message_line(kick_break_lock);
        detach_and_free_object_run(kicked_item, lock_record);
    }
    run_tag_items(kicked_item, QMAJIK_TAG_ON_OPERATE);

kick_succeeded:
    actor->stored_moves +=
        pace_after_effects(actor) / KICK_ACTION_COST_DIVISOR +
        KICK_ACTION_COST_BASE;

action_done:
    return 1;
}

#undef action_blocked_message
#undef special_actor_lists
#undef special_object_lists
#undef kick_hero
#undef kick_display_map
#undef kick_map
#undef kick_row_delta
#undef kick_column_delta
