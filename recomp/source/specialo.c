#include "gstate.h"
/* Special map-object activation recovered from MAJIK.EXE. */

struct special_variant {
    char bytes[11];
};

struct special_object {
    struct special_object far *next;
    char unused_04[4];
    int amount;
    char unused_0a[8];
    unsigned char variant;
    unsigned char group;
};

struct generated_effect {
    char unused_00[8];
    unsigned int kind;
};

struct special_actor {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct special_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct special_map_cell special_map_row[50];

struct special_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct special_display_cell special_display_row[50];

struct special_shared_state {
    char unused_0000[0x108];
    special_map_row far *map;
    char unused_010c[0x2f];
    special_display_row far *display;
};

#define special_shared (*(struct special_shared_state far *)QMAJIK_GAME_DATA_BASE)
typedef struct special_object far *special_object_pointer;
typedef special_object_pointer far *special_object_table;
#define special_object_lists \
    (*(special_object_table *)&actor_detach_error)
#define special_variant_groups \
    ((struct special_variant far * far *)(&nd003a + 16765U))
#define first_special_variant \
    (*(struct special_variant far *)(&nd003a + 16193U))
#define second_special_variant \
    (*(struct special_variant far *)(&nd003a + 16204U))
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

int activate_special_object(struct special_actor far *actor)
{
    struct special_object far *object;
    struct generated_effect far *effect;
    register int selection;

    object = special_object_lists[
        special_shared.map[actor->row][actor->column].object_list];
    while (object != 0) {
        if (special_variant_groups[object->group] + object->variant ==
                &first_special_variant ||
            special_variant_groups[object->group] + object->variant ==
                &second_special_variant)
            break;
        object = object->next;
    }

    if (object == 0)
        return 0;
    if (object->amount < 5) {
        write_message_line(insufficient_message);
        return 0;
    }

    selection = random_below(10);
    effect = (struct generated_effect far *)create_word_record(0, 0, object->amount, 0, 0);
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
