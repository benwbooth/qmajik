#include "qapi.h"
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

enum item_action_layout {
    ITEM_ACTION_RECORD_KIND_OFFSET = 8,
    ITEM_ACTION_RECORD_HANDLER_OFFSET = 10,
    ITEM_ACTION_RECORD_SUBJECT_OFFSET = 14,
    ITEM_ACTION_RECORD_FLAGS_OFFSET = 16,
    ITEM_ACTION_RECORD_MAGNITUDE_OFFSET = 18,
    ITEM_ACTION_RECORD_CONTENTS_OFFSET = 20,
    ITEM_ACTION_COMMAND_OFFSET = 32,
    ITEM_ACTION_STORED_MOVES_OFFSET = 36,
    ITEM_ACTION_ACTOR_ROW_OFFSET = 43,
    ITEM_ACTION_ACTOR_COLUMN_OFFSET = 44,
    ITEM_ACTION_ACTOR_STATE_OFFSET = 45,
    ITEM_ACTION_ACTOR_GLYPH_OFFSET = 46,
    ITEM_ACTION_ACTOR_MODES_OFFSET = 48,
    ITEM_ACTION_OBJECT_ROW_OFFSET = 13,
    ITEM_ACTION_OBJECT_COLUMN_OFFSET = 14,
    ITEM_ACTION_OBJECT_FLAGS_OFFSET = 16,
    ITEM_ACTION_COMMAND_MAGNITUDE_OFFSET = 26,
    ITEM_ACTION_VARIANT_NAME_OFFSET = 5,
    ITEM_ACTION_ACTOR_HANDLER_OFFSET = 17,
    ITEM_ACTION_OBJECT_HANDLER_OFFSET = 15,
    ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET = 19
};

enum item_action_grid_part {
    ITEM_ACTION_FLOOR_GRID_PART = 0,
    ITEM_ACTION_ACTOR_GRID_PART = 2
};

enum item_action_rule {
    ITEM_ACTION_ADJACENT_DISTANCE = 1,
    ITEM_ACTION_ESCAPE_KEY = 27,
    ITEM_ACTION_TARGETING_MODE = 4,
    ITEM_ACTION_RECORD_HUNTING_STATE = 1,
    ITEM_ACTION_MENU_COUNT_OFFSET = 3780,
    ITEM_ACTION_PENDING_COMMAND_MESSAGE_OFFSET = 455,
    ITEM_ACTION_PENDING_SUBJECT_MESSAGE_OFFSET = 460,
    ITEM_ACTION_INVALID_ACTOR_MESSAGE = 9695,
    ITEM_ACTION_CURRENT_ACTOR_MESSAGE = 9701,
    ITEM_ACTION_SELECTION_FAILED_MESSAGE = 9713,
    ITEM_ACTION_INVALID_TARGET_MESSAGE = 9721,
    ITEM_ACTION_BLOCKED_MESSAGE = 9745,
    ITEM_ACTION_MISSING_HANDLER_MESSAGE = 9797,
    ITEM_ACTION_NO_OBJECT_MESSAGE = 9843,
    ITEM_ACTION_ALLOCATION_MESSAGE = 9866,
    ITEM_ACTION_CLONE_MESSAGE = 9871
};

#define ITEM_ACTIONS_BLOCKED_MODE 0x20

#define LONG_AT(pointer, offset) \
    (*(volatile long far *)((char far *)(pointer) + (offset)))
/* Word of the 33-byte master variant entry (table at 0x4CA50). */
#define DEF_WORD(index, offset) \
    (*(int near *)((char near *)dispatch_item_definitions + \
                   (unsigned)(index) * QMAJIK_ITEM_VARIANT_BYTES + (offset)))
/* List head stored for the square's slot: grid entry part 0 = floor
   list, part 2 = creature list (row stride 400, entry 8 bytes). */
#define CELL_ADDRESS(table, row, column, part) \
    LONG_AT((table), (unsigned)QMAJIK_WORD_AT( \
        (char far *)world_grid + (unsigned)(row) * QMAJIK_GRID_ROW_BYTES + \
        (unsigned)(column) * QMAJIK_GRID_ENTRY_BYTES, (part)) * \
            QMAJIK_FAR_POINTER_BYTES)
#define CELL_POINTER(table, row, column, part) \
    QMAJIK_FAR_AT((table), (unsigned)QMAJIK_WORD_AT( \
        (char far *)world_grid + (unsigned)(row) * QMAJIK_GRID_ROW_BYTES + \
        (unsigned)(column) * QMAJIK_GRID_ENTRY_BYTES, (part)) * \
            QMAJIK_FAR_POINTER_BYTES)

extern int object_selection_state;
extern unsigned char far menu_display_data;
#define object_selection_state (*(int far *)(&menu_display_data + ITEM_ACTION_MENU_COUNT_OFFSET))

extern unsigned char floor_list_table;
/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define current_actor \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The 100x50 grid pointer (DGROUP+0x108, 0x40678). */
#define world_grid \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* Floor-list table pointer (0x40ACA) and creature-list table pointer
   (0x40ACE). */
#define map_object_heads (*(char far * near *)&floor_list_table)
#define map_actor_heads \
    (*(char far * near *)(&floor_list_table + QMAJIK_FAR_POINTER_BYTES))

#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int adjust_scrolling_view(int row, int column, int direction,
                                 int mode, unsigned char glyph);
#endif
#ifndef __clang__
extern int resolve_record_position();
#endif
#ifndef __clang__
extern int pace_after_effects(void far *actor);
#endif
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#ifndef __clang__
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
#ifndef __clang__
extern void draw_actor_inventory(char far *actor, int mode);
#endif
#ifndef __clang__
extern int getch(void);
#endif

typedef qmajik_actor pending_entity;

/* Contextual name for the canonical effect/item subject record. */
typedef qmajik_effect_record pending_subject;

/* Pool-record view: the queued command; its tag/strength words at
   +0x0e hold the subject pointer, +0x1a the magnitude to run with. */
typedef qmajik_event_record pending_command;

/* Game-state block view; only the hero pointer is read. */

extern unsigned char master_variant_table_end;
#define pending_hero \
    (*(pending_entity far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The master variant table at 0x4CA50 (stride 0x21; +5 holds the
   variant's display-name pointer) and the handler table at 0x4E121. */
#define pending_definitions \
    ((char far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define pending_handlers \
    ((pending_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
#ifndef __clang__
extern void report_cell_group_failure(char far *message);
#endif
#ifndef __clang__
extern int refresh_actor_view_edges();
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern void refresh_creature_panel(pending_entity far *focus);
#endif
#ifndef __clang__
extern int set_record_state(void far *record, int mode);
#endif
#ifndef __clang__
extern int free_event(void far *record);
#endif

union pending_pointer {
    unsigned long address;
    char far *pointer;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM
#ifdef QMAJIK_COMMAND_DATA_OWNER
#define pending_missing_command ((char near *)&command_message_data + ITEM_ACTION_PENDING_COMMAND_MESSAGE_OFFSET)
#define pending_missing_subject ((char near *)&command_message_data + ITEM_ACTION_PENDING_SUBJECT_MESSAGE_OFFSET)
#else
char pending_missing_command[] = "cII1";
char pending_missing_subject[] = "cII2";
#endif

/* Run a creature's queued command: announce the subject's variant name,
   swap the command's magnitude into the subject, call the subject's
   handler, restore the magnitude, and -- unless the creature is gone --
   advance its banked credit, set it hunting, and recycle the command. */
int apply_entity_pending_command(pending_entity far *entity)
{
    union pending_pointer subject;
    union pending_pointer command;
    register int saved_magnitude;

    if ((command.address = LONG_AT(entity, ITEM_ACTION_COMMAND_OFFSET)) == 0)
        report_cell_group_failure(pending_missing_command);

    if ((subject.address = LONG_AT(
             command.pointer, ITEM_ACTION_RECORD_SUBJECT_OFFSET)) == 0)
        report_cell_group_failure(pending_missing_subject);

    saved_magnitude = QMAJIK_WORD_AT(subject.pointer,
                              ITEM_ACTION_RECORD_MAGNITUDE_OFFSET);
    if (QMAJIK_WORD_AT(subject.pointer, ITEM_ACTION_RECORD_HANDLER_OFFSET) != 0) {
        refresh_actor_view_edges(pending_hero);
        play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
        write_message_line(*(char far * far *)(pending_definitions +
            (unsigned)(QMAJIK_WORD_AT(subject.pointer,
                               ITEM_ACTION_RECORD_KIND_OFFSET) &
                       QMAJIK_MASTER_VARIANT_INDEX_MASK) *
                QMAJIK_ITEM_VARIANT_BYTES + ITEM_ACTION_VARIANT_NAME_OFFSET));
        QMAJIK_WORD_AT(subject.pointer, ITEM_ACTION_RECORD_MAGNITUDE_OFFSET) =
            QMAJIK_WORD_AT(command.pointer, ITEM_ACTION_COMMAND_MAGNITUDE_OFFSET);
        pending_handlers[QMAJIK_WORD_AT(subject.pointer,
                                 ITEM_ACTION_RECORD_HANDLER_OFFSET)](
            entity, subject.pointer);
        QMAJIK_WORD_AT(subject.pointer, ITEM_ACTION_RECORD_MAGNITUDE_OFFSET) =
            saved_magnitude;
    }

    if ((entity->state_flags & QMAJIK_CREATURE_GONE) == 0) {
        refresh_creature_panel(pending_hero);
        entity->stored_moves++;
        set_record_state(entity, ITEM_ACTION_RECORD_HUNTING_STATE);
        entity->pending_action.record = 0;
        free_event((pending_command far *)command.pointer);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define dispatch_item_definitions ((char near *)QMAJIK_TYPE_BYTES)
#define dispatch_item_handlers ((item_handler near *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_HANDLER_TABLE_OFFSET))
#define invalid_actor_message ((char near *)ITEM_ACTION_INVALID_ACTOR_MESSAGE)
#define current_actor_message ((char near *)ITEM_ACTION_CURRENT_ACTOR_MESSAGE)
#define invalid_target_message ((char near *)ITEM_ACTION_INVALID_TARGET_MESSAGE)
#define retry_action_message ((char near *)ITEM_ACTION_CURRENT_ACTOR_MESSAGE)
#define selection_failed_message ((char near *)ITEM_ACTION_SELECTION_FAILED_MESSAGE)
#define blocked_action_message ((char near *)ITEM_ACTION_BLOCKED_MESSAGE)
#define missing_action_message ((char near *)ITEM_ACTION_MISSING_HANDLER_MESSAGE)
#define no_object_message ((char near *)ITEM_ACTION_NO_OBJECT_MESSAGE)
#define allocation_message ((char near *)ITEM_ACTION_ALLOCATION_MESSAGE)
#define clone_message ((char near *)ITEM_ACTION_CLONE_MESSAGE)
#define selection_prompt ((char near *)ITEM_ACTION_CURRENT_ACTOR_MESSAGE)
#else
char dispatch_item_definitions[1];
item_handler dispatch_item_handlers[1];

char invalid_actor_message[] = "";
char current_actor_message[] = "";
char invalid_target_message[] = "";
char retry_action_message[] = "";
char selection_failed_message[] = "";
char blocked_action_message[] = "";
char missing_action_message[] = "";
char no_object_message[] = "";
char allocation_message[] = "";
char clone_message[] = "";
char selection_prompt[] = "";
#endif

#ifndef QMAJIK_PATH_TRANSLATION_UNIT
#ifndef __clang__
extern int count_link_groups(qmajik_item far *record);
#endif
#endif

/* Aim an item at an adjacent square and run its master-variant handlers
   (entry words +0x11 on the creature there, +0x0f on what lies there,
   +0x13 for the square itself); the hero gets a floor-or-equipment
   prompt ('f'/'e', escape cancels) and pile/inventory selection menus.
   Non-hero actors are charged a move's banked credit on success. */
int dispatch_item_action(char far *actor, char far *item)
{
    char far *cell_object;
    long cell_actor;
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
        adjust_scrolling_view(QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_ROW_OFFSET),
                              QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET),
                              0, ITEM_ACTION_TARGETING_MODE,
                              QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_GLYPH_OFFSET));
    if (!resolve_record_position(actor, row_address, column_address)) {
        if (actor != current_actor)
            goto failed;
selection_failure:
        write_message_line(selection_failed_message);
        goto failed;
    }

    if (actor != current_actor) {
        if (abs(row - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_ROW_OFFSET)) >
                ITEM_ACTION_ADJACENT_DISTANCE) {
            write_message_line(invalid_target_message);
            goto failed;
        }
        if (abs(column - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET)) >
                ITEM_ACTION_ADJACENT_DISTANCE) {
            write_message_line(invalid_target_message);
            goto failed;
        }
    }
    if (abs(row - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_ROW_OFFSET)) >
            ITEM_ACTION_ADJACENT_DISTANCE)
        goto choose_target;
    if (abs(column - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET)) >
            ITEM_ACTION_ADJACENT_DISTANCE)
        goto choose_target;

    variant_index = QMAJIK_WORD_AT(item, ITEM_ACTION_RECORD_KIND_OFFSET) &
        QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (DEF_WORD(variant_index, ITEM_ACTION_ACTOR_HANDLER_OFFSET) != 0) {
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, row, column,
                                       ITEM_ACTION_ACTOR_GRID_PART)) == 0)
            goto no_actor_handler;
        handler_result = dispatch_item_handlers[
            DEF_WORD(variant_index, ITEM_ACTION_ACTOR_HANDLER_OFFSET)](
                cell_actor, item);
        if (actor == current_actor)
            goto succeeded;
        if (handler_result != 0)
            QMAJIK_WORD_AT(actor, ITEM_ACTION_STORED_MOVES_OFFSET) +=
                pace_after_effects(actor);
        goto return_result;
    }

no_actor_handler:
    if (DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET) != 0) {
      if (actor != current_actor) {
        if ((cell_object = (char far *)CELL_ADDRESS(
                 map_object_heads, row, column,
                 ITEM_ACTION_FLOOR_GRID_PART)) != 0)
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET)](
                    cell_object, item);
        else if (DEF_WORD(variant_index,
                          ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index,
                         ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                    item, row, column);
        if (handler_result == 0)
            goto failed;
        goto charge_turn;
      } else {
        action = 0;
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, row, column,
                                       ITEM_ACTION_ACTOR_GRID_PART)) !=
            (long)current_actor)
            action = 'f';

prompt_action:
        while (action != 'f' && action != 'e') {
            write_message_line(blocked_action_message);
            action = getch();
            if (action == ITEM_ACTION_ESCAPE_KEY)
                goto failed;
        }

        if (action == 'f') {
            if (QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_MODES_OFFSET) &
                    ITEM_ACTIONS_BLOCKED_MODE)
                goto blocked;
            cell_object = CELL_POINTER(map_object_heads, row, column,
                                       ITEM_ACTION_FLOOR_GRID_PART);
            if (cell_object == 0) {
                if (DEF_WORD(variant_index,
                             ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
                    handler_result = dispatch_item_handlers[
                        DEF_WORD(variant_index,
                                 ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                            item, row, column);
                if (handler_result != 0)
                    goto failed;
                goto no_object;
            }

            if (count_link_groups((struct flagged_link far *)cell_object) != 1) {
                clear_screen_entries();
                while (cell_object != 0) {
                    if (!(QMAJIK_WORD_AT(cell_object, ITEM_ACTION_OBJECT_FLAGS_OFFSET) &
                          QMAJIK_ITEM_IN_PILE)) {
                        if (find_record_by_kind(
                                *(long far *)((char far *)cell_object +
                                    ITEM_ACTION_RECORD_CONTENTS_OFFSET),
                                QMAJIK_EFFECT_CONCEALED_ITEM) == 0)
                            add_text_list_entry(cell_object, (char far *)0);
                    }
                    while (cell_object != 0 &&
                           (QMAJIK_WORD_AT(cell_object,
                                    ITEM_ACTION_OBJECT_FLAGS_OFFSET) &
                            QMAJIK_ITEM_CHAINED))
                        cell_object = QMAJIK_FAR_AT(cell_object, 0);
                    if (cell_object != 0)
                        cell_object = QMAJIK_FAR_AT(cell_object, 0);
                }
                if (object_selection_state == 0 &&
                    DEF_WORD(variant_index,
                             ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) == 0)
                    goto no_object;
                goto acquire_object;
no_object:
                write_message_line(no_object_message);
                goto failed;
acquire_object:
                cell_object = select_menu_list_record(selection_prompt, 0);
                if (cell_object == 0) {
                    write_message_line(allocation_message);
                    goto failed;
                }
            }
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET)](
                    cell_object, item);
return_result:
            return handler_result;
        }

        clear_screen_entries();
        draw_actor_inventory((char far *)cell_actor, 0);
        cell_object = select_menu_list_record(selection_prompt, 0);
        if (object_selection_state == 0) {
            write_message_line(clone_message);
        } else if (cell_object == 0) {
            if (DEF_WORD(variant_index,
                         ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
                handler_result = dispatch_item_handlers[
                    DEF_WORD(variant_index,
                             ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                        item, row, column);
            if (handler_result != 0)
                goto failed;
            goto selection_failure;
        } else {
            QMAJIK_BYTE_AT(cell_object, ITEM_ACTION_OBJECT_ROW_OFFSET) =
                QMAJIK_BYTE_AT(cell_actor, ITEM_ACTION_ACTOR_ROW_OFFSET);
            QMAJIK_BYTE_AT(cell_object, ITEM_ACTION_OBJECT_COLUMN_OFFSET) =
                QMAJIK_BYTE_AT(cell_actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET);
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET)](
                    cell_object, item);
            goto succeeded;
        }
        goto failed;
      }
    }

    if ((QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_MODES_OFFSET) &
         ITEM_ACTIONS_BLOCKED_MODE) && actor == current_actor) {
blocked:
        write_message_line(missing_action_message);
failed:
        return 0;
    }
    if (DEF_WORD(variant_index, ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
        dispatch_item_handlers[
            DEF_WORD(variant_index, ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                item, row, column);
    if (actor == current_actor)
        goto succeeded;

charge_turn:
    QMAJIK_WORD_AT(actor, ITEM_ACTION_STORED_MOVES_OFFSET) +=
        pace_after_effects(actor);
succeeded:
    return 1;
}
#endif

#undef object_selection_state
#undef pending_handlers
#undef pending_definitions
#undef pending_hero
#undef map_actor_heads
#undef map_object_heads
#undef world_grid
#undef current_actor
