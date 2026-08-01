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

extern struct look_shared_state far look_shared;
extern struct look_object far * far *look_actor_groups;
struct look_category look_categories[1];
extern struct look_object far *find_look_record(void far *records, int kind);
extern int actor_at_look_position(struct look_object far *actor,
                                  int row, int column);
extern void copy_look_text(char far *destination, char far *source);
extern void append_look_text(char far *destination, char far *source);
extern char far *look_object_name(struct look_object far *object);
extern void display_look_message(char far *message);
extern int read_look_key(void);
extern void activate_throne(struct look_object far *actor);
extern char far look_message_buffer[];

struct look_definition throne_definition;

static char stumble_message[] = "You stumble over something";
static char pile_message[] = "You see a pile of stuff";
static char hover_prefix[] = "You hover over a";
static char stand_prefix[] = "You stand on a";
static char throne_prompt[] = "sit on the throne? (y/n)";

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
                if (find_look_record(cursor->effects, 0x55) == 0) {
                    ++count;
                    object = cursor;
                    definition = &look_categories[cursor->kind]
                                      .definitions[cursor->category];
                    subtype = &definition->subtypes[cursor->variant];
                    if ((subtype->flags & 0x8000) != 0) {
                        if (find_look_record(cursor->effects, 0x54) != 0) {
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
                if (actor_at_look_position(
                        look_shared.current_actor,
                        object->row, object->column) == 0) {
                    display_look_message(stumble_message);
                    return 0;
                }
                if (count > 1) {
                    display_look_message(pile_message);
                    return 0;
                }

                if ((look_shared.current_actor->actor_flags & 0x20) != 0 ||
                    (look_shared.current_actor->actor_flags & 0x10) != 0) {
                    if (actor_at_look_position(
                            look_shared.current_actor,
                            object->row, object->column) == 0)
                        return 0;
                    copy_look_text(look_message_buffer, hover_prefix);
                    append_look_text(look_message_buffer,
                                     look_object_name(object));
                    display_look_message(look_message_buffer);
                    return 0;
                }

                copy_look_text(look_message_buffer, stand_prefix);
                append_look_text(look_message_buffer,
                                 look_object_name(object));
                display_look_message(look_message_buffer);

                if (&look_categories[object->kind]
                         .definitions[object->category] ==
                    &throne_definition) {
                    display_look_message(throne_prompt);
                    if (read_look_key() == 'y')
                        activate_throne(look_shared.current_actor);
                }
            }
        }
    }
    return 0;
}
