#include "qapi.h"
#include "gstate.h"
/* Directional bash command. Recovered from MAJIK.EXE. */

enum bash_layout {
    BASH_SHARED_PREFIX_BYTES = 16,
    BASH_SHARED_IMAGE_STATE_BYTES = 208,
    BASH_SHARED_VIEW_EVENT_BYTES = 47,
    BASH_COLUMN_DELTA_BYTES = 20
};

enum bash_message_offset {
    BASH_FLYING_MESSAGE_OFFSET = 926,
    BASH_LEVITATED_MESSAGE_OFFSET = 951,
    BASH_TARGET_WITH_SHIELD_MESSAGE_OFFSET = 979,
    BASH_TARGET_MESSAGE_OFFSET = 1009,
    BASH_NOTHING_MESSAGE_OFFSET = 1022,
    BASH_PROMPT_OFFSET = 1038,
    BASH_WITH_SHIELD_MESSAGE_OFFSET = 1049,
    BASH_OUCH_MESSAGE_OFFSET = 1076,
    BASH_SELF_DEATH_MESSAGE_OFFSET = 1088,
    BASH_EXPLODES_MESSAGE_OFFSET = 1117,
    BASH_BREAK_LOCK_MESSAGE_OFFSET = 1143
};

enum bash_rule {
    BASH_CANCELLED_DIRECTION = 0,
    BASH_SHIELD_DAMAGE_ROLL = 8,
    BASH_UNARMED_DAMAGE_ROLL = 4,
    BASH_RECOIL_ROLL = 20,
    BASH_ACTOR_RECOIL_LIMIT = 3,
    BASH_OBJECT_RECOIL_LIMIT = 2,
    BASH_RECOIL_VARIANT_INDEX = 31,
    BASH_RECOIL_LEVEL_DIVISOR = 3,
    BASH_RECOIL_LEVEL_BONUS = 1,
    BASH_SELF_DAMAGE_ROLL = 20,
    BASH_SELF_DAMAGE_LIMIT = 4,
    BASH_SELF_DAMAGE_AMOUNT_ROLL = 3,
    BASH_LOCK_BREAK_ROLL = 20,
    BASH_LOCK_BREAK_LIMIT = 5,
    BASH_SINGLE_OBJECT_COUNT = 1,
    BASH_MOVE_COST_DIVISOR = 3,
    BASH_MOVE_COST_BONUS = 1,
    BASH_MENU_SHOW_INLINE_PROMPT = 0
};

enum bash_effect_identity {
    BASH_LOCK_EFFECT = 87
};

#define BASH_DESTROY_ANNOUNCE_SOURCE ((void far *)1L)

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define bash_column_delta \
    ((int far *)(&movement_and_startup_data - BASH_COLUMN_DELTA_BYTES))
#define bash_row_delta ((int far *)(&movement_and_startup_data))
#define bash_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define bash_display_map \
    (*(qmajik_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define special_actor_lists \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + QMAJIK_FAR_POINTER_BYTES))

#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int choose_actor_direction(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int resolve_actor_attack(qmajik_actor far *actor,
                                qmajik_actor far *target);
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int intercept_damage_with_shield();
#endif
#ifndef __clang__
extern void far *make_record(int kind, int strength, int magnitude, int tag, int handler);
#endif
#ifndef __clang__
extern int apply_definition_effect(qmajik_actor far *actor,
                                   qmajik_pool_record far *effect);
#endif
#ifndef __clang__
extern int free_record_chain(void far *record);
#endif
#ifndef __clang__
extern void far *destroy_actor(void far *actor);
#endif
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
#ifndef __clang__
extern void far *remove_actor_record(void far *actor, void far *source);
#endif
#ifndef __clang__
extern int detach_and_free_object_run(void far *owner, void far *record);
#endif
#ifndef __clang__
extern int run_tag_items(void far *owner, int kind);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int pace_after_effects(void far *actor);
#endif
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define bash_flying \
    ((char near *)&command_message_data + BASH_FLYING_MESSAGE_OFFSET)
#define bash_levitated \
    ((char near *)&command_message_data + BASH_LEVITATED_MESSAGE_OFFSET)
#define bash_target_with_shield \
    ((char near *)&command_message_data + \
     BASH_TARGET_WITH_SHIELD_MESSAGE_OFFSET)
#define bash_target \
    ((char near *)&command_message_data + BASH_TARGET_MESSAGE_OFFSET)
#define bash_nothing \
    ((char near *)&command_message_data + BASH_NOTHING_MESSAGE_OFFSET)
#define bash_what \
    ((char near *)&command_message_data + BASH_PROMPT_OFFSET)
#define bash_with_shield \
    ((char near *)&command_message_data + BASH_WITH_SHIELD_MESSAGE_OFFSET)
#define bash_ouch \
    ((char near *)&command_message_data + BASH_OUCH_MESSAGE_OFFSET)
#define bash_self_death \
    ((char near *)&command_message_data + BASH_SELF_DEATH_MESSAGE_OFFSET)
#define bash_explodes \
    ((char near *)&command_message_data + BASH_EXPLODES_MESSAGE_OFFSET)
#define bash_break_lock \
    ((char near *)&command_message_data + BASH_BREAK_LOCK_MESSAGE_OFFSET)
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

/* The 'B' command: bash the chosen direction. A creature there is
   attacked (d8 with an unbroken shield, else d4, with a 3-in-20 chance
   of a level-scaled recoil effect on either side). Otherwise a visible
   marker), uncontained object is chosen and battered: its quality
   drops by d8/d4, the basher may hurt himself, a lock may break, and a
   wrecked object explodes off the map. On-operate handlers
   run afterwards. */
int bash_direction(qmajik_actor far *actor)
{
    int target_column;
    qmajik_item far *selected_item;
    qmajik_item far *scan_item;
    qmajik_pool_record far *lock_record;
    qmajik_pool_record far *effect_record;
    qmajik_actor far *target_actor;
    register int direction_or_candidate_count; /* direction, then menu candidate count */
    register int target_row;

    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(bash_flying);
        goto bash_failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_LEVITATED) != 0) {
        write_message_line(bash_levitated);
        goto bash_failed;
    }
    direction_or_candidate_count = choose_actor_direction(actor);
    if (direction_or_candidate_count == BASH_CANCELLED_DIRECTION)
        goto bash_failed;

    target_row = actor->row + bash_row_delta[direction_or_candidate_count];
    target_column =
        actor->column + bash_column_delta[direction_or_candidate_count];

    if ((target_actor = special_actor_lists[
             bash_map[target_row][target_column].creature]) != 0) {
        if (resolve_actor_attack(actor, target_actor) == 0)
            goto bash_succeeded;
        play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
        if (actor->equipment_slots != 0 &&
            (selected_item = actor->equipment_slots[
                 QMAJIK_SHIELD_ARM_SLOT]) != 0 &&
            find_record_by_kind(selected_item->effects,
                                QMAJIK_EFFECT_BROKEN_SHIELD) == 0) {
            write_message_line(bash_target_with_shield);
            intercept_damage_with_shield(
                actor, random_below(BASH_SHIELD_DAMAGE_ROLL));
            target_actor->stats->hit_points -=
                random_below(BASH_SHIELD_DAMAGE_ROLL);
        } else {
            write_message_line(bash_target);
            target_actor->stats->hit_points -=
                random_below(BASH_UNARMED_DAMAGE_ROLL);
            if (random_below(BASH_RECOIL_ROLL) <
                BASH_ACTOR_RECOIL_LIMIT) {
                effect_record = make_record(
                    QMAJIK_MASTER_VARIANT_MARK | BASH_RECOIL_VARIANT_INDEX,
                    0,
                    actor->level / BASH_RECOIL_LEVEL_DIVISOR +
                        BASH_RECOIL_LEVEL_BONUS,
                    0, 0);
                apply_definition_effect(actor, effect_record);
                free_record_chain(effect_record);
            }
        }
        if (random_below(BASH_RECOIL_ROLL) < BASH_ACTOR_RECOIL_LIMIT) {
            effect_record = make_record(
                QMAJIK_MASTER_VARIANT_MARK | BASH_RECOIL_VARIANT_INDEX,
                0,
                actor->level / BASH_RECOIL_LEVEL_DIVISOR +
                    BASH_RECOIL_LEVEL_BONUS,
                0, 0);
            apply_definition_effect(target_actor, effect_record);
            free_record_chain(effect_record);
        }
        if (target_actor->stats->hit_points < 0)
            destroy_actor(target_actor);
        goto bash_succeeded;
    }

    selected_item = special_object_lists[
        bash_map[target_row][target_column].floor_list];
    if (selected_item == 0)
        goto nothing_to_bash;

    direction_or_candidate_count = 0;
    clear_screen_entries();
    scan_item = selected_item;
    goto continue_object_scan;

scan_visible_object:
    if ((effect_record = find_record_by_kind(
             scan_item->effects, QMAJIK_EFFECT_CONCEALED_ITEM)) == 0 &&
        (scan_item->flags & QMAJIK_ITEM_IN_PILE) == 0) {
        ++direction_or_candidate_count;
        add_text_list_entry(scan_item, 0);
    }
    while (scan_item != 0 &&
           (scan_item->flags & QMAJIK_ITEM_CHAINED) != 0)
        scan_item = scan_item->next;
    if (scan_item != 0)
        scan_item = scan_item->next;

continue_object_scan:
    if (scan_item != 0)
        goto scan_visible_object;

    scan_item = selected_item;
    if (direction_or_candidate_count == BASH_SINGLE_OBJECT_COUNT)
        goto object_selected;
    selected_item = select_menu_list_record(
        bash_what, BASH_MENU_SHOW_INLINE_PROMPT);
    if (selected_item != 0)
        goto selected_object;

nothing_to_bash:
    write_message_line(bash_nothing);

bash_failed:
    return 0;

selected_object:
    scan_item = selected_item;

object_selected:
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
    if (actor->equipment_slots != 0 &&
        (scan_item = actor->equipment_slots[
             QMAJIK_SHIELD_ARM_SLOT]) != 0 &&
        find_record_by_kind(scan_item->effects,
                            QMAJIK_EFFECT_BROKEN_SHIELD) == 0) {
        write_message_line(bash_with_shield);
        intercept_damage_with_shield(
            actor, random_below(BASH_SHIELD_DAMAGE_ROLL));
        selected_item->quality -= random_below(BASH_SHIELD_DAMAGE_ROLL);
    } else {
        write_message_line(bash_target);
        selected_item->quality -= random_below(BASH_UNARMED_DAMAGE_ROLL);
        if (random_below(BASH_RECOIL_ROLL) < BASH_OBJECT_RECOIL_LIMIT) {
            effect_record = make_record(
                QMAJIK_MASTER_VARIANT_MARK | BASH_RECOIL_VARIANT_INDEX,
                0,
                actor->level / BASH_RECOIL_LEVEL_DIVISOR +
                    BASH_RECOIL_LEVEL_BONUS,
                0, 0);
            apply_definition_effect(actor, effect_record);
            free_record_chain(effect_record);
        }
        if (random_below(BASH_SELF_DAMAGE_ROLL) < BASH_SELF_DAMAGE_LIMIT) {
            write_message_line(bash_ouch);
            actor->stats->hit_points -=
                random_below(BASH_SELF_DAMAGE_AMOUNT_ROLL);
            if (actor->stats->hit_points < 0) {
                write_message_line(bash_self_death);
                destroy_actor(actor);
                goto action_done;
            }
        }
    }

    if (selected_item->quality < 0) {
        play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
        write_message_line(bash_explodes);
        bash_display_map[selected_item->row][selected_item->column]
            .flags |= QMAJIK_TERRAIN_CHANGED;
        remove_actor_record(selected_item, BASH_DESTROY_ANNOUNCE_SOURCE);
    }

    if ((lock_record = find_record_by_kind(
             selected_item->effects, BASH_LOCK_EFFECT)) != 0 &&
        random_below(BASH_LOCK_BREAK_ROLL) < BASH_LOCK_BREAK_LIMIT) {
        play_sound_effect(QMAJIK_SOUND_PULSES_RANDOM);
        write_message_line(bash_break_lock);
        detach_and_free_object_run(selected_item, lock_record);
    }
    run_tag_items(selected_item, QMAJIK_TAG_ON_OPERATE);

bash_succeeded:
    actor->stored_moves += pace_after_effects(actor) /
                               BASH_MOVE_COST_DIVISOR +
                           BASH_MOVE_COST_BONUS;

action_done:
    return 1;
}

#undef special_actor_lists
#undef special_object_lists
#undef bash_display_map
#undef bash_map
#undef bash_row_delta
#undef bash_column_delta
