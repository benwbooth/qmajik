#include "gstate.h"
/* Current-cell object inspection recovered from MAJIK.EXE. */

struct look_object {
    struct look_object far *next;
    struct look_object far *previous;
    char unused_08[5];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char category;
    unsigned char kind;
    void far *effects;
    char unused_18[0x18];
    unsigned char actor_flags;
};

struct look_subtype {
    char unused_00[0x1f];
    unsigned int flags;
};

struct look_definition {
    char unused_00[5];
    struct look_subtype far *subtypes;
    char unused_09[2];
};

struct look_category {
    struct look_definition far *definitions;
};

struct look_cell {
    unsigned int object_group;
    unsigned int actor_group;
    unsigned int field_group;
    unsigned int terrain_definition;
};

typedef struct look_cell look_row[50];

struct look_shared_state {
    char unused_0000[0x108];
    look_row far *map;
    char unused_010c[0x37];
    struct look_object far *current_actor;
};

extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
#define look_shared (*(struct look_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define look_actor_groups \
    (*(struct look_object far * far * far *)(&actor_detach_error + 4U))
#ifdef QMAJIK_NATIVE_DATA_C0D
#define look_categories ((struct look_category near *)((unsigned char near *)&nd003 + 16775))
#else
struct look_category look_categories[1];
#endif
#define look_message_buffer shared_message_buffer

#ifdef QMAJIK_NATIVE_DATA_C0D
#define throne_definition (*(struct look_definition near *)((unsigned char near *)&nd003 + 16214))
#define stumble_message ((char far *)((char near *)&nd003 + 20769))
#define pile_message ((char far *)((char near *)&nd003 + 20796))
#define hover_prefix ((char near *)&nd003 + 20820)
#define stand_prefix ((char near *)&nd003 + 20837)
#define throne_prompt ((char far *)((char near *)&nd003 + 20852))
#else
struct look_definition throne_definition;

static char stumble_message[] = "You stumble over something";
static char pile_message[] = "You see a pile of stuff";
static char hover_prefix[] = "You hover over a";
static char stand_prefix[] = "You stand on a";
static char throne_prompt[] = "sit on the throne? (y/n)";
#endif

int inspect_current_cell(struct look_object far *object)
{
    struct look_object far *cell_actor;
    struct look_object far *cursor;
    struct look_subtype far *subtype;
    struct look_definition far *definition;
    register int count;

    if (object != 0) {
        cell_actor = look_actor_groups[
            look_shared.map[object->row][object->column].actor_group];
        if (look_shared.current_actor == cell_actor) {
            cursor = object;
            count = 0;
            while (cursor != 0) {
                if (find_record_by_key_8(cursor->effects, 0x55) == 0) {
                    ++count;
                    object = cursor;
                    definition = &look_categories[cursor->kind]
                                      .definitions[cursor->category];
                    subtype = &definition->subtypes[cursor->variant];
                    if ((subtype->flags & 0x8000) != 0) {
                        if (find_record_by_key_8(cursor->effects, 0x54) != 0) {
                            while (cursor != 0) {
                                if (cursor->next != 0 &&
                                    (cursor->next->flags & 0x10) == 0)
                                    break;
                                while (cursor != 0 &&
                                       (cursor->flags & 1) != 0)
                                    cursor = cursor->next;
                                if (cursor != 0)
                                    cursor = cursor->next;
                            }
                        }
                    }
                } else {
                    definition = &look_categories[cursor->kind]
                                      .definitions[cursor->category];
                    subtype = &definition->subtypes[cursor->variant];
                    if ((subtype->flags & 0x8000) != 0) {
                        while (cursor != 0) {
                            if (cursor->next != 0 &&
                                (cursor->next->flags & 0x10) == 0)
                                break;
                            while (cursor != 0 &&
                                   (cursor->flags & 1) != 0)
                                cursor = cursor->next;
                            if (cursor != 0)
                                cursor = cursor->next;
                        }
                    }
                }

                while (cursor != 0 && (cursor->flags & 1) != 0)
                    cursor = cursor->next;
                if (cursor != 0)
                    cursor = cursor->next;
            }

            if (count != 0) {
                if (path_reaches_coordinate(
                        look_shared.current_actor,
                        object->row, object->column) == 0) {
                    write_message_line(stumble_message);
                    return 0;
                }
                if (count > 1) {
                    write_message_line(pile_message);
                    return 0;
                }

                if ((look_shared.current_actor->actor_flags & 0x20) != 0 ||
                    (look_shared.current_actor->actor_flags & 0x10) != 0) {
                    if (path_reaches_coordinate(
                            look_shared.current_actor,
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

                if (&look_categories[object->kind]
                         .definitions[object->category] ==
                    &throne_definition) {
                    write_message_line(throne_prompt);
                    if (read_and_echo_key() == 'y')
                        activate_special_object(look_shared.current_actor);
                }
            }
        }
    }
    return 0;
}


#undef look_message_buffer
#undef look_actor_groups
#undef look_shared
