#include "qapi.h"
#include "gstate.h"
/* Map-cell display glyph selection recovered from MAJIK.EXE. */

/* Eight-byte grid entry (recomp/NAMING.md). */
typedef qmajik_index_cell glyph_map_row[QMAJIK_MAP_COLUMNS];

extern unsigned char floor_list_table;
#define glyph_map \
    (*(glyph_map_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define glyph_hero shared_game_state.hero
#define glyph_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define glyph_actor_lists \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))
#define glyph_field_lists \
    (*(qmajik_pool_record far * far * far *)(&floor_list_table + 8U))
#ifndef __clang__
extern int random_below(int upper);
#endif

#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define glyph_definition_groups \
    (*(qmajik_item_kind far * near (*)[1]) \
         ((unsigned char near *)&item_factory_data_base + \
          QMAJIK_FACTORY_CLASS_TABLE_OFFSET))
#define terrain_glyph_definitions \
    (*(qmajik_item_kind near (*)[1]) \
         ((unsigned char near *)&item_factory_data_base + \
          QMAJIK_TERRAIN_GLYPH_TABLE_OFFSET))
#define obscured_glyph \
    (*(unsigned char near *) \
         ((unsigned char near *)&item_factory_data_base + \
          QMAJIK_OBSCURED_GLYPH_OFFSET))
#else
qmajik_item_kind far *glyph_definition_groups[1];
qmajik_item_kind terrain_glyph_definitions[1];
unsigned char obscured_glyph;
#endif

/* Pick the glyph a map square shows: a confused hero sees a random glyph;
   a concealment effect on the square, creature, or an unburied item
   substitutes its magnitude (the rubble marker selects the shared glyph);
   otherwise the visible
   creature's glyph, the first unconcealed item's kind glyph, or the
   terrain's glyph entry decides. */
unsigned int map_cell_glyph(register int row, int column)
{
    qmajik_item_kind far *definition;
    qmajik_actor far *actor;
    qmajik_item far *node;
    qmajik_pool_record far *effect;
    int terrain;
    register unsigned int resolved_glyph;

    if ((glyph_hero->state_flags & QMAJIK_CREATURE_CONFUSED) != 0)
        return random_below(QMAJIK_CONFUSION_GLYPH_FACES) +
            QMAJIK_CONFUSION_GLYPH_BASE;

    effect = glyph_field_lists[glyph_map[row][column].record_list];
    if ((effect = find_record_by_tag(
             effect, QMAJIK_TAG_CONCEALED_ITEM)) != 0) {
        if (effect->magnitude == QMAJIK_RUBBLE_GLYPH)
            return obscured_glyph;
        return effect->magnitude;
    }

    actor = glyph_actor_lists[glyph_map[row][column].creature];
    if (actor != 0) {
        resolved_glyph = 0;
        if ((actor->state_flags & QMAJIK_CREATURE_HIDDEN) == 0 ||
            (glyph_hero->state_flags & QMAJIK_CREATURE_SEES_HIDDEN) != 0)
            resolved_glyph = actor->glyph;
        if ((effect = find_record_by_tag(
                 actor->effects, QMAJIK_TAG_CONCEALED_ITEM)) != 0 &&
            resolved_glyph != 0) {
            if (effect->magnitude == QMAJIK_RUBBLE_GLYPH)
                resolved_glyph = obscured_glyph;
            else
                resolved_glyph = effect->magnitude;
        }
        if (resolved_glyph != 0)
            return resolved_glyph;
    }

    node = glyph_object_lists[glyph_map[row][column].floor_list];
    while (node != 0) {
        if ((node->flags & QMAJIK_ITEM_IN_PILE) == 0) {
            if ((effect = find_record_by_tag(
                     node->effects, QMAJIK_TAG_CONCEALED_ITEM)) != 0) {
                if (effect->magnitude == QMAJIK_RUBBLE_GLYPH)
                    resolved_glyph = obscured_glyph;
                else
                    return effect->magnitude;
            }
        }
        if ((effect = find_record_by_kind(
                 node->effects, QMAJIK_EFFECT_CONCEALED_ITEM)) == 0 &&
            (node->flags & QMAJIK_ITEM_IN_PILE) == 0) {
            definition = &glyph_definition_groups[node->item_class][node->kind];
            goto use_definition;
        }
        node = node->next;
    }

    terrain =
        glyph_map[row][column].terrain;
    definition = &terrain_glyph_definitions[terrain];

use_definition:
    return definition->glyph;
}


#undef glyph_field_lists
#undef glyph_actor_lists
#undef glyph_object_lists
#undef glyph_hero
#undef glyph_map
