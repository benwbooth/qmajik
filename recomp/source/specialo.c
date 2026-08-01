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

extern struct special_shared_state special_shared;
extern struct special_object far * far *special_object_lists;
extern struct special_variant far * far special_variant_groups[];
extern struct special_variant first_special_variant;
extern struct special_variant second_special_variant;
extern int random_special_below(int limit);
extern struct generated_effect far *create_generated_effect(
    int first, int second, int amount, int fourth, int fifth);
extern void add_actor_attachment(struct special_actor far *actor,
                                 int selector);
extern void poison_special_actor(struct special_actor far *actor,
                                 struct generated_effect far *effect);
extern void cure_special_actor(struct special_actor far *actor,
                               struct generated_effect far *effect);
extern void place_generated_effect(int row, int column,
                                   struct generated_effect far *effect);
extern char far *special_object_name(struct special_object far *object);
extern void format_special_message(char far *buffer, char far *format, ...);
extern void show_special_message(char far *message);
extern void destroy_special_object(struct special_object far *object,
                                   long mode);
extern void recycle_generated_effect(struct generated_effect far *effect);
extern char far special_message_buffer[];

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
        show_special_message(insufficient_message);
        return 0;
    }

    selection = random_special_below(10);
    effect = create_generated_effect(0, 0, object->amount, 0, 0);
    switch (selection) {
    case 1:
        add_actor_attachment(actor, 50);
        break;
    case 2:
        poison_special_actor(actor, effect);
        break;
    case 3:
        cure_special_actor(actor, effect);
        break;
    case 4:
        effect->kind = 0x809c;
        goto place_effect;
    case 5:
    case 6:
        effect->kind = random_special_below(13) + 0x8068;
        goto place_effect;
    case 7:
        effect->kind = 0x8041;
place_effect:
        special_shared.display[actor->row][actor->column].flags |= 2;
        place_generated_effect(actor->row, actor->column, effect);
        break;
    default:
        show_special_message(default_message);
        format_special_message(special_message_buffer,
                               disappearance_format,
                               special_object_name(object));
        show_special_message(special_message_buffer);
        destroy_special_object(object, 1L);
        break;
    }
    recycle_generated_effect(effect);
    return 0;
}
