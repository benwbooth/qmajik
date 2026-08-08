#define QMAJIK_TURBO_CALL_HEADER "wldcall.h"
#include "qconst.h"
/* World, item-description, party, and reaction systems (segment C0D01). */

#include "worlddef.h"

/* Private initialized-data storage; definitions remain in this TU. */
#include "itemdefs.h"

/* Keep the semantic text catalog visible to Turbo C before its users so the
   generated accesses remain ordinary same-segment struct references. */
#include "itemtext.h"

/* ===== Begin inlined source: terrfill.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Terrain conversion and conditional cell population recovered from MAJIK.EXE. */


enum door_placement_rule {
    DOOR_ITEM_CLASS = 9,
    DOOR_ITEM_KIND = 4,
    GUARANTEED_DOOR_LEVEL_LIMIT = 40,
    DOOR_ROLL_FACES = 20,
    DOOR_PLACEMENT_THRESHOLD = 16,
    FIXED_PROPERTY_LEVEL_LIMIT = 6,
    COMMON_PROPERTY_THRESHOLD = 15,
    COMMON_DOOR_PROPERTY = 0,
    RARE_DOOR_PROPERTY = 2
};

/* Carve a doorway square (terrain 3 becomes plain 6, walls 8 are left
   alone) and usually furnish it with a door item (class 9, kind 4):
   deep levels skip it one time in five; on shallow levels the door's
   property group is forced to the common group three times in four. */
int place_door(int input_row, int input_column, int level)
{
    qmajik_item far *item;
    register int row;
    register int column;

    column = input_column;
    row = input_row;
    if (position_in_bounds(row, column) != 0) {
        if (shared_game_state.grid[row].cells[column].terrain !=
                QMAJIK_TERRAIN_WALL) {
            if (shared_game_state.grid[row].cells[column].terrain ==
                    QMAJIK_TERRAIN_WALLED)
                shared_game_state.grid[row].cells[column].terrain =
                    QMAJIK_TERRAIN_PLAIN;
            if (level <= GUARANTEED_DOOR_LEVEL_LIMIT ||
                random_below(DOOR_ROLL_FACES) >= DOOR_PLACEMENT_THRESHOLD) {
                item = floor_item_lists[
                    shared_game_state.grid[row].cells[column].floor_list];
                while (item != 0) {
                    if (item->item_class == DOOR_ITEM_CLASS &&
                        item->kind == DOOR_ITEM_KIND)
                        return 0;
                    item = item->next;
                }

                if (level < FIXED_PROPERTY_LEVEL_LIMIT) {
                    if (random_below(DOOR_ROLL_FACES) < COMMON_PROPERTY_THRESHOLD)
                        item = manufacture_item(DOOR_ITEM_CLASS, DOOR_ITEM_KIND,
                                                QMAJIK_RANDOM_CHOICE, level,
                                                QMAJIK_RANDOM_CHOICE,
                                                COMMON_DOOR_PROPERTY);
                    else
                        item = manufacture_item(DOOR_ITEM_CLASS, DOOR_ITEM_KIND,
                                                QMAJIK_RANDOM_CHOICE, level,
                                                QMAJIK_RANDOM_CHOICE,
                                                RARE_DOOR_PROPERTY);
                } else {
                    item = manufacture_item(DOOR_ITEM_CLASS, DOOR_ITEM_KIND,
                                            QMAJIK_RANDOM_CHOICE, level,
                                            QMAJIK_RANDOM_CHOICE,
                                            QMAJIK_RANDOM_CHOICE);
                }
                if (item != 0)
                    place_on_map(row, column, item);
            }
        }
    }
    return 0;
}


/* ===== End inlined source: terrfill.c ===== */
/* ===== Begin inlined source: celllook.c ===== */
#include "qapi.h"
#include "worlddef.h"
#include "gstate.h"
/* Current-cell object inspection recovered from MAJIK.EXE. */

enum current_cell_inspection_kind {
    CURRENT_CELL_THRONE_KIND = 21
};

extern char far shared_message_buffer[];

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
        cell_actor = cell_actor_lists[
            shared_game_state.grid[object->row]
                .cells[object->column].creature];
        if (shared_game_state.hero == cell_actor) {
            cursor = object;
            count = 0;
            while (cursor != 0) {
                if (find_record_by_kind(
                        cursor->effects, QMAJIK_EFFECT_CONCEALED_ITEM) == 0) {
                    ++count;
                    object = cursor;
                    definition = &item_catalog.class_tables[cursor->item_class]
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
                    definition = &item_catalog.class_tables[cursor->item_class]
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
                    write_message_line(
                        item_name_data.you_stumble_over_something_text);
                    return 0;
                }
                if (count > 1) {
                    write_message_line(
                        item_name_data.you_see_a_pile_of_stuff_text);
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
                    strcpy(shared_message_buffer,
                           item_name_data.you_hover_over_a_text);
                    strcat(shared_message_buffer,
                           format_item_display_name(object));
                    write_message_line(shared_message_buffer);
                    return 0;
                }

                strcpy(shared_message_buffer,
                       item_name_data.you_stand_on_a_text);
                strcat(shared_message_buffer,
                       format_item_display_name(object));
                write_message_line(shared_message_buffer);

                if (&item_catalog.class_tables[object->item_class]
                                               [object->kind] ==
                    &item_catalog.general_item_kinds[
                        CURRENT_CELL_THRONE_KIND]) {
                    write_message_line(
                        item_name_data.sit_on_the_throne_y_n_text.full_text);
                    if (read_and_echo_key() == 'y')
                        activate_special_object(shared_game_state.hero);
                }
            }
        }
    }
    return 0;
}


/* ===== End inlined source: celllook.c ===== */

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_WORLD_SYSTEM
#define QMAJIK_PART QMAJIK_PART_PRIMARY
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
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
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
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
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
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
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
    shared_game_state.grid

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
#if QMAJIK_PART == QMAJIK_PART_SECONDARY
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
#if QMAJIK_PART == QMAJIK_PART_SECONDARY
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
#if QMAJIK_PART == QMAJIK_PART_SECONDARY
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
#if QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Build a nibble-spaced mask of which of the record's three pointers
   and trailing word are set. */
unsigned int pointer_flag_mask(qmajik_event_record far *record)
{
    unsigned int pointer_mask;

    pointer_mask = 0;
    if (record->first_argument != 0)
        pointer_mask |= CORE_POINTER_SMALL_PRESENT;
    if (record->second_argument != 0)
        pointer_mask |= CORE_POINTER_MEDIUM_PRESENT;
    if (record->third_argument != 0)
        pointer_mask |= CORE_POINTER_LARGE_PRESENT;
    if (record->integer_argument != 0)
        pointer_mask |= CORE_POINTER_EXTRA_PRESENT;
    return pointer_mask;
}
#endif
#endif
/* ===== End inlined source: coreutil.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

/* ===== Begin inlined source: itemname.c ===== */
#include "qapi.h"
#include "worlddef.h"
#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x0D5F5 (1D01:05E5).
 *
 * Builds the complete player-facing item name from linked status records,
 * material and class tables, identification state, bonuses, and charges.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum item_name_layout {
    ITEM_NAME_NUMBER_BUFFER_BYTES = 10,
    ITEM_NAME_DECIMAL_RADIX = 10
};

enum item_name_effect_kind {
    ITEM_NAME_ADJECTIVE_EFFECT = 28,
    ITEM_NAME_SUFFIX_EFFECT = 45,
    ITEM_NAME_CORPSE_EFFECT = 141,
    ITEM_NAME_BROKEN_EFFECT = 142,
    ITEM_NAME_SECOND_OVERRIDE_EFFECT = 148,
    ITEM_NAME_FIRST_OVERRIDE_EFFECT = 149,
    ITEM_NAME_KNOWLEDGE_EFFECT = 168
};

enum item_name_material {
    ITEM_MATERIAL_TIN = 0,
    ITEM_MATERIAL_STEEL = 2,
    ITEM_MATERIAL_WOOD = 36,
    ITEM_MATERIAL_IRON = 46,
    ITEM_MATERIAL_SILVER = 54
};

enum item_name_rule {
    ITEM_QUANTITY_LABEL_ROLL = 60,
    ITEM_QUANTITY_LABEL_LIMIT = 21,
    ITEM_IDENTIFY_LEVEL_ADVANTAGE = 7
};

#define ITEM_NAME_BURNING_EFFECT (QMAJIK_MASTER_VARIANT_MARK | 18)


/* Hero pointer (game state +0x143) and the acting creature (+0x135). */
#define hero \
    shared_game_state.hero
#define acting_creature shared_game_state.focus_actor

/* Compose the item's display name into the shared name buffer: burning
   state (kind 0x8012), full name overrides (0x95/0x94), quantity
   prefix (kind 10), broken state (0x8e), material (enchantment kind 4,
   magnitude 0x36 silver / 0x2e iron / 0x24 wooden / 0 tin / 2 steel),
   then - once identified (flag 2, granted by the hero's kind-0xa8
   knowledge effect or by the acting creature's level) and appraised
   (flag 8) - adjectives (kind 0x1c), corpse names (0x8d), power and
   to-hit/damage bonuses, "of X" suffixes (kind 0x2d) and charges
   (kind 12).  A confused hero (state bit 0x10 or a kind-0x89 effect)
   sees the name scrambled. */
char far *format_item_display_name(qmajik_item far *item)
{
    char far *number_text;
    char number[ITEM_NAME_NUMBER_BUFFER_BYTES];
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    qmajik_effect_record far *record;
    int item_level;
    char of_text[] = " of";
    register int plural;
    register int total;

    plural = total = 0;
    item_name_data.display_name[0] = 0;

    if ((record = find_record_by_kind(item->effects,
                                      ITEM_NAME_BURNING_EFFECT)) != 0)
        strcat(item_name_data.display_name, item_name_data.burning_text);

    if ((record = find_record_by_kind(item->effects,
                                      ITEM_NAME_FIRST_OVERRIDE_EFFECT)) != 0) {
        strcat(item_name_data.display_name, item_name_data.space_text);
        strcat(item_name_data.display_name,
               item_catalog.name_slots.semantic.spell_page_labels[
                   record->magnitude]);
        goto return_name;
    }

    /* a quantity effect above one prefixes "bunch/group/pile of N" */
    record = find_record_by_kind(item->effects,
                                 QMAJIK_EFFECT_QUANTITY);
    if (record != 0 &&
        record->magnitude != 1) {
        if (random_below(ITEM_QUANTITY_LABEL_ROLL) <
                ITEM_QUANTITY_LABEL_LIMIT)
            strcat(item_name_data.display_name, item_name_data.bunch_of_text);
        else if (random_below(ITEM_QUANTITY_LABEL_ROLL) <
                     ITEM_QUANTITY_LABEL_LIMIT)
            strcat(item_name_data.display_name, item_name_data.group_of_text);
        else
            strcat(item_name_data.display_name, item_name_data.pile_of_text);
        number_text = itoa(
            record->magnitude, number,
            ITEM_NAME_DECIMAL_RADIX);
        strcat(item_name_data.display_name, number_text);
        total = strlen(item_name_data.display_name);
        plural = 1;
    }

    if ((record = find_record_by_kind(item->effects,
                                      ITEM_NAME_SECOND_OVERRIDE_EFFECT)) != 0) {
        number_text = item_catalog.name_slots.semantic.spell_page_labels[
            record->magnitude];
        strcat(item_name_data.display_name, number_text);
        goto return_name;
    }

    if ((record = find_record_by_kind(item->effects,
                                      ITEM_NAME_BROKEN_EFFECT)) != 0)
        strcat(item_name_data.display_name, item_name_data.broken_text);

    if ((record = find_record_by_kind(item->effects,
                                      QMAJIK_EFFECT_ENCHANTMENT)) != 0) {
        switch (record->magnitude) {
        case ITEM_MATERIAL_SILVER:
            strcat(item_name_data.display_name, item_name_data.silver_text.full_text); break;
        case ITEM_MATERIAL_IRON:
            strcat(item_name_data.display_name, item_name_data.iron_text.full_text); break;
        case ITEM_MATERIAL_WOOD:
            strcat(item_name_data.display_name, item_name_data.wooden_text); break;
        case ITEM_MATERIAL_TIN:
            strcat(item_name_data.display_name, item_name_data.tin_text); break;
        case ITEM_MATERIAL_STEEL:
            strcat(item_name_data.display_name, item_name_data.steel_text); break;
        }
    }

    /* knowledge (kind 0xa8) at or above the item's level identifies it,
       as does an acting creature seven or more levels above it */
    if ((record = find_record_by_kind(hero->effects,
                                      ITEM_NAME_KNOWLEDGE_EFFECT)) != 0 &&
        record->magnitude >= item->level)
        item->flags |= QMAJIK_ITEM_IDENTIFIED;
    if ((int)acting_creature->level -
            ITEM_IDENTIFY_LEVEL_ADVANTAGE >
            item->level)
        item->flags |= QMAJIK_ITEM_IDENTIFIED;

    if ((item->flags & QMAJIK_ITEM_IDENTIFIED) != 0 &&
        (item->flags & QMAJIK_ITEM_APPRAISED) != 0) {
        /* adjective effects (kind 0x1c) name through the master table */
        record = find_record_by_kind(item->effects,
                                     ITEM_NAME_ADJECTIVE_EFFECT);
        while (record != 0) {
            number_text = qmajik_action_catalog[record->tag].name;
            strcat(item_name_data.display_name, number_text);
            record = record->next;
            if (record != 0)
                record = find_record_by_kind(record,
                                             ITEM_NAME_ADJECTIVE_EFFECT);
        }

        if ((record = find_record_by_kind(item->effects,
                                          ITEM_NAME_CORPSE_EFFECT)) != 0) {
            number_text = format_corpse_name(item, record);
            strcat(item_name_data.display_name, item_name_data.space_text);
            strcat(item_name_data.display_name, number_text);
        } else {
            /* base name from the variant descriptor: class table entry
               (11 bytes a kind) -> descriptor (33 bytes a variant) */
            kind_entry = &item_catalog.class_tables[item->item_class][item->kind];
            descriptor = &kind_entry->variants[item->variant];
            strcat(item_name_data.display_name, item_name_data.space_text);
            strcat(item_name_data.display_name, descriptor->name);
        }
        if (plural)
            strcat(item_name_data.display_name, item_name_data.pair_of_moccocins_text.parts.plural_suffix);

        /* flag 0x200: sum the power effects (kind 0x9b) into one bonus */
        if ((item->flags &
                QMAJIK_ITEM_CURSED) != 0) {
            total = 0;
            record = find_record_by_kind(item->effects,
                                         QMAJIK_EFFECT_POWER_BONUS);
            while (record != 0) {
                total += record->magnitude;
                record = find_record_by_kind(record->next,
                                             QMAJIK_EFFECT_POWER_BONUS);
            }
            if (total >= 0)
                strcat(item_name_data.display_name, item_name_data.positive_bonus_text);
            else
                strcat(item_name_data.display_name, item_name_data.space_text);
            number_text = itoa(total, number, ITEM_NAME_DECIMAL_RADIX);
            strcat(item_name_data.display_name, number_text);
        }

        /* flag 0x100: sum the to-hit (tag 0x408) and damage (tag 0x409)
           bonuses separately */
        if ((item->flags &
                QMAJIK_ITEM_BLESSED) != 0) {
            total = 0;
            record = find_record_by_tag(item->effects,
                                        QMAJIK_TAG_TO_HIT_BONUS);
            while (record != 0) {
                total += record->magnitude;
                record = find_record_by_tag(record->next, QMAJIK_TAG_TO_HIT_BONUS);
            }
            if (total >= 0)
                strcat(item_name_data.display_name, item_name_data.positive_bonus_text);
            else
                strcat(item_name_data.display_name, item_name_data.space_text);
            number_text = itoa(total, number, ITEM_NAME_DECIMAL_RADIX);
            strcat(item_name_data.display_name, number_text);

            total = 0;
            record = find_record_by_tag(item->effects,
                                        QMAJIK_TAG_DAMAGE_BONUS);
            while (record != 0) {
                total += record->magnitude;
                record = find_record_by_tag(record->next, QMAJIK_TAG_DAMAGE_BONUS);
            }
            if (total >= 0)
                strcat(item_name_data.display_name, item_name_data.positive_bonus_text);
            else
                strcat(item_name_data.display_name, item_name_data.space_text);
            number_text = itoa(total, number, ITEM_NAME_DECIMAL_RADIX);
            strcat(item_name_data.display_name, number_text);
        }

        /* "of X, Y" suffixes from kind-0x2d effects; the first one also
           prints the item's level as " L%d" */
        record = find_record_by_kind(item->effects,
                                     ITEM_NAME_SUFFIX_EFFECT);
        total = 1;
        while (record != 0) {
            if (total) {
                strcat(item_name_data.display_name, of_text);
                total = 0;
                if (record != 0) {
                    strcat(item_name_data.display_name, item_name_data.level_marker_text);
                    item_level = item->level;
                    sprintf(number, item_name_data.decimal_format_text, item_level);
                    strcat(item_name_data.display_name, number);
                }
            } else {
                strcat(item_name_data.display_name, item_name_data.comma_text);
            }
            strcat(item_name_data.display_name,
                   qmajik_action_catalog[record->tag].name);
            record = record->next;
            if (record != 0)
                record = find_record_by_kind(record, ITEM_NAME_SUFFIX_EFFECT);
        }

        /* charges (kind 12) print as " (N)" */
        if ((record = find_record_by_kind(item->effects,
                                          QMAJIK_EFFECT_ITEM_CHARGES)) != 0) {
            strcat(item_name_data.display_name, item_name_data.open_parenthesis_text);
            number_text = itoa(
                record->magnitude, number,
                ITEM_NAME_DECIMAL_RADIX);
            strcat(item_name_data.display_name, number_text);
            strcat(item_name_data.display_name, item_name_data.sit_on_the_throne_y_n_text.parts.close_parenthesis);
        }
    } else {
        kind_entry = &item_catalog.class_tables[item->item_class][item->kind];
        descriptor = &kind_entry->variants[item->variant];
        number_text = descriptor->name;
        strcat(item_name_data.display_name, item_name_data.space_text);
        strcat(item_name_data.display_name, number_text);
        if (plural)
            strcat(item_name_data.display_name, item_name_data.pair_of_moccocins_text.parts.plural_suffix);
    }

    if ((item->flags &
            QMAJIK_ITEM_SHOP_STOCK) != 0)
        strcat(item_name_data.display_name, item_name_data.unpaid_text);

    if ((hero->state_flags &
            QMAJIK_CREATURE_CONFUSED) != 0 ||
        find_record_by_kind(hero->effects,
                            QMAJIK_EFFECT_CONFUSION) != 0)
        randomize_text(item_name_data.display_name);

return_name:
    return item_name_data.display_name;
}


#undef qmajik_action_catalog
#undef item_name_text_at
#undef item_name_buffer_at
#undef acting_creature
#undef hero
/* ===== End inlined source: itemname.c ===== */

/* ===== Begin inlined source: txtrand.c ===== */
/* Second slice of the shared coreutil.c fragment for segment 0x0d01,
   recovered from MAJIK.EXE. */
/* Random text substitution helper. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_WORLD_SYSTEM
#define QMAJIK_PART QMAJIK_PART_SECONDARY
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
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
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
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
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
#if QMAJIK_PART == QMAJIK_PART_PRIMARY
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
    shared_game_state.grid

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
#if QMAJIK_PART == QMAJIK_PART_SECONDARY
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
#if QMAJIK_PART == QMAJIK_PART_SECONDARY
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
#if QMAJIK_PART == QMAJIK_PART_SECONDARY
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
#if QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Build a nibble-spaced mask of which of the record's three pointers
   and trailing word are set. */
unsigned int pointer_flag_mask(qmajik_event_record far *record)
{
    unsigned int pointer_mask;

    pointer_mask = 0;
    if (record->first_argument != 0)
        pointer_mask |= CORE_POINTER_SMALL_PRESENT;
    if (record->second_argument != 0)
        pointer_mask |= CORE_POINTER_MEDIUM_PRESENT;
    if (record->third_argument != 0)
        pointer_mask |= CORE_POINTER_LARGE_PRESENT;
    if (record->integer_argument != 0)
        pointer_mask |= CORE_POINTER_EXTRA_PRESENT;
    return pointer_mask;
}
#endif
#endif
/* ===== End inlined source: coreutil.c ===== */
/* ===== End inlined source: txtrand.c ===== */

/* ===== Begin inlined source: mapglyph.c ===== */
#include "qapi.h"
#include "worlddef.h"
#include "gstate.h"
/* Map-cell display glyph selection recovered from MAJIK.EXE. */

#define glyph_map \
    shared_game_state.grid
#define glyph_hero shared_game_state.hero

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

    effect = cell_record_lists.objects[glyph_map[row].cells[column].record_list];
    if ((effect = find_record_by_tag(
             effect, QMAJIK_TAG_CONCEALED_ITEM)) != 0) {
        if (effect->magnitude == QMAJIK_RUBBLE_GLYPH)
            return item_catalog.terrain_and_fixture_kinds[2].glyph;
        return effect->magnitude;
    }

    actor = cell_actor_lists[glyph_map[row].cells[column].creature];
    if (actor != 0) {
        resolved_glyph = 0;
        if ((actor->state_flags & QMAJIK_CREATURE_HIDDEN) == 0 ||
            (glyph_hero->state_flags & QMAJIK_CREATURE_SEES_HIDDEN) != 0)
            resolved_glyph = actor->glyph;
        if ((effect = find_record_by_tag(
                 actor->effects, QMAJIK_TAG_CONCEALED_ITEM)) != 0 &&
            resolved_glyph != 0) {
            if (effect->magnitude == QMAJIK_RUBBLE_GLYPH)
                resolved_glyph =
                    item_catalog.terrain_and_fixture_kinds[2].glyph;
            else
                resolved_glyph = effect->magnitude;
        }
        if (resolved_glyph != 0)
            return resolved_glyph;
    }

    node = floor_item_lists[glyph_map[row].cells[column].floor_list];
    while (node != 0) {
        if ((node->flags & QMAJIK_ITEM_IN_PILE) == 0) {
            if ((effect = find_record_by_tag(
                     node->effects, QMAJIK_TAG_CONCEALED_ITEM)) != 0) {
                if (effect->magnitude == QMAJIK_RUBBLE_GLYPH)
                    resolved_glyph =
                        item_catalog.terrain_and_fixture_kinds[2].glyph;
                else
                    return effect->magnitude;
            }
        }
        if ((effect = find_record_by_kind(
                 node->effects, QMAJIK_EFFECT_CONCEALED_ITEM)) == 0 &&
            (node->flags & QMAJIK_ITEM_IN_PILE) == 0) {
            definition = &item_catalog.class_tables[node->item_class]
                                                     [node->kind];
            goto use_definition;
        }
        node = node->next;
    }

    terrain =
        glyph_map[row].cells[column].terrain;
    definition = &item_catalog.terrain_and_fixture_kinds[terrain];

use_definition:
    return definition->glyph;
}


#undef glyph_hero
#undef glyph_map
/* ===== End inlined source: mapglyph.c ===== */
/* ===== Begin inlined source: partyall.c ===== */
/* Complete item-factory and starting-library implementation. */
#include "factdata.h"

/* ===== Begin inlined source: itemeff.c ===== */
#include "qapi.h"
#include "itemgen.h"
#include "factdata.h"
/* Item-factory effect attachment helpers recovered from MAJIK.EXE. */


/* Allocate and prepend one effect record in pool-header field order. */
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect(
    qmajik_item far *item, int kind, int strength, int magnitude,
    int tag, int handler)
{
    qmajik_factory_effect_record far *effect;

    effect = allocate_pool_record();
    effect->kind = kind;
    effect->magnitude = magnitude;
    effect->tag = tag;
    effect->handler = handler;
    effect->strength = strength;
    effect->flags = 0;
    effect->next = item->effects;
    effect->previous = 0;
    if (effect->next != 0)
        effect->next->previous = effect;
    item->effects = effect;
    QMAJIK_RETURN_ATTACHED_EFFECT(effect);
}
int no_op_item_factory_callback(int callback_context)
{
    return 0;
}

int count_entries_within_rank(qmajik_item_variant far *descriptors,
                            int level, int maximum)
{
    int count;

    for (count = 0;
         descriptors->rank <= level && count < maximum;
         ++count)
        ++descriptors;
    return count;
}

int count_paired_entries(qmajik_item_variant far *descriptor,
                         int generation_level)
{
    int far *list_cursor;
    int count;

    if (descriptor->enchantments == 0)
        return 0;
    list_cursor = descriptor->enchantments;
    count = 0;
    while (*list_cursor != 0) {
        ++list_cursor;
        ++count;
        if (*list_cursor == 0)
            ++list_cursor;
    }
    return count;
}

int count_table_entries(int item_class)
{
    int count;
    qmajik_item_kind far *entry;

    entry = item_catalog.class_tables[item_class];
    count = 0;
    while (entry->glyph != 0) {
        ++entry;
        ++count;
    }
    return count;
}

/* Count property groups whose first template is within the item level. */
int count_groups_within_rank(qmajik_item_variant far *descriptor,
                       int maximum_level)
{
    int far *list_cursor;
    qmajik_generation_template far *property;
    int count;

    if (descriptor->properties == 0)
        return 0;
    list_cursor = descriptor->properties;
    if (*list_cursor == 0)
        return 0;
    count = 0;
    while (*list_cursor != 0) {
        property = item_catalog.property_templates + *list_cursor;
        if (property->magnitude > maximum_level)
            break;
        ++count;
        while (*list_cursor != 0)
            ++list_cursor;
        ++list_cursor;
    }
    return count;
}

/* Return the word offset of one property group in the zero-ended list. */
int position_of_group(qmajik_item_variant far *descriptor,
                       int wanted_group)
{
    int far *list_cursor;
    int offset;
    int group;

    if (descriptor->properties != 0) {
        list_cursor = descriptor->properties;
        if (*list_cursor != 0) {
            offset = 0;
            group = 1;
            while (*list_cursor != 0) {
                if (group == wanted_group)
                    return offset;
                while (*list_cursor != 0) {
                    ++offset;
                    ++list_cursor;
                }
                ++offset;
                ++group;
                ++list_cursor;
            }
        }
    }
    return 0;
}
/* ===== End inlined source: itemeff.c ===== */
/* ===== Begin inlined source: stockgen.c ===== */
#include "qapi.h"
#include "items.h"
#include "factdata.h"
/* Randomized dungeon-item stocking recovered from MAJIK.EXE. */

typedef qmajik_effect_record far *stock_effect_address;

/* Stock a dungeon level with depth-weighted random items.  A descriptor's
   pile flag may make an item the anchor for less-prominent followers, while
   some first items receive a rubble/wall concealment effect. */
int populate_generated_items(int level)
{
    int attempts;
    int kind;
    int pile_remaining;
    int common_item_threshold;
    qmajik_item far *item;
    qmajik_item far *pile_anchor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    stock_effect_address record;
    register int item_class;
    register int stock_choice;

    pile_anchor = 0;
    pile_remaining = 0;

    if (item_factory_level < QMAJIK_STOCK_FIRST_DEPTH_BAND)
        common_item_threshold = QMAJIK_STOCK_FIRST_COMMON_CHANCE;
    else if (item_factory_level < QMAJIK_STOCK_SECOND_DEPTH_BAND)
        common_item_threshold = QMAJIK_STOCK_SECOND_COMMON_CHANCE;
    else if (item_factory_level < QMAJIK_STOCK_THIRD_DEPTH_BAND)
        common_item_threshold = QMAJIK_STOCK_THIRD_COMMON_CHANCE;
    else
        common_item_threshold = QMAJIK_STOCK_DEEPEST_COMMON_CHANCE;

    for (attempts = 0;
         attempts < level * QMAJIK_STOCK_ITEMS_PER_LEVEL +
                    QMAJIK_STOCK_BASE_ITEMS;
         ++attempts) {
        if (attempts > QMAJIK_STOCK_MAXIMUM_ITEMS)
            return 0;

        if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                common_item_threshold) {
            if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                    QMAJIK_STOCK_PRIMARY_CLASS_CHANCE)
                item_class = QMAJIK_STOCK_PRIMARY_ITEM_CLASS;
            else if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                     QMAJIK_STOCK_SECONDARY_CLASS_CHANCE)
                item_class = QMAJIK_STOCK_SECONDARY_ITEM_CLASS;
            else
                item_class = QMAJIK_STOCK_TERTIARY_ITEM_CLASS;
        } else {
            stock_choice = random_below(QMAJIK_STOCK_ALTERNATE_CLASS_ROLL_FACES) +
                QMAJIK_STOCK_ALTERNATE_CLASS_BASE;
            if (stock_choice == QMAJIK_STOCK_ALTERNATE_PRIMARY_RESULT)
                item_class = QMAJIK_STOCK_PRIMARY_ITEM_CLASS;
            else
                item_class = stock_choice;
        }

        kind = random_below(count_table_entries(item_class)) - 1;
        if (item_factory_level < QMAJIK_STOCK_SPECIAL_LEVEL_LIMIT &&
            random_below(QMAJIK_STOCK_SPECIAL_ROLL_FACES) <
                QMAJIK_STOCK_SPECIAL_ROLL_UNDER) {
            item_class = QMAJIK_STOCK_EARLY_SPECIAL_ITEM_CLASS;
            kind = QMAJIK_STOCK_EARLY_SPECIAL_KIND;
        } else if (item_factory_level <
                       QMAJIK_STOCK_SPECIAL_LEVEL_LIMIT &&
                   random_below(QMAJIK_STOCK_SPECIAL_ROLL_FACES) <
                       QMAJIK_STOCK_SPECIAL_ROLL_UNDER) {
            item_class = QMAJIK_STOCK_PRIMARY_ITEM_CLASS;
            kind = QMAJIK_STOCK_EARLY_PRIMARY_KIND;
        }

        item = manufacture_item(
            item_class, kind, QMAJIK_RANDOM_CHOICE,
            random_below(QMAJIK_STOCK_ITEM_LEVEL_ROLL_FACES) +
                (level * QMAJIK_STOCK_ITEM_LEVEL_MULTIPLIER) /
                    QMAJIK_STOCK_ITEM_LEVEL_DIVISOR -
                QMAJIK_STOCK_ITEM_LEVEL_ADJUSTMENT,
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);

        if (item == 0) {
            --attempts;
            goto next_attempt;
        }

        if (pile_anchor == 0)
            goto first_item;

        kind_entry = item_catalog.class_tables[item->item_class] + item->kind;
        descriptor = kind_entry->variants + item->variant;
        if (item->appearance >= pile_anchor->appearance)
            goto place_item;
        if ((descriptor->flags & QMAJIK_DESCRIPTOR_ANCHORS_PILE) != 0)
            goto place_item;
        if (item_class == QMAJIK_STOCK_NEVER_BURY_ITEM_CLASS)
            goto place_item;

        --pile_remaining;
        item->row = pile_anchor->row;
        item->column = pile_anchor->column;
        item->previous = pile_anchor;
        item->next = pile_anchor->next;
        item->flags |= QMAJIK_ITEM_IN_PILE;
        if (item->next != 0)
            item->next->previous = item;
        pile_anchor->next = item;
        if (pile_remaining != 0)
            goto check_pile_anchor;
        pile_anchor = 0;
        goto next_attempt;

first_item:
        if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                item_factory_level) {
            if (random_below(QMAJIK_STOCK_CONCEAL_ROLL_FACES) <
                    QMAJIK_STOCK_CONCEAL_RUBBLE_UNDER)
                stock_choice = QMAJIK_RUBBLE_GLYPH;
            else
                stock_choice = QMAJIK_WALL_GLYPH;
            record = make_record(QMAJIK_EFFECT_CONCEALED_ITEM, 0, stock_choice,
                                 QMAJIK_TAG_CONCEALED_ITEM, 0);
            QMAJIK_INSERT_AFTER_FIRST_EFFECT(item, record);
        }

place_item:
        place_on_map(0, 0, item);

check_pile_anchor:
        if (pile_anchor == 0) {
            kind_entry = item_catalog.class_tables[item->item_class] + item->kind;
            descriptor = kind_entry->variants + item->variant;
            if ((descriptor->flags & QMAJIK_DESCRIPTOR_ANCHORS_PILE) != 0) {
                pile_remaining = random_below(
                    QMAJIK_STOCK_PILE_ROLL_FACES) +
                    level / QMAJIK_STOCK_PILE_LEVEL_DIVISOR - 1;
                if (pile_remaining != 0)
                    pile_anchor = item;
            }
        }

next_attempt:
        ;
    }
    return 0;
}
/* ===== End inlined source: stockgen.c ===== */

#define record_count_for_kind count_table_entries
#define create_random_record manufacture_item
#define place_random_record place_on_map
/* ===== Begin inlined source: randrec.c ===== */
#include "qapi.h"
/* Random record placement loop recovered from MAJIK.EXE. */


int drop_hoard(int class_value, int count, int row, int column)
{
    int variant_index;
    void far *record;
    register int kind;
    register int index;

    if (count > QMAJIK_HOARD_COLLAPSE_OVER)
        count = QMAJIK_HOARD_COLLAPSED_COUNT;

    for (index = 0; index < count; index++) {
        do {
            kind = random_below(QMAJIK_HOARD_CLASS_ROLL_FACES) - 1;
        } while (kind > QMAJIK_HOARD_COMMON_CLASS_MAXIMUM &&
                 kind != QMAJIK_HOARD_COIN_CLASS);

        variant_index = random_below(record_count_for_kind(kind)) - 1;
        record = create_random_record(
            kind, variant_index, QMAJIK_RANDOM_CHOICE, class_value,
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
        if (record == 0)
            index--;
        else
            place_random_record(row, column, record);
    }
    return 0;
}
/* ===== End inlined source: randrec.c ===== */
#undef place_random_record
#undef create_random_record
#undef record_count_for_kind

#define create_generation_record make_record
/* ===== Begin inlined source: itemmake.c ===== */
#include "qapi.h"
#include "itemgen.h"
#include "factdata.h"
/* Item construction recovered from MAJIK.EXE. */

qmajik_item far *manufacture_item(
    int item_class, int kind, int variant_index, int level,
    int enchantment_index, int property_group)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_variant far *descriptors;
    qmajik_item far *item;
    qmajik_item far *item_chain;
    qmajik_enchantment_definition far *enchantment;
    qmajik_generation_template far *property;
    qmajik_pool_record far *effect;
    qmajik_item_kind far *kind_table;
    unsigned int far *enchantment_choice;
    unsigned int far *property_list;
    int rolled_or_master_mark;
    int descriptor_limit;
    register int factory_amount;
    register int item_level;

    item_level = level;
    item_level = item_level > QMAJIK_FACTORY_MAXIMUM_LEVEL
        ? QMAJIK_FACTORY_MAXIMUM_LEVEL : item_level;
    item_level = item_level < QMAJIK_FACTORY_MINIMUM_LEVEL
        ? QMAJIK_FACTORY_MINIMUM_LEVEL : item_level;

    kind_table = item_catalog.class_tables[item_class];
    if (kind == QMAJIK_RANDOM_CHOICE)
        kind = random_below(count_table_entries(item_class)) - 1;

    descriptors = kind_table[kind].variants;
    if (variant_index < 0) {
        descriptor_limit = kind_table[kind].rank_flags;
        factory_amount = count_entries_within_rank(descriptors, item_level,
                                          descriptor_limit);
        if (factory_amount < 1)
            return 0;
        variant_index = random_below(factory_amount) - 1;
    }

    descriptor = descriptors + variant_index;
    item_chain = 0;

    while (descriptor != 0) {
        item = allocate_item_record();
        if (item_chain == 0) {
            item_chain = item;
        } else {
            item_chain->flags |= QMAJIK_ITEM_CHAINED;
            item->previous = item_chain;
            item->next = item_chain->next;
            if (item->next != 0) {
                item->flags |= QMAJIK_ITEM_CHAINED;
                item->next->previous = item;
            }
            item_chain->next = item;
        }

        item->level = item_level;
        item->appearance = descriptor->appearance;
        item->grade = descriptor->grade;
        item->variant = (unsigned char)variant_index;
        item->item_class = (unsigned char)item_class;
        item->kind = (unsigned char)kind;

        if ((descriptor->flags &
                QMAJIK_DESCRIPTOR_HAS_ARMOUR_DICE) != 0) {
            rolled_or_master_mark = roll_dice_total(
                descriptor->primary_dice_base,
                descriptor->primary_dice_count,
                descriptor->primary_dice_faces);
            attach_item_effect(item, QMAJIK_EFFECT_ARMOUR, 0,
                               rolled_or_master_mark,
                               QMAJIK_TAG_ARMOUR_OR_POWER, 0);
        }

        if (enchantment_index < 0) {
            factory_amount = count_paired_entries(descriptor, item_level);
            enchantment_index = factory_amount != 0
                ? (random_below(factory_amount) - 1) *
                    QMAJIK_FACTORY_ENCHANTMENT_PAIR_WORDS
                : 0;
        }

        if (descriptor->grade != 0)
            item->quality = descriptor->grade /
                QMAJIK_FACTORY_GRADE_PER_QUALITY +
                QMAJIK_FACTORY_QUALITY_BASE;
        else
            item->quality = QMAJIK_FACTORY_PLAIN_QUALITY;
        item->quality += random_below(item->level);

        if (descriptor->enchantments != 0) {
            enchantment_choice = descriptor->enchantments;
            enchantment_choice = enchantment_choice + enchantment_index;
            enchantment = item_catalog.enchantment_definitions + *enchantment_choice;
            item->quality += roll_dice_total(enchantment->dice_base,
                                                enchantment->dice_count,
                                                enchantment->dice_faces);
            attach_item_effect(item, QMAJIK_EFFECT_ENCHANTMENT, 0,
                               enchantment->magnitude, 0, 0);
        }

        if ((descriptor->flags &
                QMAJIK_DESCRIPTOR_HAS_QUANTITY_DICE) != 0) {
            rolled_or_master_mark = roll_dice_total(
                0, descriptor->flags & QMAJIK_FACTORY_QUANTITY_DICE_MASK,
                QMAJIK_FACTORY_QUANTITY_ROLL_FACES);
            attach_item_effect(item, QMAJIK_EFFECT_QUANTITY, 0,
                               rolled_or_master_mark, 0, 0);
        }

        if ((descriptor->flags &
                QMAJIK_DESCRIPTOR_WITHHOLDS_APPRAISAL) == 0)
            item->flags |= QMAJIK_ITEM_APPRAISED;

        if (item_class < QMAJIK_FACTORY_EXCLUDED_CLASS_LOW ||
            item_class > QMAJIK_FACTORY_EXCLUDED_CLASS_HIGH) {
            if ((descriptor->flags &
                    QMAJIK_DESCRIPTOR_HAS_ARMOUR_DICE) != 0 &&
                random_below(QMAJIK_FACTORY_BONUS_ROLL_FACES) <
                    QMAJIK_FACTORY_BONUS_ROLL_UNDER) {
                item->flags |= QMAJIK_ITEM_CURSED;
                if (item_level < QMAJIK_FACTORY_BONUS_MINIMUM_LEVEL)
                    factory_amount = 0;
                else
                    factory_amount = random_below(
                        item_level / QMAJIK_FACTORY_POWER_LEVEL_DIVISOR);
                attach_item_effect(item, QMAJIK_EFFECT_POWER_BONUS, 0,
                                   factory_amount, QMAJIK_TAG_ARMOUR_OR_POWER, 0);
                if (random_below(QMAJIK_FACTORY_BONUS_ROLL_FACES) <
                        QMAJIK_FACTORY_CHAIN_STOPS_UNDER)
                    break;
            }

            if ((descriptor->categories &
                    QMAJIK_DESCRIPTOR_MAY_BE_BLESSED) != 0 &&
                random_below(QMAJIK_FACTORY_BONUS_ROLL_FACES) <
                    QMAJIK_FACTORY_BONUS_ROLL_UNDER) {
                item->flags |= QMAJIK_ITEM_BLESSED;
                if (item_level < QMAJIK_FACTORY_BONUS_MINIMUM_LEVEL)
                    factory_amount = 0;
                else
                    factory_amount = (random_below(
                                 QMAJIK_FACTORY_BLESSED_ROLL_FACES) +
                             item_level /
                                 QMAJIK_FACTORY_BLESSED_LEVEL_DIVISOR) *
                        QMAJIK_FACTORY_TO_HIT_MULTIPLIER;
                attach_item_effect(item, QMAJIK_EFFECT_TO_HIT_BONUS, 0,
                                   factory_amount, QMAJIK_TAG_TO_HIT_BONUS, 0);

                if (item_level < QMAJIK_FACTORY_BONUS_MINIMUM_LEVEL)
                    factory_amount = 0;
                else
                    factory_amount = random_below(
                        item_level / QMAJIK_FACTORY_BLESSED_LEVEL_DIVISOR);
                attach_item_effect(item, QMAJIK_EFFECT_DAMAGE_BONUS, 0,
                                   factory_amount, QMAJIK_TAG_DAMAGE_BONUS, 0);
                if (random_below(QMAJIK_FACTORY_BONUS_ROLL_FACES) <
                        QMAJIK_FACTORY_CHAIN_STOPS_UNDER)
                    break;
            }

            if (property_group < 0) {
                factory_amount = count_groups_within_rank(descriptor, item_level);
                if (factory_amount == 0)
                    break;
                factory_amount = random_below(factory_amount);
                property_group = position_of_group(descriptor, factory_amount);
            }

            property_list = descriptor->properties;
            property_list = property_list + property_group;
            while (*property_list != 0) {
                property = item_catalog.property_templates + *property_list;
                while (property != 0) {
                    rolled_or_master_mark =
                        property->kind & QMAJIK_MASTER_VARIANT_MARK;
                    effect = create_generation_record(
                            property->kind,
                            rolled_or_master_mark
                                ? spell_action_definitions[
                                      property->kind &
                                      QMAJIK_MASTER_VARIANT_INDEX_MASK]
                                      .strength
                                : 0,
                            rolled_or_master_mark
                                ? item_level : property->magnitude,
                            property->into_tag,
                            property->into_handler);
                    if (property->chain != 0) {
                        attach_generation_record(&item->effects, effect, 1);
                        property = item_catalog.property_templates + property->chain;
                    } else {
                        attach_generation_record(&item->effects, effect, 0);
                        property = 0;
                    }
                }
                ++property_list;
            }
        }

        descriptor = 0;
    }

    if ((item->flags & QMAJIK_ITEM_CURSED) != 0) {
        if (find_record_by_kind(item->effects,
                              QMAJIK_EFFECT_CURSE_INVERSION) == 0)
            goto finished;
        effect = find_record_by_kind(item->effects,
                                   QMAJIK_EFFECT_POWER_BONUS);
    } else {
        if ((item->flags & QMAJIK_ITEM_BLESSED) == 0)
            goto finished;
        if (find_record_by_kind(item->effects,
                              QMAJIK_EFFECT_CURSE_INVERSION) == 0)
            goto finished;
        effect = find_record_by_kind(item->effects,
                                   QMAJIK_EFFECT_TO_HIT_BONUS);
        if (effect != 0)
            effect->magnitude *= -1;
        effect = find_record_by_kind(item->effects,
                                   QMAJIK_EFFECT_DAMAGE_BONUS);
    }
    if (effect != 0)
        effect->magnitude *= -1;

finished:
    return item_chain;
}
/* ===== End inlined source: itemmake.c ===== */
#undef create_generation_record

/* ===== Begin inlined source: genlink.c ===== */
#include "qapi.h"
#include "itemgen.h"
/* Effect-chain tail insertion used by item and spell generation. */

int attach_generation_record(qmajik_pool_record far * far *head,
                             qmajik_pool_record far *record,
                             unsigned int flags)
{
    qmajik_pool_record far *cursor;

    cursor = *head;
    record->flags |= flags;
    if (cursor != 0) {
        while (cursor->next != 0)
            cursor = cursor->next;
        record->previous = cursor;
        cursor->next = record;
    } else {
        *head = record;
    }
    return 0;
}
/* ===== End inlined source: genlink.c ===== */

#define display_message write_message_line
/* ===== Begin inlined source: gemwin.c ===== */
#include "qapi.h"
#include "items.h"
#include "factdata.h"
/* The win condition: thirteen gems chained on the touchstone, recovered
 * from MAJIK.EXE. */

/*
 * Judge whether the worn item wins the game: the item itself must be
 * the shield-kind anchor at
 * variant seven, and exactly thirteen items of the second special kind
 * (the gem kind, again variant seven) must hang off its
 * flags-linked chain. On success the three victory messages print.
 */
int check_gem_win_condition(qmajik_actor far *unused_actor,
                            qmajik_item far *item)
{
    qmajik_item far *cursor;
    register int follower_count;

    follower_count = 0;
    if (item_catalog.class_tables[item->item_class] + item->kind !=
            &item_catalog.armour_kinds[3] ||
        item->variant != QMAJIK_GEM_CHAIN_REQUIRED_VARIANT)
        goto invalid_chain;

    if ((item->flags & QMAJIK_ITEM_CHAINED) != 0)
        cursor = item->next;
    else
        goto clear_cursor;
    goto test_cursor;

scan_cursor:
    if (item_catalog.class_tables[cursor->item_class] + cursor->kind !=
            &item_catalog.treasure_kinds[1] ||
        cursor->variant != QMAJIK_GEM_CHAIN_REQUIRED_VARIANT)
        goto invalid_chain;

    follower_count++;
    if (follower_count != QMAJIK_GEM_CHAIN_REQUIRED_FOLLOWERS)
        goto advance_cursor;
    display_message(item_name_data.you_have_collected_all_the_gems_text);
    display_message(item_name_data.you_are_a_winner_text);
    display_message(item_name_data.please_retire_this_character_text);

invalid_chain:
    return 0;

advance_cursor:
    if ((cursor->flags & QMAJIK_ITEM_CHAINED) == 0)
        goto clear_cursor;
    cursor = cursor->next;
    goto test_cursor;

clear_cursor:
    cursor = 0;

test_cursor:
    if (cursor != 0)
        goto scan_cursor;
    goto invalid_chain;
}
/* ===== End inlined source: gemwin.c ===== */
#undef display_message

/* ===== Begin inlined source: spelllib.c ===== */
#include "qapi.h"
#include "effects.h"
#include "items.h"
#include "factdata.h"
/* Starting spell-library construction recovered from MAJIK.EXE. */

/* Master-variant entry used to fill each spell effect's strength and
   handler.  Only the named fields are read by this module. */
typedef qmajik_effect_record far *spell_record_address;

/* Build nine chained spellbook items.  One title record labels the chain;
   each requested level then receives randomly selected divine and/or arcane
   spell records from the corresponding level band. */
qmajik_item far *manufacture_spell_library(unsigned int traditions,
                                           int requested_levels)
{
    qmajik_item far *item_chain;
    qmajik_item far *item;
    spell_record_address record;
    register int spell_index;
    register int level;

    item_chain = manufacture_item(
        QMAJIK_SPELLBOOK_ITEM_CLASS, QMAJIK_SPELLBOOK_ITEM_KIND,
        QMAJIK_SPELLBOOK_ANCHOR_VARIANT, QMAJIK_SPELLBOOK_ITEM_LEVEL,
        QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
    item_chain->flags |= QMAJIK_ITEM_CHAINED;
    item_chain->flags |= traditions << QMAJIK_SPELLBOOK_TRADITION_SHIFT;
    record = make_record(
        QMAJIK_EFFECT_ITEM_NAME_OVERRIDE, 0,
        (traditions & QMAJIK_SPELLBOOK_DIVINE) != 0
            ? QMAJIK_SPELLBOOK_DIVINE_TITLE
            : QMAJIK_SPELLBOOK_ARCANE_TITLE,
        0, 0);
    attach_generation_record(&item_chain->effects, record, 0);

    /* Prepend title variants 7 down to 0 behind the anchor. */
    for (level = QMAJIK_SPELLBOOK_TITLE_FOLLOWERS;
         level > 0; --level) {
        item = manufacture_item(
            QMAJIK_SPELLBOOK_ITEM_CLASS, QMAJIK_SPELLBOOK_ITEM_KIND,
            QMAJIK_SPELLBOOK_FOLLOWER_VARIANT,
            QMAJIK_SPELLBOOK_ITEM_LEVEL, QMAJIK_RANDOM_CHOICE,
            QMAJIK_RANDOM_CHOICE);
        record = make_record(QMAJIK_EFFECT_ITEM_NAME_OVERRIDE, 0,
                             level - 1, 0, 0);
        attach_generation_record(&item->effects, record, 0);

        item->next = item_chain->next;
        item_chain->next = item;
        if (item->next != 0) {
            item->flags |= QMAJIK_ITEM_CHAINED;
            item->next->previous = item;
        }
    }

    item = item_chain->next;
    if (requested_levels > QMAJIK_SPELLBOOK_MAXIMUM_LEVELS)
        requested_levels = QMAJIK_SPELLBOOK_MAXIMUM_LEVELS;

    for (level = 0; level < requested_levels; ++level) {
        if ((traditions & QMAJIK_SPELLBOOK_DIVINE) != 0) {
            spell_index = 0;
            while ((unsigned int)spell_action_definitions[
                       divine_spells[spell_index]].definition_parameters[
                           QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX] !=
                   (unsigned int)level + 1)
                ++spell_index;

            goto check_divine_spell;
add_divine_spell:
                if (random_below(QMAJIK_PERCENT_ROLL_FACES) >
                        QMAJIK_SPELLBOOK_SELECTION_THRESHOLD) {
                    record = make_record(
                        divine_spells[spell_index] |
                            QMAJIK_MASTER_VARIANT_MARK,
                        spell_action_definitions[
                            divine_spells[spell_index]].strength,
                        requested_levels, QMAJIK_TAG_SPELL_LIBRARY,
                        spell_action_definitions[
                            divine_spells[spell_index]].handler);
                    attach_generation_record(&item->effects, record, 0);
                }
                ++spell_index;
                if (divine_spells[spell_index] ==
                        QMAJIK_MASTER_VARIANT_LIST_END)
                    goto divine_done;
check_divine_spell:
            if ((unsigned int)spell_action_definitions[
                    divine_spells[spell_index]].definition_parameters[
                        QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX] ==
                (unsigned int)level + 1)
                goto add_divine_spell;
divine_done:
            ;
        }

        if ((traditions & QMAJIK_SPELLBOOK_ARCANE) != 0) {
            spell_index = 0;
            while ((unsigned int)spell_action_definitions[
                       arcane_spells[spell_index]].definition_parameters[
                           QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX] !=
                   (unsigned int)level + 1)
                ++spell_index;

            goto check_arcane_spell;
add_arcane_spell:
                if (random_below(QMAJIK_PERCENT_ROLL_FACES) >
                        QMAJIK_SPELLBOOK_SELECTION_THRESHOLD) {
                    record = make_record(
                        arcane_spells[spell_index] |
                            QMAJIK_MASTER_VARIANT_MARK,
                        spell_action_definitions[
                            arcane_spells[spell_index]].strength,
                        requested_levels, QMAJIK_TAG_SPELL_LIBRARY,
                        spell_action_definitions[
                            arcane_spells[spell_index]].handler);
                    attach_generation_record(&item->effects, record, 0);
                }
                ++spell_index;
                if (arcane_spells[spell_index] ==
                        QMAJIK_MASTER_VARIANT_LIST_END)
                    goto arcane_done;
check_arcane_spell:
            if ((unsigned int)spell_action_definitions[
                    arcane_spells[spell_index]].definition_parameters[
                        QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX] ==
                (unsigned int)level + 1)
                goto add_arcane_spell;
arcane_done:
            ;
        }
        item = item->next;
    }
    return item_chain;
}
/* ===== End inlined source: spelllib.c ===== */
/* ===== End inlined source: partyall.c ===== */
/* ===== Begin inlined source: reaction.c ===== */
#include "qapi.h"
#include "worlddef.h"
#include "gstate.h"
/* Material-reaction matching and feedback recovered from MAJIK.EXE. */

enum material_reaction_rule {
    MATERIAL_REACTION_COUNT = 3,
    MATERIAL_REACTION_ROLL_FACES = 20,
    MATERIAL_REACTION_POISON_THRESHOLD = 3
};

extern char far shared_message_buffer[];

/* Double the damage when the creature is vulnerable to the weapon's
   material (silver/iron/wood, matched through the requirement table),
   print the flinch message, and one time in twenty also poison the
   creature at the weapon's level.  Returns the adjusted amount. */
int apply_material_reaction(qmajik_actor far *actor,
                            qmajik_item far *source,
                            int amount)
{
    qmajik_effect_record far *record;
    register int index;
    register int reaction_amount;

    reaction_amount = 0;
    for (index = 0; index < MATERIAL_REACTION_COUNT; ++index) {
        if ((record = find_record_by_kind(
                 actor->effects,
                 item_name_data.material_reactions[index]
                               .vulnerable_effect_kind)) != 0 &&
            (record = find_record_by_kind(source->effects,
                                          QMAJIK_EFFECT_ENCHANTMENT)) != 0 &&
            record->magnitude ==
                item_name_data.material_reactions[index].weapon_material) {
            reaction_amount = amount << 1;
            break;
        }
    }

    if (reaction_amount != 0) {
        sprintf(shared_message_buffer,
                item_name_data.the_s_flinches_away_from_the_text,
                describe_related_owner(actor));
        switch (index) {
        case 0:
            strcat(shared_message_buffer,
                   item_name_data.silver_text.parts.silver);
            break;
        case 1:
            strcat(shared_message_buffer,
                   item_name_data.iron_text.parts.iron);
            break;
        case 2:
            strcat(shared_message_buffer, item_name_data.wood_text);
            break;
        }
        write_message_line(shared_message_buffer);

        if (random_below(MATERIAL_REACTION_ROLL_FACES) <
            MATERIAL_REACTION_POISON_THRESHOLD) {
            record = make_record(0, 0, source->level, 0, 0);
            apply_poison(actor, record);
            free_record_chain(record);
        }
        return reaction_amount;
    }
    return amount;
}


/* ===== End inlined source: reaction.c ===== */
