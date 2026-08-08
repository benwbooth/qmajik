#define QMAJIK_TURBO_CALL_HEADER "typcall.h"
#include "qconst.h"
#include "cmddata.h"
#include "qapi.h"
/* Historical C1DE8 path, action, and effect translation unit. */

/* Private initialized-data storage; definitions remain in this TU. */
#include "typstore.h"
/*
 * These names belonged to separate source-local namespaces in the recovered
 * fragments.  Keep their declarations distinct while letting the linker
 * resolve each external back to the same historical symbol.
 */
#define byte path_byte
#define item_handler path_item_handler
/* ===== Begin inlined source: pathall.c ===== */
/* Original actor path-selection and item-dispatch translation unit. */


/* ===== Begin inlined source: tablink.c ===== */
#include "qapi.h"
#include "actors.h"
#include "bestdata.h"

/* Count the piles on an item chain: records whose flag word has the
   low bit set belong to the pile started by the record before them. */
int count_link_groups(qmajik_item far *record)
{
    int count;

    count = 0;
    while (record != 0) {
        ++count;
        while (record != 0 &&
               (record->flags & QMAJIK_ITEM_CHAINED) != 0)
            record = record->next;
        if (record != 0)
            record = record->next;
    }
    return count;
}
/* ===== End inlined source: tablink.c ===== */
/* ===== Begin inlined source: reactrnd.c ===== */
#include "qapi.h"
#include "bestdata.h"
#include "gstate.h"
/* Random visible-actor reaction recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#define reaction_actor_definitions bestiary_data.species

#include "typeview.h"

enum visible_reaction_choice {
    REACTION_SCREAM_CHOICE = 0,
    REACTION_SPIN_CHOICE = 2,
    REACTION_GROWL_CHOICE = 5,
    REACTION_MOAN_CHOICE = 11
};


/* Report a random reaction of a creature the hero's sight path reaches
   (never the hero itself).  The subject reads "The Human" when the
   creature carries a kind-0x43d effect and the hero has no kind-0x39
   effect, "It" when no unblocked line of sight exists, otherwise
   "The <kind name>".  One of thirteen reaction lines is appended; the
   scream / spin / growl / moan reactions (indexes 0, 2, 5, 11) also
   broadcast a position record around the creature. */
int visible_actor_reaction(qmajik_actor far *actor)
{
    register int choice;

    if (shared_game_state.hero != actor &&
        can_see_coordinate(shared_game_state.hero,
                                actor->row, actor->column) != 0) {
        if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CREATURE_DISGUISE) != 0 &&
            find_record_by_kind(shared_game_state.hero->effects,
                                QMAJIK_EFFECT_TRUE_SIGHT) == 0) {
            strcpy(shared_message_buffer,
                   type_catalog.text.disguised_actor_subject_text);
        } else {
            if (find_visible_actor(
                    shared_game_state.hero->row,
                    shared_game_state.hero->column,
                    actor->row, actor->column) == 0) {
                strcpy(shared_message_buffer,
                       type_catalog.text.distant_actor_subject_text);
            } else {
                strcpy(shared_message_buffer,
                       type_catalog.text.visible_actor_subject_prefix_text);
                strcat(
                    shared_message_buffer,
                    reaction_actor_definitions[actor->kind_index].name);
            }
        }

        choice = random_below(QMAJIK_REACTION_MESSAGE_COUNT) - 1;
        strcat(shared_message_buffer,
               type_catalog.reaction_messages[choice]);
        if (choice == REACTION_SCREAM_CHOICE ||
            choice == REACTION_SPIN_CHOICE ||
            choice == REACTION_GROWL_CHOICE ||
            choice == REACTION_MOAN_CHOICE)
            create_actor_position_record(actor);
        write_message_line(shared_message_buffer);
    }
    return 0;
}
/* ===== End inlined source: reactrnd.c ===== */
#undef reaction_actor_definitions
#undef shared_reaction_state

#define actor_record positioned_actor_record
/* ===== Begin inlined source: spawnpos.c ===== */
#include "qapi.h"
#include "actors.h"
/* Positioned temporary-record creation recovered from MAJIK.EXE. */


/* Broadcast a short-lived kind-0x8092 record (top bit set: the low bits
   index the master variant table) over a radius-12 area around the
   actor's square, then free it again; plays sound-effect mode 0x10
   first.  Called for the noisy visible-actor reactions. */
int create_actor_position_record(qmajik_actor far *actor)
{
    void far *record;

    play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
    record = make_record(QMAJIK_NOISE_EFFECT_KIND, 0,
                         QMAJIK_NOISE_EFFECT_MAGNITUDE, 0, 0);
    apply_bounded_area(record, QMAJIK_NOISE_EFFECT_RADIUS,
                       actor->row, actor->column);
    free_record_chain(record);
    return 0;
}
/* ===== End inlined source: spawnpos.c ===== */
#undef actor_record

#define actor_record walking_actor_record
#define action_record walking_action_record
#define shared_actor_state_record walking_shared_actor_state_record
/* ===== Begin inlined source: dirwalk.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor directed-walk update recovered from MAJIK.EXE. */

enum directed_walk_rule {
    QMAJIK_DIRECTED_WALK_ESCAPE_KEY = 27,
    QMAJIK_DIRECTED_WALK_DIRECTION_FACES = 9,
    QMAJIK_DIRECTED_WALK_DIRECTION_CENTER = 5,
    QMAJIK_DIRECTED_WALK_SCROLL_MODE = 4
};

/* Advance a directed walk (the running command) by one step.  Escape
   aborts it (removing the walk record and banking one move); confusion
   effect on the walker randomises the heading.  After a successful step
   the hero's view edges are refreshed and the view scrolled; the corridor
   logic in select_terrain_direction then stops the walk or turns it.
   Returns 0 only when the step itself failed. */
int update_actor_directed_walk(qmajik_actor far *actor,
                               qmajik_effect_record far *action)
{
    int move_result;
    int key;
    int adjustment;
    register int direction;

    if ((key = kbhit()) != 0 &&
        (key = getch()) == QMAJIK_DIRECTED_WALK_ESCAPE_KEY) {
        detach_and_free_effect(actor, action);
        ++actor->stored_moves;
        return 1;
    }

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        while ((direction = random_below(
                    QMAJIK_DIRECTED_WALK_DIRECTION_FACES)) ==
               QMAJIK_DIRECTED_WALK_DIRECTION_CENTER)
            ;
    } else {
        direction = action->magnitude;
    }

    move_result = object_attempt_step(actor, direction);
    if (move_result != 0) {
        if (shared_game_state.hero == actor)
            refresh_actor_view_edges(actor);
        adjustment = adjust_scrolling_view(actor->row, actor->column,
                                           direction,
                                           QMAJIK_DIRECTED_WALK_SCROLL_MODE,
                                           actor->glyph);
        if (adjustment != 0) {
            detach_and_free_effect(actor, action);
            return 1;
        }
    }

    if (move_result == 0) {
        detach_and_free_effect(actor, action);
        adjust_scrolling_view(actor->row, actor->column,
                              direction, QMAJIK_DIRECTED_WALK_SCROLL_MODE,
                              actor->glyph);
    } else {
        if ((adjustment =
                 select_terrain_direction(actor, action->magnitude)) < 0)
            detach_and_free_effect(actor, action);
        if (adjustment > 0)
            action->magnitude = adjustment;
        if (move_result != 0)
            return 1;
    }
    return 0;
}
/* ===== End inlined source: dirwalk.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef action_record
#undef actor_record

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_TYPE_SYSTEM
/* ===== Begin inlined source: gridcalc.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Grid-neighbourhood counts and the noticing roll recovered from MAJIK.EXE. */

enum grid_topology_rule {
    QMAJIK_FIRST_RING_DIRECTION = 1,
    QMAJIK_DIRECTION_RING_END = 9,
    QMAJIK_REQUIRED_KIND_TRANSITIONS = 4,
    QMAJIK_NOTICE_FIRST_DEPTH_BAND = 7,
    QMAJIK_NOTICE_SECOND_DEPTH_BAND = 12,
    QMAJIK_NOTICE_THIRD_DEPTH_BAND = 17,
    QMAJIK_NOTICE_FIRST_DEPTH_SCORE = 100,
    QMAJIK_NOTICE_SECOND_DEPTH_SCORE = 75,
    QMAJIK_NOTICE_THIRD_DEPTH_SCORE = 50,
    QMAJIK_NOTICE_DEEPEST_SCORE = 25
};

/* The topology code treats the canonical grid's list indexes as unsigned int. */
#define grid_cells shared_game_state.grid

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Count the neighbours of a kind-2 square whose own kind word is 2,
   walking the eight directions in ring order. */
int count_adjacent_kind_two(int row, int column)
{
    register int direction;
    register int count;
    int index;

    if (grid_cells[row].cells[column].terrain != QMAJIK_TERRAIN_OCCUPIED)
        return 0;
    direction = QMAJIK_FIRST_RING_DIRECTION;
    count = 0;
    for (index = QMAJIK_FIRST_RING_DIRECTION;
         index < QMAJIK_DIRECTION_RING_END; ++index) {
        if (grid_cells[shared_game_state.row_steps[direction] + row]
                .cells[shared_game_state.column_steps[direction] + column]
                .terrain ==
            QMAJIK_TERRAIN_OCCUPIED)
            ++count;
        direction = shared_game_state.direction_turns[direction].left_turn;
    }
    return count;
}

/* True when walking the ring around a kind-2 square crosses between
   kind 2 and kind 3-or-8 exactly four times. */
int has_four_kind_transitions(int row, int column)
{
    register int direction;
    register int count;
    int index;
    int second_kind;
    int first_kind;

    if (grid_cells[row].cells[column].terrain == QMAJIK_TERRAIN_OCCUPIED) {
        direction = QMAJIK_FIRST_RING_DIRECTION;
        count = 0;
        for (index = QMAJIK_FIRST_RING_DIRECTION;
             index < QMAJIK_DIRECTION_RING_END; ++index) {
            first_kind = grid_cells[
                             shared_game_state.row_steps[direction] + row]
                             .cells[shared_game_state.column_steps[direction] +
                                    column].terrain;
            second_kind =
                grid_cells[shared_game_state.row_steps[
                               shared_game_state.direction_turns[direction]
                                   .left_turn] + row]
                    .cells[shared_game_state.column_steps[
                               shared_game_state.direction_turns[direction]
                                   .left_turn] + column].terrain;
            if (first_kind == QMAJIK_TERRAIN_OCCUPIED &&
                (second_kind == QMAJIK_TERRAIN_WALLED ||
                 second_kind == QMAJIK_TERRAIN_WALL))
                ++count;
            if (second_kind == QMAJIK_TERRAIN_OCCUPIED &&
                (first_kind == QMAJIK_TERRAIN_WALLED ||
                 first_kind == QMAJIK_TERRAIN_WALL))
                ++count;
            direction = shared_game_state.direction_turns[direction].left_turn;
        }
        if (count == QMAJIK_REQUIRED_KIND_TRANSITIONS)
            return 1;
    }
    return 0;
}
#endif

/* The record-list table pointer at 0x40AD2 (floor_list_table + 8). */

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
/* The noticing roll (image 0x23760, catalog 17 NOTICING_ROLL): the
   magnitude of a kind-0x25 (light) record on the square's record list,
   plus a base that falls with depth (100/75/50/25 at levels
   <7/<12/<17/deeper). */
int noticing_roll(int row, int column)
{
    qmajik_effect_record far *node;
    register int notice_score;

    node = cell_record_lists.objects[grid_cells[row].cells[column].record_list];
    notice_score = 0;
    while (node != 0) {
        if (node->kind == QMAJIK_EFFECT_CELL_LIGHT) {
            notice_score += node->magnitude;
            break;
        }
        node = node->next;
    }
    if (shared_game_state.dungeon_level < QMAJIK_NOTICE_FIRST_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_FIRST_DEPTH_SCORE;
    else if (shared_game_state.dungeon_level <
             QMAJIK_NOTICE_SECOND_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_SECOND_DEPTH_SCORE;
    else if (shared_game_state.dungeon_level <
             QMAJIK_NOTICE_THIRD_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_THIRD_DEPTH_SCORE;
    else
        notice_score += QMAJIK_NOTICE_DEEPEST_SCORE;
    return notice_score;
}
#endif
/* ===== End inlined source: gridcalc.c ===== */
#undef current_level
#undef direction_links
#undef direction_rows
#undef direction_columns
#undef opposite_directions
#undef grid_cells
#undef QMAJIK_SEGMENT

/* ===== Begin inlined source: openadj.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Three-direction open-cell predicate recovered from MAJIK.EXE. */

extern int far direction_columns[];
extern int far direction_rows[];

/* Per-direction step tables in the game-state block: +0x10 column steps,
   +0x24 row steps (catalog 11). */
#define direction_columns shared_game_state.column_steps
#define direction_rows shared_game_state.row_steps
#define cell_is_open has_four_kind_transitions

#include "typeview.h"
/* Numpad-direction opposites (10 - direction). */
#define opposite_directions type_catalog.opposite_directions

/* Return 1 when at least two of three cells pass the open test: the
   cell itself and its neighbours toward `direction` and its opposite.
   One original dirpath caller omits `direction`; under the Turbo C calling
   convention this reads the adjacent caller-stack word. Pushing an explicit
   value changes the executable, so the recovered K&R ABI remains visible. */
int has_two_open_directions(row, column, direction)
int row;
int column;
int direction;
{
    register int count;
    register int test_direction;

    test_direction = direction;
    count = 0;
    count += cell_is_open(row, column);
    count += cell_is_open(
        row + direction_rows[test_direction],
        column + direction_columns[test_direction]);
    count += cell_is_open(
        row + direction_rows[opposite_directions[test_direction]],
        column + direction_columns[opposite_directions[test_direction]]);
    count = count < 2 ? 0 : 1;
    return count;
}
/* ===== End inlined source: openadj.c ===== */
#undef direction_rows
#undef direction_columns
#undef opposite_directions
/* ===== Begin inlined source: dirpath.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Directional terrain-path selection recovered from MAJIK.EXE. */

enum terrain_direction_result {
    TERRAIN_DIRECTION_STOP = -1,
    TERRAIN_DIRECTION_NONE = 0,
    TERRAIN_CLASS_TWO_WAY = 2,
    TERRAIN_CLASS_THREE_WAY = 3
};

#define dirpath_shared shared_game_state
#define classify_direction_terrain count_adjacent_kind_two
#define direction_position_is_valid has_four_kind_transitions
#define direction_path_flag has_two_open_directions

#include "typeview.h"
/* Numpad-direction opposites (10 - direction). */
#define direction_roots type_catalog.opposite_directions

/* Steer a directed walk standing at the actor's square and heading in
   `direction`.  Returns -1 to stop the walk: something lies on the
   current square whose chain has no concealed-item marker, a creature holds
   the square ahead, or the corridor/terrain rules refuse the move.
   Returns a positive direction to continue in — possibly a turn found
   by chaining through the turn-direction nodes when a wall or doorway
   (walled or wall terrain) is ahead.  The middle classify call on the square
   behind is made and its result discarded, as in the original. */
int select_terrain_direction(qmajik_actor far *actor,
                             register int direction)
{
    int terrain;
    int current_class;
    int forward_class;
    int path_flag;
    int second_direction;
    register int first_direction;

    if (floor_item_lists[
            dirpath_shared.grid[actor->row].cells[actor->column].floor_list] != 0) {
        if (find_record_by_kind(
                floor_item_lists[
                    dirpath_shared.grid[actor->row].cells[actor->column].floor_list]
                    ->effects,
                QMAJIK_EFFECT_CONCEALED_ITEM) == 0)
            return TERRAIN_DIRECTION_STOP;
    }

    if (cell_actor_lists[
            dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[direction]]
                .cells[actor->column +
                       dirpath_shared.column_steps[direction]]
                .creature] != 0)
        return TERRAIN_DIRECTION_STOP;

    terrain = dirpath_shared.grid[
        actor->row + dirpath_shared.row_steps[direction]]
        .cells[actor->column +
               dirpath_shared.column_steps[direction]].terrain;
    path_flag = direction_path_flag(actor->row, actor->column, direction);

    if (terrain == QMAJIK_TERRAIN_WALLED || terrain == QMAJIK_TERRAIN_WALL) {
        if (path_flag == 0)
            return TERRAIN_DIRECTION_STOP;

        first_direction = dirpath_shared.direction_turns[
            dirpath_shared.direction_turns[direction_roots[direction]].left_turn]
            .left_turn;
        if (dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[first_direction]]
                .cells[actor->column +
                       dirpath_shared.column_steps[first_direction]]
                .terrain != QMAJIK_TERRAIN_OCCUPIED)
            first_direction = TERRAIN_DIRECTION_NONE;

        if (first_direction == TERRAIN_DIRECTION_NONE) {
            first_direction = dirpath_shared.direction_turns[
                dirpath_shared.direction_turns[
                    dirpath_shared.direction_turns[direction_roots[direction]]
                        .left_turn]
                    .left_turn]
                .left_turn;
            if (dirpath_shared.grid[
                    actor->row + dirpath_shared.row_steps[first_direction]]
                    .cells[actor->column +
                           dirpath_shared.column_steps[first_direction]]
                    .terrain != QMAJIK_TERRAIN_OCCUPIED)
                first_direction = TERRAIN_DIRECTION_NONE;
        }

        second_direction = dirpath_shared.direction_turns[
            dirpath_shared.direction_turns[direction_roots[direction]].right_turn]
            .right_turn;
        if (dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[second_direction]]
                .cells[actor->column +
                       dirpath_shared.column_steps[second_direction]]
                .terrain == QMAJIK_TERRAIN_OCCUPIED)
            goto second_direction_found;

        second_direction = dirpath_shared.direction_turns[
            dirpath_shared.direction_turns[
                dirpath_shared.direction_turns[direction_roots[direction]].right_turn]
                .right_turn]
            .right_turn;
        if (dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[second_direction]]
                .cells[actor->column +
                       dirpath_shared.column_steps[second_direction]]
                .terrain != QMAJIK_TERRAIN_OCCUPIED)
            goto second_direction_missing;

second_direction_found:
        if (first_direction != TERRAIN_DIRECTION_NONE)
            return TERRAIN_DIRECTION_STOP;
        return second_direction;

second_direction_missing:
        if (first_direction == TERRAIN_DIRECTION_NONE)
            return TERRAIN_DIRECTION_STOP;
        return first_direction;
    }

    current_class = classify_direction_terrain(actor->row, actor->column);
    classify_direction_terrain(
        actor->row - dirpath_shared.row_steps[direction],
        actor->column - dirpath_shared.column_steps[direction]);
    forward_class = classify_direction_terrain(
        actor->row + dirpath_shared.row_steps[direction],
        actor->column + dirpath_shared.column_steps[direction]);

    if (path_flag != 0) {
        if (current_class == TERRAIN_CLASS_TWO_WAY)
            return direction;
        if (current_class == TERRAIN_CLASS_THREE_WAY &&
            forward_class == TERRAIN_CLASS_TWO_WAY)
            return direction;
        if (direction_position_is_valid(
                actor->row + dirpath_shared.row_steps[direction],
                actor->column + dirpath_shared.column_steps[direction]) == 0)
            return TERRAIN_DIRECTION_STOP;
        if (current_class < forward_class)
            return TERRAIN_DIRECTION_STOP;
    }
    if (path_flag != 0)
        return direction;
    if (direction_path_flag(
            actor->row + dirpath_shared.row_steps[direction],
            actor->column + dirpath_shared.column_steps[direction]) != 0)
        return TERRAIN_DIRECTION_STOP;
    return direction;
}
/* ===== End inlined source: dirpath.c ===== */
#undef dirpath_shared

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_TYPE_SYSTEM
/* ===== Begin inlined source: useitem.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
#include "events.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x1E9F1 (25F8:0B71).
 *
 * Selects an adjacent target and dispatches an item's actor, ground-object,
 * or empty-cell action through the game's definition-driven handler table.
 */

#define atol qmajik_unused_atol
#include <stdlib.h>
#undef atol

typedef int (far *item_handler)();
typedef int (far *pending_handler)();

/* A pointer table entry can be tested and copied as one ABI-sized value.
   This remains four bytes in the DOS model and widens with native pointers. */
typedef union item_action_actor_reference {
    qmajik_actor far *pointer;
    qmajik_pointer_bits bits;
} item_action_actor_reference;

typedef union item_action_item_reference {
    qmajik_item far *pointer;
    qmajik_pointer_bits bits;
} item_action_item_reference;

enum item_action_grid_part {
    ITEM_ACTION_FLOOR_GRID_PART = 0,
    ITEM_ACTION_ACTOR_GRID_PART = 2
};

enum item_action_rule {
    ITEM_ACTION_ADJACENT_DISTANCE = 1,
    ITEM_ACTION_ESCAPE_KEY = 27,
    ITEM_ACTION_TARGETING_MODE = 4,
    ITEM_ACTION_RECORD_HUNTING_STATE = 1
};

#define ITEM_ACTIONS_BLOCKED_MODE 0x20

extern int object_selection_state;
#define object_selection_state menu_display_data.entry_count

/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define current_actor \
    shared_game_state.hero
/* The 100x50 grid pointer (DGROUP+0x108, 0x40678). */
#define world_grid \
    shared_game_state.grid
/* Floor-list table pointer (0x40ACA) and creature-list table pointer
   (0x40ACE). */


typedef qmajik_actor pending_entity;

/* Contextual name for the canonical effect/item subject record. */
typedef qmajik_effect_record pending_subject;

/* Pool-record view: the queued command; its tag/strength words at
   +0x0e hold the subject pointer, +0x1a the magnitude to run with. */
typedef qmajik_event_record pending_command;

/* Game-state block view; only the hero pointer is read. */

#define pending_hero \
    shared_game_state.hero
/* The master variant table at 0x4CA50 (stride 0x21; +5 holds the
   variant's display-name pointer) and the handler table at 0x4E121. */
#define pending_definitions qmajik_action_catalog
#define pending_handlers \
    ((pending_handler far *)(qmajik_effect_handler_table))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM

/* Run a creature's queued command: announce the subject's variant name,
   swap the command's magnitude into the subject, call the subject's
   handler, restore the magnitude, and -- unless the creature is gone --
   advance its banked credit, set it hunting, and recycle the command. */
int apply_entity_pending_command(pending_entity far *entity)
{
    qmajik_pool_record far *subject;
    pending_command far *command;
    register int saved_magnitude;

    command = entity->pending_action;
    if (command == 0)
        report_cell_group_failure(cmd_pending_missing_command);

    subject = (qmajik_pool_record far *)command->third_argument;
    if (subject == 0)
        report_cell_group_failure(cmd_pending_missing_subject);

    saved_magnitude = subject->magnitude;
    if (subject->handler != 0) {
        refresh_actor_view_edges(pending_hero);
        play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
        write_message_line(pending_definitions[
            subject->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].name);
        subject->magnitude = command->integer_argument;
        pending_handlers[subject->handler](entity, subject);
        subject->magnitude = saved_magnitude;
    }

    if ((entity->state_flags & QMAJIK_CREATURE_GONE) == 0) {
        refresh_creature_panel(pending_hero);
        entity->stored_moves++;
        set_record_state(entity, ITEM_ACTION_RECORD_HUNTING_STATE);
        entity->pending_action = 0;
        free_event(command);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
#include "typeview.h"
#define dispatch_item_definitions qmajik_action_catalog
#define dispatch_item_handlers ((item_handler near *)type_catalog.effect_handlers)
#define invalid_actor_message type_catalog.text.touch_internal_error_text
#define current_actor_message type_catalog.text.touch_prompt_text
#define invalid_target_message type_catalog.text.target_too_far_text
#define retry_action_message type_catalog.text.touch_prompt_text
#define selection_failed_message type_catalog.text.action_aborted_text
#define blocked_action_message type_catalog.text.touch_location_prompt_text
#define missing_action_message type_catalog.text.levitated_cannot_touch_text
#define no_object_message type_catalog.text.nothing_to_touch_text
#define allocation_message type_catalog.text.none_text
#define clone_message type_catalog.text.not_wearing_anything_text
#define selection_prompt type_catalog.text.touch_prompt_text


/* Aim an item at an adjacent square and run its master-variant handlers
   (entry words +0x11 on the creature there, +0x0f on what lies there,
   +0x13 for the square itself); the hero gets a floor-or-equipment
   prompt ('f'/'e', escape cancels) and pile/inventory selection menus.
   Non-hero actors are charged a move's banked credit on success. */
int dispatch_item_action(qmajik_actor far *actor,
                         qmajik_pool_record far *item)
{
    item_action_item_reference cell_object;
    item_action_actor_reference cell_actor;
    int far *row_address;
    int far *column_address;
    int row;
    int column;
    int action;
    register int variant_index;
    register int handler_result;

    if (actor == 0) {
        write_message_line(invalid_actor_message);
        goto failed;
    }

    handler_result = 0;
choose_target:
    if (actor == current_actor)
        write_message_line(current_actor_message);
    row = 0;
    column = 0;
    row_address = &row;
    column_address = &column;
    if (actor == current_actor)
        adjust_scrolling_view(actor->row, actor->column,
                              0, ITEM_ACTION_TARGETING_MODE,
                              actor->glyph);
    if (!resolve_record_position(actor, row_address, column_address)) {
        if (actor != current_actor)
            goto failed;
selection_failure:
        write_message_line(selection_failed_message);
        goto failed;
    }

    if (actor != current_actor) {
        if (abs(row - actor->row) >
                ITEM_ACTION_ADJACENT_DISTANCE) {
            write_message_line(invalid_target_message);
            goto failed;
        }
        if (abs(column - actor->column) >
                ITEM_ACTION_ADJACENT_DISTANCE) {
            write_message_line(invalid_target_message);
            goto failed;
        }
    }
    if (abs(row - actor->row) >
            ITEM_ACTION_ADJACENT_DISTANCE)
        goto choose_target;
    if (abs(column - actor->column) >
            ITEM_ACTION_ADJACENT_DISTANCE)
        goto choose_target;

    variant_index = item->kind &
        QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (dispatch_item_definitions[variant_index].on_creature_handler != 0) {
        if ((cell_actor.bits =
                 ((item_action_actor_reference far *)cell_actor_lists)[
                     world_grid[row].cells[column].creature].bits) == 0)
            goto no_actor_handler;
        handler_result = dispatch_item_handlers[
            dispatch_item_definitions[variant_index].on_creature_handler](
            cell_actor.bits, item);
        if (actor == current_actor)
            goto succeeded;
        if (handler_result != 0)
            actor->stored_moves += pace_after_effects(actor);
        goto return_result;
    }

no_actor_handler:
    if (dispatch_item_definitions[variant_index].on_lying_handler != 0) {
      if (actor != current_actor) {
        if ((cell_object.bits =
                 ((item_action_item_reference far *)floor_item_lists)[
                     world_grid[row].cells[column].floor_list].bits) != 0)
            handler_result = dispatch_item_handlers[
                dispatch_item_definitions[variant_index].on_lying_handler](
                    cell_object.pointer, item);
        else if (dispatch_item_definitions[variant_index].always_handler != 0)
            handler_result = dispatch_item_handlers[
                dispatch_item_definitions[variant_index].always_handler](
                    item, row, column);
        if (handler_result == 0)
            goto failed;
        goto charge_turn;
      } else {
        action = 0;
        if ((cell_actor.bits =
                 ((item_action_actor_reference far *)cell_actor_lists)[
                     world_grid[row].cells[column].creature].bits) !=
                ((item_action_actor_reference far *)&current_actor)->bits)
            action = 'f';

prompt_action:
        while (action != 'f' && action != 'e') {
            write_message_line(blocked_action_message);
            action = getch();
            if (action == ITEM_ACTION_ESCAPE_KEY)
                goto failed;
        }

        if (action == 'f') {
            if (actor->modes &
                    ITEM_ACTIONS_BLOCKED_MODE)
                goto blocked;
            cell_object.pointer = floor_item_lists[
                world_grid[row].cells[column].floor_list];
            if (cell_object.pointer == 0) {
                if (dispatch_item_definitions[variant_index].always_handler != 0)
                    handler_result = dispatch_item_handlers[
                        dispatch_item_definitions[variant_index].always_handler](
                            item, row, column);
                if (handler_result != 0)
                    goto failed;
                goto no_object;
            }

            if (count_link_groups(cell_object.pointer) != 1) {
                clear_screen_entries();
                while (cell_object.pointer != 0) {
                    if (!(cell_object.pointer->flags &
                          QMAJIK_ITEM_IN_PILE)) {
                        if (find_record_by_kind(
                                cell_object.pointer->effects,
                                QMAJIK_EFFECT_CONCEALED_ITEM) == 0)
                            add_text_list_entry(cell_object.pointer,
                                                (char far *)0);
                    }
                    while (cell_object.pointer != 0 &&
                           (cell_object.pointer->flags &
                            QMAJIK_ITEM_CHAINED))
                        cell_object.pointer = cell_object.pointer->next;
                    if (cell_object.pointer != 0)
                        cell_object.pointer = cell_object.pointer->next;
                }
                if (object_selection_state == 0 &&
                    dispatch_item_definitions[variant_index].always_handler == 0)
                    goto no_object;
                goto acquire_object;
no_object:
                write_message_line(no_object_message);
                goto failed;
acquire_object:
                cell_object.pointer =
                    select_menu_list_record(selection_prompt, 0);
                if (cell_object.pointer == 0) {
                    write_message_line(allocation_message);
                    goto failed;
                }
            }
            handler_result = dispatch_item_handlers[
                dispatch_item_definitions[variant_index].on_lying_handler](
                    cell_object.pointer, item);
return_result:
            return handler_result;
        }

        clear_screen_entries();
        draw_actor_inventory(cell_actor.pointer, 0);
        cell_object.pointer = select_menu_list_record(selection_prompt, 0);
        if (object_selection_state == 0) {
            write_message_line(clone_message);
        } else if (cell_object.pointer == 0) {
            if (dispatch_item_definitions[variant_index].always_handler != 0)
                handler_result = dispatch_item_handlers[
                    dispatch_item_definitions[variant_index].always_handler](
                        item, row, column);
            if (handler_result != 0)
                goto failed;
            goto selection_failure;
        } else {
            cell_object.pointer->row = cell_actor.pointer->row;
            cell_object.pointer->column = cell_actor.pointer->column;
            handler_result = dispatch_item_handlers[
                dispatch_item_definitions[variant_index].on_lying_handler](
                    cell_object.pointer, item);
            goto succeeded;
        }
        goto failed;
      }
    }

    if ((actor->modes &
         ITEM_ACTIONS_BLOCKED_MODE) && actor == current_actor) {
blocked:
        write_message_line(missing_action_message);
failed:
        return 0;
    }
    if (dispatch_item_definitions[variant_index].always_handler != 0)
        dispatch_item_handlers[
            dispatch_item_definitions[variant_index].always_handler](
                item, row, column);
    if (actor == current_actor)
        goto succeeded;

charge_turn:
    actor->stored_moves += pace_after_effects(actor);
succeeded:
    return 1;
}
#endif

#undef object_selection_state
#undef pending_handlers
#undef pending_definitions
#undef pending_hero
#undef world_grid
#undef current_actor
/* ===== End inlined source: useitem.c ===== */
#undef object_selection_state
#undef world_grid
#undef current_actor
#undef QMAJIK_SEGMENT

/* ===== End inlined source: pathall.c ===== */
#undef item_handler
#undef byte

/* ===== Begin inlined source: actapply.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Definition-dispatched actor action application recovered from MAJIK.EXE. */

typedef qmajik_effect_record apply_action;

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
typedef int (far *apply_handler)();

#include "typeview.h"
#define apply_definitions type_catalog.action_definitions
#define apply_handlers \
    ((apply_handler near *)type_catalog.effect_handlers)

#define unavailable_apply_message type_catalog.text.action_aborted_text

/* Apply a definition-dispatched action: resolve the target square, walk
   the visible line toward it with strength 10 * effect-adjusted stat
   + 5 * level (at least 10), then run the definition's on-creature,
   on-lying, and always handlers at the square reached.  A non-hero
   actor that is still there banks the action's cost and reports 1. */
int apply_actor_action(qmajik_actor far *actor,
                       apply_action far *action)
{
    qmajik_item far *lying_record;
    qmajik_actor far *creature_record;
    int destination_row;
    int destination_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int adjusted_stat;
    int strength;
    int row;
    int column;
    int glyph;
    int handler_result;
    register unsigned int definition;
    register int actor_row;

    row = 0;
    column = 0;
    row_address = &row;
    column_address = &column;
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (shared_game_state.hero == actor)
            write_message_line(unavailable_apply_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(actor, QMAJIK_TAG_INTELLIGENCE,
                                       actor->stats->base_stats[
                                           QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]);
    strength = adjusted_stat * 10 + actor->level * 5;
    strength = strength < 10 ? 10 : strength;
    glyph = apply_definitions[action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    actor_row = actor->row;
    destination_row = *row_address;
    actor_column = actor->column;
    destination_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (shared_game_state.hero != actor) {
        if (walk_visible_coordinate_line(row_address, column_address,
                                         destination_row, destination_column,
                                         strength, glyph, 0) == 0)
            return 0;
    }
    else {
        walk_visible_coordinate_line(row_address, column_address,
                                     destination_row, destination_column,
                                     strength, glyph, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    handler_result = 0;
    if (apply_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = cell_actor_lists[
                 shared_game_state.grid[actor_row]
                     .cells[actor_column].creature]) != 0)
            handler_result = apply_handlers[
                apply_definitions[definition].on_creature_handler](
                    creature_record, action);
    }
    if (apply_definitions[definition].on_lying_handler != 0) {
        if ((lying_record = floor_item_lists[
                 shared_game_state.grid[actor_row]
                     .cells[actor_column].floor_list]) != 0)
            handler_result = apply_handlers[
                apply_definitions[definition].on_lying_handler](
                    lying_record, action);
    }
    if (apply_definitions[definition].always_handler != 0)
        handler_result = apply_handlers[
            apply_definitions[definition].always_handler](
                action, actor_row, actor_column);

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        shared_game_state.hero != actor) {
        actor->stored_moves += pace_after_effects(actor);
        return 1;
    }
    return handler_result;
}
/* ===== End inlined source: actapply.c ===== */
#undef apply_shared

/* ===== Begin inlined source: touch.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Actor touch-action setup recovered from MAJIK.EXE. */

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the travelling glyph is read here. */
#include "typeview.h"
#define target_kinds type_catalog.action_definitions

#define aborted_message type_catalog.text.action_aborted_text

/* Begin a touch action: resolve the target square, then trace the grid
   effect from the actor's square toward it with strength 10 * effect-
   adjusted stat + 5 * level (at least 10), drawing the variant's glyph
   and ignoring blocking terrain.  A non-hero actor that is still there
   banks the action's cost and reports 1. */
int begin_actor_touch(qmajik_actor far *actor,
                      qmajik_effect_record far *target)
{
    unsigned int destination_column;
    unsigned int actor_row;
    unsigned int actor_column;
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    int adjusted_stat;
    unsigned int position[2];
    unsigned char glyph;
    int trace_result;
    register int strength;
    register unsigned int destination_row;

    position[0] = 0;
    position[1] = 0;
    row_pointer = &position[0];
    column_pointer = &position[1];
    if (resolve_record_position(actor, row_pointer, column_pointer) == 0) {
        if (shared_game_state.hero == actor)
            write_message_line(aborted_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(actor, QMAJIK_TAG_INTELLIGENCE,
        actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]);
    strength = adjusted_stat * QMAJIK_TOUCH_STAT_MULTIPLIER +
               (unsigned int)actor->level * QMAJIK_TOUCH_LEVEL_MULTIPLIER;
    strength = strength < QMAJIK_TOUCH_MINIMUM_STRENGTH
                   ? QMAJIK_TOUCH_MINIMUM_STRENGTH : strength;

    glyph = target_kinds[target->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    actor_row = actor->row;
    destination_row = *row_pointer;
    actor_column = actor->column;
    destination_column = *column_pointer;
    *row_pointer = actor_row;
    *column_pointer = actor_column;
    trace_result = trace_grid_effect(target, row_pointer, column_pointer,
                               destination_row, destination_column, strength,
                               glyph, QMAJIK_TRACE_IGNORES_TERRAIN);

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        shared_game_state.hero != actor) {
        actor->stored_moves += pace_after_effects(actor);
        return 1;
    }
    return trace_result;
}
/* ===== End inlined source: touch.c ===== */
#undef shared_actor_state

/* ===== Begin inlined source: tracefx.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Grid-line effect tracing and callback dispatch recovered from MAJIK.EXE. */


typedef int (far *trace_handler)();

#include "typeview.h"
#define trace_definitions type_catalog.action_definitions
#define trace_handlers \
    ((trace_handler near *)type_catalog.effect_handlers)
#define trace_shared shared_game_state


/* Trace the effect line from *row/*column toward the target square:
   at every square reached, draw the glyph when the square is in view
   and the hero's sight path reaches it, then run the definition's
   on-creature, on-lying, and always handlers.  Blocking terrain (kind
   3 or 8) ends the trace unless ignore_terrain is set; each square
   costs 10 of remaining_range.  Returns the last handler handler_result. */
int trace_grid_effect(qmajik_pool_record far *source,
                      int far *row, int far *column,
                      int target_row, int target_column,
                      int remaining_range, int glyph,
                      int ignore_terrain)
{
    int row_difference;
    int column_difference;
    int row_step;
    int column_step;
    int terrain;
    int handler_result;
    unsigned int definition;
    int intercept;
    int direction;
    qmajik_item far *lying_record;
    qmajik_actor far *creature_record;
    register int row_magnitude;
    register int column_magnitude;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    row_difference = target_row - *row;
    column_difference = target_column - *column;
    row_magnitude = __abs__(row_difference);
    column_magnitude = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    handler_result = 0;
    intercept = (*row * column_difference * -1) +
                (*column * row_difference);

    /* Line shapes: 1 diagonal, 2 vertical, 4 horizontal,
       8 mostly-vertical, 0x10 mostly-horizontal. */
    if (row_magnitude == column_magnitude)
        direction = QMAJIK_LINE_DIAGONAL;
    if (column_magnitude > row_magnitude)
        direction = QMAJIK_LINE_COLUMN_MAJOR;
    if (row_magnitude > column_magnitude)
        direction = QMAJIK_LINE_ROW_MAJOR;
    if (row_magnitude == 0)
        direction = QMAJIK_LINE_VERTICAL;
    if (column_magnitude == 0)
        direction = QMAJIK_LINE_HORIZONTAL;

    row_magnitude = row_difference;
    column_magnitude = column_difference;
    while (row_difference != 0 || column_difference != 0) {
        switch (direction) {
        case QMAJIK_LINE_DIAGONAL:
            *row += row_step;
        case QMAJIK_LINE_VERTICAL:
            *column += column_step;
            break;
        case QMAJIK_LINE_HORIZONTAL:
            *row += row_step;
            break;
        case QMAJIK_LINE_COLUMN_MAJOR:
            *column += column_step;
            *row = (intercept - (*column * row_magnitude)) /
                   (column_magnitude * -1);
            break;
        case QMAJIK_LINE_ROW_MAJOR:
            *row += row_step;
            *column = ((*row * column_magnitude) + intercept) / row_magnitude;
            break;
        }

        if (position_is_in_view(*row, *column) == 0)
            goto trace_callbacks;
        if (can_see_coordinate(trace_shared.hero,
                                    *row, *column) == 0)
            goto trace_callbacks;

        if (glyph != 0) {
            moveto(
                (*row - trace_shared.view_top + 1) *
                    step_across,
                (*column - trace_shared.view_left + 1) *
                    step_down);
            trace_shared.glyph_echo.bytes[0] = (char)glyph;
            draw_game_text(effect_glyph_colour,
                           &trace_shared.glyph_echo.bytes[0]);
            trace_shared.screen_cells[*row].cells[*column].glyph = (char)glyph;
            trace_shared.screen_cells[*row].cells[*column].flags |=
                QMAJIK_TERRAIN_CHANGED;
        }

trace_callbacks:
        if (trace_definitions[definition].on_creature_handler != 0) {
            if ((creature_record = cell_actor_lists[
                     trace_shared.grid[*row].cells[*column].creature]) != 0)
                handler_result = trace_handlers[
                    trace_definitions[definition].on_creature_handler](
                        creature_record, source);
        }

        if (trace_definitions[definition].on_lying_handler != 0) {
            if ((lying_record = floor_item_lists[
                     trace_shared.grid[*row].cells[*column].floor_list]) != 0)
                handler_result = trace_handlers[
                    trace_definitions[definition].on_lying_handler](
                        lying_record, source);
        }

        if (trace_definitions[definition].always_handler != 0)
            handler_result = trace_handlers[
                trace_definitions[definition].always_handler](source,
                                                              *row,
                                                              *column);

        if (ignore_terrain == 0) {
            terrain = trace_shared.grid[*row].cells[*column].terrain;
            if (terrain == QMAJIK_TERRAIN_WALLED ||
                terrain == QMAJIK_TERRAIN_WALL)
                break;
        }

        if ((remaining_range -= QMAJIK_TRACE_RANGE_COST_PER_SQUARE) <= 0)
            break;
        row_difference = target_row - *row;
        column_difference = target_column - *column;
    }
    return handler_result;
}
/* ===== End inlined source: tracefx.c ===== */
#undef trace_graphics
#undef trace_shared
/* ===== Begin inlined source: effall.c ===== */
/* Original positioned and area-effect translation unit. */


/* ===== Begin inlined source: pathmark.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Straight-line map-square marking recovered from MAJIK.EXE. */
int cdecl __abs__(int operand);

enum line_path_shape {
    LINE_PATH_DIAGONAL = 1,
    LINE_PATH_VERTICAL = 2,
    LINE_PATH_HORIZONTAL = 4,
    LINE_PATH_MOSTLY_VERTICAL = 8,
    LINE_PATH_MOSTLY_HORIZONTAL = 16
};

/* +0x13b screen/terrain grid pointer and +0x108 grid pointer in the
   game-state block (catalog 11). */
#define map_marks \
    shared_game_state.screen_cells
#define grid_cells \
    shared_game_state.grid

/* Mark bit 2 of every screen-grid square along the line from the start
   toward the target, stopping at blocking terrain: kinds 3 and 8, or
   kind 8 only when pass_kind_three is set.  The area and spread passes
   later process and clear the marked squares. */
int mark_line_path(int start_row, int start_column,
                   int target_row, int target_column,
                   int pass_kind_three)
{
    register int row;
    register int column;
    int row_difference;
    int column_difference;
    int row_magnitude;
    int column_magnitude;
    int cell_kind;
    int intercept;
    int direction;
    int row_step;
    int column_step;

    column = start_column;
    row = start_row;
    map_marks[row].cells[column].flags |= QMAJIK_TERRAIN_SEEN;

    row_difference = target_row - row;
    column_difference = target_column - column;
    row_magnitude = __abs__(row_difference);
    column_magnitude = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    intercept = column_difference * row * -1 +
                row_difference * column;

    /* Select the exact stepping formula for the line's slope. */
    if (row_magnitude == column_magnitude)
        direction = LINE_PATH_DIAGONAL;
    if (column_magnitude > row_magnitude)
        direction = LINE_PATH_MOSTLY_VERTICAL;
    if (row_magnitude > column_magnitude)
        direction = LINE_PATH_MOSTLY_HORIZONTAL;
    if (row_magnitude == 0)
        direction = LINE_PATH_VERTICAL;
    if (column_magnitude == 0)
        direction = LINE_PATH_HORIZONTAL;

    row_magnitude = row_difference;
    column_magnitude = column_difference;
    while (row_difference != 0 || column_difference != 0) {
        switch (direction) {
        case LINE_PATH_DIAGONAL:
            row += row_step;
        case LINE_PATH_VERTICAL:
            column += column_step;
            break;
        case LINE_PATH_HORIZONTAL:
            row += row_step;
            break;
        case LINE_PATH_MOSTLY_VERTICAL:
            column += column_step;
            row = (intercept - row_magnitude * column) /
                  (column_magnitude * -1);
            break;
        case LINE_PATH_MOSTLY_HORIZONTAL:
            row += row_step;
            column = (column_magnitude * row + intercept) /
                     row_magnitude;
            break;
        }

        row_difference = target_row - row;
        column_difference = target_column - column;
        map_marks[row].cells[column].flags |= QMAJIK_TERRAIN_SEEN;
        cell_kind = grid_cells[row].cells[column].terrain;

        if (pass_kind_three == 0) {
            if (cell_kind == QMAJIK_TERRAIN_WALLED ||
                cell_kind == QMAJIK_TERRAIN_WALL)
                break;
        } else if (cell_kind == QMAJIK_TERRAIN_WALL) {
            break;
        }
    }
    return 0;
}
/* ===== End inlined source: pathmark.c ===== */
#undef grid_cells
#undef map_marks

#define compact_position chain_compact_position
#define effect_record chain_effect_record
#define type_definition chain_type_definition
/* ===== Begin inlined source: poschain.c ===== */
#include "qapi.h"
#include "records.h"
#include "effects.h"
#include "items.h"
/* Positioned record-chain application recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
#include "typeview.h"

/* Shared square reached by the current positioned chain. */
#define positioned_row type_catalog.positioned_row
#define positioned_column type_catalog.positioned_column

/* Apply every record of a chain at the position's square: each is
   spread over a radius of its amount divided by its variant's divisor;
   the run continues while flag bit 1 chains records together.  The
   square is parked in the shared positioned row/column words first. */
int apply_positioned_chain(qmajik_item far *position,
                           qmajik_pool_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = position->row;
    column = position->column;
    positioned_row = row;
    positioned_column = column;

    while (record != 0) {
        scaled_amount = record->magnitude /
            type_catalog.action_definitions
                [record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & QMAJIK_RECORD_HAS_AUXILIARY) == 0)
            break;
        record = record->next;
    }
    return 0;
}
#undef positioned_row
#undef positioned_column
/* ===== End inlined source: poschain.c ===== */
#undef type_definition
#undef effect_record
#undef compact_position

#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: posexec.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Positioned-record callback execution recovered from MAJIK.EXE. */

#include "posexec.h"

#if QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Run an action's handlers at a positioned record's own square: draw
   the definition's glyph when the square is in the hero's view and
   sight, then run the on-creature, on-lying, and always handlers.
   A freed record (flags 0x80) is skipped.  The position parameter is
   reused to hold the lying record, as in the original. */
int execute_position_callbacks(qmajik_item far *position,
                               qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    int handler_result;
    register unsigned int definition;
    register int row;
    int column;

    if (position->flags == QMAJIK_RECORD_FREED)
        return 0;

    row = position->row;
    column = position->column;
    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    handler_result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        can_see_coordinate(position_shared.hero,
                                row, column) != 0) {
        moveto(
            (position->row - position_shared.view_top + 1) *
                step_across,
            (position->column - position_shared.view_left + 1) *
                step_down);
        position_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(0, &position_shared.glyph_echo.bytes[0]);
        position_shared.screen_cells[position->row].cells[position->column].glyph =
            position_shared.glyph_echo.bytes[0];
        position_shared.screen_cells[position->row].cells[position->column].flags |= 1;
    }

    if (position_action_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = cell_actor_lists[
                 position_shared.grid[row].cells[column].creature]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_creature_handler](
                    creature_record, action);
    }

    if (position_action_definitions[definition].on_lying_handler != 0) {
        if ((position = floor_item_lists[
                 position_shared.grid[row].cells[column].floor_list]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_lying_handler](
                    position, action);
    }

    if (position_action_definitions[definition].always_handler != 0)
        handler_result = position_handlers[
            position_action_definitions[definition].always_handler](
                action, row, column);
    return handler_result;
}
#endif

#if QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Run an action's handlers at one marked map square (bit 2 of the
   screen-grid attribute): draw the definition's glyph when the square
   is in the hero's view and sight, run the on-creature, on-lying, and
   always handlers, then clear the mark. */
int execute_cell_position_callbacks(register int row, register int column,
                                    qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    void far *lying_record;
    int handler_result;

    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    if ((position_shared.screen_cells[row].cells[column].flags & 2) != 0) {
        if (glyph != 0 &&
            position_is_in_view(row, column) != 0 &&
            can_see_coordinate(position_shared.hero,
                                    row, column) != 0) {
            moveto(
                (row - position_shared.view_top + 1) *
                    step_across,
                (column - position_shared.view_left + 1) *
                    step_down);
            position_shared.glyph_echo.bytes[0] = glyph;
            draw_game_text(effect_glyph_colour,
                           &position_shared.glyph_echo.bytes[0]);
            position_shared.screen_cells[row].cells[column].glyph =
                position_shared.glyph_echo.bytes[0];
            position_shared.screen_cells[row].cells[column].flags |= 1;
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler != 0) {
            if ((creature_record = cell_actor_lists[
                     position_shared.grid[row].cells[column].creature]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler](
                        creature_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler != 0) {
            if ((lying_record = floor_item_lists[
                     position_shared.grid[row].cells[column].floor_list]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler](
                        lying_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler != 0)
            handler_result = position_handlers[position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler](
                    action, row, column);

        position_shared.screen_cells[row].cells[column].flags &=
            QMAJIK_CLEAR_BYTE_BIT_1_MASK;
    }
    return handler_result;
}
#endif
/* ===== End inlined source: posexec.c ===== */
#undef QMAJIK_PART

/* ===== Begin inlined source: itemexec.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Item-definition callback execution recovered from MAJIK.EXE. */

typedef int (far *item_handler)();

#include "typeview.h"
#define item_definitions type_catalog.action_definitions
#define item_handlers \
    ((item_handler near *)type_catalog.effect_handlers)

#define item_shared shared_game_state

/* Run an item's handlers at the actor's own square: draw the
   definition's glyph when the square is in the hero's view and sight,
   then run the on-creature handler on the actor itself, the on-lying
   handler on the square's floor chain, and the always handler.  An
   actor no longer there (state bit 0x80) is skipped. */
int execute_item_callbacks(qmajik_actor far *actor,
                           qmajik_pool_record far *item)
{
    unsigned char glyph;
    void far *lying_record;
    int handler_result;
    unsigned int definition;
    register int row;
    register int column;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 0;

    row = actor->row;
    column = actor->column;
    glyph = item_definitions[item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    handler_result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        can_see_coordinate(item_shared.hero, row, column) != 0) {
        moveto(
            (row - item_shared.view_top + 1) * step_across,
            (column - item_shared.view_left + 1) *
                step_down);
        item_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(effect_glyph_colour,
                       &item_shared.glyph_echo.bytes[0]);
        item_shared.screen_cells[row].cells[column].glyph =
            item_shared.glyph_echo.bytes[0];
        item_shared.screen_cells[row].cells[column].flags |= 1;
    }

    if (item_definitions[definition].on_creature_handler != 0)
        handler_result = item_handlers[
            item_definitions[definition].on_creature_handler](actor, item);

    if (item_definitions[definition].on_lying_handler != 0) {
        if ((lying_record = floor_item_lists[
                 item_shared.grid[row].cells[column].floor_list]) != 0)
            handler_result = item_handlers[
                item_definitions[definition].on_lying_handler](lying_record,
                                                               item);
    }

    if (item_definitions[definition].always_handler != 0)
        handler_result = item_handlers[
            item_definitions[definition].always_handler](item, row,
                                                         column);
    return handler_result;
}
/* ===== End inlined source: itemexec.c ===== */
#undef item_screen
#undef item_shared

#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: posexec.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
#include "display.h"
/* Positioned-record callback execution recovered from MAJIK.EXE. */

#include "posexec.h"

#if QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Run an action's handlers at a positioned record's own square: draw
   the definition's glyph when the square is in the hero's view and
   sight, then run the on-creature, on-lying, and always handlers.
   A freed record (flags 0x80) is skipped.  The position parameter is
   reused to hold the lying record, as in the original. */
int execute_position_callbacks(qmajik_item far *position,
                               qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    int handler_result;
    register unsigned int definition;
    register int row;
    int column;

    if (position->flags == QMAJIK_RECORD_FREED)
        return 0;

    row = position->row;
    column = position->column;
    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    handler_result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        can_see_coordinate(position_shared.hero,
                                row, column) != 0) {
        moveto(
            (position->row - position_shared.view_top + 1) *
                step_across,
            (position->column - position_shared.view_left + 1) *
                step_down);
        position_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(0, &position_shared.glyph_echo.bytes[0]);
        position_shared.screen_cells[position->row].cells[position->column].glyph =
            position_shared.glyph_echo.bytes[0];
        position_shared.screen_cells[position->row].cells[position->column].flags |= 1;
    }

    if (position_action_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = cell_actor_lists[
                 position_shared.grid[row].cells[column].creature]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_creature_handler](
                    creature_record, action);
    }

    if (position_action_definitions[definition].on_lying_handler != 0) {
        if ((position = floor_item_lists[
                 position_shared.grid[row].cells[column].floor_list]) != 0)
            handler_result = position_handlers[
                position_action_definitions[definition].on_lying_handler](
                    position, action);
    }

    if (position_action_definitions[definition].always_handler != 0)
        handler_result = position_handlers[
            position_action_definitions[definition].always_handler](
                action, row, column);
    return handler_result;
}
#endif

#if QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Run an action's handlers at one marked map square (bit 2 of the
   screen-grid attribute): draw the definition's glyph when the square
   is in the hero's view and sight, run the on-creature, on-lying, and
   always handlers, then clear the mark. */
int execute_cell_position_callbacks(register int row, register int column,
                                    qmajik_pool_record far *action)
{
    unsigned char glyph;
    void far *creature_record;
    void far *lying_record;
    int handler_result;

    glyph = position_action_definitions[
        action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    if ((position_shared.screen_cells[row].cells[column].flags & 2) != 0) {
        if (glyph != 0 &&
            position_is_in_view(row, column) != 0 &&
            can_see_coordinate(position_shared.hero,
                                    row, column) != 0) {
            moveto(
                (row - position_shared.view_top + 1) *
                    step_across,
                (column - position_shared.view_left + 1) *
                    step_down);
            position_shared.glyph_echo.bytes[0] = glyph;
            draw_game_text(effect_glyph_colour,
                           &position_shared.glyph_echo.bytes[0]);
            position_shared.screen_cells[row].cells[column].glyph =
                position_shared.glyph_echo.bytes[0];
            position_shared.screen_cells[row].cells[column].flags |= 1;
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler != 0) {
            if ((creature_record = cell_actor_lists[
                     position_shared.grid[row].cells[column].creature]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_creature_handler](
                        creature_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler != 0) {
            if ((lying_record = floor_item_lists[
                     position_shared.grid[row].cells[column].floor_list]) != 0)
                handler_result = position_handlers[position_action_definitions[
                    action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].on_lying_handler](
                        lying_record, action);
        }

        if (position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler != 0)
            handler_result = position_handlers[position_action_definitions[
                action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].always_handler](
                    action, row, column);

        position_shared.screen_cells[row].cells[column].flags &=
            QMAJIK_CLEAR_BYTE_BIT_1_MASK;
    }
    return handler_result;
}
#endif
/* ===== End inlined source: posexec.c ===== */
#undef QMAJIK_PART
#undef position_screen
#undef position_shared

#define effect_record dispatch_effect_record
#define effect_owner dispatch_effect_owner
#define kind_node dispatch_kind_node
#define kind_descriptor dispatch_kind_descriptor_record
#define dispatch_shared_state dispatch_kind_shared_state
/* ===== Begin inlined source: dispkind.c ===== */
/* Kind-descriptor half of the dispatch module, for the effect TU. */
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: dispatch.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Linked effect-handler dispatch recovered from MAJIK.EXE. */

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the handler word is read here. */
typedef int (far *effect_handler)(void far *record,
                                  qmajik_pool_record far *effect,
                                  int running_to_hit);

#if QMAJIK_PART == QMAJIK_PART_SECONDARY
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define effect_handlers \
    ((effect_handler far *)(qmajik_effect_handler_table))
#endif
typedef int (far *kind_handler)(void far *context,
                                qmajik_pool_record far *node);
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
#include "typeview.h"
#define kind_descriptors type_catalog.action_definitions
#define kind_handlers \
    ((kind_handler near *)type_catalog.effect_handlers)
#endif

#if QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Dispatch a record to its variant's handler (+0x0d of the 33-byte
   entry its kind selects), passing the acting creature in place of the
   caller's first argument. */
int dispatch_kind_descriptor(void far *source_context,
                             qmajik_pool_record far *node)
{
    kind_handlers[kind_descriptors[
        node->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].handler](
        shared_game_state.focus_actor, node);
    return 1;
}
#endif

#if QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Walk the owner's effect chain for kind-0x408 (to-hit family) records,
   letting each one's handler adjust the running value; the record pointer
   passes through untouched.
   Plays sound-effect mode 4 first and adds a final 1d2 to the total. */
int run_to_hit_handlers(void far *record, qmajik_item far *owner,
                        int base_to_hit)
{
    qmajik_pool_record far *effect;
    register int adjusted_to_hit;

    adjusted_to_hit = base_to_hit;
    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
    effect = owner->effects;
    while (effect != 0) {
        effect = find_record_by_kind(effect, QMAJIK_TAG_TO_HIT_BONUS);
        if (effect == 0)
            break;
        if (effect->handler != 0)
            adjusted_to_hit = effect_handlers[effect->handler](
                record, effect, adjusted_to_hit);
        if (effect != 0)
            effect = effect->next;
    }
    return QMAJIK_TO_HIT_BONUS_COMPLEMENT -
           random_below(QMAJIK_TO_HIT_BONUS_ROLL_FACES) +
           adjusted_to_hit;
}
#endif
/* ===== End inlined source: dispatch.c ===== */
/* ===== End inlined source: dispkind.c ===== */
#undef dispatch_shared
#undef dispatch_shared_state
#undef kind_descriptor
#undef kind_node
#undef effect_owner
#undef effect_record

/* ===== Begin inlined source: sight.c ===== */
#include "qapi.h"
#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x20357 (25F8:24D7).
 *
 * The function boundary, arguments, data offsets, calls, and control-flow
 * behavior are recovered from the executable.  This unit contains ordinary C
 * only and reproduces all 2,112 bytes after linker-selected fields are
 * accounted for.
 */

#include "majik.h"

/* Game-state slots (catalog 11): hero +0x143, screen grid +0x13b, view
   corner +0x114/+0x116, wipe image +0x110, parked glyph +0x60; the two
   pixel steps live in the display setup block (catalog 12). */
#define hero \
    shared_game_state.hero
#define terrain_table \
    shared_game_state.screen_cells
#define view_top shared_game_state.view_top
#define view_left shared_game_state.view_left
#define wipe_image \
    shared_game_state.view_wipe_image
#define parked_glyph shared_game_state.glyph_echo.bytes[0]


enum sight_ray_shape {
    SIGHT_RAY_DIAGONAL = 1,
    SIGHT_RAY_VERTICAL = 2,
    SIGHT_RAY_HORIZONTAL = 4,
    SIGHT_RAY_MOSTLY_VERTICAL = 8,
    SIGHT_RAY_MOSTLY_HORIZONTAL = 16
};

#define SQUARE (&terrain_table[row].cells[column])


#define WIPE_SQUARE()                                                       \
    putimage((row - view_top + 1) * step_across,                           \
             (column - view_left + 1) * step_down, wipe_image, 0)

#define KEEP_SQUARE_CURRENT()                                               \
    do {                                                                    \
        known = SQUARE->glyph;                                               \
        if (noticed && known == ' ')                                         \
            SQUARE->flags |= QMAJIK_TERRAIN_CHANGED;                        \
        if (SQUARE->flags & QMAJIK_TERRAIN_CHANGED) {                       \
            if (noticed) {                                                   \
                glyph = map_cell_glyph(row, column);                        \
                if (position_is_in_view(row, column)) {                     \
                    if (glyph != ' ') {                                     \
                        parked_glyph = glyph;                               \
                        if (known != glyph) {                               \
                            WIPE_SQUARE();                                  \
                            draw_game_text_at(                              \
                                0, (row - view_top + 1) * step_across,       \
                                (column - view_left + 1) * step_down,        \
                                &parked_glyph);                              \
                            SQUARE->glyph = glyph;                           \
                        }                                                   \
                        SQUARE->flags &= ~QMAJIK_TERRAIN_CHANGED;            \
                    } else {                                                \
                        WIPE_SQUARE();                                      \
                    }                                                       \
                } else {                                                    \
                    SQUARE->glyph = glyph;                                  \
                    SQUARE->flags &= ~QMAJIK_TERRAIN_CHANGED;               \
                }                                                           \
            } else {                                                        \
                if (position_is_in_view(row, column)) {                     \
                    if (known != QMAJIK_WALL_GLYPH)                         \
                        WIPE_SQUARE();                                      \
                    SQUARE->flags &= ~QMAJIK_TERRAIN_CHANGED;               \
                }                                                           \
                if (known != QMAJIK_WALL_GLYPH)                             \
                    SQUARE->glyph = ' ';                                    \
                noticed = 1;                                                 \
            }                                                               \
        }                                                                   \
        if (!noticed) {                                                      \
            known = SQUARE->glyph;                                          \
            if (known != ' ' && known != QMAJIK_WALL_GLYPH &&              \
                position_is_in_view(row, column)) {                         \
                SQUARE->glyph = ' ';                                        \
                WIPE_SQUARE();                                              \
            }                                                               \
        }                                                                   \
    } while (0)

/* Keep the screen grid current along one sight ray from the given
   square out to the ring square: each square is redrawn, wiped, or
   remembered as its visibility changes (noticed squares show their map
   glyph; squares back in the open are blanked).  A square is noticed
   when its noticing roll beats 100 minus the hero's stealth score; a
   blind hero (flag 0x80) notices nothing.  The ray stops at a square
   that blocks sight unless the hero sees through walls. */
int keep_sight_line_current(int row, int column,
                            int ring_row, int ring_column)
{
    int across;
    int down;
    int across_abs;
    int down_abs;
    int step_row;
    int step_column;
    int known;
    int cross;
    int shape;
    int noticed;
    int glyph;
    int blind;
    int through_walls;
    int notice_threshold;

    through_walls = blind = 0;
    if (hero->state_flags & QMAJIK_CREATURE_SEES_THROUGH_WALLS)
        through_walls = 1;
    if (hero->modes & QMAJIK_CREATURE_CANNOT_SEE)
        blind = 1;
    notice_threshold = effective_seeing(hero);
    notice_threshold = QMAJIK_PERCENT_ROLL_FACES - notice_threshold;

    noticed = 0;
    if (noticing_roll(row, column) > notice_threshold && !blind)
        noticed = 1;
    KEEP_SQUARE_CURRENT();

    across = ring_row - row;
    down = ring_column - column;
    across_abs = __abs__(across);
    down_abs = __abs__(down);
    step_row = across > 0 ? 1 : -1;
    step_column = down > 0 ? 1 : -1;
    cross = down * row * -1 + across * column;
    if (across_abs == down_abs)
        shape = SIGHT_RAY_DIAGONAL;
    if (down_abs > across_abs)
        shape = SIGHT_RAY_MOSTLY_VERTICAL;
    if (across_abs > down_abs)
        shape = SIGHT_RAY_MOSTLY_HORIZONTAL;
    if (across_abs == 0)
        shape = SIGHT_RAY_VERTICAL;
    if (down_abs == 0)
        shape = SIGHT_RAY_HORIZONTAL;
    across_abs = across;
    down_abs = down;

    while (across != 0 || down != 0) {
        switch (shape) {
        case SIGHT_RAY_DIAGONAL:
            row += step_row;
            column += step_column;
            break;
        case SIGHT_RAY_VERTICAL:
            column += step_column;
            break;
        case SIGHT_RAY_HORIZONTAL:
            row += step_row;
            break;
        case SIGHT_RAY_MOSTLY_VERTICAL:
            column += step_column;
            row = (cross - across_abs * column) / (down_abs * -1);
            break;
        case SIGHT_RAY_MOSTLY_HORIZONTAL:
            row += step_row;
            column = (down_abs * row + cross) / across_abs;
            break;
        }

        noticed = 0;
        if (noticing_roll(row, column) > notice_threshold && !blind)
            noticed = 1;
        KEEP_SQUARE_CURRENT();
        if (!through_walls && !cell_transmits_sight(row, column))
            break;
        across = ring_row - row;
        down = ring_column - column;
    }
    return 0;
}
/* ===== End inlined source: sight.c ===== */
#undef parked_glyph
#undef wipe_image
#undef step_down
#undef step_across
#undef view_left
#undef view_top
#undef terrain_table
#undef hero

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_TYPE_SYSTEM
/* ===== Begin inlined source: coreutil.c ===== */
#if !defined(QMAJIK_SEGMENT) || \
        QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
#define QMAJIK_FAR_STRING_IMPLEMENTATION 1
#endif
#include "qapi.h"
#include "gstate.h"
#include "records.h"
/* Small game-owned leaf routines recovered directly from MAJIK.EXE. */

#include "coredef.h"

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clamp a panel coordinate to the 0..34 band (shims: 0x56B0). */
int clamp_panel_row(int panel_row)
{
    panel_row = panel_row < 0 ? 0 : panel_row;
    panel_row = panel_row > CORE_PANEL_ROW_MAXIMUM
        ? CORE_PANEL_ROW_MAXIMUM
        : panel_row;
    return panel_row;
}

/* Clamp a panel coordinate to the 0..76 band (shims: 0x56DD). */
int clamp_panel_column(int panel_column)
{
    panel_column = panel_column < 0 ? 0 : panel_column;
    panel_column = panel_column > CORE_PANEL_COLUMN_MAXIMUM
        ? CORE_PANEL_COLUMN_MAXIMUM
        : panel_column;
    return panel_column;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
/* The item factory's byte clear (image 0xD5D1; catalog 17). */
int clear_bytes(char far *where, int count)
{
    int index;

    for (index = 0; index < count; ++index) {
        *where = 0;
        ++where;
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Clamp a map row to the 0..99 grid. */
int clamp_map_row(int map_row)
{
    map_row = map_row < 0 ? 0 : map_row;
    map_row = map_row > QMAJIK_LAST_MAP_ROW ? QMAJIK_LAST_MAP_ROW : map_row;
    return map_row;
}

/* Clamp a map column to the 0..49 grid. */
int clamp_map_column(int map_column)
{
    map_column = map_column < 0 ? 0 : map_column;
    map_column = map_column > QMAJIK_LAST_MAP_COLUMN
                     ? QMAJIK_LAST_MAP_COLUMN : map_column;
    return map_column;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* The runtime's own far string copy (image 0x1D058; catalog COPY_TO). */
int strcpy(char far *destination, char far *source)
{
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}

/* Far string append (image 0x1D08A; catalog APPEND_TO). */
int strcat(char far *destination, char far *source)
{
    while (*destination != 0)
        ++destination;
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Effect-total callback (image 0x21C84): add the record's magnitude to
   the running total.  The candidate the total is being computed for
   arrives as a far-pointer word pair and is not read. */
int record_value_plus(int candidate_offset, int candidate_segment,
                      qmajik_pool_record far *record, int amount)
{
    return record->magnitude + amount;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* Far string length (image 0x1D0CA; catalog MEASURE_STRING). */
int strlen(char far *text)
{
    int length;

    length = 0;
    while (*text != 0) {
        ++length;
        ++text;
    }
    return length;
}

/* Far string comparison: zero when equal, one otherwise. */
int text_different(char far *left, char far *right)
{
    while (*left != 0) {
        if (*left != *right)
            goto different;
        ++left;
        ++right;
    }
    if (*right == 0)
        return 0;
different:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
/* True inside the playable map area, rows 1..98 and columns 1..48
   (image 0x9854; catalog IN_BOUNDS). */
int position_in_bounds(int row, int column)
{
    return column <= CORE_INTERIOR_COLUMN_MAXIMUM && column >= 1 &&
           row <= CORE_INTERIOR_ROW_MAXIMUM && row >= 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_CELL_LISTS
#define core_map_grid \
    shared_game_state.grid

/* Set a square's kind word to 2 (image 0xB980; catalog MARK_SQUARE).  Every
   recovered caller also supplies a level/context word, which this operation
   does not need. */
int mark_square(int row, int column, int ignored_level)
{
    core_map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
    return 0;
}

#undef core_map_grid
#endif

/* Creature-record view (catalog 3). */
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Clear mode bits on a creature, unless it is no longer there. */
int clear_other_flags(qmajik_actor far *record, unsigned char mask)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) == 0)
        record->modes &= ~mask;
    return 1;
}
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Roll `rolls` dice of `sides` faces onto a base (image 0x5923;
   catalog ROLL_DICE_POOL); zero faces returns the base alone. */
int roll_dice_total(int base, int rolls, int sides)
{
    int index;
    int total;

    total = 0;
    if (sides == 0)
        return base;
    for (index = 0; index < rolls; ++index)
        total += random_below(sides);
    return base + total;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_DISPLAY
/* Sweep the speaker from one frequency toward another in fixed steps. */
int play_tone_sweep(qmajik_speaker_frequency frequency,
                    qmajik_speaker_frequency end,
                    qmajik_tone_delay duration, int step)
{
    for (; frequency < end; frequency = frequency + step) {
        sound(frequency);
        delay(duration);
    }
    nosound();
    return 0;
}

/* Alternate two speaker tones a fixed number of times. */
int play_alternating_tones(qmajik_speaker_frequency first_frequency,
                           qmajik_speaker_frequency second_frequency,
                           qmajik_tone_delay duration, int repeats)
{
    int index;

    for (index = 0; index < repeats; ++index) {
        sound(first_frequency);
        delay(duration);
        sound(second_frequency);
        delay(duration);
    }
    nosound();
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Replace every character of a string with a random one from the
   58-character run starting at '@' (image 0xDECF). */
int randomize_text(char far *text)
{
    int index;

    for (index = 0; text[index] != 0; ++index) {
        text[index] = (char)random_below(CORE_RANDOM_TEXT_CHARACTER_COUNT) +
            '@';
    }
    return 0;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Decay a record's magnitude by a tenth each tick; unlink and recycle
   it from its square once the magnitude runs out. */
int decay_record(qmajik_pool_record far *owner,
                 qmajik_pool_record far *record)
{
    record->magnitude -= record->magnitude / CORE_RECORD_DECAY_DIVISOR;
    if (record->magnitude <= 0)
        unlink_and_recycle_record(owner);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Build a nibble-spaced mask of which of the record's three pointers
   and trailing word are set. */
unsigned int pointer_flag_mask(qmajik_event_record far *record)
{
    unsigned int pointer_mask;

    pointer_mask = 0;
    if (record->first_argument != 0)
        pointer_mask |= CORE_POINTER_SMALL_PRESENT;
    if (record->second_argument != 0)
        pointer_mask |= CORE_POINTER_MEDIUM_PRESENT;
    if (record->third_argument != 0)
        pointer_mask |= CORE_POINTER_LARGE_PRESENT;
    if (record->integer_argument != 0)
        pointer_mask |= CORE_POINTER_EXTRA_PRESENT;
    return pointer_mask;
}
#endif
#endif
/* ===== End inlined source: coreutil.c ===== */
#undef QMAJIK_SEGMENT

#define actor_record view_edge_actor_record
/* ===== Begin inlined source: viewedge.c ===== */
#include "qapi.h"
#include "actors.h"
/* Actor-centered map-edge refresh recovered from MAJIK.EXE. */

#define refresh_map_edge keep_sight_line_current

/* Refresh the actor's sight ring: run one sight ray from the actor to
   every edge square of the clamped 25-by-25 box around it (12 is the
   sight limit), keeping the screen grid current along each ray. */
int refresh_actor_view_edges(qmajik_actor far *actor)
{
    int top;
    int bottom;
    int left;
    int right;
    register int row;
    register int column;

    top = actor->row - QMAJIK_ACTOR_SIGHT_RADIUS;
    top = clamp_map_row(top);
    bottom = actor->row + QMAJIK_ACTOR_SIGHT_RADIUS;
    bottom = clamp_map_row(bottom);
    left = actor->column - QMAJIK_ACTOR_SIGHT_RADIUS;
    left = clamp_map_column(left);
    right = actor->column + QMAJIK_ACTOR_SIGHT_RADIUS;
    right = clamp_map_column(right);

    for (row = top; row <= bottom; ++row) {
        refresh_map_edge(actor->row, actor->column, row, left);
        refresh_map_edge(actor->row, actor->column, row, right);
    }
    for (column = left; column <= right; ++column) {
        refresh_map_edge(actor->row, actor->column, top, column);
        refresh_map_edge(actor->row, actor->column, bottom, column);
    }
    return 0;
}
/* ===== End inlined source: viewedge.c ===== */
#undef actor_record

/* ===== Begin inlined source: areafx.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Bounded radial action application recovered from MAJIK.EXE. */

typedef qmajik_effect_record area_action;

#define AREA_DEFINITION_DRAWS_BOUNDARY 0x10U

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the flag word is read here. */
/* Screen/terrain grid cell: glyph plus attribute bits; bit 2 is the
   scratch mark the boundary pass leaves and this pass consumes. */
/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */

#include "typeview.h"
#define area_definitions type_catalog.action_definitions

#define clamp_area_row clamp_map_row
#define clamp_area_column clamp_map_column
#define prepare_area_boundary mark_line_path
#define apply_area_cell execute_cell_position_callbacks

/* Apply an action over a square area around the centre: mark every
   line from the centre to the clamped box edges (the marks stop at
   blocking terrain), then visit the marked squares ring by ring from
   the centre outward, running the action's cell callbacks and clearing
   each mark.  The radius is capped at 5 for definitions past 5. */
int apply_bounded_area(area_action far *action, int radius,
                       int center_row, int center_column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int draw_boundary;
    int scan_column;
    register int distance;
    register int scan_row;

    minimum_row = center_row - radius;
    minimum_row = clamp_area_row(minimum_row);
    maximum_row = center_row + radius;
    maximum_row = clamp_area_row(maximum_row);
    minimum_column = center_column - radius;
    minimum_column = clamp_area_column(minimum_column);
    maximum_column = center_column + radius;
    maximum_column = clamp_area_column(maximum_column);

    if (radius > 4 && ((int)action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK) > 5)
        radius = 5;

    if ((area_definitions[
             (int)action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].flags &
         AREA_DEFINITION_DRAWS_BOUNDARY) == 0)
        draw_boundary = 0;
    else
        draw_boundary = 1;

    scan_row = minimum_row;
    while (scan_row <= maximum_row) {
        prepare_area_boundary(center_row, center_column, scan_row,
                              minimum_column, draw_boundary);
        prepare_area_boundary(center_row, center_column, scan_row,
                              maximum_column, draw_boundary);
        scan_row++;
    }
    scan_column = minimum_column;
    while (scan_column <= maximum_column) {
        prepare_area_boundary(center_row, center_column, minimum_row,
                              scan_column, draw_boundary);
        prepare_area_boundary(center_row, center_column, maximum_row,
                              scan_column, draw_boundary);
        scan_column++;
    }

    distance = 0;
    while (distance <= radius) {
        scan_row = center_row - distance;
        while (scan_row <= center_row + distance) {
            if (scan_row >= minimum_row && scan_row <= maximum_row) {
                if (center_column - distance >= minimum_column &&
                    (shared_game_state.screen_cells[scan_row].cells[center_column - distance].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(scan_row, center_column - distance,
                                    action);
                    shared_game_state.screen_cells[scan_row].cells[center_column - distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (center_column + distance <= maximum_column &&
                    (shared_game_state.screen_cells[scan_row].cells[center_column + distance].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(scan_row, center_column + distance,
                                    action);
                    shared_game_state.screen_cells[scan_row].cells[center_column + distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
            scan_row++;
        }

        scan_column = center_column - distance;
        while (scan_column <= center_column + distance) {
            if (scan_column >= minimum_column &&
                scan_column <= maximum_column) {
                if (center_row - distance >= minimum_row &&
                    (shared_game_state.screen_cells[center_row - distance].cells[scan_column].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(center_row - distance, scan_column,
                                    action);
                    shared_game_state.screen_cells[center_row - distance].cells[scan_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (center_row + distance <= maximum_row &&
                    (shared_game_state.screen_cells[center_row + distance].cells[scan_column].flags &
                         QMAJIK_DISPLAY_CELL_MARKED) != 0) {
                    apply_area_cell(center_row + distance, scan_column,
                                    action);
                    shared_game_state.screen_cells[center_row + distance].cells[scan_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
            scan_column++;
        }
        distance++;
    }
    return 0;
}
/* ===== End inlined source: areafx.c ===== */
#undef area_shared
/* ===== Begin inlined source: efsprd.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Definition-scaled map-effect spreading recovered from MAJIK.EXE. */

/* Contextual name for the canonical effect record being spread. */
typedef qmajik_effect_record spread_source;

#define SPREAD_DEFINITION_REVERSES_AMOUNT 0x80U
#define SPREAD_DEFINITION_DRAWS_BOUNDARY 0x10U

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
/* Screen/terrain grid cell: glyph plus attribute bits; bit 2 is the
   scratch mark the edge pass leaves and this pass consumes. */
#include "typeview.h"
#define spread_definitions type_catalog.action_definitions

/* +0x13b screen/terrain grid pointer in the game-state block. */
#define spread_map \
    shared_game_state.screen_cells
#define clamp_spread_row clamp_map_row
#define clamp_spread_column clamp_map_column
#define trace_spread_edge mark_line_path

/* Spread a map effect around a square: the radius is the source amount
   over the variant's divisor plus one (capped at 5 past definition 5),
   the polarity comes from flag 0x80.  Every line from the centre to the
   clamped box edges is marked (stopping at blocking terrain), then each
   marked square's kind record is adjusted by the amount and the mark
   cleared, ring by ring from the centre outward. */
int spread_map_effect(spread_source far *source, int row, int column)
{
    int radius;
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int effect_kind;
    int blocked;
    int definition;
    int polarity;
    int test_column;
    register int distance;
    register int test_row;

    radius = source->magnitude /
             spread_definitions[(int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor + 1;
    effect_kind =
        spread_definitions[(int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].effect_kind;
    definition = (int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (radius > 4 && ((int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK) > 5)
        radius = 5;

    if ((spread_definitions[definition].flags &
         SPREAD_DEFINITION_REVERSES_AMOUNT) != 0)
        polarity = 1;
    else
        polarity = -1;

    minimum_row = row - radius;
    minimum_row = clamp_spread_row(minimum_row);
    maximum_row = row + radius;
    maximum_row = clamp_spread_row(maximum_row);
    minimum_column = column - radius;
    minimum_column = clamp_spread_column(minimum_column);
    maximum_column = column + radius;
    maximum_column = clamp_spread_column(maximum_column);
    if ((spread_definitions[
             (int)source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].flags &
         SPREAD_DEFINITION_DRAWS_BOUNDARY) == 0)
        blocked = 0;
    else
        blocked = 1;

    for (test_row = minimum_row; test_row <= maximum_row; ++test_row) {
        trace_spread_edge(row, column, test_row, minimum_column, blocked);
        trace_spread_edge(row, column, test_row, maximum_column, blocked);
    }
    for (test_column = minimum_column;
         test_column <= maximum_column; ++test_column) {
        trace_spread_edge(row, column, minimum_row, test_column, blocked);
        trace_spread_edge(row, column, maximum_row, test_column, blocked);
    }

    for (distance = 0; distance <= radius; ++distance) {
        for (test_row = row - distance;
             test_row <= row + distance; ++test_row) {
            if (test_row >= minimum_row && test_row <= maximum_row) {
                if (column - distance >= minimum_column &&
                    (spread_map[test_row].cells[column - distance].flags & 2) != 0) {
                    update_cell_record_amount(test_row, column - distance,
                                              effect_kind, source->magnitude,
                                              polarity);
                    spread_map[test_row].cells[column - distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (column + distance <= maximum_column &&
                    (spread_map[test_row].cells[column + distance].flags & 2) != 0) {
                    update_cell_record_amount(test_row, column + distance,
                                              effect_kind, source->magnitude,
                                              polarity);
                    spread_map[test_row].cells[column + distance].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
        }

        for (test_column = column - distance;
             test_column <= column + distance; ++test_column) {
            if (test_column >= minimum_column &&
                test_column <= maximum_column) {
                if (row - distance >= minimum_row &&
                    (spread_map[row - distance].cells[test_column].flags & 2) != 0) {
                    update_cell_record_amount(row - distance, test_column,
                                              effect_kind, source->magnitude,
                                              polarity);
                    spread_map[row - distance].cells[test_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
                if (row + distance <= maximum_row &&
                    (spread_map[row + distance].cells[test_column].flags & 2) != 0) {
                    update_cell_record_amount(row + distance, test_column,
                                              effect_kind, source->magnitude,
                                              polarity);
                    spread_map[row + distance].cells[test_column].flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
                }
            }
        }
    }
    return 0;
}
/* ===== End inlined source: efsprd.c ===== */
#undef spread_map

#define map_cell amount_map_cell
#define map_row amount_map_row
#define display_cell amount_display_cell
#define display_row amount_display_row
#define shared_map_state_record amount_shared_map_state_record
/* ===== Begin inlined source: cellupd.c ===== */
#include "qapi.h"
#include "gstate.h"
/* General map-cell record amount update recovered from MAJIK.EXE. */

/* The amount operation wraps as an unsigned int word; the record itself is the
   canonical effect layout. */
typedef qmajik_effect_record unsigned_amount_record;


/* Adjust the kind record hanging on a square's record list: find it
   (creating and attaching a fresh one when missing), add amount times
   polarity (plus or minus one, passed as unsigned int) to its magnitude,
   detach it when the total reaches zero, and mark the square changed. */
int update_cell_record_amount(int row, int column, int kind,
                              unsigned int amount, unsigned int polarity)
{
    unsigned_amount_record far *record;
    if (position_in_bounds(row, column) != 0) {
        record = find_record_by_kind(
            cell_record_lists.objects[
                shared_game_state.grid[row].cells[column].record_list],
            kind);
        if (record == 0) {
            record = make_record(kind, 0, 0, 0, 0);
            add_node_chain_to_cell(row, column, record);
        }
        if (record != 0) {
            record->magnitude += amount * polarity;
            if (record->magnitude == 0)
                remove_cell_link(row, column, record);
        }
        shared_game_state.screen_cells[row].cells[column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }
    return 0;
}
/* ===== End inlined source: cellupd.c ===== */
#undef shared_map_state
#undef shared_map_state_record
#undef display_row
#undef display_cell
#undef map_row
#undef map_cell

#define compact_position wrapper_compact_position
#define actor_position wrapper_actor_position
#define effect_record wrapper_effect_record
#define type_definition wrapper_type_definition
/* ===== Begin inlined source: poswrap.c ===== */
#include "qapi.h"
#include "records.h"
#include "effects.h"
#include "gstate.h"
/* Adjacent coordinate/effect wrappers recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
#include "typeview.h"

/* Spread the effect around the item's square with radius amount over
   the variant's divisor, plus one. */
int apply_effect_at_compact_position(qmajik_item far *position,
                                     qmajik_pool_record far *effect)
{
    apply_bounded_area(
        effect,
        effect->magnitude /
                type_catalog.action_definitions
                    [effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor +
            1,
        position->row, position->column);
    return 0;
}

/* Spread a map effect at the creature's square. */
int apply_pair_at_actor_position(qmajik_actor far *actor,
                                 qmajik_effect_record far *source)
{
    spread_map_effect(source, actor->row, actor->column);
    return 1;
}

/* Spread the effect around the creature's square with radius amount
   over the variant's divisor, plus one. */
int apply_effect_at_actor_position(qmajik_actor far *actor,
                                   qmajik_pool_record far *effect)
{
    apply_bounded_area(
        effect,
        effect->magnitude /
                type_catalog.action_definitions
                    [effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor +
            1,
        actor->row, actor->column);
    return 1;
}

/* Spread a map effect at the item's square. */
int apply_pair_at_compact_position(qmajik_item far *position,
                                   qmajik_effect_record far *source)
{
    spread_map_effect(source, position->row, position->column);
    return 0;
}
/* ===== End inlined source: poswrap.c ===== */
#undef type_definition
#undef effect_record
#undef actor_position
#undef compact_position

/* ===== Begin inlined source: actexec.c ===== */
#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Actor-selected action execution recovered from MAJIK.EXE. */

/* Contextual name for the canonical effect record used as an action. */
typedef qmajik_effect_record action_item;

/* Head of the master variant-table entry (33 bytes, image 0x4CA50;
   catalog 7); the divisor and the travelling glyph are read here. */
#include "typeview.h"
#define action_definitions type_catalog.action_definitions
#define action_aborted_message type_catalog.text.action_aborted_text

/* Shared square reached by the current selected action. */
#define action_destination_row type_catalog.positioned_row
#define action_destination_column type_catalog.positioned_column

/* The hero pointer at game-state +0x143 (catalog 11). */
#define action_focus_actor \
    shared_game_state.hero
#define apply_action_item apply_bounded_area

/* Execute a selected action: resolve the target square, walk the
   visible line toward it with strength 10 * effect-adjusted stat
   + 5 * level (at least 10), park the reached square in the shared
   destination words, then apply each record of the action chain there
   (amount over its variant's divisor) while flag bit 1 chains the run
   on.  A non-hero actor banks the action's cost. */
int execute_selected_action(qmajik_actor far *actor,
                            action_item far *item)
{
    int destination_row;
    int destination_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int adjusted_stat;
    int item_amount;
    int walk_row;
    int walk_column;
    unsigned char glyph;
    register int strength;
    register int actor_row;

    walk_row = 0;
    walk_column = 0;
    row_address = &walk_row;
    column_address = &walk_column;
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (action_focus_actor == actor)
            write_message_line(action_aborted_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(
        actor, QMAJIK_TAG_INTELLIGENCE,
        actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]);
    strength = adjusted_stat * 10 + actor->level * 5;
    strength = strength < 10 ? 10 : strength;
    glyph =
        action_definitions[item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;

    actor_row = actor->row;
    destination_row = *row_address;
    actor_column = actor->column;
    destination_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (action_focus_actor != actor) {
        if (walk_visible_coordinate_line(
                row_address, column_address,
                destination_row, destination_column, strength,
                glyph, 0) == 0)
            return 0;
    } else {
        walk_visible_coordinate_line(row_address, column_address,
                                     destination_row, destination_column,
                                     strength, glyph, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    action_destination_row = actor_row;
    action_destination_column = actor_column;
    while (item != 0) {
        item_amount =
            item->magnitude /
            action_definitions[item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor;
        apply_action_item(item, item_amount, actor_row, actor_column);
        if ((item->flags & 2) == 0)
            break;
        item = item->next;
    }

    if (action_focus_actor != actor)
        actor->stored_moves += pace_after_effects(actor);
    return 1;
}
/* ===== End inlined source: actexec.c ===== */
#undef action_focus_actor
#undef action_destination_column
#undef action_destination_row
#undef action_definitions
/* ===== Begin inlined source: linewalk.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Bounded visible coordinate-line walk recovered from MAJIK.EXE. */

#define line_shared shared_game_state
#define refresh_line_actor_edges refresh_actor_view_edges

enum visible_line_rule {
    VISIBLE_LINE_STEP_COST = 10
};

/* Walk *row_pointer/*column_pointer along the line toward the target
   square, drawing the glyph on squares in the hero's view and sight;
   each square costs 10 of the budget.  Returns 0 when blocking terrain
   (kind 3 or 8) ends the walk, 1 otherwise; refreshes the hero's view
   edges when the hero is the acting creature. */
int walk_visible_coordinate_line(int far *row_pointer,
                                 int far *column_pointer,
                                 int target_row, int target_column,
                                 int budget, int glyph,
                                 int ignore_blocking_terrain)
{
    int delta_row;
    int delta_column;
    int row_step;
    int column_step;
    int line_constant;
    int direction;
    int terrain_kind;
    register int row_magnitude;
    register int column_magnitude;

    delta_row = target_row - *row_pointer;
    delta_column = target_column - *column_pointer;
    row_magnitude = __abs__(delta_row);
    column_magnitude = __abs__(delta_column);
    row_step = delta_row > 0 ? 1 : -1;
    column_step = delta_column > 0 ? 1 : -1;
    line_constant = *row_pointer * delta_column * -1 +
                    *column_pointer * delta_row;

    /* Line-shape bits record which coordinate dominates the walk. */
    if (row_magnitude == column_magnitude)
        direction = QMAJIK_LINE_SHAPE_DIAGONAL;
    if (column_magnitude > row_magnitude)
        direction = QMAJIK_LINE_SHAPE_COLUMN_MAJOR;
    if (row_magnitude > column_magnitude)
        direction = QMAJIK_LINE_SHAPE_ROW_MAJOR;
    if (row_magnitude == 0)
        direction = QMAJIK_LINE_SHAPE_SINGLE_ROW;
    if (column_magnitude == 0)
        direction = QMAJIK_LINE_SHAPE_SINGLE_COLUMN;

    row_magnitude = delta_row;
    column_magnitude = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        switch (direction) {
        case QMAJIK_LINE_SHAPE_DIAGONAL:
            *row_pointer += row_step;
        case QMAJIK_LINE_SHAPE_SINGLE_ROW:
            *column_pointer += column_step;
            break;
        case QMAJIK_LINE_SHAPE_SINGLE_COLUMN:
            *row_pointer += row_step;
            break;
        case QMAJIK_LINE_SHAPE_COLUMN_MAJOR:
            *column_pointer += column_step;
            *row_pointer =
                (line_constant - row_magnitude * *column_pointer) /
                (column_magnitude * -1);
            break;
        case QMAJIK_LINE_SHAPE_ROW_MAJOR:
            *row_pointer += row_step;
            *column_pointer =
                (column_magnitude * *row_pointer + line_constant) /
                row_magnitude;
            break;
        }

        if (position_is_in_view(*row_pointer, *column_pointer) != 0 &&
            can_see_coordinate(line_shared.hero,
                                    *row_pointer, *column_pointer) != 0 &&
            glyph != 0) {
            moveto(
                (*row_pointer - line_shared.view_top + 1) *
                    step_across,
                (*column_pointer - line_shared.view_left + 1) *
                    step_down);
            line_shared.glyph_echo.bytes[0] = glyph;
            line_shared.screen_cells[*row_pointer].cells[*column_pointer].glyph =
                line_shared.glyph_echo.bytes[0];
            draw_game_text(effect_glyph_colour,
                           &line_shared.glyph_echo.bytes[0]);
            line_shared.screen_cells[*row_pointer].cells[*column_pointer].flags |=
                QMAJIK_DISPLAY_CELL_CHANGED;
        }

        if (ignore_blocking_terrain == 0) {
            terrain_kind =
                line_shared.grid[*row_pointer].cells[*column_pointer].terrain;
            if (terrain_kind == QMAJIK_TERRAIN_WALLED ||
                terrain_kind == QMAJIK_TERRAIN_WALL)
                return 0;
        }

        if ((budget -= VISIBLE_LINE_STEP_COST) <= 0)
            break;
        delta_row = target_row - *row_pointer;
        delta_column = target_column - *column_pointer;
    }

    if (line_shared.focus_actor == line_shared.hero)
        refresh_line_actor_edges(line_shared.hero);
    return 1;
}
/* ===== End inlined source: linewalk.c ===== */
#undef line_screen
#undef line_shared

#define actor_record chain_actor_record
#define effect_record actor_chain_effect_record
#define type_definition actor_chain_type_definition
#define actor_state_record actor_chain_state_record
/* ===== Begin inlined source: acteff.c ===== */
#include "qapi.h"
#include "records.h"
#include "effects.h"
#include "gstate.h"
/* Positioned actor-effect chain application recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
#include "typeview.h"

/* Shared square reached by the current actor-effect chain. */
#define positioned_actor_row type_catalog.positioned_row
#define positioned_actor_column type_catalog.positioned_column

/* Apply every record of a chain at the actor's own square: each is
   spread over a radius of its amount divided by its variant's divisor;
   the run continues while flag bit 1 chains records together.  The
   square is parked in the shared positioned row/column words, and a
   non-hero actor banks the action's cost. */
int apply_actor_effect_chain(qmajik_actor far *actor,
                             qmajik_pool_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    positioned_actor_row = row;
    positioned_actor_column = column;

    while (record != 0) {
        scaled_amount = record->magnitude /
            type_catalog.action_definitions
                [record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & QMAJIK_RECORD_HAS_AUXILIARY) == 0)
            break;
        record = record->next;
    }
    if (shared_game_state.hero != actor)
        actor->stored_moves += pace_after_effects(actor);
    return 1;
}
/* ===== End inlined source: acteff.c ===== */
#undef actor_state
#undef apply_positioned_amount
#undef actor_state_record
#undef type_definition
#undef effect_record
#undef actor_record
#undef TYPE_ACTION_MESSAGE

/* ===== End inlined source: effall.c ===== */
