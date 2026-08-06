#include "qapi.h"
#include "gstate.h"
/* Current-cell object inspection recovered from MAJIK.EXE. */

enum current_cell_inspection_data_offset {
    QMAJIK_THRONE_KIND_OFFSET = 16214,
    QMAJIK_STUMBLE_MESSAGE_OFFSET = 20769,
    QMAJIK_PILE_MESSAGE_OFFSET = 20796,
    QMAJIK_HOVER_PREFIX_OFFSET = 20820,
    QMAJIK_STAND_PREFIX_OFFSET = 20837,
    QMAJIK_THRONE_PROMPT_OFFSET = 20852
};

extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define look_creature_lists \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))
#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define look_categories \
    ((qmajik_item_kind far * near *)((unsigned char near *) \
         &item_factory_data_base + QMAJIK_FACTORY_CLASS_TABLE_OFFSET))
#else
qmajik_item_kind far *look_categories[1];
#endif
#define look_message_buffer shared_message_buffer

#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define throne_definition \
    (*(qmajik_item_kind near *)((unsigned char near *) \
         &item_factory_data_base + QMAJIK_THRONE_KIND_OFFSET))
#define stumble_message \
    ((char far *)((char near *)&item_factory_data_base + \
                  QMAJIK_STUMBLE_MESSAGE_OFFSET))
#define pile_message \
    ((char far *)((char near *)&item_factory_data_base + \
                  QMAJIK_PILE_MESSAGE_OFFSET))
#define hover_prefix \
    ((char near *)&item_factory_data_base + QMAJIK_HOVER_PREFIX_OFFSET)
#define stand_prefix \
    ((char near *)&item_factory_data_base + QMAJIK_STAND_PREFIX_OFFSET)
#define throne_prompt \
    ((char far *)((char near *)&item_factory_data_base + \
                  QMAJIK_THRONE_PROMPT_OFFSET))
#else
qmajik_item_kind throne_definition;

static char stumble_message[] = "You stumble over something";
static char pile_message[] = "You see a pile of stuff";
static char hover_prefix[] = "You hover over a";
static char stand_prefix[] = "You stand on a";
static char throne_prompt[] = "sit on the throne? (y/n)";
#endif

/* Describe what lies on the hero's square: count the unconcealed items,
   report a stumble when the square
   cannot be reached, a pile when more than one shows, otherwise name
   the single item ("hover over" when the hero is airborne) and offer
   the sit prompt when its kind entry is the throne's. */
int inspect_current_cell(qmajik_item far *object,
                         long unused_transition_mode)
{
    qmajik_actor far *cell_actor;
    qmajik_item far *cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *definition;
    register int count;

    if (object != 0) {
        cell_actor = look_creature_lists[
            ((qmajik_index_row far *)shared_game_state.grid)
                [object->row][object->column].creature];
        if (shared_game_state.hero == cell_actor) {
            cursor = object;
            count = 0;
            while (cursor != 0) {
                if (find_record_by_kind(
                        cursor->effects, QMAJIK_EFFECT_CONCEALED_ITEM) == 0) {
                    ++count;
                    object = cursor;
                    definition = &look_categories[cursor->item_class]
                                      [cursor->kind];
                    descriptor = &definition->variants[cursor->variant];
                    if ((descriptor->flags & QMAJIK_DESCRIPTOR_ANCHORS_PILE) != 0) {
                        if (find_record_by_kind(
                                cursor->effects,
                                QMAJIK_EFFECT_CLOSED_CONTAINER) != 0) {
                            /* A closed pile anchor hides the items beneath it. */
                            while (cursor != 0) {
                                if (cursor->next != 0 &&
                                    (cursor->next->flags &
                                     QMAJIK_ITEM_IN_PILE) == 0)
                                    break;
                                while (cursor != 0 &&
                                       (cursor->flags &
                                        QMAJIK_ITEM_CHAINED) != 0)
                                    cursor = cursor->next;
                                if (cursor != 0)
                                    cursor = cursor->next;
                            }
                        }
                    }
                } else {
                    definition = &look_categories[cursor->item_class]
                                      [cursor->kind];
                    descriptor = &definition->variants[cursor->variant];
                    if ((descriptor->flags & QMAJIK_DESCRIPTOR_ANCHORS_PILE) != 0) {
                        while (cursor != 0) {
                            if (cursor->next != 0 &&
                                (cursor->next->flags &
                                 QMAJIK_ITEM_IN_PILE) == 0)
                                break;
                            while (cursor != 0 &&
                                   (cursor->flags &
                                    QMAJIK_ITEM_CHAINED) != 0)
                                cursor = cursor->next;
                            if (cursor != 0)
                                cursor = cursor->next;
                        }
                    }
                }

                /* step past the fastened (bit-1) run to the next item */
                while (cursor != 0 &&
                       (cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                    cursor = cursor->next;
                if (cursor != 0)
                    cursor = cursor->next;
            }

            if (count != 0) {
                if (can_see_coordinate(
                        shared_game_state.hero,
                        object->row, object->column) == 0) {
                    write_message_line(stumble_message);
                    return 0;
                }
                if (count > 1) {
                    write_message_line(pile_message);
                    return 0;
                }

                if ((shared_game_state.hero->modes &
                     QMAJIK_CREATURE_LEVITATED) != 0 ||
                    (shared_game_state.hero->modes &
                     QMAJIK_CREATURE_FLYING) != 0) {
                    if (can_see_coordinate(
                            shared_game_state.hero,
                            object->row, object->column) == 0)
                        return 0;
                    strcpy(look_message_buffer, hover_prefix);
                    strcat(look_message_buffer,
                           format_item_display_name(object));
                    write_message_line(look_message_buffer);
                    return 0;
                }

                strcpy(look_message_buffer, stand_prefix);
                strcat(look_message_buffer,
                       format_item_display_name(object));
                write_message_line(look_message_buffer);

                if (&look_categories[object->item_class][object->kind] ==
                    &throne_definition) {
                    write_message_line(throne_prompt);
                    if (read_and_echo_key() == 'y')
                        activate_special_object(shared_game_state.hero);
                }
            }
        }
    }
    return 0;
}


#undef look_message_buffer
#undef look_creature_lists
