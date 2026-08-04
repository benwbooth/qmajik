#include "gstate.h"
/* Special map-object activation recovered from MAJIK.EXE. */

/* An eleven-byte item kind entry (catalog 7); only its address is
   compared here. */
struct special_kind_entry {
    char kind_fields[11];
};

/* Item record view (catalog 6). */
struct special_object {
    struct special_object far *next;
    struct special_object far *previous;
    int level;                      /* +0x08 item level; reused as the magnitude below */
    unsigned char quality;          /* +0x0a */
    unsigned char appearance;       /* +0x0b */
    unsigned char grade;            /* +0x0c */
    unsigned char row;              /* +0x0d */
    unsigned char column;           /* +0x0e */
    unsigned char variant;          /* +0x0f */
    unsigned int flags;             /* +0x10 */
    unsigned char kind;             /* +0x12 kind within the class table */
    unsigned char class;            /* +0x13 which class table */
};

struct generated_effect {
    struct generated_effect far *next;
    struct generated_effect far *previous;
    unsigned int kind;              /* +0x08 record kind */
};

/* Creature record view (catalog 3); only the square is read. */
struct special_actor {
    struct special_actor far *next;
    struct special_actor far *previous;
    void far *effects;              /* +0x08 */
    void far *owner;                /* +0x0c */
    void far *quarry;               /* +0x10 */
    void far *stats;                /* +0x14 */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                /* +0x1c */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 */
    char variant;                   /* +0x26 */
    char kind_index;                /* +0x27 */
    char level;                     /* +0x28 */
    char armour;                    /* +0x29 */
    char shield;                    /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
};

/* Grid entry (catalog 9): word indexes into the list tables. */
struct special_map_cell {
    unsigned int floor_list;        /* +0x00 indexes the floor lists (0x4_0ACA) */
    unsigned int creature;          /* +0x02 indexes the creature lists (0x4_0ACE) */
    unsigned int record_list;       /* +0x04 indexes the record lists (0x4_0AD2) */
    unsigned int terrain;           /* +0x06 the position's kind word */
};

typedef struct special_map_cell special_map_row[50];

struct special_display_cell {
    unsigned char glyph;
    unsigned char flags;            /* bit 2 marks the square seen */
};

typedef struct special_display_cell special_display_row[50];

/* Game-state view (catalog 11). */
struct special_shared_state {
    char game_state_head[0x108];
    special_map_row far *map;               /* +0x108 grid pointer */
    char view_and_event_state[0x2f];        /* +0x10c view corner, clock, events ... */
    special_display_row far *display;       /* +0x13b glyph/attribute grid */
};

#define special_shared (*(struct special_shared_state far *)QMAJIK_GAME_DATA_BASE)
typedef struct special_object far *special_object_pointer;
typedef special_object_pointer far *special_object_table;
#define special_object_lists \
    (*(special_object_table *)&actor_detach_error)
/* Per-class kind-entry tables inside the item factory data; the
   catalog's class-table anchor 0x4_4C67 sits ten bytes past this
   reference. */
#define special_class_tables \
    ((struct special_kind_entry far * far *)(&nd003a + 16765U))
/* Two adjacent eleven-byte kind entries in the factory data
   (0x4_4A21 and 0x4_4A2C). */
#define first_special_kind \
    (*(struct special_kind_entry far *)(&nd003a + 16193U))
#define second_special_kind \
    (*(struct special_kind_entry far *)(&nd003a + 16204U))
extern void far *create_word_record();
extern void create_actor_attachment(struct special_actor far *actor,
                                    int selector);
extern void apply_poison(struct special_actor far *actor,
                         struct generated_effect far *effect);
extern void cure_poison(struct special_actor far *actor,
                        struct generated_effect far *effect);
extern void execute_cell_position_callbacks(
    int row, int column, struct generated_effect far *effect);
extern char far *format_item_display_name();
extern int sprintf();
#define special_message_buffer shared_message_buffer

static char insufficient_message[] = "Woweee!";
static char default_message[] = "Hmmmmm...";
static char disappearance_format[] = "the%s disappears!";

/* Fire the special object lying on the actor's square (one of two
   specific item kind entries, matched by address). Level five and up
   rolls d10: poison, cure, an attachment, or a master-table effect
   (kinds with the top bit set, catalog 7) burst on the square; any
   other roll makes the object vanish. The scratch record carries the
   object's level as its magnitude -- creator arguments run kind,
   strength, magnitude, tag, handler. */
int activate_special_object(struct special_actor far *actor)
{
    struct special_object far *object;
    struct generated_effect far *effect;
    register int selection;

    object = special_object_lists[
        special_shared.map[actor->row][actor->column].floor_list];
    while (object != 0) {
        if (special_class_tables[object->class] + object->kind ==
                &first_special_kind ||
            special_class_tables[object->class] + object->kind ==
                &second_special_kind)
            break;
        object = object->next;
    }

    if (object == 0)
        return 0;
    if (object->level < 5) {
        write_message_line(insufficient_message);
        return 0;
    }

    selection = random_below(10);
    effect = (struct generated_effect far *)create_word_record(0, 0, object->level, 0, 0);
    switch (selection) {
    case 1:
        create_actor_attachment(actor, 50);
        break;
    case 2:
        apply_poison(actor, effect);
        break;
    case 3:
        cure_poison(actor, effect);
        break;
    case 4:
        effect->kind = 0x809c;
        goto place_effect;
    case 5:
    case 6:
        effect->kind = random_below(13) + 0x8068;
        goto place_effect;
    case 7:
        effect->kind = 0x8041;
place_effect:
        special_shared.display[actor->row][actor->column].flags |= 2;
        execute_cell_position_callbacks(actor->row, actor->column, effect);
        break;
    default:
        write_message_line(default_message);
        sprintf(special_message_buffer, disappearance_format,
                format_item_display_name(object));
        write_message_line(special_message_buffer);
        remove_actor_record(object, 1L);
        break;
    }
    recycle_node_chain(effect);
    return 0;
}
