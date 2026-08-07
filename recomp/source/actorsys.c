#define QMAJIK_TURBO_CALL_HEADER "actcall.h"
#include "qconst.h"
/* Actor lifecycle and relationship systems (segment C0F48). */

/* Private initialized-data storage; definitions remain in this TU. */
#include "beststor.h"
/* ===== Begin inlined source: actorall.c ===== */
/* Original actor creation, advancement, and population translation unit. */


#define map_cell description_map_cell
#define map_row description_map_row
/* ===== Begin inlined source: actdesc.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "bestdata.h"
/* Actor/object description construction recovered from MAJIK.EXE. */

enum actor_description_rule {
    ACTOR_DESC_CHOICE_COUNT = 9,
    ACTOR_NUMBER_EFFECT = 28,
    ACTOR_GLOBAL_NAME_INDEX = 27,
    ACTOR_DESC_KIND_16 = 16,
    ACTOR_DESC_KIND_16_GLYPH = 15,
    ACTOR_DESC_TOWNSFOLK_KIND = 0,
    ACTOR_DESC_TOWN_VARIANT = 7,
    ACTOR_DESC_TOWN_SPECIAL_GLYPH = 73,
    ACTOR_DESC_TOWN_DEFAULT_GLYPH = 70
};

/* Five-byte short descriptor (bestiary_data+0): name pointer, rank last. */
struct name_entry {
    char far *name;
    unsigned char rank;
};

extern unsigned char item_definition_data;
/* Despite its name this is the ACTING creature (+0x135); the hero lives
   in the current_actor macro below (+0x143).  Both names are pinned by
   the fragment manifests. */
#define secondary_actor \
    shared_game_state.focus_actor
#define map_grid \
    (*(qmajik_display_grid_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define current_actor \
    shared_game_state.hero
/* The forty-byte name slots (catalog: KIND_NAME_SLOTS). */
#define special_record_names \
    ((char far * far *)(&item_definition_data + 16944U))
#define description_buffer ((char far *)(&item_definition_data + 17120U))

#define name_entries (*(struct name_entry near (*)[1])((unsigned char near *)&bestiary_data))
#define category_indices (*(qmajik_actor_kind near (*)[1])((unsigned char near *)&bestiary_data + 12612))
#define related_choices (*(void far * near (*)[ACTOR_DESC_CHOICE_COUNT])((unsigned char near *)&bestiary_data + 13590))
/* Picks the phrase appended after the creature's name: a random one of
   the nine choices while it is disguised (effect kind 0x43d), otherwise
   the one its temperament selects. */
void far *choose_related_record(qmajik_actor far *owner)
{
    if (find_record_by_kind(owner->effects, QMAJIK_EFFECT_CREATURE_DISGUISE) != 0)
        return related_choices[
            random_below(ACTOR_DESC_CHOICE_COUNT) - 1];
    return related_choices[owner->temperament];
}

/* Builds the creature's display name in the shared buffer.  A kind-0x95
   name-slot effect short-circuits to its stored name.  A disguise
   (kind 0x43d) reads as "townsperson" unless the hero carries true sight
   (kind 0x39), in which case the disguise is stripped, the square marked
   changed, and the true glyph restored per kind.  Otherwise the name is
   the kind-0x1c number effects' adjectives followed by the template
   name, plus a temperament phrase when the acting creature has effect
   0x39; a confused hero (state flag 0x10) reads it garbled. */
char far *describe_related_owner(qmajik_actor far *owner)
{
    qmajik_actor_template far *definitions;
    qmajik_pool_record far *record;

    if ((record = find_record_by_kind(
             owner->effects, QMAJIK_EFFECT_CREATURE_NAME)) != 0) {
        strcpy(description_buffer, special_record_names[record->magnitude]);
        goto finished;
    }

    if ((record = find_record_by_kind(owner->effects, QMAJIK_EFFECT_CREATURE_DISGUISE)) != 0) {
        if (find_record_by_kind(
                current_actor->effects, QMAJIK_EFFECT_TRUE_SIGHT) != 0) {
            write_message_line(related_alert_text);
            detach_and_free_effect(owner, record);
            map_grid[owner->row].cells[owner->column].flags |=
                QMAJIK_TERRAIN_CHANGED;

            switch (owner->kind_index) {
            case STATUS_DISGUISED_KIND_7:
                owner->glyph = STATUS_KIND_7_RESTORED_GLYPH;
                break;
            case STATUS_DISGUISED_KIND_8:
                owner->glyph = STATUS_KIND_8_RESTORED_GLYPH;
                break;
            case ACTOR_DESC_KIND_16:
                owner->glyph = ACTOR_DESC_KIND_16_GLYPH;
                break;
            case ACTOR_DESC_TOWNSFOLK_KIND:
                if (owner->variant == ACTOR_DESC_TOWN_VARIANT)
                    owner->glyph = ACTOR_DESC_TOWN_SPECIAL_GLYPH;
                else
                    owner->glyph = ACTOR_DESC_TOWN_DEFAULT_GLYPH;
                break;
            }
        } else {
            strcpy(description_buffer, related_fallback_text);
            goto finished;
        }
    }

    strcpy(description_buffer, related_prefix_text);
    record = find_record_by_kind(owner->effects, ACTOR_NUMBER_EFFECT);
    while (record != 0) {
        definitions = category_indices[owner->kind_index].variants;
        if (record->magnitude != ACTOR_GLOBAL_NAME_INDEX)
            strcat(description_buffer,
                        name_entries[
                            definitions[owner->variant]
                                .form_name_indices[record->magnitude]
                        ].name);
        else
            strcat(description_buffer, name_entries[record->magnitude].name);
        strcat(description_buffer, related_separator_text);
        record = record->next;
        record = find_record_by_kind(record, ACTOR_NUMBER_EFFECT);
    }

    definitions = category_indices[owner->kind_index].variants;
    strcat(description_buffer, definitions[owner->variant].name);

    if (secondary_actor != 0 &&
        find_record_by_kind(
            secondary_actor->effects, QMAJIK_EFFECT_TRUE_SIGHT) != 0) {
        strcat(description_buffer, secondary_actor_text);
        strcat(description_buffer,
                    (char far *)choose_related_record(owner));
    }

    if (current_actor != 0 &&
        (current_actor->state_flags & QMAJIK_CREATURE_CONFUSED) != 0)
        randomize_text(description_buffer);

finished:
    return description_buffer;
}
/* ===== End inlined source: actdesc.c ===== */
#undef description_buffer
#undef special_record_names
#undef current_actor
#undef map_grid
#undef secondary_actor
#undef map_row
#undef map_cell

/* ===== Begin inlined source: corpse.c ===== */
#include "qapi.h"
#include "actors.h"
#include "effects.h"
#include "bestdata.h"
/* Corpse-name formatting helper recovered from MAJIK.EXE. */

enum corpse_layout {
    CORPSE_BESTIARY_GROUP_OFFSET = 12612
};

enum corpse_effect_rule {
    CORPSE_DEFAULT_VARIANT_INDEX = 146
};

#define CORPSE_DEFAULT_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | CORPSE_DEFAULT_VARIANT_INDEX)

#define corpse_name_groups \
    ((qmajik_actor_kind near *) \
         ((unsigned char near *)&bestiary_data + \
          CORPSE_BESTIARY_GROUP_OFFSET))
extern unsigned char master_variant_table_end;
/* The master variant table (0x4CA50), reached through the tail anchor. */
#define kind_properties \
    ((qmajik_action_definition far *) \
         ((unsigned char far *)&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
/* Strength and handler for the default 0x8092 entry below; the macro
   names are pinned by the fragment manifests. */
#define default_entry_value_10 \
    (*(int far *)(&master_variant_table_end + 572U))
#define default_entry_value_0a \
    (*(int far *)(&master_variant_table_end + 574U))

/* Formats "<template name> corpse" from the kind-0x8d record's stored
   creature coordinates.  The name is built in a stack buffer whose
   address is returned, as the original binary does.  The item bearing
   the corpse effect is not otherwise needed here. */
char far *format_corpse_name(qmajik_item far *unused_item,
                             qmajik_pool_record far *record)
{
    char text[40];
    qmajik_actor_template far *variants;
    char far *name;

    variants = corpse_name_groups[record->strength].variants;
    name = variants[record->magnitude].name;
    strcpy(text, name);
    strcat(text, corpse_suffix);
    return text;
}

/* Attaches one granted effect to the creature from a six-byte template:
   kind and tag come from the template, magnitude from the caller.  When
   the kind's top bit is set the low fifteen bits index the master
   variant table, which supplies the strength and (when the template
   leaves it zero) the handler. */
int add_described_entry(qmajik_actor far *owner,
                        qmajik_actor_grant far *descriptor,
                        int magnitude)
{
    qmajik_pool_record far *entry;

    entry = allocate_pool_record();
    entry->kind = descriptor->kind;
    entry->magnitude = magnitude;
    entry->tag = descriptor->tag;
    if (descriptor->handler != 0)
        entry->handler = descriptor->handler;
    else if ((descriptor->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
        entry->handler =
            kind_properties[descriptor->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].handler;
    if ((descriptor->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
        entry->strength =
            kind_properties[descriptor->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].strength;
    else
        entry->strength = 0;
    entry->flags = 0;
    entry->next = owner->effects;
    entry->previous = 0;
    if (owner->effects != 0)
        entry->next->previous = entry;
    owner->effects = entry;
    return 0;
}

/* Attaches the stock effect kind 0x8092 (master variant 0x92, tag 0x3f3)
   at the creature's own level, then arms the record with mode 1. */
int add_default_entry(qmajik_actor far *owner)
{
    qmajik_pool_record far *entry;

    entry = allocate_pool_record();
    entry->kind = CORPSE_DEFAULT_EFFECT;
    entry->magnitude = owner->level;
    entry->tag = QMAJIK_TAG_CORPSE_DEFAULT_EFFECT;
    entry->handler = default_entry_value_0a;
    entry->strength = default_entry_value_10;
    entry->flags = 0;
    entry->next = owner->effects;
    entry->previous = 0;
    if (owner->effects != 0)
        entry->next->previous = entry;
    owner->effects = entry;
    set_record_state(owner, QMAJIK_STATE_START_HUNTING);
    return 0;
}

#undef CORPSE_DEFAULT_EFFECT
#undef corpse_name_groups
/* ===== End inlined source: corpse.c ===== */
#undef default_entry_value_0a
#undef default_entry_value_10
#undef kind_properties
/* ===== Begin inlined source: tablevel.c ===== */
#include "qapi.h"
#include "actors.h"
#include "bestdata.h"

#define creature_kind_table \
    (*(qmajik_actor_kind near (*)[1]) \
         ((unsigned char near *)&bestiary_data + \
          QMAJIK_BESTIARY_KIND_TABLE_OFFSET))

/* Count a kind's leading templates whose level passes the gate. */
int count_templates_within_level(int group, int level)
{
    int count;
    qmajik_actor_template far *item;

    count = 0;
    item = creature_kind_table[group].variants;
    while (item->attributes.base_level <= level &&
           count < creature_kind_table[group].variant_count) {
        ++item;
        ++count;
    }
    return count;
}

/* A record carrying a zero-terminated descriptor-id list at +0x04. */
struct id_container {
    char before_ids[4];   /* +0x00 no reader recovered here */
    int far *ids;         /* +0x04 descriptor ids; zero ends the list */
};

/* Five-byte short descriptor (catalog 7, table at bestiary_data base 0x45D50);
   the rank byte comes last. */
struct id_kind {
    char detail[4];       /* +0x00 no reader recovered here */
    unsigned char rank;   /* +0x04 rank the count gates on */
};

#define short_descriptors (*(struct id_kind near (*)[1])((unsigned char near *)&bestiary_data))

/* Count the container's leading descriptor ids whose short-descriptor
   rank passes the gate. */
int count_level_ids(struct id_container far *container, int level)
{
    int count;
    int far *id;

    count = 0;
    id = container->ids;
    if (id == 0)
        return 0;
    while (*id != 0 && short_descriptors[*id].rank <= level) {
        ++id;
        ++count;
    }
    return count;
}
/* ===== End inlined source: tablevel.c ===== */
/* ===== Begin inlined source: findspot.c ===== */
#include "qapi.h"
#include "bestdata.h"
/* Random open-position search recovered from MAJIK.EXE. */


/* "fnc1" - the placement search's leftover debug marker (catalog
   section 10, GIVING_UP_TEXT). */
/* Finds an open square near *row/*column, or answers 1 immediately when
   the given square accepts.  Throws darts inside a square reach that
   starts at 2 and widens by 2 after every 32 misses (catalog section
   10: FIRST_REACH, WIDER_BY, TRIES_PER_REACH, REACH_CAP 0x41).  On
   success writes the square back and answers 1; past the reach cap it
   prints "fnc1", zeroes the position, and answers 0. */
int find_open_position(int far *row, int far *column)
{
    register int radius;
    register int candidate_row;
    int candidate_column;
    int attempts;

    if (cell_accepts_object(*row, *column) != 0)
        return 1;
    radius = 2;
    candidate_row = radius - random_below(radius * 2 - 1) + *row;
    candidate_column = radius - random_below(radius * 2 - 1) + *column;
    attempts = 0;
    while (cell_accepts_object(candidate_row, candidate_column) == 0 &&
           radius < 65) {
        if (attempts < 32) {
            candidate_row = radius - random_below(radius * 2 - 1) + *row;
            candidate_column =
                radius - random_below(radius * 2 - 1) + *column;
            ++attempts;
        } else {
            radius += 2;
            attempts = 0;
        }
    }
    if (radius < 65) {
        *row = candidate_row;
        *column = candidate_column;
        return 1;
    }
    write_message_line(findspot_failure_message);
    *row = 0;
    *column = 0;
    return 0;
}
/* ===== End inlined source: findspot.c ===== */

#define map_cell nearby_map_cell
#define map_row nearby_map_row
/* ===== Begin inlined source: findobj.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Expanding random map-object search recovered from MAJIK.EXE. */

enum nearby_object_search_rule {
    QMAJIK_NEARBY_INITIAL_RADIUS = 2,
    QMAJIK_NEARBY_RADIUS_GROWTH = 2,
    QMAJIK_NEARBY_ATTEMPTS_PER_RADIUS = 16,
    QMAJIK_NEARBY_MAXIMUM_RADIUS = 16
};

extern unsigned char floor_list_table;
/* The floor-list table at 0x40ACA (catalog section 9). */
#define object_table \
    (*(qmajik_item far * far * far *)&floor_list_table)

/* Random search for something lying near the given centre: throws darts
   inside a square reach that expands after each bounded set of in-bounds
   misses, answering the first square whose floor list is occupied, or null
   once the maximum reach is exhausted. */
qmajik_item far *find_random_nearby_object(int far *center_row,
                                           int far *center_column)
{
    int selected_column;
    int attempts;
    qmajik_item far *found_object;
    register int radius;
    register int selected_row;

    found_object = 0;
    radius = QMAJIK_NEARBY_INITIAL_RADIUS;

    do {
        selected_row = radius -
            random_below(radius * QMAJIK_NEARBY_RADIUS_GROWTH - 1) +
            *center_row;
        selected_column = radius -
            random_below(radius * QMAJIK_NEARBY_RADIUS_GROWTH - 1) +
                          *center_column;
    } while (position_in_bounds(selected_row, selected_column) == 0);

    goto reset_attempts;

retry_check:
    if (attempts >= QMAJIK_NEARBY_ATTEMPTS_PER_RADIUS)
        goto grow_radius;

retry_position:
    selected_row = radius -
        random_below(radius * QMAJIK_NEARBY_RADIUS_GROWTH - 1) +
        *center_row;
    selected_column = radius -
        random_below(radius * QMAJIK_NEARBY_RADIUS_GROWTH - 1) +
                      *center_column;
    if (position_in_bounds(selected_row, selected_column) == 0)
        goto retry_position;
    attempts++;
    goto lookup_object;

grow_radius:
    radius += QMAJIK_NEARBY_RADIUS_GROWTH;

reset_attempts:
    attempts = 0;

lookup_object:
    if ((found_object = object_table[
             shared_game_state.grid[selected_row][selected_column]
                 .floor_list]) != 0 ||
        radius >= QMAJIK_NEARBY_MAXIMUM_RADIUS) {
        if (found_object != 0)
            return found_object;
        return 0;
    }
    goto retry_check;
}
/* ===== End inlined source: findobj.c ===== */
#undef object_table
#undef shared_map_state
#undef map_row
#undef map_cell

#define add_population_default add_default_entry
/* ===== Begin inlined source: populate.c ===== */
#include "qapi.h"
#include "mapaddr.h"
#include "gstate.h"
/* Random level population recovered from MAJIK.EXE. */

enum population_rule {
    POPULATION_LEVEL_MULTIPLIER = 2,
    POPULATION_BASE_ACTORS = 8,
    POPULATION_NORMAL_LIMIT = 30,
    POPULATION_REDUCED_LIMIT = 20,
    POPULATION_KIND_ROLL_FACES = 22,
    POPULATION_KIND_ROLL_BASE = 1,
    POPULATION_EXCLUDED_KIND_ONE = 1,
    POPULATION_EXCLUDED_KIND_TWO = 17,
    POPULATION_LEVEL_DIVISOR = 3,
    POPULATION_LEVEL_BASE = 1,
    POPULATION_STATE_ROLL_FACES = 20,
    POPULATION_HUNTING_ROLL_UNDER = 11,
    POPULATION_BAND_DEPTH_START = 30,
    POPULATION_BAND_DEPTH_DIVISOR = 2,
    POPULATION_MAXIMUM_BAND_SIZE = 10,
    POPULATION_BAND_DECAY_ROLL_FACES = 10,
    POPULATION_BAND_DECAY_ROLL_UNDER = 5,
    POPULATION_BAND_DECAY_DIVISOR = 4,
    POPULATION_BAND_LEVEL_BASE = 1,
    POPULATION_FOLLOWER_ROLL_FACES = 20,
    POPULATION_FOLLOWER_HUNTING_UNDER = 7,
    POPULATION_TURN_DELAY_ROLL_FACES = 10,
    POPULATION_TURN_DELAY_BASE = 1,
    POPULATION_ROLL_KIND_ONCE = 1,
    POPULATION_ROLL_KIND_EACH_ACTOR = 0
};

#define POPULATION_REDUCED_FLAG_OFFSET 70U

typedef int dungeon_depth;
typedef int creature_population_count;
typedef int creature_kind_index;
typedef int creature_variant_index;
typedef int creature_level;

/* The map builder's marked-level word (0x40A36): when set, stocking
   caps at twenty creatures instead of thirty (catalog section 5). */
#define reduced_population \
    (*(int far *)(&map_runtime_data + POPULATION_REDUCED_FLAG_OFFSET))
/* Game clock (+0x11e) and creature-chain head (+0x13f); section 11. */
#define population_clock (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GAME_CLOCK_OFFSET))
#define population_head \
    (*(qmajik_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_CREATURE_LIST_OFFSET))


/* Stocks a level with creatures: level*2+8 of them, capped at thirty
   (twenty on a marked level; catalog section 18).  Kinds roll d22-1
   per creature - or once for all when fixed_kind is 1 - refusing kinds
   1 and 17; each is made at level/3+1 with a rolled variant, armed
   with mode 1 (11 in 20) or 2, and banked until clock + d10 + 1.
   Past level 30, a creature outleveling (level-30)/2 becomes a band
   leader: up to ten more of its kind follow at a level that decays by
   a quarter half the time, are seeded near the leader, and the band
   ends with loot dropped at the leader's feet. */
int populate_level_actors(dungeon_depth depth, int reuse_one_random_kind)
{
    creature_population_count population_index;
    creature_kind_index creature_kind;
    creature_population_count population_limit;
    creature_level band_level;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;
    qmajik_actor far *new_actor;
    qmajik_actor far *actor_chain_tail;
    qmajik_actor far *band_leader;
    register creature_variant_index variant_index;
    creature_population_count band_remaining;

    band_remaining = 0;
    row_pointer = &row;
    column_pointer = &column;
    population_limit =
        depth * POPULATION_LEVEL_MULTIPLIER + POPULATION_BASE_ACTORS;
    population_limit =
        population_limit > POPULATION_NORMAL_LIMIT
            ? POPULATION_NORMAL_LIMIT
            : population_limit;
    if (reduced_population != 0)
        population_limit =
            population_limit > POPULATION_REDUCED_LIMIT
                ? POPULATION_REDUCED_LIMIT
                : population_limit;

    band_leader = 0;

    if (reuse_one_random_kind == POPULATION_ROLL_KIND_ONCE) {
        do {
            creature_kind = random_below(POPULATION_KIND_ROLL_FACES) -
                            POPULATION_KIND_ROLL_BASE;
        } while (creature_kind == POPULATION_EXCLUDED_KIND_ONE ||
                 creature_kind == POPULATION_EXCLUDED_KIND_TWO);
    }

    for (population_index = 0;
         population_index < population_limit;
         ++population_index) {
        if (band_remaining == 0) {
            *row_pointer = *column_pointer = 0;

            if (reuse_one_random_kind == POPULATION_ROLL_KIND_EACH_ACTOR)
                creature_kind = random_below(POPULATION_KIND_ROLL_FACES) -
                                POPULATION_KIND_ROLL_BASE;

            variant_index = count_templates_within_level(
                creature_kind,
                depth / POPULATION_LEVEL_DIVISOR + POPULATION_LEVEL_BASE);
            if (variant_index != 0)
                variant_index = random_below(variant_index) - 1;
            else
                variant_index = QMAJIK_RANDOM_CREATURE_CHOICE;

            new_actor = create_creature(
                creature_kind, variant_index, QMAJIK_RANDOM_CREATURE_CHOICE,
                depth / POPULATION_LEVEL_DIVISOR + POPULATION_LEVEL_BASE);
            if (new_actor == 0) {
                --population_index;
                continue;
            }

            if (random_below(POPULATION_STATE_ROLL_FACES) <
                POPULATION_HUNTING_ROLL_UNDER)
                set_record_state(new_actor, QMAJIK_CREATURE_HUNTING);
            else
                set_record_state(new_actor, QMAJIK_CREATURE_ASLEEP);

            if (depth > POPULATION_BAND_DEPTH_START &&
                band_remaining == 0 &&
                new_actor->level >
                    (depth - POPULATION_BAND_DEPTH_START) /
                        POPULATION_BAND_DEPTH_DIVISOR) {
                band_remaining = random_below(
                                     depth - POPULATION_BAND_DEPTH_START) +
                                 POPULATION_LEVEL_BASE;
                band_remaining =
                    band_remaining > POPULATION_MAXIMUM_BAND_SIZE
                        ? POPULATION_MAXIMUM_BAND_SIZE
                        : band_remaining;
                band_level = new_actor->level;
                band_leader = new_actor;
                set_record_state(band_leader, QMAJIK_CREATURE_HUNTING);
                add_population_default(band_leader);
            }
        } else {
            if (random_below(POPULATION_BAND_DECAY_ROLL_FACES) <
                POPULATION_BAND_DECAY_ROLL_UNDER)
                band_level = band_level -
                             band_level / POPULATION_BAND_DECAY_DIVISOR +
                             POPULATION_BAND_LEVEL_BASE;

            variant_index =
                count_templates_within_level(creature_kind, band_level);
            variant_index = variant_index - 1;
            new_actor = create_creature(
                creature_kind, variant_index,
                QMAJIK_RANDOM_CREATURE_CHOICE, band_level);
            if (new_actor == 0) {
                --population_index;
                band_remaining = 0;
                band_leader = 0;
                continue;
            }

            if (random_below(POPULATION_FOLLOWER_ROLL_FACES) <
                POPULATION_FOLLOWER_HUNTING_UNDER)
                set_record_state(new_actor, QMAJIK_CREATURE_HUNTING);
            else
                set_record_state(new_actor, QMAJIK_CREATURE_ASLEEP);

            --band_remaining;
            if (band_remaining == 0) {
                drop_hoard(
                    band_leader->level,
                    band_leader->level / POPULATION_LEVEL_DIVISOR +
                        POPULATION_LEVEL_BASE,
                    band_leader->row, band_leader->column);
            }

            *row_pointer = band_leader->row;
            *column_pointer = band_leader->column;
            find_open_position(row_pointer, column_pointer);
        }

        if (new_actor == 0) {
            --population_index;
            continue;
        }

        new_actor->stored_moves =
            random_below(POPULATION_TURN_DELAY_ROLL_FACES) +
            population_clock + POPULATION_TURN_DELAY_BASE;
        place_cell_payload(*row_pointer, *column_pointer, new_actor);

        actor_chain_tail = new_actor;
        while (actor_chain_tail->next != 0)
            actor_chain_tail = actor_chain_tail->next;
        actor_chain_tail->next = population_head;
        if (population_head != 0)
            actor_chain_tail->next->previous = actor_chain_tail;
        population_head = new_actor;
    }

    return 0;
}
/* ===== End inlined source: populate.c ===== */
#undef population_head
#undef population_clock
#undef reduced_population
#undef add_population_default

#define count_class_definitions count_templates_within_level
#define count_class_forms count_level_ids
#define add_class_attribute add_described_entry
/* ===== Begin inlined source: classobj.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "bestdata.h"
/* Class-object allocation and template-driven statistic setup from MAJIK.EXE. */

enum class_stat_index {
    CLASS_STAT_STRENGTH = 0,
    CLASS_STAT_AGILITY,
    CLASS_STAT_CONSTITUTION,
    CLASS_STAT_INTELLIGENCE,
    CLASS_STAT_WISDOM,
    CLASS_STAT_CHARISMA,
    CLASS_STAT_TO_HIT,
    CLASS_STAT_DAMAGE,
    CLASS_STAT_SLOT_COUNT
};

enum class_data_layout {
    CLASS_GROUPS_OFFSET = 12612,
    CLASS_FIRST_ATTRIBUTE_TABLE_OFFSET = 12882,
    CLASS_SECOND_ATTRIBUTE_TABLE_OFFSET = 12978,
    CLASS_THIRD_ATTRIBUTE_TABLE_OFFSET = 13074,
    CLASS_FOURTH_ATTRIBUTE_TABLE_OFFSET = 13170,
    CLASS_FIFTH_ATTRIBUTE_TABLE_OFFSET = 13266,
    CLASS_SIXTH_ATTRIBUTE_TABLE_OFFSET = 13362,
    CLASS_SEVENTH_ATTRIBUTE_TABLE_OFFSET = 13458,
    CLASS_EIGHTH_ATTRIBUTE_TABLE_OFFSET = 13554
};

enum class_generation_rule {
    CLASS_MINIMUM_LEVEL = 1,
    CLASS_GENERATION_LEVEL_DIVISOR = 3,
    CLASS_LEVEL_VARIATION_ROLL = 4,
    CLASS_NONLEVELLED_LEVEL_ROLL = 5,
    CLASS_LEVEL_SCALING_DIVISOR = 10,
    CLASS_DEFENCE_SCALING_DIVISOR = 4,
    CLASS_STAT_SCALING_DIVISOR = 5,
    CLASS_HERO_KIND_INDEX = 0,
    CLASS_HERO_EXPERIENCE_PER_LEVEL = 250,
    CLASS_HERO_FIRST_POWER_LEVEL = 10,
    CLASS_HERO_SEE_HIDDEN_LEVEL = 16,
    CLASS_HERO_SECOND_POWER_LEVEL = 20,
    CLASS_HERO_THIRD_POWER_LEVEL = 25,
    CLASS_SHALLOW_DEPTH_LIMIT = 20,
    CLASS_MIDDLE_DEPTH_LIMIT = 50,
    CLASS_DEEP_DEPTH_LIMIT = 70,
    CLASS_SHALLOW_PACE_ROLL = 3,
    CLASS_SHALLOW_PACE_BASE = 3,
    CLASS_MIDDLE_PACE_ROLL = 2,
    CLASS_MIDDLE_PACE_BASE = 2,
    CLASS_DEEP_PACE_ROLL = 2,
    CLASS_MORALE_BASE = 4,
    CLASS_MORALE_DIE_FACES = 4,
    CLASS_GRANT_TABLE_BITS = 16,
    CLASS_FIRST_GRANT_BIT = 1,
    CLASS_TRAIT_GRANT_FIRST_INDEX = 11,
    CLASS_TRAIT_GRANT_EXCLUDED_INDEX = 12,
    CLASS_FLAGS_GRANT_BITS = 6
};

enum class_temperament_rule {
    CLASS_RANDOM_TEMPERAMENT_RANK = 9,
    CLASS_TIMID_TEMPERAMENT_RANK = 10,
    CLASS_RANDOM_TEMPERAMENT_ROLL = 9,
    CLASS_TIMID_DISCARDED_ROLL = 3,
    CLASS_TIMID_TEST_ROLL = 10,
    CLASS_TIMID_TEST_LIMIT = 6,
    CLASS_TIMID_TEMPERAMENT = 0,
    CLASS_WARY_TEMPERAMENT = 6
};

enum class_innate_effect_kind {
    CLASS_FORM_EFFECT = 28,
    CLASS_HERO_FIRST_POWER_EFFECT = 80,
    CLASS_HERO_SECOND_POWER_EFFECT = 65,
    CLASS_HERO_THIRD_POWER_EFFECT = 9
};

/* These are masks rather than quantities, so hexadecimal preserves their
   bit layout.  The rank mask needs U because it does not fit Turbo C's
   16-bit signed int, matching the type of the original 0xf000 literal. */
#define CLASS_EXTRA_COPY_MASK 0x0c00
#define CLASS_EXTRA_COPY_SHIFT 10
#define CLASS_TEMPERAMENT_RANK_MASK 0xf000U
#define CLASS_TEMPERAMENT_RANK_SHIFT 12
#define CLASS_LEVELLED_TRAIT 0x0001
#define CLASS_EQUIPPED_TRAIT 0x0004
#define CLASS_THIRD_GRANT_SEES_HIDDEN 0x0008
#define CLASS_THIRD_GRANT_HIDDEN 0x0010
#define CLASS_FOURTH_GRANT_THROUGH_WALLS 0x1000
#define CLASS_TRAIT_GRANT_FIRST_BIT 0x0800

#define class_groups (*(qmajik_actor_kind near (*)[1])((unsigned char near *)&bestiary_data + CLASS_GROUPS_OFFSET))
#define first_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_FIRST_ATTRIBUTE_TABLE_OFFSET))
#define second_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_SECOND_ATTRIBUTE_TABLE_OFFSET))
#define third_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_THIRD_ATTRIBUTE_TABLE_OFFSET))
#define fourth_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_FOURTH_ATTRIBUTE_TABLE_OFFSET))
#define fifth_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_FIFTH_ATTRIBUTE_TABLE_OFFSET))
#define sixth_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_SIXTH_ATTRIBUTE_TABLE_OFFSET))
#define seventh_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_SEVENTH_ATTRIBUTE_TABLE_OFFSET))
#define eighth_attribute_table (*(qmajik_actor_grant near (*)[1])((unsigned char near *)&bestiary_data + CLASS_EIGHTH_ATTRIBUTE_TABLE_OFFSET))

/* The dungeon level driving generation (game state +0x120). */
#define current_generation_level \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

/* Fills the prepare_record slots: kind to +0x08, strength to +0x10,
   magnitude to +0x12, tag to +0x0e, handler to +0x0a. */
/* Argument order follows the template's hit-dice fields (catalog
   section 5): base, then dice count, then faces. */

/* The creature factory.  Negative arguments are rolled: kind d22-1,
   variant among those the level allows, form among the template's name
   forms.  Makes one creature plus the extra copies the template flags
   ask for, links them into a band behind the first, and
   fills each from the fifty-byte template.  Temperament comes from the
   flags' rank nibble (rank 9 rolls d9-1; rank 10 is mostly timid, else
   wary, after a discarded d3).  Levelled kinds (trait bit 1) scale
   dice, pace, and stats with level; the hero kind instead earns bonus
   experience, gains three innate powers and see-hidden at named level
   thresholds, and paces by depth band (catalog section 18).  Morale is
   4 + level d4.  Equipped kinds (trait bit 4) get a slot bundle and an
   outfit, and every set bit in the six grant words (plus the usable
   bits of traits and flags) attaches its table's effect template. */
qmajik_actor far *create_creature(int kind_index, int variant,
                                  int form, int level)
{
    qmajik_actor_template far *definitions;
    qmajik_actor_template far *definition;
    qmajik_actor far *current_creature;
    qmajik_actor far *pack_leader;
    int remaining_copies;
    int levelled_pace;
    unsigned char temperament_rank;
    register unsigned int table_index;
    register unsigned int grant_bit;

    level = level < CLASS_MINIMUM_LEVEL
        ? current_generation_level / CLASS_GENERATION_LEVEL_DIVISOR +
              CLASS_MINIMUM_LEVEL
        : level;
    level = level > QMAJIK_FACTORY_MAXIMUM_LEVEL
        ? QMAJIK_FACTORY_MAXIMUM_LEVEL
        : level;

    if (kind_index < 0)
        kind_index = random_below(QMAJIK_CREATURE_KIND_COUNT) - 1;

    definitions = class_groups[kind_index].variants;
    if (variant < 0) {
        table_index = count_class_definitions(kind_index, level);
        if (table_index != 0)
            variant = random_below(table_index) - 1;
        else
            return 0;
    }
    definition = definitions + variant;

    pack_leader = current_creature = 0;
    for (remaining_copies =
             (definition->flags & CLASS_EXTRA_COPY_MASK) >>
                 CLASS_EXTRA_COPY_SHIFT;
         remaining_copies >= 0; --remaining_copies) {
        current_creature = allocate_creature_record();
        if (pack_leader == 0) {
            pack_leader = current_creature;
            current_creature->leader = 0;
            current_creature->next = 0;
            current_creature->previous = 0;
        } else {
            current_creature->next = pack_leader->next;
            current_creature->previous = pack_leader;
            current_creature->next->previous = current_creature;
            pack_leader->next = current_creature;
        }

        current_creature->modes =
            definition->attributes.modes & QMAJIK_CLEAR_BYTE_BIT_2_MASK;
        ((unsigned int far *)&current_creature->effects)[1] = 0;
        ((unsigned int far *)&current_creature->effects)[0] = 0;
        current_creature->kind_index = (unsigned char)kind_index;
        current_creature->variant = (unsigned char)variant;
        current_creature->quarry = 0;
        current_creature->glyph = definition->attributes.glyph;

        temperament_rank =
            (definition->flags & CLASS_TEMPERAMENT_RANK_MASK) >>
                CLASS_TEMPERAMENT_RANK_SHIFT;
        if (temperament_rank == CLASS_TIMID_TEMPERAMENT_RANK) {
            temperament_rank = (unsigned char)
                (random_below(CLASS_TIMID_DISCARDED_ROLL) - 1);
            if (random_below(CLASS_TIMID_TEST_ROLL) <
                    CLASS_TIMID_TEST_LIMIT)
                current_creature->temperament = CLASS_TIMID_TEMPERAMENT;
            else
                current_creature->temperament = CLASS_WARY_TEMPERAMENT;
        } else {
            if (temperament_rank != CLASS_RANDOM_TEMPERAMENT_RANK)
                current_creature->temperament = temperament_rank;
            else
                current_creature->temperament = (unsigned char)
                    (random_below(CLASS_RANDOM_TEMPERAMENT_ROLL) - 1);
        }

        if (definition->form_name_indices != 0) {
            if (form < 0) {
                table_index = count_class_forms(definition, level);
                form = table_index == 0
                    ? 0
                    : random_below(table_index) - 1;
            }
            prepend_effect_record(current_creature, CLASS_FORM_EFFECT,
                                  0, form, 0, 0);
        }

        levelled_pace = CLASS_MINIMUM_LEVEL;
        if ((definition->traits & CLASS_LEVELLED_TRAIT) != 0) {
            if (current_creature->kind_index != CLASS_HERO_KIND_INDEX)
                current_creature->level = (unsigned char)
                    (random_below(CLASS_LEVEL_VARIATION_ROLL) + level - 1);
            else
                current_creature->level = (unsigned char)level;
            current_creature->level =
                current_creature->level > QMAJIK_FACTORY_MAXIMUM_LEVEL
                    ? QMAJIK_FACTORY_MAXIMUM_LEVEL
                    : current_creature->level;

            current_creature->armour =
                definition->attributes.armour +
                (definition->attributes.armour *
                 (current_creature->level / CLASS_LEVEL_SCALING_DIVISOR)) /
                    CLASS_DEFENCE_SCALING_DIVISOR;
            current_creature->shield =
                definition->attributes.shield +
                (definition->attributes.shield *
                 (current_creature->level / CLASS_LEVEL_SCALING_DIVISOR)) /
                    CLASS_DEFENCE_SCALING_DIVISOR;
            current_creature->stats->maximum_hit_points =
                roll_dice_total(definition->hit_dice.base,
                                definition->hit_dice.count +
                                    current_creature->level /
                                        CLASS_LEVEL_SCALING_DIVISOR,
                                definition->hit_dice.faces);
            current_creature->stats->hit_points =
                current_creature->stats->maximum_hit_points;
            current_creature->stats->experience = definition->hit_dice.experience;

            if (current_creature->kind_index != CLASS_HERO_KIND_INDEX) {
                levelled_pace = definition->attributes.pace -
                    current_creature->level / CLASS_LEVEL_SCALING_DIVISOR;
                current_creature->stats->pace =
                    levelled_pace < CLASS_MINIMUM_LEVEL
                        ? CLASS_MINIMUM_LEVEL
                        : (unsigned char)levelled_pace;
            } else {
                current_creature->stats->experience =
                    definition->hit_dice.experience + current_creature->level *
                        CLASS_HERO_EXPERIENCE_PER_LEVEL;
                if (current_creature->level > CLASS_HERO_FIRST_POWER_LEVEL)
                    prepend_effect_record(
                        current_creature, CLASS_HERO_FIRST_POWER_EFFECT, 0,
                        current_creature->level, 0, 0);
                if (current_creature->level > CLASS_HERO_SEE_HIDDEN_LEVEL)
                    current_creature->state_flags |=
                        QMAJIK_CREATURE_SEES_HIDDEN;
                if (current_creature->level > CLASS_HERO_SECOND_POWER_LEVEL)
                    prepend_effect_record(
                        current_creature, CLASS_HERO_SECOND_POWER_EFFECT, 0,
                        current_creature->level, 0, 0);
                if (current_creature->level > CLASS_HERO_THIRD_POWER_LEVEL)
                    prepend_effect_record(
                        current_creature, CLASS_HERO_THIRD_POWER_EFFECT, 0,
                        current_creature->level, 0, 0);

                if (current_generation_level < CLASS_SHALLOW_DEPTH_LIMIT)
                    current_creature->stats->pace = definition->attributes.pace;
                else if (current_generation_level < CLASS_MIDDLE_DEPTH_LIMIT)
                    current_creature->stats->pace = (unsigned char)
                        (random_below(CLASS_SHALLOW_PACE_ROLL) +
                         CLASS_SHALLOW_PACE_BASE);
                else if (current_generation_level < CLASS_DEEP_DEPTH_LIMIT)
                    current_creature->stats->pace = (unsigned char)
                        (random_below(CLASS_MIDDLE_PACE_ROLL) +
                         CLASS_MIDDLE_PACE_BASE);
                else
                    current_creature->stats->pace = (unsigned char)
                        random_below(CLASS_DEEP_PACE_ROLL);
            }

            current_creature->stats->working_pace =
                current_creature->stats->pace;
            current_creature->stats->stealth =
                definition->attributes.stealth_base + current_creature->level;
            current_creature->stats->armour_base =
                definition->attributes.armour_base;
            current_creature->stats->base_stats[CLASS_STAT_STRENGTH] =
                definition->attributes.strength + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_AGILITY] =
                definition->attributes.agility + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_CONSTITUTION] =
                definition->attributes.constitution + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_INTELLIGENCE] =
                definition->attributes.intelligence + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_WISDOM] =
                definition->attributes.wisdom + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->base_stats[CLASS_STAT_CHARISMA] =
                definition->attributes.charisma + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
            current_creature->stats->to_hit =
                definition->attributes.to_hit + current_creature->level;
            current_creature->stats->damage =
                definition->attributes.damage + current_creature->level /
                    CLASS_STAT_SCALING_DIVISOR;
        } else {
            current_creature->level = (unsigned char)
                (random_below(CLASS_NONLEVELLED_LEVEL_ROLL) +
                 definition->attributes.base_level - 1);
            current_creature->level =
                current_creature->level > QMAJIK_FACTORY_MAXIMUM_LEVEL
                    ? QMAJIK_FACTORY_MAXIMUM_LEVEL
                    : current_creature->level;
            current_creature->armour = definition->attributes.armour;
            current_creature->shield = definition->attributes.shield;
            current_creature->stats->maximum_hit_points =
                roll_dice_total(definition->hit_dice.base,
                                definition->hit_dice.count,
                                definition->hit_dice.faces);
            current_creature->stats->hit_points =
                current_creature->stats->maximum_hit_points;
            current_creature->stats->experience = definition->hit_dice.experience;
            current_creature->stats->pace = definition->attributes.pace;
            current_creature->stats->working_pace =
                current_creature->stats->pace;
            current_creature->stats->stealth = definition->attributes.stealth_base;
            current_creature->stats->armour_base =
                definition->attributes.armour_base;
            current_creature->stats->base_stats[CLASS_STAT_STRENGTH] =
                definition->attributes.strength;
            current_creature->stats->base_stats[CLASS_STAT_AGILITY] =
                definition->attributes.agility;
            current_creature->stats->base_stats[CLASS_STAT_CONSTITUTION] =
                definition->attributes.constitution;
            current_creature->stats->base_stats[CLASS_STAT_INTELLIGENCE] =
                definition->attributes.intelligence;
            current_creature->stats->base_stats[CLASS_STAT_WISDOM] =
                definition->attributes.wisdom;
            current_creature->stats->base_stats[CLASS_STAT_CHARISMA] =
                definition->attributes.charisma;
            current_creature->stats->to_hit =
                definition->attributes.to_hit;
            current_creature->stats->damage =
                definition->attributes.damage;
        }

        current_creature->stats->working_stats[CLASS_STAT_STRENGTH] =
            current_creature->stats->base_stats[CLASS_STAT_STRENGTH];
        current_creature->stats->working_stats[CLASS_STAT_AGILITY] =
            current_creature->stats->base_stats[CLASS_STAT_AGILITY];
        current_creature->stats->working_stats[CLASS_STAT_CONSTITUTION] =
            current_creature->stats->base_stats[CLASS_STAT_CONSTITUTION];
        current_creature->stats->working_stats[CLASS_STAT_INTELLIGENCE] =
            current_creature->stats->base_stats[CLASS_STAT_INTELLIGENCE];
        current_creature->stats->working_stats[CLASS_STAT_WISDOM] =
            current_creature->stats->base_stats[CLASS_STAT_WISDOM];
        current_creature->stats->working_stats[CLASS_STAT_CHARISMA] =
            current_creature->stats->base_stats[CLASS_STAT_CHARISMA];

        current_creature->stats->maximum_mana = (unsigned char)
            roll_dice_total(CLASS_MORALE_BASE, level,
                            CLASS_MORALE_DIE_FACES);
        current_creature->stats->mana =
            current_creature->stats->maximum_mana;

        if ((definition->traits & CLASS_EQUIPPED_TRAIT) != 0) {
            current_creature->equipment_slots = allocate_equipment_slots();
            initialize_creature_extras(current_creature, level);
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_masks.first_table & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    first_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_masks.second_table & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    second_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_masks.third_table & grant_bit) != 0) {
                if (grant_bit == CLASS_THIRD_GRANT_SEES_HIDDEN)
                    current_creature->state_flags |=
                        QMAJIK_CREATURE_SEES_HIDDEN;
                else if (grant_bit == CLASS_THIRD_GRANT_HIDDEN)
                    current_creature->state_flags |= QMAJIK_CREATURE_HIDDEN;
                else
                    add_class_attribute(current_creature,
                                        third_attribute_table + table_index,
                                        current_creature->level);
            }
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_masks.fourth_table & grant_bit) != 0) {
                if (grant_bit != CLASS_FOURTH_GRANT_THROUGH_WALLS)
                    add_class_attribute(current_creature,
                                        fourth_attribute_table + table_index,
                                        current_creature->level);
                else
                    current_creature->state_flags |=
                        QMAJIK_CREATURE_SEES_THROUGH_WALLS;
            }
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_masks.fifth_table & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    fifth_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_GRANT_TABLE_BITS;
             ++table_index) {
            if ((definition->grant_masks.sixth_table & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    sixth_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_TRAIT_GRANT_FIRST_BIT;
        for (table_index = CLASS_TRAIT_GRANT_FIRST_INDEX;
             table_index < CLASS_GRANT_TABLE_BITS; ++table_index) {
            if (table_index != CLASS_TRAIT_GRANT_EXCLUDED_INDEX &&
                (definition->traits & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    seventh_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }

        grant_bit = CLASS_FIRST_GRANT_BIT;
        for (table_index = 0; table_index < CLASS_FLAGS_GRANT_BITS;
             ++table_index) {
            if ((definition->flags & grant_bit) != 0)
                add_class_attribute(current_creature,
                                    eighth_attribute_table + table_index,
                                    current_creature->level);
            grant_bit <<= 1;
        }
    }
    return pack_leader;
}
/* ===== End inlined source: classobj.c ===== */
#undef current_generation_level
#undef add_class_attribute
#undef count_class_forms
#undef count_class_definitions
/* ===== Begin inlined source: levelup.c ===== */
#include "qapi.h"
#include "actors.h"
#include "bestdata.h"
/* Actor advancement and randomized stat growth recovered from MAJIK.EXE. */

#define advancement_requirements (*(unsigned long near (*)[QMAJIK_CREATURE_KIND_COUNT])((unsigned char near *)&bestiary_data + QMAJIK_EXPERIENCE_REQUIREMENTS_OFFSET))

/* Levels the actor up while its experience clears the threshold: the
   class's base requirement doubles for each level already held (each
   step saturating at +0x40000), capped at level 30.  Every level grants
   morale (from wisdom for classes 12/14/15/6/20, else intelligence) and
   hit points (from constitution), and class-dependent 6-in-20 rolls may
   raise strength, intelligence, wisdom, or agility; constitution rises
   on 6-in-20 for the strength classes, else 3-in-20.  Raising a stat
   bumps both the working copy and the base.  Redraws the level line and
   reruns the stage machinery after each gain. */
int advance_actor_level(qmajik_actor far *actor)
{
    int advancement_complete;
    unsigned long requirement;
    register int character_class;
    register int level_step_or_growth_limit;

    advancement_complete = 0;
    character_class = actor->variant;
    while (advancement_complete == 0) {
        requirement = advancement_requirements[character_class];
        for (level_step_or_growth_limit = 0;
             level_step_or_growth_limit < actor->level - 1;
             ++level_step_or_growth_limit) {
            if (requirement < QMAJIK_EXPERIENCE_REQUIREMENT_INCREMENT)
                requirement += requirement;
            else
                requirement += QMAJIK_EXPERIENCE_REQUIREMENT_INCREMENT;
        }

        if (requirement <= actor->stats->experience) {
            if (actor->level >= QMAJIK_FACTORY_MAXIMUM_LEVEL)
                return 0;
            actor->level++;
            play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
            write_message_line(advancement_heading);
            write_message_line(advancement_mana_message);

            if (character_class == QMAJIK_CLASS_ROW_12 ||
                character_class == QMAJIK_CLASS_ROW_14 ||
                character_class == QMAJIK_CLASS_ROW_15 ||
                character_class == QMAJIK_CLASS_ROW_06 ||
                character_class == QMAJIK_CLASS_ROW_20)
                actor->stats->maximum_mana +=
                    random_below(actor->stats->working_stats[QMAJIK_WISDOM_BASE_STAT_INDEX]) /
                        QMAJIK_LEVEL_STAT_DIVISOR +
                    QMAJIK_ADVANCEMENT_MANA_BASE_GAIN;
            else
                actor->stats->maximum_mana +=
                    random_below(actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) /
                        QMAJIK_LEVEL_STAT_DIVISOR +
                    QMAJIK_ADVANCEMENT_MANA_BASE_GAIN;

            if ((character_class == QMAJIK_CLASS_ROW_01 ||
                 character_class == QMAJIK_CLASS_ROW_21 ||
                 character_class == QMAJIK_CLASS_ROW_04 ||
                 character_class == QMAJIK_CLASS_ROW_05 ||
                 character_class == QMAJIK_CLASS_ROW_03 ||
                 character_class == QMAJIK_CLASS_ROW_13 ||
                 character_class == QMAJIK_CLASS_ROW_15 ||
                 character_class == QMAJIK_CLASS_ROW_06) &&
                random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                    QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                write_message_line(advancement_strength_message);
                actor->stats->working_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]++;
            }

            if ((character_class == QMAJIK_CLASS_ROW_02 ||
                 character_class == QMAJIK_CLASS_ROW_07 ||
                 character_class == QMAJIK_CLASS_ROW_08 ||
                 character_class == QMAJIK_CLASS_ROW_09 ||
                 character_class == QMAJIK_CLASS_ROW_03 ||
                 character_class == QMAJIK_CLASS_ROW_21 ||
                 character_class == QMAJIK_CLASS_ROW_20) &&
                random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                    QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                write_message_line(advancement_intelligence_message);
                actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]++;
            }

            if ((character_class == QMAJIK_CLASS_ROW_12 ||
                 character_class == QMAJIK_CLASS_ROW_14 ||
                 character_class == QMAJIK_CLASS_ROW_15 ||
                 character_class == QMAJIK_CLASS_ROW_06 ||
                 character_class == QMAJIK_CLASS_ROW_20) &&
                random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                    QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                write_message_line(advancement_wisdom_message);
                actor->stats->working_stats[QMAJIK_WISDOM_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_WISDOM_BASE_STAT_INDEX]++;
            }

            if ((character_class == QMAJIK_CLASS_ROW_06 ||
                 character_class == QMAJIK_CLASS_ROW_11 ||
                 character_class == QMAJIK_CLASS_ROW_05 ||
                 character_class == QMAJIK_CLASS_ROW_13) &&
                random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                    QMAJIK_LEVEL_COMMON_GROWTH_LIMIT) {
                write_message_line(advancement_agility_message);
                actor->stats->working_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]++;
            }

            actor->stats->maximum_hit_points +=
                random_below(actor->stats->working_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX]) /
                    QMAJIK_LEVEL_STAT_DIVISOR +
                QMAJIK_ADVANCEMENT_HIT_POINT_BASE_GAIN;
            write_message_line(advancement_hit_point_message);

            if (character_class == QMAJIK_CLASS_ROW_01 ||
                character_class == QMAJIK_CLASS_ROW_21 ||
                character_class == QMAJIK_CLASS_ROW_04 ||
                character_class == QMAJIK_CLASS_ROW_05 ||
                character_class == QMAJIK_CLASS_ROW_03 ||
                character_class == QMAJIK_CLASS_ROW_13 ||
                character_class == QMAJIK_CLASS_ROW_15 ||
                character_class == QMAJIK_CLASS_ROW_06)
                level_step_or_growth_limit =
                    QMAJIK_LEVEL_COMMON_GROWTH_LIMIT;
            else
                level_step_or_growth_limit =
                    QMAJIK_LEVEL_UNCOMMON_GROWTH_LIMIT;
            if (random_below(QMAJIK_LEVEL_GROWTH_ROLL) <
                    level_step_or_growth_limit) {
                write_message_line(advancement_constitution_message);
                actor->stats->working_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX]++;
                actor->stats->base_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX]++;
            }

            draw_level(actor);
            refresh_creature_panel(actor);
        } else {
            advancement_complete = 1;
        }
    }
    return 0;
}
/* ===== End inlined source: levelup.c ===== */
#define refresh_death_actor advance_actor_level
#define death_actor_name describe_related_owner
/* ===== Begin inlined source: actdeath.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "bestdata.h"
/* Actor death, map removal, corpse creation, and reference cleanup. */

enum actor_death_rule {
    DEATH_PHRASE_COUNT = 7,
    DEATH_PHRASE_INDEX_ADJUSTMENT = 1,
    DEATH_SPECIAL_CREATURE_KIND = 0,
    DEATH_SPECIAL_CREATURE_VARIANT = 17,
    DEATH_MAIN_HAND_SLOT = 0,
    DEATH_OFF_HAND_SLOT = 1,
    DEATH_NEXT_EQUIPMENT_SLOT = 2,
    DEATH_HOARD_LEVEL_DIVISOR = 9,
    DEATH_HOARD_MINIMUM_SIZE = 1,
    DEATH_CORPSE_ROLL_FACES = 20,
    DEATH_CORPSE_ROLL_UNDER = 8,
    DEATH_CORPSE_ITEM_CLASS = 0,
    DEATH_CORPSE_ITEM_KIND = 0,
    DEATH_CORPSE_ITEM_VARIANT = 0,
    DEATH_CORPSE_ENCHANTMENT = 0
};

#define death_shared shared_game_state
/* These two tables are populated by the recovered game-data initializer. */
#define death_definition_groups (*(qmajik_actor_kind near (*)[1])((unsigned char near *)&bestiary_data + 12612))
#define death_phrases (*(char far * near (*)[DEATH_PHRASE_COUNT])((unsigned char near *)&bestiary_data + 13714))
extern char far shared_message_buffer[];

/* Fills the prepare_record slots: kind to +0x08, strength to +0x10,
   magnitude to +0x12, tag to +0x0e, handler to +0x0a. */

/* Kills a creature.  The hero's death loops on escape; a leaderless kill
   pays its experience to the hero; the death of a pet (a creature with a
   leader) only draws a scolding.  The victim's pack and equipment drop on
   its square (an item filling two slots is cleared from its twin), loot
   may spawn unless the template's modes bit 4 withholds it, and on a
   corpse roll a corpse item is left carrying a corpse-identity record with the
   victim's kind and variant (format_corpse_name reads it back).  Every
   survivor that had the victim as leader or quarry is unlinked, the
   follower-position, follower-duration, and bond effects are stripped, the
   victim's creature-name slot is released, and the square is redrawn.
   Returns the corpse, if one was made. */
void far *destroy_actor(qmajik_actor far *actor)
{
    void far *dropped_object;
    void far * far *slot;
    qmajik_actor far *survivor;
    void far *effect;
    qmajik_actor_template far *definition;
    register int index;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 0;

    if (death_shared.hero == actor) {
        write_message_line(dead_player_message);
        play_sound_effect(QMAJIK_SOUND_PATTERN_TONES);
        while (read_key_code() != QMAJIK_KEY_ESCAPE)
            write_message_line(escape_key_message);
        draw_six_line_panel();
    }

    if (death_shared.focus_actor == death_shared.hero &&
        actor->leader == 0) {
        death_shared.focus_actor->stats->experience +=
            actor->stats->experience;
        draw_experience(death_shared.focus_actor);
        refresh_death_actor(death_shared.focus_actor);
    }

    if (death_shared.focus_actor == death_shared.hero &&
        actor->leader != 0)
        write_message_line(pet_death_message);

    strcpy(shared_message_buffer, death_prefix);
    strcat(shared_message_buffer, death_actor_name(actor));
    index = random_below(DEATH_PHRASE_COUNT) -
        DEATH_PHRASE_INDEX_ADJUSTMENT;
    strcat(shared_message_buffer, death_phrases[index]);
    if (find_visible_actor(death_shared.hero->row,
                           death_shared.hero->column,
                           actor->row, actor->column) != 0)
        write_message_line(shared_message_buffer);

    draw_experience(death_shared.hero);

    /* Kind zero, variant 17 is the creature create_level_cell_entity
       plants; its death clears mode bit 4 on the hero. */
    if (actor->kind_index == DEATH_SPECIAL_CREATURE_KIND &&
        actor->variant == DEATH_SPECIAL_CREATURE_VARIANT)
        death_shared.hero->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;

    if (actor->inventory != 0) {
        add_object_chain_to_cell(actor->row, actor->column,
                            actor->inventory);
        actor->inventory = 0;
    }

    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            dropped_object = *slot;
            if (dropped_object != 0) {
                if (index == DEATH_MAIN_HAND_SLOT &&
                    actor->equipment_slots[DEATH_OFF_HAND_SLOT] ==
                        dropped_object)
                    actor->equipment_slots[DEATH_OFF_HAND_SLOT] = 0;
                if (index == DEATH_OFF_HAND_SLOT &&
                    actor->equipment_slots[DEATH_NEXT_EQUIPMENT_SLOT] ==
                        dropped_object)
                    actor->equipment_slots[DEATH_NEXT_EQUIPMENT_SLOT] = 0;
                add_object_chain_to_cell(actor->row, actor->column, dropped_object);
                *slot = 0;
            }
            ++slot;
        }
    }

    definition = death_definition_groups[actor->kind_index].variants;
    if ((definition[actor->variant].attributes.modes &
         QMAJIK_CREATURE_WITHHOLDS_DEATH_LOOT) == 0)
        drop_hoard(actor->level,
                   actor->level / DEATH_HOARD_LEVEL_DIVISOR +
                       DEATH_HOARD_MINIMUM_SIZE,
                             actor->row, actor->column);

    dropped_object = 0;
    if (random_below(DEATH_CORPSE_ROLL_FACES) <
        DEATH_CORPSE_ROLL_UNDER) {
        dropped_object = manufacture_item(
            DEATH_CORPSE_ITEM_CLASS, DEATH_CORPSE_ITEM_KIND,
            DEATH_CORPSE_ITEM_VARIANT, actor->level,
            DEATH_CORPSE_ENCHANTMENT,
            QMAJIK_RANDOM_CHOICE);
        if (dropped_object != 0) {
            attach_item_effect(dropped_object, QMAJIK_EFFECT_CORPSE_IDENTITY,
                               actor->kind_index, actor->variant,
                               QMAJIK_TAG_NONE, QMAJIK_HANDLER_NONE);
            place_on_map(actor->row, actor->column, dropped_object);
        }
    }

    survivor = death_shared.creature_list;
    while (survivor != 0) {
        if (survivor->quarry == actor)
            survivor->quarry = 0;
        if (survivor->leader == actor) {
            survivor->leader = 0;
            effect = find_record_by_kind(
                survivor->effects, QMAJIK_EFFECT_FOLLOWER_POSITION);
            if (effect != 0)
                detach_and_free_effect(survivor, effect);
            else
                write_message_line(missing_record_message);

            effect = find_record_by_kind(
                survivor->effects, QMAJIK_EFFECT_FOLLOWER_DURATION);
            if (effect != 0)
                detach_and_free_effect(survivor, effect);

            effect = find_record_by_kind(
                survivor->effects, QMAJIK_EFFECT_FOLLOWER_BOND);
            if (effect != 0)
                detach_and_free_effect(survivor, effect);
        }
        survivor = survivor->next;
    }

    release_name_slots(actor);
    remove_creature_at(actor->row, actor->column);
    return dropped_object;
}
/* ===== End inlined source: actdeath.c ===== */
#undef death_shared
#undef death_actor_name
#undef refresh_death_actor

/* ===== Begin inlined source: purgefx.c ===== */
#include "qapi.h"
#include "actors.h"
/* Removal of item-name override effects from an actor and carried items. */

extern unsigned char item_definition_data;
/* The forty-byte name slots (catalog: KIND_NAME_SLOTS). */
#define item_name_slots \
    ((unsigned char far * far *) \
        (&item_definition_data + QMAJIK_ITEM_NAME_SLOT_TABLE_OFFSET))

/* Release every name slot the actor holds: its own name-override effect,
   then one per item in every equipment slot and in its pack. Each fixed-size
   slot is cleared before the owning effect is freed. */
int release_name_slots(qmajik_actor far *actor)
{
    qmajik_item far *record;
    qmajik_item far * far *group;
    qmajik_pool_record far *effect;
    register int index;

    if ((effect = find_record_by_kind(
             actor->effects, QMAJIK_EFFECT_NAME_SLOT)) != 0) {
        clear_bytes(item_name_slots[effect->magnitude], QMAJIK_ITEM_NAME_BYTES);
        detach_and_free_effect(actor, effect);
    }

    if (actor->equipment_slots != 0) {
        group = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            record = *group;
            while (record != 0) {
                if ((effect = find_record_by_kind(record->effects,
                            QMAJIK_EFFECT_NAME_SLOT)) != 0) {
                    clear_bytes(item_name_slots[effect->magnitude],
                                QMAJIK_ITEM_NAME_BYTES);
                    detach_and_free_object_run(record, effect);
                }
                record = record->next;
            }
            ++group;
        }
    }

    if (actor->inventory != 0) {
        record = actor->inventory;
        while (record != 0) {
            if ((effect = find_record_by_kind(record->effects,
                        QMAJIK_EFFECT_NAME_SLOT)) != 0) {
                clear_bytes(item_name_slots[effect->magnitude],
                            QMAJIK_ITEM_NAME_BYTES);
                detach_and_free_object_run(record, effect);
            }
            record = record->next;
        }
    }
    return 0;
}

#undef item_name_slots
/* ===== End inlined source: purgefx.c ===== */

#define remove_actor_from_cell release_name_slots
/* ===== Begin inlined source: actrmv.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "bestdata.h"
/* Actor removal and relationship cleanup recovered from MAJIK.EXE. */

/* Contextual name for a canonical leader-bond effect. */
typedef qmajik_effect_record removal_record;

/* Head of the creature chain at game state +0x13f (catalog section 11). */
#define actor_list \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_CREATURE_LIST_OFFSET))

/* Releases a creature without a death: remove_actor_from_cell (bound to
   release_name_slots in the umbrella unit) frees its name slots, then
   every living creature clearing quarry links at it is unlinked, and each
   follower loses its leader link and the leader-bond effects (kinds 0x58,
   0x59, 0x81; a missing 0x58 is reported).  Finally its square is
   redrawn. */
int remove_parley_actor(qmajik_actor far *actor)
{
    qmajik_actor far *scan;
    removal_record far *record;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 0;

    remove_actor_from_cell(actor);
    scan = actor_list;
    while (scan != 0) {
        if (scan->quarry == actor)
            scan->quarry = 0;
        if (scan->leader == actor) {
            scan->leader = 0;
            record = find_record_by_kind(
                scan->effects, QMAJIK_EFFECT_FOLLOWER_POSITION);
            if (record != 0)
                detach_and_free_effect(scan, record);
            else
                write_message_line(missing_owner_record);
            record = find_record_by_kind(
                scan->effects, QMAJIK_EFFECT_FOLLOWER_DURATION);
            if (record != 0)
                detach_and_free_effect(scan, record);
            record = find_record_by_kind(
                scan->effects, QMAJIK_EFFECT_FOLLOWER_BOND);
            if (record != 0)
                detach_and_free_effect(scan, record);
        }
        scan = scan->next;
    }

    remove_creature_at(actor->row, actor->column);
    return 0;
}
/* ===== End inlined source: actrmv.c ===== */
#undef actor_list
#undef remove_actor_from_cell

#define band_detail value_band_detail
#define band_record value_band_record
#define sequence_record value_sequence_record
#define grouped_sequence_record value_grouped_sequence_record
#define sequence_kind value_sequence_kind
#define marked_node value_marked_node
#define node_groups value_node_groups
#define filter_node value_filter_node
#define filter_record value_filter_record
#define filter_result value_filter_result
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_ACTOR_SYSTEM
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: recutil.c ===== */
#include "qapi.h"
#include "actors.h"
#include "bestdata.h"
#include "rtypes.h"
/* Health banding, descriptor-table counts, and item-mark sweeps
   recovered from MAJIK.EXE. */

typedef qmajik_actor band_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Split the creature's maximum hit points into five equal bands and
   return which band (0 full .. 4 nearly dead) its current hits sit in. */
int value_band(band_record far *record)
{
    int step;
    int band;

    step = record->stats->maximum_hit_points / 5;
    for (band = 0; band < 5; ++band) {
        if (record->stats->hit_points <=
                record->stats->maximum_hit_points - step * band &&
            record->stats->maximum_hit_points - (band + 1) * step <=
                record->stats->hit_points)
            return band;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Count the descriptor's enchantment ids (image 0xE259; the factory's
   count_paired_entries): a zero word ends each group, a second zero
   word is skipped. */
int count_value_pairs(struct sequence_record far *record)
{
    int far *list_cursor;
    int count;

    if (record->enchantments == 0)
        return 0;
    list_cursor = record->enchantments;
    count = 0;
    while (*list_cursor != 0) {
        ++list_cursor;
        ++count;
        if (*list_cursor == 0)
            ++list_cursor;
    }
    return count;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
struct sequence_kind property_table[1];
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Count the descriptor's property groups whose first property passes
   the rank gate (image 0xE2E3; the factory's count_groups_within_rank).
   Groups are zero-word separated runs of property ids. */
int count_rank_groups_within(struct grouped_sequence_record far *record,
                          int maximum_level)
{
    int far *list_cursor;
    struct sequence_kind far *kind;
    int count;

    if (record->properties == 0)
        return 0;
    list_cursor = record->properties;
    if (*list_cursor == 0)
        return 0;
    count = 0;
    while (*list_cursor != 0) {
        kind = (struct sequence_kind far *)property_table + *list_cursor;
        if (kind->rank > maximum_level)
            break;
        ++count;
        while (*list_cursor != 0)
            ++list_cursor;
        ++list_cursor;
    }
    return count;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Word offset of the wanted property group inside the descriptor's
   property list (image 0xE35D; the factory's position_of_group). */
int rank_group_offset(struct grouped_sequence_record far *record,
                          int wanted_group)
{
    int far *list_cursor;
    int offset;
    int group;

    if (record->properties != 0) {
        list_cursor = record->properties;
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
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Clear bit 0x4 of the flag word on every item the creature carries:
   the whole pack chain, then each of the sixteen slot chains. */
int clear_node_marks(qmajik_actor far *record)
{
    qmajik_item far *node;
    qmajik_item far * far *group;
    int index;

    for (node = record->inventory; node != 0; node = node->next)
        node->flags &= QMAJIK_CLEAR_WORD_BIT_2_MASK;
    if (record->equipment_slots != 0) {
        group = record->equipment_slots;
        for (index = 0; index < 16; ++index) {
            for (node = *group; node != 0; node = node->next)
                node->flags &= QMAJIK_CLEAR_WORD_BIT_2_MASK;
            ++group;
        }
    }
    return 0;
}
#endif

typedef qmajik_effect_owner filter_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#define collected_list (*(struct filter_result near (*)[21])((unsigned char near *)&bestiary_data + 13764))

/* Collect up to twenty eligible records (kind bit 0x8000 set) whose
   quality bits cover the requested mask, zero-terminating the table.
   The visit counter is kept but never read -- a recovered artifact. */
int collect_filter_nodes(filter_record far *record, unsigned mask)
{
    qmajik_effect_record far *node;
    int visited;
    int count;

    node = (qmajik_effect_record far *)record->effects;
    visited = 0;
    count = visited;
    while (node != 0 && count < 20) {
        if ((node->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
            (QMAJIK_EFFECT_UNSIGNED_STRENGTH(node) & mask) == mask) {
            collected_list[count].node = node;
            collected_list[count].mark = 0;
            ++count;
        }
        node = node->next;
        ++visited;
    }
    collected_list[count].node = 0;
    collected_list[count].mark = 0;
    return count;
}
#endif
#endif
/* ===== End inlined source: recutil.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef filter_result
#undef filter_record
#undef filter_node
#undef node_groups
#undef marked_node
#undef sequence_kind
#undef grouped_sequence_record
#undef sequence_record
#undef band_record
#undef band_detail

/* ===== Begin inlined source: statband.c ===== */
#include "qapi.h"
#include "actors.h"
/* Classify a creature's intelligence shortfall against its quarry. */

typedef qmajik_actor comparing_creature;

/* Splits how far the creature's base intelligence falls below its
   quarry's into five bands of a fifth of the quarry's score each: band
   0 is the closest fifth, band 4 the farthest.  Answers 0 when the
   creature is not the weaker one (or no band brackets the shortfall). */
int intelligence_shortfall_band(comparing_creature far *creature)
{
    register int band;
    register int step;

    if (creature->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] <
            creature->quarry->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) {
        step = creature->quarry->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] /
               QMAJIK_INTELLIGENCE_BAND_COUNT;
        for (band = 0; band < QMAJIK_INTELLIGENCE_BAND_COUNT; ++band) {
            if (creature->quarry->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] - step * band >=
                    creature->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] &&
                creature->quarry->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] -
                        (band + 1) * step <=
                    creature->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX])
                return band;
        }
    }
    return 0;
}
/* ===== End inlined source: statband.c ===== */
/* ===== Begin inlined source: objai.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "bestdata.h"
/* Monster per-turn action selection recovered from MAJIK.EXE. */

#include <stdlib.h>

typedef unsigned long ai_floor_item_address;

enum ai_action_rule {
    AI_FILTER_RESULT_COUNT = 21,
    AI_FILTER_RESULTS_OFFSET = 13764,
    AI_PICKUP_ROLL = 20,
    AI_PICKUP_LIMIT = 11,
    AI_PICKUP_APPEARANCE_LIMIT = 50,
    AI_LOW_INTELLIGENCE_LIMIT = 10,
    AI_LOW_INTELLIGENCE_DISTANCE = 25,
    AI_MIDDLE_INTELLIGENCE_LIMIT = 15,
    AI_MIDDLE_INTELLIGENCE_DISTANCE = 50,
    AI_DISTANCE_FARTHER_THAN = 5,
    AI_DISTANCE_ADJACENT_BELOW = 2,
    AI_PERCENT_ROLL = 100,
    AI_REVEAL_ROLL_OVER = 80,
    AI_PRIMARY_STRATEGY_PERCENT = 75,
    AI_FIRST_PRIMARY_BAND = 0,
    AI_SECOND_PRIMARY_BAND = 1,
    AI_THIRD_PRIMARY_BAND = 2,
    AI_FIRST_FLEEING_BAND = 3,
    AI_SECOND_FLEEING_BAND = 4
};

#define AI_SITUATION_TARGET_VISIBLE 0x0001
#define AI_SITUATION_TARGET_FAR 0x0004
#define AI_SITUATION_TARGET_ADJACENT 0x0008
#define AI_SITUATION_FLEEING 0x0040
#define AI_SITUATION_TARGET_NOT_VISIBLE 0x0080
#define AI_SITUATION_TARGET_MIDDLE_DISTANCE 0x0800
#define AI_CLEAR_TARGET_NOT_VISIBLE_MASK 0xff7fU

/* One slot of the candidate table the action filter fills. */
struct ai_result {
    qmajik_pool_record far *action;
    int used;                           /* set once the action failed this turn */
};

typedef int (far *ai_handler)(qmajik_actor far *actor,
                              qmajik_pool_record far *action);

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
#define ai_grid \
    ((qmajik_map_grid_row far *)shared_game_state.grid)
/* The floor-list table at 0x40ACA (catalog section 9). */
#define ai_feature_groups \
    (*(volatile unsigned long far * far *)&floor_list_table)
#define ai_filter_results (*(struct ai_result near (*)[AI_FILTER_RESULT_COUNT])((unsigned char near *)&bestiary_data + AI_FILTER_RESULTS_OFFSET))
#define ai_handlers \
    ((ai_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))


/* One monster turn.  A sleeping/banked creature (state flag 2) only
   regenerates.  A creature with equipment slots may pick up (11 in 20)
   a plain item lying on its square, unless the item bears a kind-0x55
   or 0x56 effect or the creature's modes 0x10/0x20 forbid it.  Dim
   creatures give up distant quarries (intelligence <= 10 past 25
   squares, <= 15 past 50).  The turn then builds a situation mask -
   quarry visible (1) or not (0x80), farther than 5 (4), adjacent (8),
   or in between (0x800); band 3..4 of value_band usually (75%) swaps in
   the fleeing bit 0x40, and no quarry asks for the idle bit 0x8000 -
   filters the creature's actions by it, and keeps trying randomly
   chosen candidates until one acts.  A candidate with no handler only
   prints its mm1/mm2/mm3 marker.  When nothing acts, or the actor is
   done, its pace cost or rest is banked. */
int object_ai_turn(qmajik_actor far *actor)
{
    int value_band_index;
    int candidate_slot;
    int distance;
    int acted;
    int attempts;
    qmajik_pool_record far *action;
    ai_floor_item_address floor_item;
    register unsigned situation_mask;
    register int candidate_count;

    if ((actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0)
        goto regenerate;

    acted = 0;
    if (actor->quarry != 0 && (actor->quarry->state_flags & QMAJIK_CREATURE_GONE) != 0)
        update_actor_awareness(actor);

    if (random_below(AI_PICKUP_ROLL) < AI_PICKUP_LIMIT &&
        actor->equipment_slots != 0) {
        if ((floor_item = ai_feature_groups[
                ai_grid[actor->row].cells[actor->column].floor_list]) != 0 &&
            ((qmajik_item far *)floor_item)->appearance <
                AI_PICKUP_APPEARANCE_LIMIT &&
            find_record_by_kind(
                ((qmajik_item far *)floor_item)->effects,
                QMAJIK_EFFECT_CONCEALED_ITEM) == 0 &&
            find_record_by_kind(
                ((qmajik_item far *)floor_item)->effects,
                QMAJIK_EFFECT_HAZARD) == 0 &&
            (actor->modes & QMAJIK_CREATURE_LEVITATED) == 0 &&
            (actor->modes & QMAJIK_CREATURE_FLYING) == 0) {
            detach_object_chain((qmajik_item far *)floor_item);
            insert_inventory_chain(
                actor, (qmajik_item far *)floor_item);
        }
    }

    distance = abs(actor->row - actor->quarry->row);
    if (distance < abs(actor->column - actor->quarry->column))
        distance = abs(actor->column - actor->quarry->column);

    value_band_index = value_band(actor);
    if (actor->quarry == 0)
        goto no_target;

    if (actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] <=
            AI_LOW_INTELLIGENCE_LIMIT &&
        distance > AI_LOW_INTELLIGENCE_DISTANCE)
        goto regenerate;
    if (actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] <=
            AI_MIDDLE_INTELLIGENCE_LIMIT &&
        distance > AI_MIDDLE_INTELLIGENCE_DISTANCE)
        goto regenerate;

    attempts = 0;
    switch (value_band_index) {
    case AI_FIRST_PRIMARY_BAND:
    case AI_SECOND_PRIMARY_BAND:
    case AI_THIRD_PRIMARY_BAND:
first_strategy:
        situation_mask = find_visible_actor(
            actor->row, actor->column,
            actor->quarry->row, actor->quarry->column) != 0
            ? AI_SITUATION_TARGET_VISIBLE
            : AI_SITUATION_TARGET_NOT_VISIBLE;
        if (distance > AI_DISTANCE_FARTHER_THAN)
            situation_mask |= AI_SITUATION_TARGET_FAR;
        else if (distance < AI_DISTANCE_ADJACENT_BELOW)
            situation_mask |= AI_SITUATION_TARGET_ADJACENT;
        else
            situation_mask |= AI_SITUATION_TARGET_MIDDLE_DISTANCE;
        if ((situation_mask & AI_SITUATION_TARGET_ADJACENT) != 0 &&
            random_below(AI_PERCENT_ROLL) > AI_REVEAL_ROLL_OVER &&
            (situation_mask & AI_SITUATION_TARGET_NOT_VISIBLE) != 0) {
            situation_mask |= AI_SITUATION_TARGET_VISIBLE;
            situation_mask &= AI_CLEAR_TARGET_NOT_VISIBLE_MASK;
        }

        candidate_count = collect_filter_nodes(actor, situation_mask);
        attempts = 0;
first_retry:
        if (candidate_count == 0)
            goto no_candidates;
        candidate_slot = random_below(candidate_count) - 1;
        if (ai_filter_results[candidate_slot].used != 0)
            goto first_retry;
        action = ai_filter_results[candidate_slot].action;
        if (action->handler != 0)
            acted = ai_handlers[action->handler](actor, action);
        else
            write_message_line(first_missing_action_message);
        if (acted != 0 || candidate_count == 1)
            goto cleanup;
        ai_filter_results[candidate_slot].used = 1;
        ++attempts;
        if (attempts == candidate_count)
            goto cleanup;
        goto first_retry;

    case AI_FIRST_FLEEING_BAND:
    case AI_SECOND_FLEEING_BAND:
        if (random_below(AI_PERCENT_ROLL) >= AI_PRIMARY_STRATEGY_PERCENT)
            goto first_strategy;
        situation_mask = AI_SITUATION_FLEEING;
        if (distance > AI_DISTANCE_FARTHER_THAN)
            situation_mask |= AI_SITUATION_TARGET_FAR;
        else if (distance < AI_DISTANCE_ADJACENT_BELOW)
            situation_mask |= AI_SITUATION_TARGET_ADJACENT;
        else
            situation_mask |= AI_SITUATION_TARGET_MIDDLE_DISTANCE;

        candidate_count = collect_filter_nodes(actor, situation_mask);
        attempts = 0;
second_retry:
        if (candidate_count == 0)
            goto no_candidates;
        candidate_slot = random_below(candidate_count) - 1;
        if (ai_filter_results[candidate_slot].used != 0)
            goto second_retry;
        action = ai_filter_results[candidate_slot].action;
        if (action->handler != 0)
            acted = ai_handlers[action->handler](actor, action);
        else
            write_message_line(second_missing_action_message);
        if (acted != 0 || candidate_count == 1)
            goto cleanup;
        ai_filter_results[candidate_slot].used = 1;
        ++attempts;
        if (attempts == candidate_count)
            goto cleanup;
        goto second_retry;
    }
    goto cleanup;

no_target:
    if (value_band_index == AI_FIRST_FLEEING_BAND ||
        value_band_index == AI_SECOND_FLEEING_BAND) {
        situation_mask = AI_SITUATION_FLEEING;
        if (distance > AI_DISTANCE_FARTHER_THAN)
            situation_mask |= AI_SITUATION_TARGET_FAR;
        else if (distance < AI_DISTANCE_ADJACENT_BELOW)
            situation_mask |= AI_SITUATION_TARGET_ADJACENT;
        else
            situation_mask |= AI_SITUATION_TARGET_MIDDLE_DISTANCE;
    } else {
        situation_mask = QMAJIK_AI_IDLE_DECISION;
    }

    attempts = 0;
    candidate_count = collect_filter_nodes(actor, situation_mask);
third_retry:
    if (candidate_count == 0)
        goto no_candidates;
    candidate_slot = random_below(candidate_count) - 1;
    if (ai_filter_results[candidate_slot].used == 0)
        goto third_action;
    goto third_retry;

no_candidates:
    actor->stored_moves += pace_after_effects(actor);
    return 1;

third_action:
    action = ai_filter_results[candidate_slot].action;
    if (action->handler != 0)
        acted = ai_handlers[action->handler](actor, action);
    else
        write_message_line(third_missing_action_message);
    if (acted != 0 || candidate_count == 1)
        goto cleanup;
    ai_filter_results[candidate_slot].used = 1;
    ++attempts;
    if (attempts != candidate_count)
        goto third_retry;
    goto cleanup;

cleanup:
    if (acted != 0)
        return 1;
regenerate:
    update_actor_rest(actor);
    return 1;
}
/* ===== End inlined source: objai.c ===== */
#undef ai_handlers
#undef ai_feature_groups
#undef ai_grid

#define band_detail filter_band_detail
#define band_record filter_band_record
#define sequence_record filter_sequence_record
#define grouped_sequence_record filter_grouped_sequence_record
#define sequence_kind filter_sequence_kind
#define marked_node filter_marked_node
#define node_groups filter_node_groups
#define filter_node collected_filter_node
#define filter_record collected_filter_record
#define filter_result collected_filter_result
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_ACTOR_SYSTEM
#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: recutil.c ===== */
#include "qapi.h"
#include "actors.h"
#include "bestdata.h"
#include "rtypes.h"
/* Health banding, descriptor-table counts, and item-mark sweeps
   recovered from MAJIK.EXE. */

typedef qmajik_actor band_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Split the creature's maximum hit points into five equal bands and
   return which band (0 full .. 4 nearly dead) its current hits sit in. */
int value_band(band_record far *record)
{
    int step;
    int band;

    step = record->stats->maximum_hit_points / 5;
    for (band = 0; band < 5; ++band) {
        if (record->stats->hit_points <=
                record->stats->maximum_hit_points - step * band &&
            record->stats->maximum_hit_points - (band + 1) * step <=
                record->stats->hit_points)
            return band;
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Count the descriptor's enchantment ids (image 0xE259; the factory's
   count_paired_entries): a zero word ends each group, a second zero
   word is skipped. */
int count_value_pairs(struct sequence_record far *record)
{
    int far *list_cursor;
    int count;

    if (record->enchantments == 0)
        return 0;
    list_cursor = record->enchantments;
    count = 0;
    while (*list_cursor != 0) {
        ++list_cursor;
        ++count;
        if (*list_cursor == 0)
            ++list_cursor;
    }
    return count;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
struct sequence_kind property_table[1];
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Count the descriptor's property groups whose first property passes
   the rank gate (image 0xE2E3; the factory's count_groups_within_rank).
   Groups are zero-word separated runs of property ids. */
int count_rank_groups_within(struct grouped_sequence_record far *record,
                          int maximum_level)
{
    int far *list_cursor;
    struct sequence_kind far *kind;
    int count;

    if (record->properties == 0)
        return 0;
    list_cursor = record->properties;
    if (*list_cursor == 0)
        return 0;
    count = 0;
    while (*list_cursor != 0) {
        kind = (struct sequence_kind far *)property_table + *list_cursor;
        if (kind->rank > maximum_level)
            break;
        ++count;
        while (*list_cursor != 0)
            ++list_cursor;
        ++list_cursor;
    }
    return count;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Word offset of the wanted property group inside the descriptor's
   property list (image 0xE35D; the factory's position_of_group). */
int rank_group_offset(struct grouped_sequence_record far *record,
                          int wanted_group)
{
    int far *list_cursor;
    int offset;
    int group;

    if (record->properties != 0) {
        list_cursor = record->properties;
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
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Clear bit 0x4 of the flag word on every item the creature carries:
   the whole pack chain, then each of the sixteen slot chains. */
int clear_node_marks(qmajik_actor far *record)
{
    qmajik_item far *node;
    qmajik_item far * far *group;
    int index;

    for (node = record->inventory; node != 0; node = node->next)
        node->flags &= QMAJIK_CLEAR_WORD_BIT_2_MASK;
    if (record->equipment_slots != 0) {
        group = record->equipment_slots;
        for (index = 0; index < 16; ++index) {
            for (node = *group; node != 0; node = node->next)
                node->flags &= QMAJIK_CLEAR_WORD_BIT_2_MASK;
            ++group;
        }
    }
    return 0;
}
#endif

typedef qmajik_effect_owner filter_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#define collected_list (*(struct filter_result near (*)[21])((unsigned char near *)&bestiary_data + 13764))

/* Collect up to twenty eligible records (kind bit 0x8000 set) whose
   quality bits cover the requested mask, zero-terminating the table.
   The visit counter is kept but never read -- a recovered artifact. */
int collect_filter_nodes(filter_record far *record, unsigned mask)
{
    qmajik_effect_record far *node;
    int visited;
    int count;

    node = (qmajik_effect_record far *)record->effects;
    visited = 0;
    count = visited;
    while (node != 0 && count < 20) {
        if ((node->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
            (QMAJIK_EFFECT_UNSIGNED_STRENGTH(node) & mask) == mask) {
            collected_list[count].node = node;
            collected_list[count].mark = 0;
            ++count;
        }
        node = node->next;
        ++visited;
    }
    collected_list[count].node = 0;
    collected_list[count].mark = 0;
    return count;
}
#endif
#endif
/* ===== End inlined source: recutil.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef filter_result
#undef filter_record
#undef filter_node
#undef node_groups
#undef marked_node
#undef sequence_kind
#undef grouped_sequence_record
#undef sequence_record
#undef band_record
#undef band_detail

#define add_creature_definition_effect add_described_entry
/* ===== Begin inlined source: creafx.c ===== */
#include "qapi.h"
#include "actors.h"
#include "bestdata.h"
#include "itemfar.h"
/* Creature equipment and innate effects recovered from MAJIK.EXE. */

enum creature_extra_rule {
    CREATURE_SPECIAL_GRANT_OFFSET = 13464,
    CREATURE_SPECIAL_WEAPON_ROLL_FACES = 20,
    CREATURE_SPECIAL_WEAPON_ROLL_UNDER = 11,
    CREATURE_PREFERRED_CLASS_DIVISOR = 5,
    CREATURE_PREFERRED_CLASS_BASE = 1,
    CREATURE_PREFERRED_ITEM_CLASS = 2,
    CREATURE_COMMON_ITEM_CLASS = 5,
    CREATURE_SPECIAL_WEAPON_KIND = 8,
    CREATURE_GENERAL_WEAPON_ROLL_UNDER = 51,
    CREATURE_LIBRARY_LEVEL_DIVISOR = 3,
    CREATURE_LIBRARY_MINIMUM_LEVEL = 1
};

/* Thirty-three-byte item variant descriptor (catalog section 7); only
   the categories word at +0x1d is read here. */
/* Eleven-byte item kind entry (catalog section 7). */
#define creature_definition_groups (*(qmajik_actor_kind near (*)[1])((unsigned char near *)&bestiary_data + 12612))
#define item_class_groups ((qmajik_item_kind far * far *)((unsigned char far *)&item_definition_data + 16765))

/* Six bytes at bestiary_data+13464 - entry 1 of the seventh grant table - used
   as the effect template for trait-2 creatures ("crow feather" in the
   stand-alone fallback). */
#define special_definition \
    ((char near *)&bestiary_data + CREATURE_SPECIAL_GRANT_OFFSET)

/* Outfits a fresh creature from its template's traits.  Trait bit 2
   attaches the special grant above and, 11 times in 20, hands it a
   class-2 (or usually class-5) weapon-slot item.  Otherwise a coin flip
   arms it the same way, mirroring the item into the off-hand slot when
   its descriptor's category bit 0x800 says it fills both hands.  Item
   class 2 is picked over 5 with chance level/5+1 in 100.  Trait bits 8
   and 0x10 chain a generated party of kind 1 or 2 (level/3+1 strong)
   onto the creature. */
int initialize_creature_extras(qmajik_actor far *creature,
                               int level)
{
    qmajik_item far *item;
    qmajik_actor_template far *definition;
    qmajik_item_variant far *descriptor;

    definition = creature_definition_groups[creature->kind_index]
                     .variants;
    definition += creature->variant;

    if ((definition->traits & QMAJIK_ACTOR_TRAIT_SPECIAL_EQUIPMENT) != 0) {
        add_creature_definition_effect(creature, special_definition, level);
        if (random_below(CREATURE_SPECIAL_WEAPON_ROLL_FACES) <
            CREATURE_SPECIAL_WEAPON_ROLL_UNDER) {
            if (random_below(QMAJIK_PERCENT_SCALE) <
                level / CREATURE_PREFERRED_CLASS_DIVISOR +
                    CREATURE_PREFERRED_CLASS_BASE)
                item = manufacture_item(
                    CREATURE_PREFERRED_ITEM_CLASS,
                    CREATURE_SPECIAL_WEAPON_KIND, QMAJIK_RANDOM_CHOICE,
                    level, QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
            else
                item = manufacture_item(
                    CREATURE_COMMON_ITEM_CLASS, CREATURE_SPECIAL_WEAPON_KIND,
                    QMAJIK_RANDOM_CHOICE, level, QMAJIK_RANDOM_CHOICE,
                    QMAJIK_RANDOM_CHOICE);
            if (item == 0)
                return 0;
            creature->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = item;
            return 0;
        }
    }

    if (random_below(QMAJIK_PERCENT_SCALE) <
        CREATURE_GENERAL_WEAPON_ROLL_UNDER) {
        if (random_below(QMAJIK_PERCENT_SCALE) <
            level / CREATURE_PREFERRED_CLASS_DIVISOR +
                CREATURE_PREFERRED_CLASS_BASE)
            item = manufacture_item(
                CREATURE_PREFERRED_ITEM_CLASS, QMAJIK_RANDOM_CHOICE,
                QMAJIK_RANDOM_CHOICE, level, QMAJIK_RANDOM_CHOICE,
                QMAJIK_RANDOM_CHOICE);
        else
            item = manufacture_item(
                CREATURE_COMMON_ITEM_CLASS, QMAJIK_RANDOM_CHOICE,
                QMAJIK_RANDOM_CHOICE, level, QMAJIK_RANDOM_CHOICE,
                QMAJIK_RANDOM_CHOICE);
        if (item != 0) {
            descriptor = item_class_groups[item->item_class][item->kind]
                             .variants;
            descriptor = descriptor + item->variant;
            creature->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = item;
            if ((descriptor->categories & QMAJIK_CATEGORY_TWO_HANDED) != 0)
                creature->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = item;
        }
    }

    if ((definition->traits & QMAJIK_ACTOR_TRAIT_DIVINE_LIBRARY) != 0) {
        item = manufacture_spell_library(
            QMAJIK_SPELLBOOK_DIVINE,
            level / CREATURE_LIBRARY_LEVEL_DIVISOR +
                CREATURE_LIBRARY_MINIMUM_LEVEL);
        insert_inventory_chain(creature, item);
        creature->level = (unsigned char)level;
    }
    if ((definition->traits & QMAJIK_ACTOR_TRAIT_ARCANE_LIBRARY) != 0) {
        item = manufacture_spell_library(
            QMAJIK_SPELLBOOK_ARCANE,
            level / CREATURE_LIBRARY_LEVEL_DIVISOR +
                CREATURE_LIBRARY_MINIMUM_LEVEL);
        insert_inventory_chain(creature, item);
        creature->level = (unsigned char)level;
    }
    return 0;
}
/* ===== End inlined source: creafx.c ===== */
#undef add_creature_definition_effect

#define map_cell entity_map_cell
#define map_row entity_map_row
#define allocate_entity create_creature
/* ===== Begin inlined source: creatmap.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Map entity-chain creation recovered from MAJIK.EXE. */

enum chained_cell_entity_rule {
    CHAINED_CELL_ENTITY_KIND = 22,
    LEVEL_CELL_ENTITY_KIND = 0,
    LEVEL_CELL_ENTITY_VARIANT = 17,
    LEVEL_CELL_ENTITY_FORM = 0,
    ENTITY_TURN_DELAY = 10,
    FIRST_DUNGEON_LEVEL = 1,
    FIRST_DUNGEON_ENTITY_LEVEL = 10,
    DUNGEON_ENTITY_LEVEL_BONUS = 10
};

extern unsigned char floor_list_table;
/* The creature-list table at 0x40ACE (catalog section 9). */
#define middle_slots \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))

/* If the square holds no creature, makes the chained-cell creature kind
   (the umbrella unit binds allocate_entity to create_creature), starts it
   hunting, banks it until ten turns from now, and prepends its whole band to
   the creatures-alive chain before placing it on the square. */
int create_chained_cell_entity(int row, int column)
{
    qmajik_actor far *entity;
    qmajik_actor far *cursor;

    if (middle_slots[
            shared_game_state.grid[row][column].creature] == 0) {
        entity = allocate_entity(CHAINED_CELL_ENTITY_KIND,
                                 QMAJIK_RANDOM_CREATURE_CHOICE,
                                 QMAJIK_RANDOM_CHOICE,
                                 QMAJIK_RANDOM_CHOICE);
        if (entity != 0) {
            set_record_state(entity, QMAJIK_STATE_START_HUNTING);
            entity->stored_moves = shared_game_state.game_clock +
                                   ENTITY_TURN_DELAY;
            cursor = entity;
            while (cursor->next != 0)
                cursor = cursor->next;
            cursor->next = shared_game_state.creature_list;
            if (shared_game_state.creature_list != 0)
                cursor->next->previous = cursor;
            shared_game_state.creature_list = entity;
            place_cell_payload(row, column, entity);
        }
    }
    return 0;
}

/* Makes the special kind-zero, variant-seventeen creature (the one whose
   death clears the hero's corresponding mode bit in actdeath.c) at the
   dungeon level plus ten, capped at the factory maximum. It banks ten turns,
   places the creature on the
   square, and prepends it to the creatures-alive chain. */
int create_level_cell_entity(int row, int column)
{
    qmajik_actor far *entity;
    register int limit;

    limit = 0;
    if (shared_game_state.dungeon_level > FIRST_DUNGEON_LEVEL) {
        limit = shared_game_state.dungeon_level + DUNGEON_ENTITY_LEVEL_BONUS;
        limit = limit > QMAJIK_FACTORY_MAXIMUM_LEVEL
            ? QMAJIK_FACTORY_MAXIMUM_LEVEL : limit;
    } else {
        limit = FIRST_DUNGEON_ENTITY_LEVEL;
    }
    entity = allocate_entity(LEVEL_CELL_ENTITY_KIND,
                             LEVEL_CELL_ENTITY_VARIANT,
                             LEVEL_CELL_ENTITY_FORM, limit);
    if (entity != 0) {
        set_record_state(entity, QMAJIK_STATE_START_HUNTING);
        entity->stored_moves = shared_game_state.game_clock + ENTITY_TURN_DELAY;
        place_cell_payload(row, column, entity);
        entity->next = shared_game_state.creature_list;
        if (shared_game_state.creature_list != 0)
            entity->next->previous = entity;
        shared_game_state.creature_list = entity;
    }
    return 0;
}
/* ===== End inlined source: creatmap.c ===== */
#undef middle_slots
#undef entity_state
#undef allocate_entity
#undef map_row
#undef map_cell

#define actor_record focus_actor_record
/* ===== Begin inlined source: focusact.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Focused-actor random actions recovered from MAJIK.EXE. */

enum focus_action_rule {
    FOCUS_ACTION_ROLL_FACES = 20,
    RANDOM_FOCUS_SKIP_THRESHOLD = 4,
    RANDOM_FOCUS_RELEASE_THRESHOLD = 14,
    SOURCE_FOCUS_VARIANT_THRESHOLD = 11,
    SOURCE_FOCUS_RELEASE_THRESHOLD = 5,
    SOURCE_FOCUS_CREATURE_KIND = 3,
    SOURCE_FOCUS_SINGLE_COUNT = 1
};

/* Breeder-effect handler: after a one-in-five skip, the acting creature
   spawns one more of its own kind, variant, and level beside itself. A
   non-hero spawner usually sheds the effect, then pays its pace
   cost into its banked moves.  The first two arguments are ignored. */
int apply_random_focus_action(int dispatch_context, int dispatch_code,
                              void far *effect)
{
    if (random_below(FOCUS_ACTION_ROLL_FACES) <
        RANDOM_FOCUS_SKIP_THRESHOLD)
        return 0;

    populate_actors(shared_game_state.focus_actor->kind_index,
                    shared_game_state.focus_actor->variant,
                    shared_game_state.focus_actor->level,
                    SOURCE_FOCUS_SINGLE_COUNT,
                    shared_game_state.focus_actor->row,
                    shared_game_state.focus_actor->column);
    if (shared_game_state.focus_actor != shared_game_state.hero) {
        if (random_below(FOCUS_ACTION_ROLL_FACES) <
            RANDOM_FOCUS_RELEASE_THRESHOLD)
            detach_and_free_effect(shared_game_state.focus_actor, effect);
    }
    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}

/* Spawner-effect handler for kind 3: variant by coin flip, level from
   the effect's magnitude, count selected by the population factory,
   and position arguments passed through. A non-hero spawner sheds the
   effect 4 times in 20 and pays its pace cost. */
int apply_source_focus_action(qmajik_effect_record far *source,
                              int row, int column)
{
    register int mode;

    mode = random_below(FOCUS_ACTION_ROLL_FACES) <
        SOURCE_FOCUS_VARIANT_THRESHOLD ? 0 : 1;
    populate_actors(SOURCE_FOCUS_CREATURE_KIND, mode, source->magnitude,
                    QMAJIK_RANDOM_CHOICE, row, column);
    if (shared_game_state.focus_actor != shared_game_state.hero &&
        random_below(FOCUS_ACTION_ROLL_FACES) <
            SOURCE_FOCUS_RELEASE_THRESHOLD)
        detach_and_free_effect(shared_game_state.focus_actor, source);
    if (shared_game_state.focus_actor != shared_game_state.hero)
        shared_game_state.focus_actor->stored_moves +=
            pace_after_effects(shared_game_state.focus_actor);
    return 1;
}
/* ===== End inlined source: focusact.c ===== */
#undef focus_state
#undef actor_record

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_ACTOR_SYSTEM
#define create_spawn_actor create_creature
#define prepare_spawn_coordinates find_open_position
/* ===== Begin inlined source: spawnact.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "bestdata.h"
/* Actor population and placement recovered from MAJIK.EXE. */

enum actor_spawn_rule {
    ACTOR_SPAWN_TIMED_KIND = 7,
    ACTOR_SPAWN_RANDOM_CHOICE = -1,
    ACTOR_SPAWN_TIMED_LEVEL_ROLL = 10,
    ACTOR_SPAWN_TIMED_LEVEL_BASE = 20,
    ACTOR_SPAWN_POPULATION_LIMIT = 50,
    ACTOR_SPAWN_STRENGTH_DIVISOR = 6,
    ACTOR_SPAWN_EFFECT_ROLL_FACES = 100,
    ACTOR_SPAWN_EFFECT_ROLL_UNDER = 51,
    ACTOR_SPAWN_FIRST_TURN_DELAY = 2,
    ACTOR_SPAWN_OPTIONAL_EFFECT_INDEX = 149
};

#define ACTOR_SPAWN_OPTIONAL_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | ACTOR_SPAWN_OPTIONAL_EFFECT_INDEX)

extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define spawn_grid \
    (*(qmajik_index_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* The creature-list table pointer at 0x40ACE (floor_list_table + 4):
   one far pointer -- the creature standing there -- per slot.  The name
   is kept for the umbrella units that #undef it. */
#define spawn_terrain_definitions \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + QMAJIK_FAR_POINTER_BYTES))


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
static char timed_effect_failed[] = "nothing arrives, WHEW!";
static char timed_effect_appears[] = "you feel the air displace";

/* Delayed arrival: make a class-7 creature at level 20+d10; announce
   it when the hero has a path to the acting creature's square; find an
   open square near there, set the newcomer hunting, schedule its first
   act one move ahead of the clock (charging the summoner a move too,
   unless the summoner is the hero), place it, and link it into the
   creatures-alive chain. */
int spawn_timed_context_effect(qmajik_actor far *unused_actor,
                               qmajik_item far *unused_item)
{
    qmajik_actor far *record;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;

    record = create_creature(
        ACTOR_SPAWN_TIMED_KIND,
        ACTOR_SPAWN_RANDOM_CHOICE,
        ACTOR_SPAWN_RANDOM_CHOICE,
        random_below(ACTOR_SPAWN_TIMED_LEVEL_ROLL) +
            ACTOR_SPAWN_TIMED_LEVEL_BASE);
    if (record == 0) {
        strcpy(shared_message_buffer, timed_effect_failed);
        write_message_line(shared_message_buffer);
        goto finished;
    }

    if (can_see_coordinate(
            shared_game_state.hero,
            shared_game_state.focus_actor->row,
            shared_game_state.focus_actor->column) != 0)
        write_message_line(timed_effect_appears);

    row_pointer = &row;
    column_pointer = &column;
    *row_pointer = shared_game_state.focus_actor->row;
    *column_pointer = shared_game_state.focus_actor->column;
    find_open_position(row_pointer, column_pointer);

    set_record_state(record, QMAJIK_STATE_START_HUNTING);
    record->stored_moves =
        pace_after_effects(record) + shared_game_state.game_clock;
    if (shared_game_state.focus_actor != shared_game_state.hero)
        shared_game_state.focus_actor->stored_moves +=
            pace_after_effects(shared_game_state.focus_actor);

    place_cell_payload(*row_pointer, *column_pointer, record);
    record->next = shared_game_state.creature_list;
    if (shared_game_state.creature_list != 0)
        record->next->previous = record;
    shared_game_state.creature_list = record;

finished:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
/* Stock creatures of a kind: a negative request derives the count from
   strength/6 up to the fifty-creature cap and, when the hero is acting,
   picks a target square and fixes the hero's quarry on the creature
   standing there.  Each newcomer may lose a kind-0x8095 effect chain
   (even chance), starts hunting with the acting creature's quarry, is
   scheduled two turns ahead, placed on an open square near the target,
   and linked into the creatures-alive chain. */
int populate_actors(int kind, int variant, int strength, int requested,
                    int row_argument, int column_argument)
{
    int far *row_address;
    int far *column_address;
    int row;
    int column;
    qmajik_actor far *created;
    qmajik_actor far *scan;
    void far *related;
    register int count;
    register int index;

    count = requested;
    row_address = &row;
    column_address = &column;
    row = row_argument;
    column = column_argument;

    if (count < 0) {
        count = 0;
        scan = shared_game_state.creature_list;
        while (scan != 0) {
            count++;
            scan = scan->next;
        }
        count = ACTOR_SPAWN_POPULATION_LIMIT - count;
        count = strength / ACTOR_SPAWN_STRENGTH_DIVISOR < count
            ? strength / ACTOR_SPAWN_STRENGTH_DIVISOR : count;
        if (count <= 0)
            return 0;

        if (shared_game_state.focus_actor == shared_game_state.hero) {
            pick_map_target(shared_game_state.hero,
                                     row_address, column_address);
            if (spawn_terrain_definitions
                    [spawn_grid[*row_address]
                         [*column_address].creature] != 0) {
                shared_game_state.hero->quarry =
                    spawn_terrain_definitions
                        [spawn_grid[*row_address]
                             [*column_address].creature];
            }
            else {
                write_message_line(missing_spawn_terrain_message);
                return 0;
            }
        }
    }
    else {
        row = row_argument;
        column = column_argument;
    }

    index = 0;
    while (index < count) {
        created = create_spawn_actor(
            kind, variant, ACTOR_SPAWN_RANDOM_CHOICE, strength);
        if (created != 0) {
            if (random_below(ACTOR_SPAWN_EFFECT_ROLL_FACES) <
                    ACTOR_SPAWN_EFFECT_ROLL_UNDER) {
                if ((related = find_record_by_kind(
                         created->effects,
                         ACTOR_SPAWN_OPTIONAL_EFFECT)) != 0)
                    detach_and_free_effect(created, related);
            }
            play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
            set_record_state(created, QMAJIK_STATE_START_HUNTING);
            created->stored_moves = shared_game_state.game_clock +
                ACTOR_SPAWN_FIRST_TURN_DELAY;
            created->quarry = shared_game_state.focus_actor->quarry;
            prepare_spawn_coordinates(row_address, column_address);
            created->next = shared_game_state.creature_list;
            if (shared_game_state.creature_list != 0)
                created->next->previous = created;
            shared_game_state.creature_list = created;
            place_cell_payload(*row_address, *column_address, created);
        }
        index++;
    }
    return 1;
}
#endif

#undef ACTOR_SPAWN_OPTIONAL_EFFECT
#undef spawn_grid
/* ===== End inlined source: spawnact.c ===== */
#undef spawn_terrain_definitions
#undef spawn_shared
#undef prepare_spawn_coordinates
#undef create_spawn_actor
#undef QMAJIK_SEGMENT

#define actor_record update_actor_record
#define apply_update_values populate_actors
/* ===== Begin inlined source: focusup.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Focused-actor update recovered from MAJIK.EXE. */

enum focused_actor_update_rule {
    QMAJIK_FOCUSED_ACTOR_KIND = 2,
    QMAJIK_FOCUSED_ACTOR_RELEASE_FACES = 20,
    QMAJIK_FOCUSED_ACTOR_RELEASE_BELOW = 5
};
/* Respawn-effect handler: stocks kind-2 creatures at the effect's
   magnitude level, count taken from the population census.  A non-hero
   bearer pays its pace cost into its banked moves and sheds the effect
   4 times in 20. */
int update_focused_actor(qmajik_effect_record far *record,
                         int row, int column)
{
    apply_update_values(QMAJIK_FOCUSED_ACTOR_KIND, QMAJIK_RANDOM_CHOICE,
                        record->magnitude, QMAJIK_RANDOM_CHOICE,
                        row, column);
    if (shared_game_state.focus_actor != shared_game_state.hero) {
        shared_game_state.focus_actor->stored_moves +=
            pace_after_effects(shared_game_state.focus_actor);
        if (random_below(QMAJIK_FOCUSED_ACTOR_RELEASE_FACES) <
                QMAJIK_FOCUSED_ACTOR_RELEASE_BELOW)
            detach_and_free_effect(shared_game_state.focus_actor, record);
    }
    return 1;
}
/* ===== End inlined source: focusup.c ===== */
#undef shared_actor_state
#undef apply_update_values
#undef actor_record
/* ===== End inlined source: actorall.c ===== */

#define related_owner applied_related_owner
#define find_related_record find_applied_related_record
/* ===== Begin inlined source: effsweep.c ===== */
#include "qapi.h"
#include "actors.h"
#include "bestdata.h"
/* Related-record selection and application recovered from MAJIK.EXE. */


/* The eleven effect kinds stripped by the sweep below. */
#define related_kinds (*(int near (*)[11])((unsigned char near *)&bestiary_data + 13742))

/* Strip each of the eleven listed effect kinds from the creature's
   effect chain. */
int apply_all_related_records(qmajik_actor far *owner)
{
    register int index;
    void far *related;

    for (index = 0; index < 11; ++index) {
        if ((related = find_record_by_kind(
                owner->effects, related_kinds[index])) != 0)
            detach_and_free_effect(owner, related);
    }
    return 0;
}
/* ===== End inlined source: effsweep.c ===== */
#undef find_related_record
#undef related_owner
#endif
