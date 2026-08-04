#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x1E9F1 (25F8:0B71).
 *
 * Selects an adjacent target and dispatches an item's actor, ground-object,
 * or empty-cell action through the game's definition-driven handler table.
 */

#define atol qmajik_unused_atol
#include <stdlib.h>
#undef atol

typedef unsigned char byte;
typedef int (far *item_handler)();
typedef int (far *pending_handler)();

#define BYTE_AT(pointer, offset) \
    (*(byte far *)((char far *)(pointer) + (offset)))
#define WORD_AT(pointer, offset) \
    (*(int far *)((char far *)(pointer) + (offset)))
#define FAR_AT(pointer, offset) \
    (*(char far * far *)((char far *)(pointer) + (offset)))
#define LONG_AT(pointer, offset) \
    (*(volatile long far *)((char far *)(pointer) + (offset)))
#define DEF_WORD(index, offset) \
    (*(int near *)((char near *)dispatch_item_definitions + \
                   (unsigned)(index) * 0x21U + (offset)))
#define CELL_ADDRESS(table, x, y, part) \
    LONG_AT((table), (unsigned)WORD_AT( \
        (char far *)world_grid + (unsigned)(x) * 400U + \
        (unsigned)(y) * 8U, (part)) * 4U)
#define CELL_POINTER(table, x, y, part) \
    FAR_AT((table), (unsigned)WORD_AT( \
        (char far *)world_grid + (unsigned)(x) * 400U + \
        (unsigned)(y) * 8U, (part)) * 4U)

extern int object_selection_state;
extern unsigned char far nd005;
#define object_selection_state (*(int far *)(&nd005 + 3780))

extern unsigned char actor_detach_error;
#define current_actor \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + 323U))
#define world_grid \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + 264U))
#define map_object_heads (*(char far * near *)&actor_detach_error)
#define map_actor_heads \
    (*(char far * near *)(&actor_detach_error + 4U))

extern int write_message_line(char far *message);
extern int adjust_scrolling_view(int x, int y, int first, int second,
                                 byte style);
extern int resolve_record_position();
extern int actor_minimum_value(void far *actor);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *find_record_by_key_8(void far *records, int kind);
extern void far *select_menu_list_record(char far *prompt, int silent);
extern void draw_actor_inventory(char far *actor, int mode);
extern int getch(void);

struct pending_entity {
    char unused_00[0x20];
    struct pending_command far *command;
    int turn_counter;
    char unused_26[7];
    unsigned char flags;
};

struct pending_command {
    char unused_00[0x0e];
    struct pending_subject far *subject;
    char unused_12[8];
    int magnitude;
};

struct pending_subject {
    char unused_00[8];
    unsigned int kind;
    unsigned int selector;
    char unused_0c[6];
    int magnitude;
};

struct pending_shared_state {
    char unused_0000[0x143];
    struct pending_entity far *focus;
};

extern unsigned char type_data_tail;
#define pending_focus \
    (*(struct pending_entity far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define pending_definitions \
    ((char far *)(&type_data_tail - 4257U))
#define pending_handlers \
    ((pending_handler far *)(&type_data_tail + 1584U))
extern void report_cell_group_failure(char far *message);
extern int refresh_actor_view_edges();
extern int play_sound_effect(int effect);
extern void process_all_stages(struct pending_entity far *focus);
extern int select_record_mode(void far *record, int mode);
extern int prepend_wide_link(void far *record);

union pending_pointer {
    unsigned long value;
    char far *pointer;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1721
#ifdef QMAJIK_NATIVE_DATA_C172
#define pending_missing_command ((char near *)&nd006 + 455)
#define pending_missing_subject ((char near *)&nd006 + 460)
#else
char pending_missing_command[] = "cII1";
char pending_missing_subject[] = "cII2";
#endif

int apply_entity_pending_command(struct pending_entity far *entity)
{
    union pending_pointer subject;
    union pending_pointer command;
    register int saved_magnitude;

    if ((command.value = LONG_AT(entity, 0x20)) == 0)
        report_cell_group_failure(pending_missing_command);

    if ((subject.value = LONG_AT(command.pointer, 0x0e)) == 0)
        report_cell_group_failure(pending_missing_subject);

    saved_magnitude = WORD_AT(subject.pointer, 0x12);
    if (WORD_AT(subject.pointer, 0x0a) != 0) {
        refresh_actor_view_edges(pending_focus);
        play_sound_effect(8);
        write_message_line(*(char far * far *)(pending_definitions +
            (unsigned)(WORD_AT(subject.pointer, 8) & 0x7fff) *
                0x21U + 5));
        WORD_AT(subject.pointer, 0x12) = WORD_AT(command.pointer, 0x1a);
        pending_handlers[WORD_AT(subject.pointer, 0x0a)](
            entity, subject.pointer);
        WORD_AT(subject.pointer, 0x12) = saved_magnitude;
    }

    if ((entity->flags & 0x80) == 0) {
        process_all_stages(pending_focus);
        entity->turn_counter++;
        select_record_mode(entity, 1);
        entity->command = 0;
        prepend_wide_link((struct pending_command far *)command.pointer);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1de8
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define dispatch_item_definitions ((char near *)QMAJIK_TYPE_BYTES)
#define dispatch_item_handlers ((item_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#define invalid_actor_message ((char near *)9695)
#define current_actor_message ((char near *)9701)
#define invalid_target_message ((char near *)9721)
#define retry_action_message ((char near *)9701)
#define selection_failed_message ((char near *)9713)
#define blocked_action_message ((char near *)9745)
#define missing_action_message ((char near *)9797)
#define no_object_message ((char near *)9843)
#define allocation_message ((char near *)9866)
#define clone_message ((char near *)9871)
#define selection_prompt ((char near *)9701)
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
struct flagged_link {
    struct flagged_link far *next;
    char unused[12];
    unsigned flags;
};

extern int count_link_groups(struct flagged_link far *record);
#endif

int dispatch_item_action(char far *actor, char far *item)
{
    char far *cell_object;
    long cell_actor;
    int far *x_address;
    int far *y_address;
    int x;
    int y;
    int action;
    register int item_id;
    register int result;

    if (actor == 0) {
        write_message_line(invalid_actor_message);
        goto failed;
    }

    result = 0;
choose_target:
    if (actor == current_actor)
        write_message_line(current_actor_message);
    x = 0;
    y = 0;
    x_address = &x;
    y_address = &y;
    if (actor == current_actor)
        adjust_scrolling_view(BYTE_AT(actor, 0x2b), BYTE_AT(actor, 0x2c),
                              0, 4, BYTE_AT(actor, 0x2e));
    if (!resolve_record_position(actor, x_address, y_address)) {
        if (actor != current_actor)
            goto failed;
selection_failure:
        write_message_line(selection_failed_message);
        goto failed;
    }

    if (actor != current_actor) {
        if (abs(x - BYTE_AT(actor, 0x2b)) > 1) {
            write_message_line(invalid_target_message);
            goto failed;
        }
        if (abs(y - BYTE_AT(actor, 0x2c)) > 1) {
            write_message_line(invalid_target_message);
            goto failed;
        }
    }
    if (abs(x - BYTE_AT(actor, 0x2b)) > 1)
        goto choose_target;
    if (abs(y - BYTE_AT(actor, 0x2c)) > 1)
        goto choose_target;

    item_id = WORD_AT(item, 8) & 0x7fff;
    if (DEF_WORD(item_id, 0x11) != 0) {
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, x, y, 2)) == 0)
            goto no_actor_handler;
        result = dispatch_item_handlers[DEF_WORD(item_id, 0x11)](cell_actor, item);
        if (actor == current_actor)
            goto succeeded;
        if (result != 0)
            WORD_AT(actor, 0x24) += actor_minimum_value(actor);
        goto return_result;
    }

no_actor_handler:
    if (DEF_WORD(item_id, 0x0f) != 0) {
      if (actor != current_actor) {
        if ((cell_object = (char far *)CELL_ADDRESS(
                 map_object_heads, x, y, 0)) != 0)
            result = dispatch_item_handlers[DEF_WORD(item_id, 0x0f)](cell_object, item);
        else if (DEF_WORD(item_id, 0x13) != 0)
            result = dispatch_item_handlers[DEF_WORD(item_id, 0x13)](item, x, y);
        if (result == 0)
            goto failed;
        goto charge_turn;
      } else {
        action = 0;
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, x, y, 2)) !=
            (long)current_actor)
            action = 0x66;

prompt_action:
        while (action != 0x66 && action != 0x65) {
            write_message_line(blocked_action_message);
            action = getch();
            if (action == 0x1b)
                goto failed;
        }

        if (action == 0x66) {
            if (BYTE_AT(actor, 0x30) & 0x20)
                goto blocked;
            cell_object = CELL_POINTER(map_object_heads, x, y, 0);
            if (cell_object == 0) {
                if (DEF_WORD(item_id, 0x13) != 0)
                    result = dispatch_item_handlers[DEF_WORD(item_id, 0x13)](item, x, y);
                if (result != 0)
                    goto failed;
                goto no_object;
            }

            if (count_link_groups((struct flagged_link far *)cell_object) != 1) {
                clear_screen_entries();
                while (cell_object != 0) {
                    if (!(WORD_AT(cell_object, 0x10) & 0x10)) {
                        if (find_record_by_key_8(
                                *(long far *)((char far *)cell_object + 0x14),
                                0x55) == 0)
                            add_text_list_entry(cell_object, (char far *)0);
                    }
                    while (cell_object != 0 && (WORD_AT(cell_object, 0x10) & 1))
                        cell_object = FAR_AT(cell_object, 0);
                    if (cell_object != 0)
                        cell_object = FAR_AT(cell_object, 0);
                }
                if (object_selection_state == 0 &&
                    DEF_WORD(item_id, 0x13) == 0)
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
            result = dispatch_item_handlers[DEF_WORD(item_id, 0x0f)](cell_object, item);
return_result:
            return result;
        }

        clear_screen_entries();
        draw_actor_inventory((char far *)cell_actor, 0);
        cell_object = select_menu_list_record(selection_prompt, 0);
        if (object_selection_state == 0) {
            write_message_line(clone_message);
        } else if (cell_object == 0) {
            if (DEF_WORD(item_id, 0x13) != 0)
                result = dispatch_item_handlers[DEF_WORD(item_id, 0x13)](item, x, y);
            if (result != 0)
                goto failed;
            goto selection_failure;
        } else {
            BYTE_AT(cell_object, 0x0d) = BYTE_AT(cell_actor, 0x2b);
            BYTE_AT(cell_object, 0x0e) = BYTE_AT(cell_actor, 0x2c);
            result = dispatch_item_handlers[DEF_WORD(item_id, 0x0f)](cell_object, item);
            goto succeeded;
        }
        goto failed;
      }
    }

    if ((BYTE_AT(actor, 0x30) & 0x20) && actor == current_actor) {
blocked:
        write_message_line(missing_action_message);
failed:
        return 0;
    }
    if (DEF_WORD(item_id, 0x13) != 0)
        dispatch_item_handlers[DEF_WORD(item_id, 0x13)](item, x, y);
    if (actor == current_actor)
        goto succeeded;

charge_turn:
    WORD_AT(actor, 0x24) += actor_minimum_value(actor);
succeeded:
    return 1;
}
#endif

#undef object_selection_state
#undef pending_handlers
#undef pending_definitions
#undef pending_focus
#undef map_actor_heads
#undef map_object_heads
#undef world_grid
#undef current_actor
