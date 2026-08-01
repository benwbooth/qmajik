/*
 * Byte-exact Turbo C recovery of MAJIK+0x1E9F1 (25F8:0B71).
 *
 * Selects an adjacent target and dispatches an item's actor, ground-object,
 * or empty-cell action through the game's definition-driven handler table.
 */

#include <stdlib.h>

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
    (*(int *)((char *)dispatch_item_definitions + (unsigned)(index) * 0x21U + (offset)))
#define CELL_ADDRESS(table, x, y, part) \
    LONG_AT((table), (unsigned)WORD_AT( \
        (char far *)world_grid + (unsigned)(x) * 400U + \
        (unsigned)(y) * 8U, (part)) * 4U)
#define CELL_POINTER(table, x, y, part) \
    FAR_AT((table), (unsigned)WORD_AT( \
        (char far *)world_grid + (unsigned)(x) * 400U + \
        (unsigned)(y) * 8U, (part)) * 4U)

extern char far *current_actor;
extern char far *world_grid;
extern char far *map_object_heads;
extern char far *map_actor_heads;
extern int object_selection_state;

extern void display_message(char far *text);
extern void animate_targeting(int x, int y, int first, int second, byte style);
extern int select_adjacent_target(char far *actor, int far *x, int far *y);
extern int actor_turn_cost(char far *actor);
extern void begin_object_selection(void);
extern void detach_ground_object(char far *object, int first, int second);
extern char far *find_spatial_record(long coordinates, int kind);
extern char far *acquire_selected_object(char far *prompt, int mode);
extern void relocate_actor(char far *actor, int mode);
extern int prompt_item_action(void);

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

extern struct pending_shared_state pending_shared;
extern char far pending_definitions[];
extern pending_handler pending_handlers[];
extern void pending_error(char far *message);
extern void highlight_pending_focus(struct pending_entity far *focus);
extern void play_pending_sound(int effect);
extern void refresh_pending_hud(struct pending_entity far *focus);
extern void set_pending_state(struct pending_entity far *entity, int state);
extern void release_pending_command(struct pending_command far *command);

union pending_pointer {
    unsigned long value;
    char far *pointer;
};

char pending_missing_command[] = "cII1";
char pending_missing_subject[] = "cII2";

int apply_entity_pending_command(struct pending_entity far *entity)
{
    union pending_pointer subject;
    union pending_pointer command;
    register int saved_magnitude;

    if ((command.value = LONG_AT(entity, 0x20)) == 0)
        pending_error(pending_missing_command);

    if ((subject.value = LONG_AT(command.pointer, 0x0e)) == 0)
        pending_error(pending_missing_subject);

    saved_magnitude = WORD_AT(subject.pointer, 0x12);
    if (WORD_AT(subject.pointer, 0x0a) != 0) {
        highlight_pending_focus(pending_shared.focus);
        play_pending_sound(8);
        display_message(*(char far * far *)(pending_definitions +
            (unsigned)(WORD_AT(subject.pointer, 8) & 0x7fff) *
                0x21U + 5));
        WORD_AT(subject.pointer, 0x12) = WORD_AT(command.pointer, 0x1a);
        pending_handlers[WORD_AT(subject.pointer, 0x0a)](
            entity, subject.pointer);
        WORD_AT(subject.pointer, 0x12) = saved_magnitude;
    }

    if ((entity->flags & 0x80) == 0) {
        refresh_pending_hud(pending_shared.focus);
        entity->turn_counter++;
        set_pending_state(entity, 1);
        entity->command = 0;
        release_pending_command((struct pending_command far *)command.pointer);
    }
    return 1;
}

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

struct flagged_link {
    struct flagged_link far *next;
    char unused[12];
    unsigned flags;
};

extern int count_link_groups(struct flagged_link far *record);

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
        display_message(invalid_actor_message);
        goto failed;
    }

    result = 0;
choose_target:
    if (actor == current_actor)
        display_message(current_actor_message);
    x = 0;
    y = 0;
    x_address = &x;
    y_address = &y;
    if (actor == current_actor)
        animate_targeting(BYTE_AT(actor, 0x2b), BYTE_AT(actor, 0x2c),
                          0, 4, BYTE_AT(actor, 0x2e));
    if (!select_adjacent_target(actor, x_address, y_address)) {
        if (actor != current_actor)
            goto failed;
selection_failure:
        display_message(selection_failed_message);
        goto failed;
    }

    if (actor != current_actor) {
        if (abs(x - BYTE_AT(actor, 0x2b)) > 1) {
            display_message(invalid_target_message);
            goto failed;
        }
        if (abs(y - BYTE_AT(actor, 0x2c)) > 1) {
            display_message(invalid_target_message);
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
            WORD_AT(actor, 0x24) += actor_turn_cost(actor);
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
            display_message(blocked_action_message);
            action = prompt_item_action();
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
                begin_object_selection();
                while (cell_object != 0) {
                    if (!(WORD_AT(cell_object, 0x10) & 0x10)) {
                        if (find_spatial_record(
                                *(long far *)((char far *)cell_object + 0x14),
                                0x55) == 0)
                            detach_ground_object(cell_object, 0, 0);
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
                display_message(no_object_message);
                goto failed;
acquire_object:
                cell_object = acquire_selected_object(selection_prompt, 0);
                if (cell_object == 0) {
                    display_message(allocation_message);
                    goto failed;
                }
            }
            result = dispatch_item_handlers[DEF_WORD(item_id, 0x0f)](cell_object, item);
return_result:
            return result;
        }

        begin_object_selection();
        relocate_actor((char far *)cell_actor, 0);
        cell_object = acquire_selected_object(selection_prompt, 0);
        if (object_selection_state == 0) {
            display_message(clone_message);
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
        display_message(missing_action_message);
failed:
        return 0;
    }
    if (DEF_WORD(item_id, 0x13) != 0)
        dispatch_item_handlers[DEF_WORD(item_id, 0x13)](item, x, y);
    if (actor == current_actor)
        goto succeeded;

charge_turn:
    WORD_AT(actor, 0x24) += actor_turn_cost(actor);
succeeded:
    return 1;
}
