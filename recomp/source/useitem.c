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
/* Word of the 33-byte master variant entry (table at 0x4CA50). */
#define DEF_WORD(index, offset) \
    (*(int near *)((char near *)dispatch_item_definitions + \
                   (unsigned)(index) * 0x21U + (offset)))
/* List head stored for the square's slot: grid entry part 0 = floor
   list, part 2 = creature list (row stride 400, entry 8 bytes). */
#define CELL_ADDRESS(table, row, column, part) \
    LONG_AT((table), (unsigned)WORD_AT( \
        (char far *)world_grid + (unsigned)(row) * 400U + \
        (unsigned)(column) * 8U, (part)) * 4U)
#define CELL_POINTER(table, row, column, part) \
    FAR_AT((table), (unsigned)WORD_AT( \
        (char far *)world_grid + (unsigned)(row) * 400U + \
        (unsigned)(column) * 8U, (part)) * 4U)

extern int object_selection_state;
extern unsigned char far nd005;
#define object_selection_state (*(int far *)(&nd005 + 3780))

extern unsigned char floor_list_table;
/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define current_actor \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + 323U))
/* The 100x50 grid pointer (DGROUP+0x108, 0x40678). */
#define world_grid \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + 264U))
/* Floor-list table pointer (0x40ACA) and creature-list table pointer
   (0x40ACE). */
#define map_object_heads (*(char far * near *)&floor_list_table)
#define map_actor_heads \
    (*(char far * near *)(&floor_list_table + 4U))

extern int write_message_line(char far *message);
extern int adjust_scrolling_view(int x, int y, int first, int second,
                                 byte style);
extern int resolve_record_position();
extern int pace_after_effects(void far *actor);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *find_record_by_kind(void far *records, int kind);
extern void far *select_menu_list_record(char far *prompt, int silent);
extern void draw_actor_inventory(char far *actor, int mode);
extern int getch(void);

/* Creature-record view (catalog 3): the creature carrying the pending
   command in its spare words at +0x20. */
struct pending_entity {
    struct pending_entity far *next;     /* +0x00 chain link */
    struct pending_entity far *previous; /* +0x04 backward link */
    void far *effects;                   /* +0x08 the creature's effect chain */
    void far *leader;                    /* +0x0c band leader, when following one */
    void far *quarry;                    /* +0x10 what it has fixed on */
    void far *stats;                     /* +0x14 28-byte stats/kind block */
    void far *inventory;                 /* +0x18 pack chain */
    void far *slots;                     /* +0x1c sixteen equipment-slot pointers */
    struct pending_command far *command; /* +0x20 the queued command record */
    int stored_moves;                    /* +0x24 turn credit banked instead of acting */
    unsigned char variant;               /* +0x26 variant template it was made from */
    unsigned char kind_index;            /* +0x27 creature-kind index */
    unsigned char level;                 /* +0x28 level */
    unsigned char armour;                /* +0x29 armour byte */
    unsigned char shield;                /* +0x2a shield byte */
    unsigned char row;                   /* +0x2b the square it stands on */
    unsigned char column;                /* +0x2c */
    unsigned char state_flags;           /* +0x2d state bits; 0x80 = no longer there */
};

/* Pool-record view: the queued command; its tag/strength words at
   +0x0e hold the subject pointer, +0x1a the magnitude to run with. */
struct pending_command {
    struct pending_command far *next;      /* +0x00 chain link */
    struct pending_command far *previous;  /* +0x04 backward link */
    unsigned int kind;                     /* +0x08 record kind word */
    unsigned int handler;                  /* +0x0a handler-table index */
    unsigned int flags;                    /* +0x0c flags word */
    struct pending_subject far *subject;   /* +0x0e the item the command applies */
    int record_magnitude;                  /* +0x12 the record's own magnitude; unread here */
    void far *contents;                    /* +0x14 list hanging beneath the record */
    int spare_word;                        /* +0x18 no reader recovered here */
    int magnitude;                         /* +0x1a magnitude the handler runs with */
};

/* Pool-record header view: the item record the command runs. */
struct pending_subject {
    struct pending_subject far *next;      /* +0x00 chain link */
    struct pending_subject far *previous;  /* +0x04 backward link */
    unsigned int kind;                     /* +0x08 kind word; low 15 bits index the
                                              master variant table */
    unsigned int handler;                  /* +0x0a handler-table index (0x4E121) */
    unsigned int flags;                    /* +0x0c flags word */
    unsigned int tag;                      /* +0x0e second identifier */
    unsigned int strength;                 /* +0x10 strength word */
    int magnitude;                         /* +0x12 magnitude word */
};

/* Game-state block view; only the hero pointer is read. */
struct pending_shared_state {
    char before_hero[0x143];             /* view metrics, clock, acting creature */
    struct pending_entity far *hero;     /* +0x143 the hero pointer (0x406B3) */
};

extern unsigned char master_variant_table_end;
#define pending_hero \
    (*(struct pending_entity far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
/* The master variant table at 0x4CA50 (stride 0x21; +5 holds the
   variant's display-name pointer) and the handler table at 0x4E121. */
#define pending_definitions \
    ((char far *)(&master_variant_table_end - 4257U))
#define pending_handlers \
    ((pending_handler far *)(&master_variant_table_end + 1584U))
extern void report_cell_group_failure(char far *message);
extern int refresh_actor_view_edges();
extern int play_sound_effect(int effect);
extern void refresh_creature_panel(struct pending_entity far *focus);
extern int set_record_state(void far *record, int mode);
extern int free_event(void far *record);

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

/* Run a creature's queued command: announce the subject's variant name,
   swap the command's magnitude into the subject, call the subject's
   handler, restore the magnitude, and -- unless the creature is gone --
   advance its banked credit, set it hunting, and recycle the command. */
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
        refresh_actor_view_edges(pending_hero);
        play_sound_effect(8);
        write_message_line(*(char far * far *)(pending_definitions +
            (unsigned)(WORD_AT(subject.pointer, 8) & 0x7fff) *
                0x21U + 5));
        WORD_AT(subject.pointer, 0x12) = WORD_AT(command.pointer, 0x1a);
        pending_handlers[WORD_AT(subject.pointer, 0x0a)](
            entity, subject.pointer);
        WORD_AT(subject.pointer, 0x12) = saved_magnitude;
    }

    if ((entity->state_flags & 0x80) == 0) {
        refresh_creature_panel(pending_hero);
        entity->stored_moves++;
        set_record_state(entity, 1);
        entity->command = 0;
        free_event((struct pending_command far *)command.pointer);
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
/* Item-record view; the flag word's low bit chains pile members. */
struct flagged_link {
    struct flagged_link far *next;     /* +0x00 chain link */
    struct flagged_link far *previous; /* +0x04 backward link */
    unsigned int level;                /* +0x08 clamped item level */
    unsigned char quality;             /* +0x0a quality (0 = plain) */
    unsigned char appearance;          /* +0x0b copied from the descriptor */
    unsigned char grade;               /* +0x0c copied from the descriptor */
    unsigned char row;                 /* +0x0d the square it lies on */
    unsigned char column;              /* +0x0e */
    unsigned char variant;             /* +0x0f variant within the kind's table */
    unsigned flags;                    /* +0x10 item flag word */
};

extern int count_link_groups(struct flagged_link far *record);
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
    register int result;

    if (actor == 0) {
        write_message_line(invalid_actor_message);
        goto failed;
    }

    result = 0;
choose_target:
    if (actor == current_actor)
        write_message_line(current_actor_message);
    row = 0;
    column = 0;
    row_address = &row;
    column_address = &column;
    if (actor == current_actor)
        adjust_scrolling_view(BYTE_AT(actor, 0x2b), BYTE_AT(actor, 0x2c),
                              0, 4, BYTE_AT(actor, 0x2e));
    if (!resolve_record_position(actor, row_address, column_address)) {
        if (actor != current_actor)
            goto failed;
selection_failure:
        write_message_line(selection_failed_message);
        goto failed;
    }

    if (actor != current_actor) {
        if (abs(row - BYTE_AT(actor, 0x2b)) > 1) {
            write_message_line(invalid_target_message);
            goto failed;
        }
        if (abs(column - BYTE_AT(actor, 0x2c)) > 1) {
            write_message_line(invalid_target_message);
            goto failed;
        }
    }
    if (abs(row - BYTE_AT(actor, 0x2b)) > 1)
        goto choose_target;
    if (abs(column - BYTE_AT(actor, 0x2c)) > 1)
        goto choose_target;

    variant_index = WORD_AT(item, 8) & 0x7fff;
    if (DEF_WORD(variant_index, 0x11) != 0) {
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, row, column, 2)) == 0)
            goto no_actor_handler;
        result = dispatch_item_handlers[DEF_WORD(variant_index, 0x11)](cell_actor, item);
        if (actor == current_actor)
            goto succeeded;
        if (result != 0)
            WORD_AT(actor, 0x24) += pace_after_effects(actor);
        goto return_result;
    }

no_actor_handler:
    if (DEF_WORD(variant_index, 0x0f) != 0) {
      if (actor != current_actor) {
        if ((cell_object = (char far *)CELL_ADDRESS(
                 map_object_heads, row, column, 0)) != 0)
            result = dispatch_item_handlers[DEF_WORD(variant_index, 0x0f)](cell_object, item);
        else if (DEF_WORD(variant_index, 0x13) != 0)
            result = dispatch_item_handlers[DEF_WORD(variant_index, 0x13)](item, row, column);
        if (result == 0)
            goto failed;
        goto charge_turn;
      } else {
        action = 0;
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, row, column, 2)) !=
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
            cell_object = CELL_POINTER(map_object_heads, row, column, 0);
            if (cell_object == 0) {
                if (DEF_WORD(variant_index, 0x13) != 0)
                    result = dispatch_item_handlers[DEF_WORD(variant_index, 0x13)](item, row, column);
                if (result != 0)
                    goto failed;
                goto no_object;
            }

            if (count_link_groups((struct flagged_link far *)cell_object) != 1) {
                clear_screen_entries();
                while (cell_object != 0) {
                    if (!(WORD_AT(cell_object, 0x10) & 0x10)) {
                        if (find_record_by_kind(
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
                    DEF_WORD(variant_index, 0x13) == 0)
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
            result = dispatch_item_handlers[DEF_WORD(variant_index, 0x0f)](cell_object, item);
return_result:
            return result;
        }

        clear_screen_entries();
        draw_actor_inventory((char far *)cell_actor, 0);
        cell_object = select_menu_list_record(selection_prompt, 0);
        if (object_selection_state == 0) {
            write_message_line(clone_message);
        } else if (cell_object == 0) {
            if (DEF_WORD(variant_index, 0x13) != 0)
                result = dispatch_item_handlers[DEF_WORD(variant_index, 0x13)](item, row, column);
            if (result != 0)
                goto failed;
            goto selection_failure;
        } else {
            BYTE_AT(cell_object, 0x0d) = BYTE_AT(cell_actor, 0x2b);
            BYTE_AT(cell_object, 0x0e) = BYTE_AT(cell_actor, 0x2c);
            result = dispatch_item_handlers[DEF_WORD(variant_index, 0x0f)](cell_object, item);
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
    if (DEF_WORD(variant_index, 0x13) != 0)
        dispatch_item_handlers[DEF_WORD(variant_index, 0x13)](item, row, column);
    if (actor == current_actor)
        goto succeeded;

charge_turn:
    WORD_AT(actor, 0x24) += pace_after_effects(actor);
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
