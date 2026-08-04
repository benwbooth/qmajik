#include "gstate.h"
/* Uppercase-T take-off-equipment action recovered from MAJIK.EXE. */

/* Full pool-record header; only the kind word matters to the searches
   made through this view (kind 0x80 marks a cursed, welded-on item). */
struct takeoff_record {
    struct takeoff_record far *next;
    struct takeoff_record far *previous;
    unsigned int kind;          /* +0x08: record kind, the find-by-kind key */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    unsigned int magnitude;     /* +0x12 */
};

/* Item record (recomp/NAMING.md item family). */
struct takeoff_item {
    struct takeoff_item far *next;
    struct takeoff_item far *previous;
    int level;                  /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: 0x1 next item is fastened on */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct takeoff_record far *effects; /* +0x14: the item's effect chain */
};

/* The sixteen equipment slots; captions at nd005+0x12da run right hand,
   left hand, shield arm, belt, head, neck, hands, feet, wrists, fingers,
   armor, cloak. */
struct takeoff_equipment {
    struct takeoff_item far *slots[16];
};

/* Partial view of a creature record (recomp/NAMING.md). */
struct takeoff_actor {
    struct takeoff_actor far *next;
    struct takeoff_actor far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    void far *pack;             /* +0x18: carried-inventory chain */
    struct takeoff_equipment far *equipment;    /* +0x1c */
    unsigned char spare_bytes[4];       /* +0x20: cleared on reuse; no recovered reader */
    int action_count;           /* +0x24: turn credit spent by acting */
    unsigned char variant;      /* +0x26 */
    unsigned char kind_index;   /* +0x27 */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;
    unsigned char column;
    unsigned char state_flags;  /* +0x2d */
    unsigned char glyph;        /* +0x2e */
    unsigned char temperament;  /* +0x2f */
    unsigned char modes;        /* +0x30: 0x4 blocked by the shopkeeper */
};

/* View of the game-state block: only the hero pointer at +0x143 is read. */
struct takeoff_shared_state {
    unsigned char state_before_hero[0x143];
    struct takeoff_actor far *hero;     /* +0x143 (0x4_06B3): the hero pointer */
};

/* 33-byte variant descriptor (catalog 7); flag 0x4000 at +0x1f marks an
   item that fastens onto a worn one instead of filling a slot. */
struct takeoff_descriptor {
    unsigned char dice_and_pointer_fields[0x1d];
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct takeoff_kind_entry {
    unsigned char undecoded[5];
    struct takeoff_descriptor far *descriptors; /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

/* Unused here: a class table is an array of kind entries. */
struct takeoff_definition {
    struct takeoff_kind_entry far *kind_entries;
};

extern unsigned char nd003a;
extern char far shared_message_buffer[];
#define definition_groups \
    ((struct takeoff_kind_entry far * far *)(&nd003a + 16765U))
#define special_shared \
    (*(struct takeoff_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define message_buffer shared_message_buffer
#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_count (*(int near *)((unsigned char near *)&nd005 + 3780))
#define action_blocked_message \
    (*(char far * near *)((unsigned char near *)&nd005 + 20))
#define action_nothing_selected_message \
    (*(char far * near *)((unsigned char near *)&nd005 + 16))
#else
int menu_list_count;
char far *action_blocked_message;
char far *action_nothing_selected_message;
#endif
extern int clear_screen_entries(void);
extern int draw_actor_inventory();
extern void far *select_menu_list_record();
extern int write_message_line(char far *text);
extern void far *find_record_by_key_8();
extern int show_generic_fatal_message(int first, int second);
extern int visit_chained_owner_actions();
extern int visit_action_nodes();
extern int insert_inventory_chain();
extern int play_sound_effect();
extern int strcpy();
extern int strcat();
extern char far *format_item_display_name();
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define takeoff_prompt ((char near *)&nd005 + 5951)
#define takeoff_hands_first ((char near *)&nd005 + 5966)
#define takeoff_prefix ((char near *)&nd005 + 6004)
#else
static char takeoff_prompt[] = "Take off what?";
static char takeoff_hands_first[] =
    "(P)ut things in your hand in the pack";
static char takeoff_prefix[] = "You take off the";
#endif

/* T command: take a worn item off and put it in the pack. Items merely
   held in a hand are refused (P handles those); a kind-0x80 effect on the
   run is a welded curse; fastened items (descriptor flag 0x4000) unlink
   from their host chain, others clear every slot they fill. Tag 0x3ea
   asks permission, 0x3f0 runs the arrival back in the pack. */
int action_t_upper(struct takeoff_actor far *actor)
{
    struct takeoff_item far *selected;
    struct takeoff_item far * far *equipment_cursor;
    struct takeoff_item far *chain_cursor;
    struct takeoff_descriptor far *descriptor;
    struct takeoff_kind_entry far *kind_entry;
    register int index;

    if (actor == special_shared.hero &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }

    clear_screen_entries();
    draw_actor_inventory(actor, 0x3ff);
    selected = select_menu_list_record(takeoff_prompt, 1);
    if (menu_list_count == 0)
        goto failed;
    if (selected == 0) {
        write_message_line(action_nothing_selected_message);
        goto failed;
    }
    /* Held in the right hand, or in the left hand without being strapped
       to the shield arm: not worn, so not for this command. */
    if (actor->equipment->slots[0] == selected ||
        (actor->equipment->slots[1] == selected &&
         actor->equipment->slots[2] != selected)) {
        write_message_line(takeoff_hands_first);
        goto failed;
    }
    goto selected_item;

failed:
    return 0;

selected_item:
    kind_entry = &definition_groups[selected->item_class][selected->kind];
    descriptor = &kind_entry->descriptors[selected->variant];
    chain_cursor = selected;
    chain_cursor->row = actor->row;
    chain_cursor->column = actor->column;
    if ((descriptor->flags & 0x4000) == 0) {
        while (chain_cursor != 0) {
            chain_cursor->row = actor->row;
            chain_cursor->column = actor->column;
            if (find_record_by_key_8(chain_cursor->effects, 0x80) != 0) {
                show_generic_fatal_message(0, 0);
                goto finished;
            }
            if ((chain_cursor->flags & 1) != 0)
                chain_cursor = chain_cursor->next;
            else
                chain_cursor = 0;
        }
        if (visit_chained_owner_actions(selected, 0x3ea) != 0)
            goto finished;
    }

    equipment_cursor = actor->equipment->slots;
    kind_entry = &definition_groups[selected->item_class][selected->kind];
    descriptor = &kind_entry->descriptors[selected->variant];
    if ((descriptor->flags & 0x4000) != 0) {
        if (visit_action_nodes(selected->effects, 0x3ea,
                               selected) != 0)
            goto finished;
        if ((selected->flags & 1) == 0)
            selected->previous->flags &= 0xfffe;
        selected->flags &= 0xfffe;
        selected->previous->next = selected->next;
        if (selected->next != 0)
            selected->next->previous = selected->previous;
        selected->next = 0;
        selected->previous = 0;
    } else {
        for (index = 0; index < 16; ++index) {
            if (*equipment_cursor == selected)
                *equipment_cursor = 0;
            ++equipment_cursor;
        }
    }

    selected->row = actor->row;
    selected->column = actor->column;
    visit_chained_owner_actions(selected, 0x3f0);
    insert_inventory_chain(actor, selected);
    play_sound_effect(0);
    strcpy(message_buffer, takeoff_prefix);
    strcat(message_buffer, format_item_display_name(selected));
    write_message_line(message_buffer);

finished:
    actor->action_count += actor_minimum_value(actor);
    return 1;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef takeoff_prefix
#undef takeoff_hands_first
#undef takeoff_prompt
#undef action_nothing_selected_message
#undef action_blocked_message
#undef menu_list_count
#endif

#undef message_buffer
#undef special_shared
#undef definition_groups
