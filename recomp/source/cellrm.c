#define QMAJIK_TURBO_CALL_HEADER "cellcall.h"
#include "qapi.h"
#include "maptypes.h"
#include "records.h"
#include "qconst.h"
#include "gstate.h"
/* Square record-list removal and map invalidation recovered from
   MAJIK.EXE; umbrella for the historical map-cell translation unit. */

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
/* Screen/terrain grid cell: glyph plus change/seen bits. */
static char cellrm_prefix[2] = {'b', 'd'};
enum cell_removal_data_offset {
    CELL_REMOVAL_GRID_POINTER_OFFSET = 254,
    CELL_REMOVAL_RECORD_LIST_NEAR_ADDRESS = 18,
    CELL_REMOVAL_SCREEN_GRID_POINTER_OFFSET = 305
};
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define list_grid \
    (*(qmajik_map_grid_row far * far *) \
        ((unsigned char far *)&gameinit_data_prefix + \
         CELL_REMOVAL_GRID_POINTER_OFFSET))
/* The record-list table at DS:0x12 (flat 0x4_0AD2, catalog 9);
   the constant-address cast is byte-load-bearing. */
#define record_lists \
    (*(qmajik_effect_record far * far * near *) \
        CELL_REMOVAL_RECORD_LIST_NEAR_ADDRESS)
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define screen_grid \
    (*(qmajik_display_grid_row far * far *) \
        ((unsigned char far *)&gameinit_data_prefix + \
         CELL_REMOVAL_SCREEN_GRID_POINTER_OFFSET))
#define release_chain_record free_record_chain

/* Unlink a record (and the bit-1-grouped records after it) from its
   square's record list, fix the list-table slot — freeing the slot
   when the list empties — release the span to the record pool, and
   mark the screen cell changed.  Already-freed records (flags word
   0x80) are left alone. */
int remove_cell_link(int row, int column, qmajik_effect_record far *record)
{
    qmajik_effect_record far *cursor;
    register int grid_row;
    register int grid_column;

    grid_column = column;
    grid_row = row;
    if (record != 0 && record->flags != QMAJIK_RECORD_FREED) {
        cursor = record;
        while (cursor->next != 0 &&
               (cursor->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
            cursor = cursor->next;
        if (record->previous != 0)
            record->previous->next = cursor->next;
        if (cursor->next != 0)
            cursor->next->previous = record->previous;
        if (record_lists[list_grid[grid_row].cells[grid_column].record_list] ==
            record) {
            record_lists[list_grid[grid_row].cells[grid_column].record_list] =
                cursor->next;
            if (cursor->next == 0)
                list_grid[grid_row].cells[grid_column].record_list = 0;
        }
        cursor->next = 0;
        record->previous = 0;
        release_chain_record(record);
        screen_grid[grid_row].cells[grid_column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }
    return 1;
}

/* ---- second historical module half of C0AF50 ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Original map-cell insertion, removal, and placement translation unit. */

/* ===== Begin inlined source: CELLDATA.C ===== */
#include "qconst.h"
#include "celldata.h"
/* Per-square record-list anchors recovered from MAJIK.EXE. */
/* The four serialized bytes preserve the historical data prefix. */
typedef struct cell_list_data_layout cell_list_data_layout;
extern cell_list_data_layout cell_list_data;
struct cell_list_data_layout {
    unsigned char serialized_bytes_0000[4];
};
cell_list_data_layout cell_list_data = {
    {
        0x73, 0x31, 0x00, 0x00,
    },
};
unsigned char floor_list_table = 0;
static unsigned char floor_list_table_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
unsigned char creature_list_table = 0;
static unsigned char creature_list_table_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
unsigned char field_groups_anchor = 0;
static unsigned char field_group_pointer_tail[
    QMAJIK_FAR_POINTER_BYTES - 1] = {0, 0, 0};
/* ===== End inlined source: CELLDATA.C ===== */


/* ===== Begin inlined source: celladd.c ===== */
#include "qapi.h"
#include "mapaddr.h"
#include "gstate.h"
#include "celldata.h"
/* Square record-list and floor-list attachment recovered from MAJIK.EXE. */

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
/* Screen/terrain grid cell: glyph plus change/seen bits. */
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define grid_cells \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define map_marks \
    (*(qmajik_display_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
/* Record-list table 0x4_0AD2 and floor-list table 0x4_0ACA (catalog 9). */
#define cell_node_groups QMAJIK_RECORD_LIST_TABLE(qmajik_link_node)
#define cell_object_groups QMAJIK_FLOOR_LIST_TABLE(qmajik_item)
/* Far pointers to the table-full messages, stored in map_runtime_data's data. */
#define cell_group_error_message \
    (*(char far * far *)(&map_runtime_data + 34U))
#define cell_object_group_error_message \
    (*(char far * far *)(&map_runtime_data + 38U))

int report_cell_group_failure(char far *message);
int run_tag_items(void far *chain, int flags);

/* Attach a record chain to a square's record list: reuse the square's
   slot when it has one, prepending the chain, else probe the table
   for a free slot (1..997 — the last two are unreachable by design),
   and mark the screen cell changed. */
int add_node_chain_to_cell(int source_row, int column,
                           qmajik_link_node far *chain)
{
    register int row;
    register int group;
    qmajik_link_node far *old_head;

    row = source_row;
    if (grid_cells[row].cells[column].record_list == 0) {
        group = 1;
        while (cell_node_groups[group] != 0 && group < 999)
            ++group;
        if (group < 998) {
            grid_cells[row].cells[column].record_list = group;
            cell_node_groups[group] = chain;
        } else {
            report_cell_group_failure(cell_group_error_message);
        }
    } else {
        old_head = cell_node_groups[
            grid_cells[row].cells[column].record_list];
        cell_node_groups[grid_cells[row].cells[column].record_list] = chain;
        while (chain->next != 0)
            chain = chain->next;
        chain->next = old_head;
        old_head->previous = chain;
    }
    map_marks[row].cells[column].flags |= 1;
    return 0;
}

/* Attach an item chain to a square's floor list: mark the screen cell
   changed, stamp every item's row/column, prepend to the square's
   slot or probe the floor table for a free one (1..298), then run the
   chain's arrival actions (tag 0x3f0). */
int add_object_chain_to_cell(int row, int column,
                             qmajik_item far *chain)
{
    register int group;
    qmajik_item far *cursor;
    qmajik_item far *old_head;

    if (chain != 0) {
        map_marks[row].cells[column].flags |= 1;
        if (grid_cells[row].cells[column].floor_list == 0) {
            group = 1;
            while (cell_object_groups[group] != 0 && group < 299)
                ++group;
            if (group < 299) {
                grid_cells[row].cells[column].floor_list = group;
                cell_object_groups[group] = chain;
                cursor = chain;
                while (cursor != 0) {
                    cursor->row = (unsigned char)row;
                    cursor->column = (unsigned char)column;
                    cursor = cursor->next;
                }
            } else {
                report_cell_group_failure(cell_object_group_error_message);
            }
        } else {
            chain->row = (unsigned char)row;
            chain->column = (unsigned char)column;
            cursor = chain;
            while (cursor->next != 0) {
                cursor = cursor->next;
                cursor->row = (unsigned char)row;
                cursor->column = (unsigned char)column;
            }
            old_head = cell_object_groups[
                grid_cells[row].cells[column].floor_list];
            cell_object_groups[grid_cells[row].cells[column].floor_list] =
                chain;
            cursor->next = old_head;
            old_head->previous = cursor;
        }
        run_tag_items(chain, QMAJIK_TAG_ENTITY_ARRIVAL);
    }
    return 0;
}
/* ===== End inlined source: celladd.c ===== */
/* ===== Begin inlined source: actoradd.c ===== */
#include "qapi.h"
#include "mapaddr.h"
#include "gstate.h"
#include "celldata.h"
/* Square creature attachment and display update recovered from MAJIK.EXE. */

enum actor_add_display_rule {
    ACTOR_ADD_CONFUSION_GLYPH_COUNT = 58
};

extern int far video_class;
extern int far inner_border_colour;
extern int far accent_border_colour;
#define added_shared \
    shared_game_state
/* Floor 0x4_0ACA, creature 0x4_0ACE, record 0x4_0AD2 list tables. */
#define added_object_groups QMAJIK_FLOOR_LIST_TABLE(qmajik_item)
#define added_actor_groups QMAJIK_CREATURE_LIST_TABLE(qmajik_actor)
#define added_field_groups QMAJIK_RECORD_LIST_TABLE(qmajik_item)

/* A square's pixel steps across/down (0x5_22CB / 0x5_22E3). */
#define added_step_across \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define added_step_down \
    (*(int far *)((unsigned char far *)&video_class + 50U))
#define added_current_color accent_border_colour
#define added_other_color inner_border_colour
/* Far pointer to the creature-table-full message in map_runtime_data's data. */
#define added_group_error (*(char far * far *)(&map_runtime_data + 42U))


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
/* ===== End inlined source: actoradd.c ===== */

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_CELL_LISTS
/* ===== Begin inlined source: coreutil.c ===== */
#if !defined(QMAJIK_SEGMENT) || \
        QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
#define QMAJIK_FAR_STRING_IMPLEMENTATION 1
#endif
#include "qapi.h"
#include "gstate.h"
#include "records.h"
/* Small game-owned leaf routines recovered directly from MAJIK.EXE. */

#include "coredef.h"

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clamp a panel coordinate to the 0..34 band (shims: 0x56B0). */
int clamp_panel_row(int panel_row)
{
    panel_row = panel_row < 0 ? 0 : panel_row;
    panel_row = panel_row > CORE_PANEL_ROW_MAXIMUM
        ? CORE_PANEL_ROW_MAXIMUM
        : panel_row;
    return panel_row;
}

/* Clamp a panel coordinate to the 0..76 band (shims: 0x56DD). */
int clamp_panel_column(int panel_column)
{
    panel_column = panel_column < 0 ? 0 : panel_column;
    panel_column = panel_column > CORE_PANEL_COLUMN_MAXIMUM
        ? CORE_PANEL_COLUMN_MAXIMUM
        : panel_column;
    return panel_column;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* The item factory's byte clear (image 0xD5D1; catalog 17). */
int clear_bytes(char far *where, int count)
{
    int index;

    for (index = 0; index < count; ++index) {
        *where = 0;
        ++where;
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Clamp a map row to the 0..99 grid. */
int clamp_map_row(int map_row)
{
    map_row = map_row < 0 ? 0 : map_row;
    map_row = map_row > QMAJIK_LAST_MAP_ROW ? QMAJIK_LAST_MAP_ROW : map_row;
    return map_row;
}

/* Clamp a map column to the 0..49 grid. */
int clamp_map_column(int map_column)
{
    map_column = map_column < 0 ? 0 : map_column;
    map_column = map_column > QMAJIK_LAST_MAP_COLUMN
                     ? QMAJIK_LAST_MAP_COLUMN : map_column;
    return map_column;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* The runtime's own far string copy (image 0x1D058; catalog COPY_TO). */
int strcpy(char far *destination, char far *source)
{
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}

/* Far string append (image 0x1D08A; catalog APPEND_TO). */
int strcat(char far *destination, char far *source)
{
    while (*destination != 0)
        ++destination;
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Effect-total callback (image 0x21C84): add the record's magnitude to
   the running total.  The candidate the total is being computed for
   arrives as a far-pointer word pair and is not read. */
int record_value_plus(int candidate_offset, int candidate_segment,
                      qmajik_pool_record far *record, int amount)
{
    return record->magnitude + amount;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* Far string length (image 0x1D0CA; catalog MEASURE_STRING). */
int strlen(char far *text)
{
    int length;

    length = 0;
    while (*text != 0) {
        ++length;
        ++text;
    }
    return length;
}

/* Far string comparison: zero when equal, one otherwise. */
int text_different(char far *left, char far *right)
{
    while (*left != 0) {
        if (*left != *right)
            goto different;
        ++left;
        ++right;
    }
    if (*right == 0)
        return 0;
different:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
/* True inside the playable map area, rows 1..98 and columns 1..48
   (image 0x9854; catalog IN_BOUNDS). */
int position_in_bounds(int row, int column)
{
    return column <= CORE_INTERIOR_COLUMN_MAXIMUM && column >= 1 &&
           row <= CORE_INTERIOR_ROW_MAXIMUM && row >= 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_CELL_LISTS
#define core_map_grid \
    (*(qmajik_map_grid_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Set a square's kind word to 2 (image 0xB980; catalog MARK_SQUARE).  Every
   recovered caller also supplies a level/context word, which this operation
   does not need. */
int mark_square(int row, int column, int ignored_level)
{
    core_map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
    return 0;
}

#undef core_map_grid
#endif

/* Creature-record view (catalog 3). */
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Clear mode bits on a creature, unless it is no longer there. */
int clear_other_flags(qmajik_actor far *record, unsigned char mask)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) == 0)
        record->modes &= ~mask;
    return 1;
}
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Roll `rolls` dice of `sides` faces onto a base (image 0x5923;
   catalog ROLL_DICE_POOL); zero faces returns the base alone. */
int roll_dice_total(int base, int rolls, int sides)
{
    int index;
    int total;

    total = 0;
    if (sides == 0)
        return base;
    for (index = 0; index < rolls; ++index)
        total += random_below(sides);
    return base + total;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_DISPLAY
/* Sweep the speaker from one frequency toward another in fixed steps. */
int play_tone_sweep(qmajik_speaker_frequency frequency,
                    qmajik_speaker_frequency end,
                    qmajik_tone_delay duration, int step)
{
    for (; frequency < end; frequency = frequency + step) {
        sound(frequency);
        delay(duration);
    }
    nosound();
    return 0;
}

/* Alternate two speaker tones a fixed number of times. */
int play_alternating_tones(qmajik_speaker_frequency first_frequency,
                           qmajik_speaker_frequency second_frequency,
                           qmajik_tone_delay duration, int repeats)
{
    int index;

    for (index = 0; index < repeats; ++index) {
        sound(first_frequency);
        delay(duration);
        sound(second_frequency);
        delay(duration);
    }
    nosound();
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Replace every character of a string with a random one from the
   58-character run starting at '@' (image 0xDECF). */
int randomize_text(char far *text)
{
    int index;

    for (index = 0; text[index] != 0; ++index) {
        text[index] = (char)random_below(CORE_RANDOM_TEXT_CHARACTER_COUNT) +
            '@';
    }
    return 0;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Decay a record's magnitude by a tenth each tick; unlink and recycle
   it from its square once the magnitude runs out. */
int decay_record(qmajik_pool_record far *owner,
                 qmajik_pool_record far *record)
{
    record->magnitude -= record->magnitude / CORE_RECORD_DECAY_DIVISOR;
    if (record->magnitude <= 0)
        unlink_and_recycle_record(owner);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* A record holding three far pointers and a trailing word from +0x0e
   on; not matched to a catalog family, so it remains private here. */
struct pointer_flags {
    char before_pointers[CORE_POINTER_RECORD_PREFIX_BYTES];
    void far *large;           /* +0x0e */
    void far *medium;          /* +0x12 */
    void far *small;           /* +0x16 */
    int extra;                 /* +0x1a */
};

/* Build a nibble-spaced mask of which of the record's three pointers
   and trailing word are set. */
unsigned pointer_flag_mask(struct pointer_flags far *record)
{
    unsigned pointer_mask;

    pointer_mask = 0;
    if (record->small != 0)
        pointer_mask |= CORE_POINTER_SMALL_PRESENT;
    if (record->medium != 0)
        pointer_mask |= CORE_POINTER_MEDIUM_PRESENT;
    if (record->large != 0)
        pointer_mask |= CORE_POINTER_LARGE_PRESENT;
    if (record->extra != 0)
        pointer_mask |= CORE_POINTER_EXTRA_PRESENT;
    return pointer_mask;
}
#endif
#endif
/* ===== End inlined source: coreutil.c ===== */
#undef QMAJIK_SEGMENT

#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: mapcell.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square chain teardown and terrain updates recovered from MAJIK.EXE. */

#include "mapcell.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clear a square back to plain terrain (6), releasing any floor chain
   first; solid squares (2) keep their terrain word. */
int reset_square(int row, int column, int unused_level)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    if (map_object_grid[row].cells[column].terrain != QMAJIK_TERRAIN_OCCUPIED)
        map_object_grid[row].cells[column].terrain = 6;
    return 0;
}

/* Set a square's terrain word, releasing any floor chain first. */
int set_square_kind(int row, int column, int state, int unused_level)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    map_object_grid[row].cells[column].terrain = state;
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Release a square's floor chain back to the item/owner pool and free
   its floor-table slot. */
int remove_cell_object(int row, int column)
{
    if (map_object_grid[row].cells[column].floor_list != 0) {
        release_item_chain(
            object_slots[map_object_grid[row].cells[column].floor_list].object);
        object_slots[map_object_grid[row].cells[column].floor_list].object = 0;
        map_object_grid[row].cells[column].floor_list = 0;
    }
    return 0;
}
#endif


#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Recycle a square's record chain back to the pool and free its
   record-table slot. */
int remove_map_cell_link(int row, int column)
{
    if (map_object_grid[row].cells[column].record_list != 0) {
        free_record_chain(
            link_slots[map_object_grid[row].cells[column].record_list].object);
        link_slots[map_object_grid[row].cells[column].record_list].object = 0;
        map_object_grid[row].cells[column].record_list = 0;
    }
    return 0;
}
#endif
/* ===== End inlined source: mapcell.c ===== */
#undef QMAJIK_PART

#define cell_link grid_cell_link
#define list_grid_cell grid_list_grid_cell
#define list_grid_row grid_list_grid_row
/* ===== Begin inlined source: listgrid.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square record-list unlink (no release) recovered from MAJIK.EXE. */

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define list_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* The record-list table at 0x4_0AD2 (catalog 9). */
#define unlink_cell_lists QMAJIK_RECORD_LIST_TABLE(qmajik_effect_record)

/* Unlink a record (and the bit-1-grouped records after it) from its
   square's record list, fixing the list-table slot and freeing it
   when the list empties; the same walk as remove_cell_link without
   the pool release or the screen mark. */
int unlink_cell_link(qmajik_effect_record far *record, int row, int column)
{
    qmajik_effect_record far *cursor;
    register int grid_row;
    register int grid_column;

    grid_column = column;
    grid_row = row;
    cursor = record;
    while (cursor != 0 &&
           (cursor->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
        cursor = cursor->next;
    if (record->previous != 0)
        record->previous->next = cursor->next;
    if (cursor->next != 0)
        cursor->next->previous = record->previous;
    if (unlink_cell_lists[list_grid[grid_row].cells[grid_column].record_list] == record) {
        unlink_cell_lists[list_grid[grid_row].cells[grid_column].record_list] =
            cursor->next;
        if (cursor->next == 0)
            list_grid[grid_row].cells[grid_column].record_list = 0;
    }
    cursor->next = 0;
    record->previous = 0;
    return 0;
}
/* ===== End inlined source: listgrid.c ===== */
#undef list_grid_row
#undef list_grid_cell
#undef cell_link

#define object_node detached_object_node
/* ===== Begin inlined source: objdet.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square floor-list item detachment recovered from MAJIK.EXE. */

typedef qmajik_item object_node;

/* Grid entry; only the floor-list index is used. */
struct object_cell {
    int floor_list;                     /* +0x00 floor-list table index */
    char rest_of_entry[6];              /* +0x02 creature, record list, terrain */
};

struct object_row {
    struct object_cell cells[QMAJIK_MAP_COLUMNS];
};

/* Screen/terrain grid cell: glyph plus change/seen bits. */
/* 33-byte item variant descriptor; only the flags word is used. */
struct object_subtype {
    char before_flags[31];              /* +0x00 dice, value, name fields */
    unsigned int flags;                 /* +0x1f descriptor flags; 0x8000 changes
                                           how a pile is spanned below */
};

extern unsigned char item_definition_data;
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define object_display \
    (*(qmajik_display_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define object_grid \
    (*(struct object_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* The floor-list table at 0x4_0ACA (catalog 9). */
#define object_groups QMAJIK_FLOOR_LIST_TABLE(object_node)
#define object_categories \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))


char object_head_error[] = "lmi1";
char object_member_error[] = "lmi2";

/* Detach an item chain from its square's floor list: mark the screen
   cell changed, run the leaving actions (tag 0x3ee), then unlink the
   item's span — bit-1-grouped records travel together, and when the
   variant's descriptor flag 0x8000 is set the trailing in-pile items
   (flag 0x10) go with it — fixing the floor-table slot and clearing
   the detached records' squares.  "lmi1"/"lmi2" report a floor list
   that is empty or does not contain the item. */
int detach_object_chain(object_node far *record)
{
    object_node far *cursor;
    struct object_subtype far *subtype;
    qmajik_item_kind far *definition;

    object_display[record->row].cells[record->column].flags |= 1;
    run_tag_items(record, QMAJIK_TAG_DEPARTURE);
    cursor = object_groups[
        object_grid[record->row].cells[record->column].floor_list];
    if (cursor == 0)
        report_cell_group_failure(object_head_error);

    if (cursor == record && cursor->next == 0) {
        object_groups[
            object_grid[record->row].cells[record->column].floor_list] = 0;
        object_grid[record->row].cells[record->column].floor_list = 0;
        record->row = 0;
        record->column = 0;
    } else {
        while (cursor != 0 && cursor != record)
            cursor = cursor->next;
        if (cursor == 0)
            report_cell_group_failure(object_member_error);

        definition = object_categories[record->item_class] + record->kind;
        subtype = (struct object_subtype far *)definition->variants +
                  record->variant;
        if ((subtype->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0) {
            while (cursor->next != 0) {
                if ((cursor->next->flags & QMAJIK_ITEM_IN_PILE) == 0)
                    break;
                do {
                    cursor = cursor->next;
                } while ((cursor->flags & 1) != 0);
            }
        } else {
            while ((cursor->flags & 1) != 0)
                cursor = cursor->next;
        }

        if (cursor->next != 0)
            cursor->next->previous = record->previous;

        if (object_groups[
                object_grid[record->row].cells[record->column].floor_list]
            == record) {
            object_groups[
                object_grid[record->row].cells[record->column].floor_list] =
                cursor->next;
            if (cursor->next == 0)
                object_grid[record->row].cells[record->column].floor_list = 0;
        }

        if (record->previous != 0)
            record->previous->next = cursor->next;
        cursor->next = 0;
        record->previous = 0;

        cursor = record;
        while (cursor != 0) {
            cursor->row = 0;
            cursor->column = 0;
            cursor = cursor->next;
        }
    }
    return 0;
}
/* ===== End inlined source: objdet.c ===== */
#undef object_node

/* ===== Begin inlined source: actdet.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square creature detachment and redraw recovered from MAJIK.EXE. */

/* Screen/terrain grid cell: glyph plus change/seen bits. */
extern int far video_class;
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define actor_display \
    (*(qmajik_display_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define actor_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* The creature-list table at 0x4_0ACE (catalog 9). */
#define actor_groups QMAJIK_CREATURE_LIST_TABLE(qmajik_actor)

/* Zero until the dungeon view is on screen (DGROUP+0x6c). */
#define map_showing \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + 108U))
/* The hero pointer at DGROUP+0x143 (flat 0x4_06B3). */
#define hero \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The map corner the view shows (DGROUP+0x114/+0x116). */
#define view_top (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_left (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
/* The saved square image handed to putimage (DGROUP+0x110). */
#define wipe_image \
    (*(long far *)(QMAJIK_GAME_DATA_BASE + 272U))
/* A square's pixel steps across/down (0x5_22CB / 0x5_22E3). */
#define step_across \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define step_down \
    (*(int far *)((unsigned char far *)&video_class + 50U))
/* The one-character string glyphs are drawn through (DGROUP+0x60). */
#define glyph_text (*(char far *)(QMAJIK_GAME_DATA_BASE + 96U))
#define actor_hands(actor) \
    ((qmajik_equipped_hands far *)(actor)->equipment_slots)


/* "lmmx": the square's creature slot does not hold this creature. */
static char actor_detach_error_text[] = "lmmx";

/* Take a creature down from its square: mark the screen cell changed,
   run the leaving actions (tag 0x3ee) for it and its wielded items,
   free the square's creature-table slot ("lmmx" when the slot does
   not hold it) and zero the creature's square.  With the map up, a
   seen in-view square is redrawn with what lies beneath — the hero's
   own coordinates are put back for the path test, then cleared
   again. */
int detach_actor_from_cell(qmajik_actor far *actor)
{
    qmajik_actor far *head;
    unsigned int row;
    unsigned int column;
    register int glyph;

    row = actor->row;
    column = actor->column;
    actor_display[actor->row].cells[actor->column].flags |= 1;
    run_tag_holder(actor, QMAJIK_TAG_DEPARTURE);

    if (actor_hands(actor) != 0) {
        if (actor_hands(actor)->right_hand != 0) {
            actor_hands(actor)->right_hand->row = (unsigned char)row;
            actor_hands(actor)->right_hand->column = (unsigned char)column;
            run_tag_items(actor_hands(actor)->right_hand,
                          QMAJIK_TAG_DEPARTURE);
        }
        if (actor_hands(actor)->left_hand != 0) {
            if (actor_hands(actor)->right_hand !=
                actor_hands(actor)->left_hand) {
                actor_hands(actor)->left_hand->row = (unsigned char)row;
                actor_hands(actor)->left_hand->column = (unsigned char)column;
                run_tag_items(actor_hands(actor)->left_hand,
                                            QMAJIK_TAG_DEPARTURE);
            }
        }
    }

    head = actor_groups[
        actor_grid[actor->row].cells[actor->column].creature];
    if (head == actor) {
        actor_groups[
            actor_grid[actor->row].cells[actor->column].creature] = 0;
        actor_grid[actor->row].cells[actor->column].creature = 0;
        actor->row = 0;
        actor->column = 0;

        if (map_showing != 0) {
            if (hero == actor) {
                actor->row = (unsigned char)row;
                actor->column = (unsigned char)column;
            }

            if (can_see_coordinate(hero, row, column) != 0 &&
                position_is_in_view(row, column) != 0) {
                glyph = map_cell_glyph(row, column);
                actor_display[row].cells[column].glyph = glyph & QMAJIK_LOW_BYTE_MASK;
                putimage(
                    (row - view_top + 1) * step_across,
                    (column - view_left + 1) * step_down,
                    wipe_image, 0);
                moveto(
                    (row - view_top + 1) * step_across,
                    (column - view_left + 1) * step_down);
                glyph_text = glyph & QMAJIK_LOW_BYTE_MASK;
                draw_game_text(glyph >> 8, &glyph_text);
                actor_display[row].cells[column].flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
            }

            if (hero == actor) {
                actor->row = 0;
                actor->column = 0;
            }
        }
    } else {
        report_cell_group_failure(actor_detach_error_text);
    }
    return 0;
}

#undef actor_hands
/* ===== End inlined source: actdet.c ===== */

#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: mapcell.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square chain teardown and terrain updates recovered from MAJIK.EXE. */

#include "mapcell.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clear a square back to plain terrain (6), releasing any floor chain
   first; solid squares (2) keep their terrain word. */
int reset_square(int row, int column, int unused_level)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    if (map_object_grid[row].cells[column].terrain != QMAJIK_TERRAIN_OCCUPIED)
        map_object_grid[row].cells[column].terrain = 6;
    return 0;
}

/* Set a square's terrain word, releasing any floor chain first. */
int set_square_kind(int row, int column, int state, int unused_level)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    map_object_grid[row].cells[column].terrain = state;
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Release a square's floor chain back to the item/owner pool and free
   its floor-table slot. */
int remove_cell_object(int row, int column)
{
    if (map_object_grid[row].cells[column].floor_list != 0) {
        release_item_chain(
            object_slots[map_object_grid[row].cells[column].floor_list].object);
        object_slots[map_object_grid[row].cells[column].floor_list].object = 0;
        map_object_grid[row].cells[column].floor_list = 0;
    }
    return 0;
}
#endif


#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Recycle a square's record chain back to the pool and free its
   record-table slot. */
int remove_map_cell_link(int row, int column)
{
    if (map_object_grid[row].cells[column].record_list != 0) {
        free_record_chain(
            link_slots[map_object_grid[row].cells[column].record_list].object);
        link_slots[map_object_grid[row].cells[column].record_list].object = 0;
        map_object_grid[row].cells[column].record_list = 0;
    }
    return 0;
}
#endif
/* ===== End inlined source: mapcell.c ===== */
#undef QMAJIK_PART

#define map_cell updated_map_cell
#define map_row updated_map_row
#define object_table updated_object_table
/* ===== Begin inlined source: cellobj.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square creature removal and release recovered from MAJIK.EXE. */

#define prepare_cell_object(object)                            \
    detach_actor_from_cell((qmajik_actor far *)(object))

/* The creature-list table at 0x4_0ACE (catalog 9). */
#define object_table QMAJIK_CREATURE_LIST_TABLE(qmajik_actor)

/* Remove and free the creature standing on a square: detach it from
   the square, unlink it from the creature list, and release its
   record back to the creature pool. */
int remove_creature_at(int row, int column)
{
    qmajik_actor far *object;

    if (shared_game_state.grid[row][column].creature != 0) {
        object = object_table[
            shared_game_state.grid[row][column].creature];
        prepare_cell_object(object);
        unlink_headed_node(object);
        release_creature_record(object);
    }
    return 0;
}
/* ===== End inlined source: cellobj.c ===== */
#undef object_table
#undef map_row
#undef map_cell

#define QMAJIK_PART QMAJIK_PART_TERTIARY
/* ===== Begin inlined source: mapcell.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square chain teardown and terrain updates recovered from MAJIK.EXE. */

#include "mapcell.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clear a square back to plain terrain (6), releasing any floor chain
   first; solid squares (2) keep their terrain word. */
int reset_square(int row, int column, int unused_level)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    if (map_object_grid[row].cells[column].terrain != QMAJIK_TERRAIN_OCCUPIED)
        map_object_grid[row].cells[column].terrain = 6;
    return 0;
}

/* Set a square's terrain word, releasing any floor chain first. */
int set_square_kind(int row, int column, int state, int unused_level)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    map_object_grid[row].cells[column].terrain = state;
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Release a square's floor chain back to the item/owner pool and free
   its floor-table slot. */
int remove_cell_object(int row, int column)
{
    if (map_object_grid[row].cells[column].floor_list != 0) {
        release_item_chain(
            object_slots[map_object_grid[row].cells[column].floor_list].object);
        object_slots[map_object_grid[row].cells[column].floor_list].object = 0;
        map_object_grid[row].cells[column].floor_list = 0;
    }
    return 0;
}
#endif


#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Recycle a square's record chain back to the pool and free its
   record-table slot. */
int remove_map_cell_link(int row, int column)
{
    if (map_object_grid[row].cells[column].record_list != 0) {
        free_record_chain(
            link_slots[map_object_grid[row].cells[column].record_list].object);
        link_slots[map_object_grid[row].cells[column].record_list].object = 0;
        map_object_grid[row].cells[column].record_list = 0;
    }
    return 0;
}
#endif
/* ===== End inlined source: mapcell.c ===== */
#undef QMAJIK_PART

/* ===== Begin inlined source: adjacent.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Directional adjacent-terrain test recovered from MAJIK.EXE. */

/* Grid entry; only the terrain word is used. */
struct adjacent_cell {
    char before_terrain[6];             /* +0x00 floor, creature, record indices */
    int terrain;                        /* +0x06 the position's kind word */
};

struct adjacent_row {
    struct adjacent_cell cells[QMAJIK_MAP_COLUMNS];
};

extern unsigned char movement_and_startup_data;
/* The per-direction step tables at 0x4_0594 / 0x4_0580 (catalog 10);
   directions are numpad-style, 5 meaning none. */
#define adjacent_row_offsets ((int far *)&movement_and_startup_data)
#define adjacent_column_offsets \
    ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define adjacent_grid \
    (*(struct adjacent_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Answer whether any square of the three-wide band two steps toward
   `direction` has terrain equal to `kind` or to 8 (wall/carved).
   Diagonal directions (1/3/7/9) test both the column band and the
   row band; 2/8 test only the column band, 4/6 only the row band. */
int matching_cell_near_step(register int row, register int column,
                          qmajik_direction direction, int kind)
{
    int row_offset;
    int column_offset;

    row_offset = adjacent_row_offsets[direction] * 2;
    column_offset = adjacent_column_offsets[direction] * 2;

    if (((direction == QMAJIK_DIRECTION_NORTHEAST ||
          direction == QMAJIK_DIRECTION_NORTHWEST ||
          direction == QMAJIK_DIRECTION_SOUTHEAST ||
          direction == QMAJIK_DIRECTION_SOUTHWEST) &&
         (adjacent_grid[row - 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row - 1].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column - 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column - 1].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == QMAJIK_TERRAIN_WALL)) ||
        ((direction == QMAJIK_DIRECTION_NORTH ||
          direction == QMAJIK_DIRECTION_SOUTH) &&
         (adjacent_grid[row - 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row - 1].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL)) ||
        ((direction == QMAJIK_DIRECTION_EAST ||
          direction == QMAJIK_DIRECTION_WEST) &&
         (adjacent_grid[row + row_offset].cells[column - 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column - 1].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == QMAJIK_TERRAIN_WALL)))
        return 1;
    return 0;
}
/* ===== End inlined source: adjacent.c ===== */
/* ===== Begin inlined source: listzero.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "celldata.h"
/* Clear the three per-square record-list lookup tables. */

/* The three per-square list tables (catalog 9): record lists at
   0x4_0AD2 (1000 slots), floor lists at 0x4_0ACA (300 slots),
   creature lists at 0x4_0ACE (65 slots). */
#define square_record_lists QMAJIK_RECORD_LIST_TABLE(void)
#define square_floor_lists QMAJIK_FLOOR_LIST_TABLE(void)
#define square_creature_lists QMAJIK_CREATURE_LIST_TABLE(void)

/* Null every slot of the record-, floor- and creature-list tables. */
int clear_square_list_tables(void)
{
    int index;

    for (index = 0; index < QMAJIK_RECORD_LIST_TABLE_CAPACITY; ++index) {
        square_record_lists[index] = 0;
    }
    for (index = 0; index < QMAJIK_FLOOR_LIST_TABLE_CAPACITY; ++index) {
        square_floor_lists[index] = 0;
    }
    for (index = 0; index < QMAJIK_CREATURE_LIST_TABLE_CAPACITY; ++index) {
        square_creature_lists[index] = 0;
    }
    return 0;
}
/* ===== End inlined source: listzero.c ===== */

#define object_node path_object_node
#define map_cell path_map_cell
#define map_row path_map_row
#define shared_map_state_record path_shared_map_state_record
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: cellpath.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square occupancy, sight, and random creature placement recovered
   from MAJIK.EXE. */

#include "cellpath.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Answer whether a square can take a placed thing: rows 1..99 and
   columns 1..49 only; terrain 3 and 8 block, an occupying creature
   blocks, and so does any floor item bearing a kind-0x45c
   (blocks-placement) effect. */
int cell_accepts_object(int row, int column)
{
    qmajik_item far *cursor;
    void far *effects;

    if (row <= 0)
        goto blocked;
    if (row > QMAJIK_LAST_MAP_ROW)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > QMAJIK_LAST_MAP_COLUMN)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALL)
        goto blocked;
    if (shared_game_state.grid[row][column].creature != 0)
        goto blocked;
    if (shared_game_state.grid[row][column].floor_list == 0)
        goto accepted;

    cursor = object_table[
        shared_game_state.grid[row][column].floor_list];
    goto test_object;

scan_object:
    effects = cursor->effects;
    if (effects == 0)
        goto next_object;
    if (find_record_by_kind(effects, QMAJIK_EFFECT_BLOCKS_CELL) == 0)
        goto next_object;

blocked:
    return 0;

next_object:
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

accepted:
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Answer whether sight passes a square: bounds and terrain as above;
   any floor item whose effects carry kind 0x45c blocks.  Of the
   square's record list only the first record's kind is tested — the
   advance below it never loops, kept as recovered. */
int cell_transmits_sight(int row, int column)
{
    qmajik_item far *cursor;
    qmajik_item far *floor_object;

    if (row <= 0)
        goto blocked;
    if (row > QMAJIK_LAST_MAP_ROW)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > QMAJIK_LAST_MAP_COLUMN)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain ==
            QMAJIK_TERRAIN_WALLED)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain ==
            QMAJIK_TERRAIN_WALL)
        goto blocked;
    if (shared_game_state.grid[row][column].floor_list == 0)
        goto check_floor;

    cursor = object_table[
        shared_game_state.grid[row][column].floor_list];
    goto test_object;

scan_object:
    if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
        goto blocked;
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

check_floor:
    if (shared_game_state.grid[row][column].record_list == 0)
        goto accepted;
    floor_object = floor_object_table[
        shared_game_state.grid[row][column].record_list];
    if (floor_object == 0)
        goto accepted;
    if (find_record_by_kind(floor_object, QMAJIK_EFFECT_BLOCKS_CELL) == 0)
        goto next_floor_object;

blocked:
    return 0;

next_floor_object:
    floor_object = floor_object->next;

accepted:
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Stand a creature on the given square when it names one and no
   creature holds it; otherwise roll random in-bounds squares until
   one is open floor (terrain 2), free of creatures, and free of
   kind-0x45c floor items, and stand it there. */
int place_cell_payload(int row, int column, void far *payload)
{
    int occupied;
    qmajik_item far *cursor;
    register int selected_row;
    register int selected_column;

    if (row != 0 && column != 0 &&
        shared_game_state.grid[row][column].creature == 0) {
        add_cell_payload(row, column, payload);
    } else {
        do {
            do {
                do {
                    selected_row = random_below(QMAJIK_INTERIOR_ROW_CHOICES);
                    selected_column = random_below(QMAJIK_INTERIOR_COLUMN_CHOICES);
                } while (position_in_bounds(selected_row, selected_column) == 0);
                occupied = 0;
            } while (shared_game_state.grid[selected_row][selected_column].terrain != QMAJIK_TERRAIN_OCCUPIED ||
                     shared_game_state.grid[selected_row][selected_column].creature != 0);

            if ((cursor = object_table[
                     shared_game_state.grid[selected_row][selected_column]
                         .floor_list]) != 0) {
                while (cursor != 0) {
                    if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
                        occupied = 1;
                    cursor = cursor->next;
                }
            }
        } while (occupied != 0);
        add_cell_payload(selected_row, selected_column, payload);
    }
    return 0;
}
#endif
/* ===== End inlined source: cellpath.c ===== */
#undef QMAJIK_PART
#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: cellpath.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square occupancy, sight, and random creature placement recovered
   from MAJIK.EXE. */

#include "cellpath.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Answer whether a square can take a placed thing: rows 1..99 and
   columns 1..49 only; terrain 3 and 8 block, an occupying creature
   blocks, and so does any floor item bearing a kind-0x45c
   (blocks-placement) effect. */
int cell_accepts_object(int row, int column)
{
    qmajik_item far *cursor;
    void far *effects;

    if (row <= 0)
        goto blocked;
    if (row > QMAJIK_LAST_MAP_ROW)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > QMAJIK_LAST_MAP_COLUMN)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALL)
        goto blocked;
    if (shared_game_state.grid[row][column].creature != 0)
        goto blocked;
    if (shared_game_state.grid[row][column].floor_list == 0)
        goto accepted;

    cursor = object_table[
        shared_game_state.grid[row][column].floor_list];
    goto test_object;

scan_object:
    effects = cursor->effects;
    if (effects == 0)
        goto next_object;
    if (find_record_by_kind(effects, QMAJIK_EFFECT_BLOCKS_CELL) == 0)
        goto next_object;

blocked:
    return 0;

next_object:
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

accepted:
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Answer whether sight passes a square: bounds and terrain as above;
   any floor item whose effects carry kind 0x45c blocks.  Of the
   square's record list only the first record's kind is tested — the
   advance below it never loops, kept as recovered. */
int cell_transmits_sight(int row, int column)
{
    qmajik_item far *cursor;
    qmajik_item far *floor_object;

    if (row <= 0)
        goto blocked;
    if (row > QMAJIK_LAST_MAP_ROW)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > QMAJIK_LAST_MAP_COLUMN)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain ==
            QMAJIK_TERRAIN_WALLED)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain ==
            QMAJIK_TERRAIN_WALL)
        goto blocked;
    if (shared_game_state.grid[row][column].floor_list == 0)
        goto check_floor;

    cursor = object_table[
        shared_game_state.grid[row][column].floor_list];
    goto test_object;

scan_object:
    if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
        goto blocked;
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

check_floor:
    if (shared_game_state.grid[row][column].record_list == 0)
        goto accepted;
    floor_object = floor_object_table[
        shared_game_state.grid[row][column].record_list];
    if (floor_object == 0)
        goto accepted;
    if (find_record_by_kind(floor_object, QMAJIK_EFFECT_BLOCKS_CELL) == 0)
        goto next_floor_object;

blocked:
    return 0;

next_floor_object:
    floor_object = floor_object->next;

accepted:
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Stand a creature on the given square when it names one and no
   creature holds it; otherwise roll random in-bounds squares until
   one is open floor (terrain 2), free of creatures, and free of
   kind-0x45c floor items, and stand it there. */
int place_cell_payload(int row, int column, void far *payload)
{
    int occupied;
    qmajik_item far *cursor;
    register int selected_row;
    register int selected_column;

    if (row != 0 && column != 0 &&
        shared_game_state.grid[row][column].creature == 0) {
        add_cell_payload(row, column, payload);
    } else {
        do {
            do {
                do {
                    selected_row = random_below(QMAJIK_INTERIOR_ROW_CHOICES);
                    selected_column = random_below(QMAJIK_INTERIOR_COLUMN_CHOICES);
                } while (position_in_bounds(selected_row, selected_column) == 0);
                occupied = 0;
            } while (shared_game_state.grid[selected_row][selected_column].terrain != QMAJIK_TERRAIN_OCCUPIED ||
                     shared_game_state.grid[selected_row][selected_column].creature != 0);

            if ((cursor = object_table[
                     shared_game_state.grid[selected_row][selected_column]
                         .floor_list]) != 0) {
                while (cursor != 0) {
                    if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
                        occupied = 1;
                    cursor = cursor->next;
                }
            }
        } while (occupied != 0);
        add_cell_payload(selected_row, selected_column, payload);
    }
    return 0;
}
#endif
/* ===== End inlined source: cellpath.c ===== */
#undef QMAJIK_PART
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef object_node

#define object_node placed_object_node
#define map_cell placed_map_cell
#define map_row placed_map_row
#define shared_map_state_record placed_shared_map_state_record
/* ===== Begin inlined source: placeobj.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Map-object placement and random-position search recovered from MAJIK.EXE. */

#define add_object_to_cell(row, column, object)                 \
    add_object_chain_to_cell(                                   \
        (row), (column), (struct cell_node far *)(object))
/* The floor-list table at 0x4_0ACA (catalog 9). */
#define place_object_table QMAJIK_FLOOR_LIST_TABLE(qmajik_item)

/* Put an item down at the given square, or — when none is named —
   at a random in-bounds open-floor square (terrain 2) free of
   kind-0x45c (blocks-placement) floor items; stamps the item's
   square and attaches it to the floor list, which runs its arrival
   actions. */
int place_on_map(int row, int column,
                 qmajik_item far *object)
{
    int selected_row;
    int selected_column;
    qmajik_item far *cursor;
    register int occupied;

    if (object != 0) {
        if (row != 0 && column != 0) {
            selected_row = row;
            selected_column = column;
        } else {
            do {
                do {
                    do {
                        selected_row = random_below(QMAJIK_INTERIOR_ROW_CHOICES);
                        selected_column = random_below(QMAJIK_INTERIOR_COLUMN_CHOICES);
                        occupied = 0;
                    } while (position_in_bounds(selected_row,
                                                selected_column) == 0);
                } while (shared_game_state
                             .grid[selected_row][selected_column]
                             .terrain != QMAJIK_TERRAIN_OCCUPIED);

                if ((cursor = place_object_table[
                         shared_game_state
                             .grid[selected_row][selected_column]
                             .floor_list]) != 0) {
                    while (cursor != 0) {
                        if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
                            occupied = 1;
                        cursor = cursor->next;
                    }
                }
            } while (occupied);
        }

        object->row = selected_row;
        object->column = selected_column;
        add_object_to_cell(selected_row, selected_column, object);
    }
    return 0;
}
/* ===== End inlined source: placeobj.c ===== */
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef object_node

#define object_node path_object_node
#define map_cell path_map_cell
#define map_row path_map_row
#define shared_map_state_record path_shared_map_state_record
#define QMAJIK_PART QMAJIK_PART_TERTIARY
/* ===== Begin inlined source: cellpath.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square occupancy, sight, and random creature placement recovered
   from MAJIK.EXE. */

#include "cellpath.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Answer whether a square can take a placed thing: rows 1..99 and
   columns 1..49 only; terrain 3 and 8 block, an occupying creature
   blocks, and so does any floor item bearing a kind-0x45c
   (blocks-placement) effect. */
int cell_accepts_object(int row, int column)
{
    qmajik_item far *cursor;
    void far *effects;

    if (row <= 0)
        goto blocked;
    if (row > QMAJIK_LAST_MAP_ROW)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > QMAJIK_LAST_MAP_COLUMN)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALL)
        goto blocked;
    if (shared_game_state.grid[row][column].creature != 0)
        goto blocked;
    if (shared_game_state.grid[row][column].floor_list == 0)
        goto accepted;

    cursor = object_table[
        shared_game_state.grid[row][column].floor_list];
    goto test_object;

scan_object:
    effects = cursor->effects;
    if (effects == 0)
        goto next_object;
    if (find_record_by_kind(effects, QMAJIK_EFFECT_BLOCKS_CELL) == 0)
        goto next_object;

blocked:
    return 0;

next_object:
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

accepted:
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Answer whether sight passes a square: bounds and terrain as above;
   any floor item whose effects carry kind 0x45c blocks.  Of the
   square's record list only the first record's kind is tested — the
   advance below it never loops, kept as recovered. */
int cell_transmits_sight(int row, int column)
{
    qmajik_item far *cursor;
    qmajik_item far *floor_object;

    if (row <= 0)
        goto blocked;
    if (row > QMAJIK_LAST_MAP_ROW)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > QMAJIK_LAST_MAP_COLUMN)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain ==
            QMAJIK_TERRAIN_WALLED)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain ==
            QMAJIK_TERRAIN_WALL)
        goto blocked;
    if (shared_game_state.grid[row][column].floor_list == 0)
        goto check_floor;

    cursor = object_table[
        shared_game_state.grid[row][column].floor_list];
    goto test_object;

scan_object:
    if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
        goto blocked;
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

check_floor:
    if (shared_game_state.grid[row][column].record_list == 0)
        goto accepted;
    floor_object = floor_object_table[
        shared_game_state.grid[row][column].record_list];
    if (floor_object == 0)
        goto accepted;
    if (find_record_by_kind(floor_object, QMAJIK_EFFECT_BLOCKS_CELL) == 0)
        goto next_floor_object;

blocked:
    return 0;

next_floor_object:
    floor_object = floor_object->next;

accepted:
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Stand a creature on the given square when it names one and no
   creature holds it; otherwise roll random in-bounds squares until
   one is open floor (terrain 2), free of creatures, and free of
   kind-0x45c floor items, and stand it there. */
int place_cell_payload(int row, int column, void far *payload)
{
    int occupied;
    qmajik_item far *cursor;
    register int selected_row;
    register int selected_column;

    if (row != 0 && column != 0 &&
        shared_game_state.grid[row][column].creature == 0) {
        add_cell_payload(row, column, payload);
    } else {
        do {
            do {
                do {
                    selected_row = random_below(QMAJIK_INTERIOR_ROW_CHOICES);
                    selected_column = random_below(QMAJIK_INTERIOR_COLUMN_CHOICES);
                } while (position_in_bounds(selected_row, selected_column) == 0);
                occupied = 0;
            } while (shared_game_state.grid[selected_row][selected_column].terrain != QMAJIK_TERRAIN_OCCUPIED ||
                     shared_game_state.grid[selected_row][selected_column].creature != 0);

            if ((cursor = object_table[
                     shared_game_state.grid[selected_row][selected_column]
                         .floor_list]) != 0) {
                while (cursor != 0) {
                    if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
                        occupied = 1;
                    cursor = cursor->next;
                }
            }
        } while (occupied != 0);
        add_cell_payload(selected_row, selected_column, payload);
    }
    return 0;
}
#endif
/* ===== End inlined source: cellpath.c ===== */
#undef QMAJIK_PART
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef object_node
