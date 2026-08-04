#include "gstate.h"
/* Map-cell display glyph selection recovered from MAJIK.EXE. */

struct glyph_effect {
    char unused_00[0x12];
    unsigned int amount;
};

struct glyph_actor {
    char unused_00[8];
    void far *effects;
    char unused_0c[0x21];
    unsigned char flags;
    unsigned char glyph;
};

struct glyph_node {
    struct glyph_node far *next;
    char unused_04[0x0c];
    unsigned int flags;
    unsigned char type;
    unsigned char group;
    void far *effects;
};

struct glyph_definition {
    unsigned char glyph;
    char unused_01[10];
};

struct glyph_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct glyph_map_cell glyph_map_row[50];

struct glyph_shared_state {
    char unused_0000[0x108];
    glyph_map_row far *map;
    char unused_010c[0x37];
    struct glyph_actor far *focus_actor;
};

extern unsigned char actor_detach_error;
#define glyph_shared \
    (*(struct glyph_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define glyph_object_lists \
    (*(struct glyph_node far * far * far *)&actor_detach_error)
#define glyph_actor_lists \
    (*(struct glyph_actor far * far * far *)(&actor_detach_error + 4U))
#define glyph_field_lists \
    (*(void far * far * far *)(&actor_detach_error + 8U))
extern int random_below(int upper);

#ifdef QMAJIK_NATIVE_DATA_C0D
#define glyph_definition_groups (*(struct glyph_definition far * near (*)[1])((unsigned char near *)&nd003 + 16775))
#define terrain_glyph_definitions (*(struct glyph_definition near (*)[1])((unsigned char near *)&nd003 + 16588))
#define obscured_glyph (*(unsigned char near *)((unsigned char near *)&nd003 + 16610))
#else
struct glyph_definition far *glyph_definition_groups[1];
struct glyph_definition terrain_glyph_definitions[1];
unsigned char obscured_glyph;
#endif

unsigned int map_cell_glyph(register int row, int column)
{
    struct glyph_definition far *definition;
    struct glyph_actor far *actor;
    struct glyph_node far *node;
    struct glyph_effect far *effect;
    int terrain_definition;
    register unsigned int result;

    if ((glyph_shared.focus_actor->flags & 0x10) != 0)
        return random_below(0x3a) + 0x40;

    effect = (struct glyph_effect far *)
        glyph_field_lists[glyph_shared.map[row][column].field_list];
    if ((effect = find_record_by_key_14(effect, 0x413)) != 0) {
        if (effect->amount == 0xfa)
            return obscured_glyph;
        return effect->amount;
    }

    actor = glyph_actor_lists[glyph_shared.map[row][column].actor_list];
    if (actor != 0) {
        result = 0;
        if ((actor->flags & 0x20) == 0 ||
            (glyph_shared.focus_actor->flags & 0x40) != 0)
            result = actor->glyph;
        if ((effect = find_record_by_key_14(actor->effects, 0x413)) != 0 &&
            result != 0) {
            if (effect->amount == 0xfa)
                result = obscured_glyph;
            else
                result = effect->amount;
        }
        if (result != 0)
            return result;
    }

    node = glyph_object_lists[glyph_shared.map[row][column].object_list];
    while (node != 0) {
        if ((node->flags & 0x10) == 0) {
            if ((effect = find_record_by_key_14(node->effects, 0x413)) != 0) {
                if (effect->amount == 0xfa)
                    result = obscured_glyph;
                else
                    return effect->amount;
            }
        }
        if ((effect = find_record_by_key_8(node->effects, 0x55)) == 0 &&
            (node->flags & 0x10) == 0) {
            definition = &glyph_definition_groups[node->group][node->type];
            goto use_definition;
        }
        node = node->next;
    }

    terrain_definition =
        glyph_shared.map[row][column].terrain_definition;
    definition = &terrain_glyph_definitions[terrain_definition];

use_definition:
    return definition->glyph;
}


#undef glyph_field_lists
#undef glyph_actor_lists
#undef glyph_object_lists
#undef glyph_shared
