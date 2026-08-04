#include "gstate.h"
/* Current-cell object inspection recovered from MAJIK.EXE. */

/*
 * Item record (recomp/NAMING.md item family).  The same view doubles as
 * the hero pointer, whose creature record only has its modes byte at
 * +0x30 read here.
 */
struct look_object {
    struct look_object far *next;
    struct look_object far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bit 1 fastens the next item on, 0x10 buried in a pile */
    unsigned char kind;         /* +0x12: kind within the class table */
    unsigned char item_class;   /* +0x13: which class table */
    void far *effects;          /* +0x14: the item's effect chain */
    char creature_middle[0x18]; /* +0x18..+0x2f: creature-view fields (pack, slots,
                                   moves, kind bytes); none read here */
    unsigned char modes;        /* +0x30: creature modes byte; 0x10/0x20 airborne -
                                   the hero hovers over the square instead of standing */
};

/* 33-byte variant descriptor (catalog 7); only the flag word is read. */
struct look_descriptor {
    char name_dice_and_pointers[0x1f];
    unsigned int flags;         /* +0x1f: 0x8000 marks a pile-anchoring kind */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct look_definition {
    char undecoded[5];
    struct look_descriptor far *descriptors;    /* +0x05 */
    char rank_flags[2];         /* +0x09 */
};

/* One slot of the per-class table list at 0x4_4C67. */
struct look_category {
    struct look_definition far *definitions;
};

/* Eight-byte grid entry (recomp/NAMING.md); only the creature slot is read. */
struct look_cell {
    unsigned int floor_list;    /* +0x00: indexes the floor list table at 0x4_0ACA */
    unsigned int creature_list; /* +0x02: indexes the creature list table at 0x4_0ACE */
    unsigned int record_list;   /* +0x04: indexes the record list table at 0x4_0AD2 */
    unsigned int terrain;       /* +0x06: the position's kind word */
};

typedef struct look_cell look_row[50];

/* Game-state block view (catalog 11): grid pointer and hero pointer. */
struct look_shared_state {
    char before_grid[0x108];
    look_row far *map;          /* +0x108: the 100x50 grid */
    char between_grid_and_hero[0x37];
    struct look_object far *hero;       /* +0x143: the hero pointer */
};

extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
#define look_shared (*(struct look_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define look_creature_lists \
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

/* Describe what lies on the hero's square: count the unconcealed items
   (a kind-0x55 effect conceals one), report a stumble when the square
   cannot be reached, a pile when more than one shows, otherwise name
   the single item ("hover over" when the hero is airborne) and offer
   the sit prompt when its kind entry is the throne's. */
int inspect_current_cell(struct look_object far *object)
{
    struct look_object far *cell_actor;
    struct look_object far *cursor;
    struct look_descriptor far *descriptor;
    struct look_definition far *definition;
    register int count;

    if (object != 0) {
        cell_actor = look_creature_lists[
            look_shared.map[object->row][object->column].creature_list];
        if (look_shared.hero == cell_actor) {
            cursor = object;
            count = 0;
            while (cursor != 0) {
                if (find_record_by_key_8(cursor->effects, 0x55) == 0) {
                    ++count;
                    object = cursor;
                    definition = &look_categories[cursor->item_class]
                                      .definitions[cursor->kind];
                    descriptor = &definition->descriptors[cursor->variant];
                    if ((descriptor->flags & 0x8000) != 0) {
                        if (find_record_by_key_8(cursor->effects, 0x54) != 0) {
                            /* pile anchor with a kind-0x54 effect: skip
                               to the bottom of the buried pile */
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
                    definition = &look_categories[cursor->item_class]
                                      .definitions[cursor->kind];
                    descriptor = &definition->descriptors[cursor->variant];
                    if ((descriptor->flags & 0x8000) != 0) {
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

                /* step past the fastened (bit-1) run to the next item */
                while (cursor != 0 && (cursor->flags & 1) != 0)
                    cursor = cursor->next;
                if (cursor != 0)
                    cursor = cursor->next;
            }

            if (count != 0) {
                if (path_reaches_coordinate(
                        look_shared.hero,
                        object->row, object->column) == 0) {
                    write_message_line(stumble_message);
                    return 0;
                }
                if (count > 1) {
                    write_message_line(pile_message);
                    return 0;
                }

                if ((look_shared.hero->modes & 0x20) != 0 ||
                    (look_shared.hero->modes & 0x10) != 0) {
                    if (path_reaches_coordinate(
                            look_shared.hero,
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

                if (&look_categories[object->item_class]
                         .definitions[object->kind] ==
                    &throne_definition) {
                    write_message_line(throne_prompt);
                    if (read_and_echo_key() == 'y')
                        activate_special_object(look_shared.hero);
                }
            }
        }
    }
    return 0;
}


#undef look_message_buffer
#undef look_creature_lists
#undef look_shared
