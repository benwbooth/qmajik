#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Special map-object activation recovered from MAJIK.EXE. */

/* An eleven-byte item kind entry (catalog 7); only its address is
   compared here. */
struct special_kind_entry {
    char kind_fields[11];
};

typedef qmajik_item special_object;

typedef qmajik_effect_record generated_effect;

typedef qmajik_actor special_actor;

#define special_map ((qmajik_index_row far *)shared_game_state.grid)

typedef special_object far *special_object_pointer;
typedef special_object_pointer far *special_object_table;
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define special_object_lists \
    (*(special_object_table *)&floor_list_table)
/* Per-class kind-entry tables inside the item factory data; the
   catalog's class-table anchor 0x4_4C67 sits ten bytes past this
   reference. */
#define special_class_tables \
    ((struct special_kind_entry far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Two adjacent eleven-byte kind entries in the factory data
   (0x4_4A21 and 0x4_4A2C). */
#define first_special_kind \
    (*(struct special_kind_entry far *)(&item_definition_data + 16193U))
#define second_special_kind \
    (*(struct special_kind_entry far *)(&item_definition_data + 16204U))
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern void create_actor_attachment(special_actor far *actor,
                                    int selector);
#endif
#ifndef __clang__
extern void apply_poison(special_actor far *actor,
                         generated_effect far *effect);
#endif
#ifndef __clang__
extern void cure_poison(special_actor far *actor,
                        generated_effect far *effect);
#endif
#ifndef __clang__
extern void execute_cell_position_callbacks(
    int row, int column, generated_effect far *effect);
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#define special_message_buffer shared_message_buffer

static char insufficient_message[] = "Woweee!";
static char default_message[] = "Hmmmmm...";
static char disappearance_format[] = "the%s disappears!";

enum special_object_effect_index {
    SPECIAL_OBJECT_FIXED_EFFECT_INDEX = 156,
    SPECIAL_OBJECT_RANDOM_EFFECT_FIRST_INDEX = 104,
    SPECIAL_OBJECT_RANDOM_EFFECT_COUNT = 13,
    SPECIAL_OBJECT_FINAL_EFFECT_INDEX = 65
};

/* These encoded kinds are unsigned 16-bit values whose high bit selects
   the master-variant table.  Turbo C does not fold the equivalent enum-plus-
   mask expression without changing this function's instruction sequence. */
#define SPECIAL_OBJECT_FIXED_EFFECT_KIND 32924U
#define SPECIAL_OBJECT_RANDOM_EFFECT_FIRST_KIND 32872U
#define SPECIAL_OBJECT_FINAL_EFFECT_KIND 32833U

/* Fire the special object lying on the actor's square (one of two
   specific item kind entries, matched by address). Level five and up
   rolls d10: poison, cure, an attachment, or a master-table effect
   (kinds with the top bit set, catalog 7) burst on the square; any
   other roll makes the object vanish. The scratch record carries the
   object's level as its magnitude -- creator arguments run kind,
   strength, magnitude, tag, handler. */
int activate_special_object(special_actor far *actor)
{
    special_object far *object;
    generated_effect far *effect;
    register int selection;

    object = special_object_lists[
        special_map[actor->row][actor->column].floor_list];
    while (object != 0) {
        if (special_class_tables[object->item_class] + object->kind ==
                &first_special_kind ||
            special_class_tables[object->item_class] + object->kind ==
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
    effect = (generated_effect far *)make_record(0, 0, object->level, 0, 0);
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
        effect->kind = SPECIAL_OBJECT_FIXED_EFFECT_KIND;
        goto place_effect;
    case 5:
    case 6:
        effect->kind = random_below(SPECIAL_OBJECT_RANDOM_EFFECT_COUNT) +
            SPECIAL_OBJECT_RANDOM_EFFECT_FIRST_KIND;
        goto place_effect;
    case 7:
        effect->kind = SPECIAL_OBJECT_FINAL_EFFECT_KIND;
place_effect:
        shared_game_state.screen_cells[actor->row][actor->column].flags |=
            QMAJIK_DISPLAY_CELL_MARKED;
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
    free_record_chain(effect);
    return 0;
}
