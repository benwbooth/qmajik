#include "qapi.h"
#include "gstate.h"
/* Square creature attachment and display update recovered from MAJIK.EXE. */

enum actor_add_display_rule {
    ACTOR_ADD_CONFUSION_GLYPH_COUNT = 58
};

extern unsigned char map_runtime_data;
extern int far video_class;
extern int far inner_border_colour;
extern int far accent_border_colour;
#define added_shared \
    shared_game_state
#ifdef QMAJIK_NATIVE_DATA_CELL
/* Floor 0x4_0ACA, creature 0x4_0ACE, record 0x4_0AD2 list tables. */
#define added_object_groups (*(qmajik_item far * far * near *)((unsigned char near *)&cell_list_data_base + 10))
#define added_actor_groups (*(qmajik_actor far * far * near *)((unsigned char near *)&cell_list_data_base + 14))
#define added_field_groups (*(qmajik_item far * far * near *)((unsigned char near *)&cell_list_data_base + 18))
#else
qmajik_item far * far *added_object_groups;
qmajik_actor far * far *added_actor_groups;
qmajik_item far * far *added_field_groups;
#endif

/* A square's pixel steps across/down (0x5_22CB / 0x5_22E3). */
#define added_step_across \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define added_step_down \
    (*(int far *)((unsigned char far *)&video_class + 50U))
#define added_current_color accent_border_colour
#define added_other_color inner_border_colour
/* Far pointer to the creature-table-full message in map_runtime_data's data. */
#define added_group_error (*(char far * far *)(&map_runtime_data + 42U))

#ifndef __clang__
extern int report_cell_group_failure(char far *message);
#endif
#ifndef __clang__
extern int run_tag_holder(void far *actor, int kind);
#endif
#ifndef __clang__
extern int run_tag_items(void far *node, int kind);
#endif
#ifndef __clang__
extern int find_visible_actor(int first_row, int first_column,
                              int second_row, int second_column);
#endif
#ifndef __clang__
extern int position_is_in_view(int row, int column);
#endif
#ifndef __clang__
extern void putimage();
#endif
#ifndef __clang__
extern void moveto();
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern void draw_game_text();
#endif
#ifndef __clang__
extern void any_effect_handles(void far *effects, int kind,
                               qmajik_actor far *actor);
#endif

static char occupied_actor_group_error[] = "pm1";

/* Stand a creature onto a square: take a free creature-table slot
   (1..64; "pm1" if the square already holds one), stamp the creature
   and its wielded items with the square and run their entity-arrival
   actions.  With the map up and the square visible, draw it — a confused
   hero shows a random printable glyph.  Unless the creature flies or
   levitates, the square's floor items and field records then run their
   arrival actions (and their map-field actions for the hero). */
int add_actor_to_cell(int row, int column,
                      qmajik_actor far *actor)
{
    qmajik_item far *cursor;
    qmajik_item far *field_record;
    register int group_index_or_colour;

    added_shared.screen_cells[row][column].flags |= QMAJIK_TERRAIN_CHANGED;

    if (added_shared.grid[row][column].creature == 0) {
        group_index_or_colour = 1;
        while (added_actor_groups[group_index_or_colour] != 0 &&
               group_index_or_colour < QMAJIK_CREATURE_LIST_TABLE_CAPACITY)
            ++group_index_or_colour;
        if (group_index_or_colour < QMAJIK_CREATURE_LIST_TABLE_CAPACITY) {
            added_shared.grid[row][column].creature = group_index_or_colour;
            added_actor_groups[group_index_or_colour] = actor;
        } else {
            report_cell_group_failure(added_group_error);
        }
    } else {
        report_cell_group_failure(occupied_actor_group_error);
    }

    actor->column = (unsigned char)column;
    actor->row = (unsigned char)row;
    run_tag_holder(actor, QMAJIK_TAG_ENTITY_ARRIVAL);

    if (actor->equipment_slots != 0) {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0) {
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->row =
                (unsigned char)row;
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->column =
                (unsigned char)column;
            run_tag_items(actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
                          QMAJIK_TAG_ENTITY_ARRIVAL);
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0) {
            if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] !=
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]) {
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->row =
                    (unsigned char)row;
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->column =
                    (unsigned char)column;
                run_tag_items(actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT],
                              QMAJIK_TAG_ENTITY_ARRIVAL);
            }
        }
    }

    if (added_shared.map_showing != 0) {
        if (find_visible_actor(
                added_shared.hero->row,
                added_shared.hero->column,
                actor->row, actor->column) != 0 &&
            position_is_in_view(actor->row, actor->column) != 0) {
            if (actor->leader != 0 ||
                added_shared.hero == actor)
                group_index_or_colour = added_current_color;
            else
                group_index_or_colour = added_other_color;

            putimage(
                (actor->row - added_shared.view_top + 1) *
                    added_step_across,
                (actor->column - added_shared.view_left + 1) *
                    added_step_down,
                added_shared.view_wipe_image, 0);
            moveto(
                (actor->row - added_shared.view_top + 1) *
                    added_step_across,
                (actor->column - added_shared.view_left + 1) *
                    added_step_down);

            if ((added_shared.hero->state_flags &
                 QMAJIK_CREATURE_CONFUSED) != 0)
                added_shared.glyph_echo.bytes[0] =
                    (unsigned char)(random_below(
                        ACTOR_ADD_CONFUSION_GLYPH_COUNT) + '@');
            else
                added_shared.glyph_echo.bytes[0] = actor->glyph;
            draw_game_text(0, added_shared.glyph_echo.bytes);
            added_shared.screen_cells[actor->row][actor->column].flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
            added_shared.screen_cells[actor->row][actor->column].glyph =
                actor->glyph;
        }

        if ((actor->modes & QMAJIK_CREATURE_FLYING) == 0 &&
            (actor->modes & QMAJIK_CREATURE_LEVITATED) == 0) {
            cursor = added_object_groups[
                added_shared.grid[row][column].floor_list];
            while (cursor != 0) {
                if (added_shared.hero == actor)
                    any_effect_handles(cursor->effects, QMAJIK_TAG_MAP_FIELD, actor);
                any_effect_handles(cursor->effects, QMAJIK_TAG_ARRIVAL, actor);
                cursor = cursor->next;
            }

            field_record = added_field_groups[
                added_shared.grid[row][column].record_list];
            if (field_record != 0) {
                if (added_shared.hero == actor)
                    any_effect_handles(field_record, QMAJIK_TAG_MAP_FIELD, actor);
                any_effect_handles(field_record, QMAJIK_TAG_ARRIVAL, actor);
            }
        }
    }
    return 0;
}
