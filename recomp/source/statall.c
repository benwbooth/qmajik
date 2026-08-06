#define QMAJIK_TURBO_CALL_HEADER "stacall.h"
#include "qapi.h"
#include "qconst.h"
/* Original actor-status and map-effect translation unit. */

/* ===== Begin inlined source: statdata.c ===== */
#include "statdata.h"

/* Unreferenced "ing!" tail the original data segment carries just ahead
   of the message buffer; kept to preserve the data layout. */
static char preceding_text_tail[6] = "ing!";
char shared_message_buffer[80] = {0};

struct stat_data_layout stat_data = {
    "the monster cringes in pain!",
    "you feel better",
    "it feels better",
    "you are blessed",
    "the ",
    " is blessed",
    "you are stiffening",
    " is stiffening",
    "you are slower",
    "you are weaker",
    "you are less agile",
    "you are faster",
    "you are stronger",
    "you are nimbler",
    "you are cursed",
    " is cursed",
    "you are still paralyzed",
    "it is still paralyzed",
    "you resist paralyzation!",
    "it resists paralyzation!",
    "you ignore it",
    " ignores the annoying sound",
    " shudders and continues on",
    "you resist the spell",
    " resists the spell",
    "you are still %s",
    "a command is spoken: DIE!",
    "a command is spoken: GIVE UP!",
    "a command is spoken: HALT!",
    "the spellcast is interrupted",
    "you feel %s",
    "the %s feels %s",
    "you are more in control of your feet",
    " has regained control over it's feet",
    "you are still running away",
    "you are running away",
    " runs away",
    "it has no effect",
    "it turns and runs!",
    "you are still charmed",
    "WHA' HUH?",
    "you see a dark cloud dissipate",
    "no spirit is found",
    "the %s ",
    "regenerates!",
    "you regenerate",
    "you are splashed!",
    " is splashed",
    "fortunately you can breathe water!",
    "the fire is extinguished",
    "You detect the %s %s",
    "you are sensitive to %s",
    "you see the light %s",
    "the light from the",
    "the darkness from the",
    " goes out!",
    "you are silenced!",
    "the spellcast is muffled!",
    "you feel protected",
    "you are protected",
    " is protected",
    "it is less poisoned",
    "it is less spoiled",
    "item is now pure",
    "sd1",
    "you ate the spoiled food!",
    "it ate the spoiled food!",
    "it is poisoned",
    "ap1",
    "you are poisoned",
    "you resist the poison",
    "it resists the poison",
    "you are cured!",
    "it is cured",
    "the poison is reduced",
    "you are still poisoned!",
    "you die due to poison",
    "it dies due to poison",
    "item is now poisoned, spoiled, and unholy ",
    "you are not afraid",
    "you are less afraid",
    "you are",
    "it is",
    " really scared, but resist running",
    " more afraid",
    "you feel courageous"
};
/* ===== End inlined source: statdata.c ===== */


#define actor_record resist_actor_record
#define effect_record resist_effect_record
#define status_record resist_status_record
/* ===== Begin inlined source: resist.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Accumulated effect-resistance check recovered from MAJIK.EXE. */


/* Roll d100 against the actor's spell resistance: the sum of every
   effect tagged 0x412 (protection) or 0x40e, plus its 0x41b effect
   total scaled by the fourth base stat.  find_record_by_tag searches
   the tag word at +0x0e.  Returns nonzero when the actor resists. */
int effect_resistance_succeeds(qmajik_actor far *actor)
{
    qmajik_effect_record far *effect;
    register int resistance;

    resistance = 0;
    effect = actor->effects;
    while (effect != 0) {
        effect = find_record_by_tag(effect, QMAJIK_TAG_EFFECT_PROTECTION);
        if (effect != 0)
            resistance += effect->magnitude;
        if (effect != 0)
            effect = effect->next;
    }

    effect = actor->effects;
    while (effect != 0) {
        effect = find_record_by_tag(effect, QMAJIK_TAG_TOUCH_RESISTANCE);
        if (effect != 0)
            resistance += effect->magnitude;
        if (effect != 0)
            effect = effect->next;
    }

    return random_below(QMAJIK_PERCENT_ROLL_FACES) <
           total_actor_effect(actor, QMAJIK_EFFECT_RESISTANCE_STAT,
                           actor->stats->base_stats[
                               QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) +
               resistance;
}
/* ===== End inlined source: resist.c ===== */
#undef status_record
#undef effect_record
#undef actor_record

#define allocated_words effect_allocated_words
#define guarded_record word_guarded_record
#define positioned_record word_positioned_record
#define target_detail word_target_detail
#define targeted_record word_targeted_record
#define value_record word_value_record
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: recops.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Effect-handler wrappers around record creation and dispatch
   recovered from MAJIK.EXE. */

typedef qmajik_actor positioned_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Compute the compass direction from one record's square to another's;
   the result is discarded here. */
QMAJIK_RECORD_DELTA_RETURN apply_record_delta(
    positioned_record far *from, positioned_record far *to)
{
    QMAJIK_RETURN_RECORD_DELTA(direction_from_delta(
        (unsigned)to->row - (unsigned)from->row,
        (unsigned)to->column - (unsigned)from->column));
}
#endif

/* A twenty-byte pool record seen as its ten words (catalog 1): word 4
   is the kind, 5 the handler, 7 the tag, 8 the strength, 9 the
   magnitude; words 0..3 are the two chain links. */
struct allocated_words {
    int words[10];
};


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Allocate a pool record and fill its header (image 0x21C29; catalog
   MAKE_RECORD), clearing both chain links. */
void far *make_record(kind, strength, magnitude, tag, handler)
int kind;
int strength;
int magnitude;
int tag;
int handler;
{
    struct allocated_words far *record;

    record = allocate_pool_record();
    record->words[4] = kind;
    record->words[8] = strength;
    record->words[9] = magnitude;
    record->words[7] = tag;
    record->words[5] = handler;
    record->words[1] = 0;
    record->words[0] = 0;
    record->words[3] = 0;
    record->words[2] = 0;
    return record;
}
#endif
#endif

typedef qmajik_actor targeted_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_PARLEY
/* A creature's stealth (image 0x34F95; catalog STEALTH): the stealth
   trait byte plus the total of its kind-0x410 effects. */
int effective_seeing(targeted_record far *record)
{
    register int effective_concealment;

    effective_concealment = record->stats->stealth;
    effective_concealment = total_actor_effect(
        record, QMAJIK_TAG_SEEING, effective_concealment);
    return effective_concealment;
}
#endif

/* Contextual name for the canonical value-carrying effect. */
typedef qmajik_effect_record value_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Attach an item-use action effect carrying the
   source record's magnitude. */
int create_record_effect(void far *owner,
                         value_record far *record)
{
    attach_item_effect(
        owner, QMAJIK_EFFECT_ITEM_USE_ACTION, 0, record->magnitude,
        QMAJIK_TAG_ITEM_USE, QMAJIK_HANDLER_ITEM_USE_ACTION);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Definition-handler wrapper: dispatch the item action for the acting
   creature (DGROUP+0x135, 0x406A5); the target words pushed by the
   dispatch are unread, the item pointer words are forwarded. */
int dispatch_acting_item_success(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS

/* Same success-reporting dispatch, emitted in the item-effect segment. */
int dispatch_acting_item_success_alt(void far *unused_target,
                                     qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define acting_creature \
    (*(void far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
/* The zero-returning sibling of the wrappers above. */
int dispatch_acting_item_failure(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(acting_creature, item);
    return 0;
}
#undef acting_creature
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
enum guarded_effect_rule {
    GUARDED_EFFECT_MASTER_INDEX = 20
};

/* Unless the creature is gone, attach master variant 20 with the
   pre-action tag and guarded-effect handler, carrying the source record's
   magnitude. */
int apply_guarded_effect(qmajik_actor far *record,
                         value_record far *source_effect)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    prepend_effect_record(
        record, QMAJIK_MASTER_VARIANT_KIND(GUARDED_EFFECT_MASTER_INDEX), 0,
        source_effect->magnitude, QMAJIK_TAG_PRE_ACTION_PHASE,
        QMAJIK_HANDLER_GUARDED_EFFECT);
    return 0;
}
#endif
/* ===== End inlined source: recops.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef value_record
#undef targeted_record
#undef target_detail
#undef positioned_record
#undef guarded_record
#undef allocated_words

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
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
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

/* ===== Begin inlined source: effins.c ===== */
#include "qapi.h"
#include "records.h"
/* Prepend one effect to a record's doubly-linked effect chain. */

typedef qmajik_link_node inserted_effect;

typedef qmajik_effect_owner effect_chain_owner;

/* Prepend the node onto the owner's chain at +0x08, fixing the old
   head's back link. */
int prepend_effect_node(effect_chain_owner far *owner,
                        inserted_effect far *effect)
{
    effect->next = (inserted_effect far *)owner->effects;
    effect->previous = 0;
    if (owner->effects != 0)
        effect->next->previous = effect;
    owner->effects = (qmajik_effect_record far *)effect;
    return 0;
}
/* ===== End inlined source: effins.c ===== */
/* ===== Begin inlined source: linkins.c ===== */
#include "qapi.h"
#include "records.h"
/* Node insertion object split from the recovered list-helper catch-all. */

/* Splice the record into the chain immediately after `position`. */
int insert_node_after(qmajik_link_node far *position, qmajik_link_node far *record)
{
    record->previous = position;
    record->next = position->next;
    if (record->next != 0)
        record->next->previous = record;
    position->next = record;
    return 0;
}
/* ===== End inlined source: linkins.c ===== */
/* ===== Begin inlined source: blink.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Three-cycle map-cell blink recovered from MAJIK.EXE. */

extern unsigned char video_class;
/* Display-constants words around the public video_class: square pixel
   width at +26, text draw mode at +40, square pixel height at +50 (the
   same offsets redraw.c and relocate.c use). */
#define blink_cell_width \
    (*(unsigned int far *)(&video_class + 26U))
#define blink_draw_mode \
    (*(int far *)(&video_class + 40U))
#define blink_cell_height \
    (*(unsigned int far *)(&video_class + 50U))

/* Flash `character` over the map square three times when the hero can see
   it and it is inside the view, repainting the saved square image and the
   real glyph between flashes; the empty 16000-count loops pace the blink. */
int blink_map_position(unsigned char character, register int row,
                       register int column)
{
    int cycle;
    int delay;

    if (can_see_coordinate(shared_game_state.hero,
                                  row, column) != 0 &&
        position_is_in_view(row, column) == 1) {
        for (cycle = 0; cycle < 3; ++cycle) {
            putimage(
                (row - shared_game_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_game_state.view_left + 1) *
                    blink_cell_height,
                shared_game_state.view_wipe_image, 0);
            moveto(
                (row - shared_game_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_game_state.view_left + 1) *
                    blink_cell_height);
            shared_game_state.glyph_echo.bytes[0] = character;
            draw_game_text(blink_draw_mode,
                                 shared_game_state.glyph_echo.bytes);
            for (delay = 1; delay <= 16000; ++delay) {
            }

            putimage(
                (row - shared_game_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_game_state.view_left + 1) *
                    blink_cell_height,
                shared_game_state.view_wipe_image, 0);
            moveto(
                (row - shared_game_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_game_state.view_left + 1) *
                    blink_cell_height);
            if ((shared_game_state.glyph_echo.bytes[0] =
                     shared_game_state.screen_cells[row][column].glyph) != ' ')
                draw_game_text(0,
                                     shared_game_state.glyph_echo.bytes);
            for (delay = 1; delay <= 16000; ++delay) {
            }
        }
    }
    return 0;
}
/* ===== End inlined source: blink.c ===== */

#define actor_record healing_actor_record
#define effect_record healing_effect_record
#define status_record healing_status_record
#define shared_actor_state_record healing_shared_actor_state_record
/* ===== Begin inlined source: healhurt.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Actor healing or pain effect recovered from MAJIK.EXE. */

enum healing_or_pain_rule {
    HEALING_PAIN_KIND_THREE = 3,
    HEALING_PAIN_KIND_FIVE = 5,
    HEALING_PAIN_KIND_SIX = 6,
    HEALING_PAIN_KIND_NINE = 9,
    HEALING_PAIN_DICE_COUNT = 1,
    HEALING_PAIN_AMOUNT_DIVISOR = 6,
    HEALING_PAIN_DICE_BASE = 6,
    HEALING_RECOVERY_DIVISOR = 30
};


/* Healing harms creature kinds 3, 5, 6, and 9 (a d(amount/6+1)+6 roll of
   damage, dying below zero); everyone else regains max*amount/30 hit
   points, capped at maximum, and the hero's panel line is redrawn. */
int apply_healing_or_pain(qmajik_actor far *actor,
                          qmajik_effect_record far *effect)
{
    if (actor->kind_index == HEALING_PAIN_KIND_THREE ||
        actor->kind_index == HEALING_PAIN_KIND_FIVE ||
        actor->kind_index == HEALING_PAIN_KIND_SIX ||
        actor->kind_index == HEALING_PAIN_KIND_NINE) {
        write_message_line(pain_message);
        actor->stats->hit_points -= roll_dice_total(
            HEALING_PAIN_DICE_COUNT,
            effect->magnitude / HEALING_PAIN_AMOUNT_DIVISOR + 1,
            HEALING_PAIN_DICE_BASE);
        if (actor->stats->hit_points < 0)
            destroy_actor(actor);
    } else {
        actor->stats->hit_points += actor->stats->maximum_hit_points *
            effect->magnitude / HEALING_RECOVERY_DIVISOR;
        actor->stats->hit_points =
            actor->stats->hit_points > actor->stats->maximum_hit_points
                ? actor->stats->maximum_hit_points
                : actor->stats->hit_points;
        if (shared_game_state.hero == actor) {
            write_message_line(player_better_message);
            draw_hit_points(actor);
        } else {
            write_message_line(monster_better_message);
        }
    }
    return 1;
}
/* ===== End inlined source: healhurt.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef status_record
#undef effect_record
#undef actor_record

#define amount_record scaled_amount_record
#define shared_actor_state_record scaled_shared_actor_state_record
/* ===== Begin inlined source: lightdrp.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Paired scaled light-drop wrappers recovered from MAJIK.EXE. */

/* Contextual name for the canonical light effect. */
typedef qmajik_effect_record light_amount_record;

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
#define shared_actor_state \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)

/* Drop a factory-made light-bearing object (class 9, kind 2) on the
   square and run the light applier over it; when the acting record is
   not the hero the amount is applied tenfold (scaled up, then back
   down).  The original carries two byte-identical copies of this
   routine. */
int apply_scaled_effect_one(light_amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = manufacture_item(9, 2, 0, 1, -1, -1);
    place_on_map(row, column, record);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->magnitude *= 10;
    apply_light(record, source);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->magnitude /= 10;
    return 1;
}

/* Byte-identical twin of apply_scaled_effect_one. */
int apply_scaled_effect_two(light_amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = manufacture_item(9, 2, 0, 1, -1, -1);
    place_on_map(row, column, record);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->magnitude *= 10;
    apply_light(record, source);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->magnitude /= 10;
    return 1;
}
/* ===== End inlined source: lightdrp.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef amount_record

#define create_blessing_effect make_record
#define link_blessing_effects insert_node_after
#define blink_blessing_position blink_map_position
/* ===== Begin inlined source: blessing.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Timed creature blessing construction recovered from MAJIK.EXE. */



/* Attach the blessing's to-hit bonus, full-strength secondary bonus, and
   timed marker; schedule expiry, blink '+' over the creature, and report
   who was blessed. */
int apply_blessing(qmajik_actor far *recipient,
                   qmajik_effect_record far *source_effect)
{
    qmajik_effect_record far *secondary_bonus;
    qmajik_effect_record far *to_hit_bonus;
    qmajik_effect_record far *expiry_marker;

    to_hit_bonus = prepend_effect_record(
        recipient, QMAJIK_EFFECT_ACTOR_BLESSING, 0,
        source_effect->magnitude / QMAJIK_BLESSING_AMOUNT_DIVISOR +
            QMAJIK_BLESSING_BASE_BONUS,
        QMAJIK_TAG_TO_HIT_BONUS, QMAJIK_HANDLER_NONE);
    to_hit_bonus->flags = QMAJIK_RECORD_RUN_CONTINUES;
    create_event_record(0, recipient, (void far *)0, to_hit_bonus,
                       source_effect->magnitude *
                           QMAJIK_BLESSING_TURNS_PER_AMOUNT +
                           QMAJIK_BLESSING_BASE_TURNS,
                       QMAJIK_HANDLER_TOUCH_EXPIRY, 0);

    secondary_bonus = create_blessing_effect(
        QMAJIK_EFFECT_ACTOR_BLESSING, 0, source_effect->magnitude,
        QMAJIK_TAG_TOUCH_SECONDARY, QMAJIK_HANDLER_NONE);
    secondary_bonus->flags = QMAJIK_RECORD_RUN_CONTINUES;
    link_blessing_effects(to_hit_bonus, secondary_bonus);

    expiry_marker = create_blessing_effect(
        QMAJIK_EFFECT_TIMED_HERO_MARKER, 0,
        QMAJIK_BLESSING_MARKER_MAGNITUDE,
        QMAJIK_TAG_NONE, QMAJIK_HANDLER_NONE);
    link_blessing_effects(secondary_bonus, expiry_marker);
    blink_blessing_position(QMAJIK_PLUS_GLYPH,
                            recipient->row, recipient->column);

    if (shared_game_state.hero == recipient) {
        write_message_line(blessing_player_message);
    } else {
        strcpy(blessing_message_buffer, blessing_actor_prefix);
        strcat(blessing_message_buffer,
               describe_related_owner(recipient));
        strcat(blessing_message_buffer, blessing_actor_suffix);
        write_message_line(blessing_message_buffer);
    }
    return 1;
}
/* ===== End inlined source: blessing.c ===== */
#undef blink_blessing_position
#undef link_blessing_effects
#undef create_blessing_effect
/* ===== Begin inlined source: intox.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Randomized intoxication/status changes recovered from MAJIK.EXE. */

typedef qmajik_actor intoxication_actor;



/* With 11-in-20 odds the actor stiffens (reported when visible); then
   three further 11-in-20 rolls each degrade one trait - pace up (slower),
   strength down (weaker), agility down (less agile) - and the hero's
   derived stats are recomputed. */
int apply_random_intoxication(intoxication_actor far *actor)
{
    if (random_below(20) < 11) {
        if (shared_game_state.hero == actor) {
            write_message_line(intoxication_first_message);
        } else if (can_see_coordinate(
                       shared_game_state.hero,
                       actor->row, actor->column) != 0) {
            strcpy(intoxication_message_buffer,
                                intoxication_prefix);
            strcat(intoxication_message_buffer,
                                 describe_related_owner(actor));
            strcat(intoxication_message_buffer,
                                 intoxication_seen_suffix);
            write_message_line(intoxication_message_buffer);
        }

        if (random_below(20) < 11) {
            if (shared_game_state.hero == actor)
                write_message_line(intoxication_second_message);
            ++actor->stats->pace;
        }
        if (random_below(20) < 11) {
            if (shared_game_state.hero == actor)
                write_message_line(intoxication_third_message);
            --actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX];
        }
        if (random_below(20) < 11) {
            if (shared_game_state.hero == actor)
                write_message_line(intoxication_fourth_message);
            --actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX];
        }

        if (shared_game_state.hero == actor)
            refresh_creature_panel(actor);
    }
    return 0;
}
/* ===== End inlined source: intox.c ===== */

#define actor_record restore_actor_record
#define shared_actor_state_record restore_shared_actor_state_record
#define source_effect restore_source_effect
/* ===== Begin inlined source: restore.c ===== */
#include "qapi.h"
#include "records.h"
#include "gstate.h"
#include "statdata.h"
/* Three-stage actor stat restoration recovered from MAJIK.EXE. */

enum restoration_rule {
    RESTORATION_BASE_POINTS = 1
};



/* Spend amount/10 + 1 points of restoration: first strip any stat-drain
   effect, then lower the pace byte toward the working pace (faster),
   raise base strength toward its working copy (stronger), and raise base
   agility toward its working copy (nimbler), telling the hero each step. */
int restore_actor_resources(qmajik_actor far *actor,
                            qmajik_pool_record far *source)
{
    void far *effect;
    register int remaining;

    if ((effect = find_record_by_kind(actor->effects,
                                      QMAJIK_EFFECT_STAT_DRAIN)) != 0)
        detach_and_free_effect(actor, effect);

    remaining = source->magnitude / QMAJIK_DRAIN_MAGNITUDE_DIVISOR +
                RESTORATION_BASE_POINTS;
    while (remaining != 0 &&
           actor->stats->pace > actor->stats->working_pace) {
        actor->stats->pace--;
        remaining--;
        if (shared_game_state.hero == actor)
            write_message_line(restore_first_message);
    }

    while (remaining != 0 &&
           actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX] <
               actor->stats->working_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]) {
        actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]++;
        remaining--;
        if (shared_game_state.hero == actor)
            write_message_line(restore_second_message);
    }

    while (remaining != 0 &&
           actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX] <
               actor->stats->working_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]) {
        actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]++;
        remaining--;
        if (shared_game_state.hero == actor)
            write_message_line(restore_third_message);
    }
    return 0;
}
/* ===== End inlined source: restore.c ===== */
#undef source_effect
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_record

#define create_curseapp_record make_record
#define link_curseapp_records insert_node_after
#define mark_curseapp_position blink_map_position
/* ===== Begin inlined source: curseapp.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Actor curse-effect application recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3); only the square
   it stands on is read here. */
typedef qmajik_actor curseapp_actor;

/* Effect record whose magnitude carries the curse strength. */


/* Curse the actor: attach a kind-0x80 effect chain to it - a to-hit
   penalty (tag 0x408, -(amount/5 + 1)), a second -amount piece on tag
   0x40b, and a timed hero marker (kind 0x49) - schedule its expiry
   (amount*20 + 30 turns, event kind 0x8e), blink 'p' over its square,
   and report who was cursed. */
int apply_actor_curse(curseapp_actor far *actor,
                      qmajik_effect_record far *source)
{
    qmajik_effect_record far *secondary_penalty;
    qmajik_effect_record far *primary_penalty;
    qmajik_effect_record far *timed_marker;

    primary_penalty = prepend_effect_record(
        actor, QMAJIK_EFFECT_ACTOR_CURSE, 0,
        (source->magnitude / QMAJIK_CURSE_AMOUNT_DIVISOR +
         QMAJIK_CURSE_BASE_PENALTY) * -1,
        QMAJIK_TAG_TO_HIT_BONUS, QMAJIK_HANDLER_NONE);
    primary_penalty->flags = QMAJIK_RECORD_RUN_CONTINUES;
    create_event_record(0, actor, (void far *)0, primary_penalty,
                      source->magnitude * QMAJIK_CURSE_TURNS_PER_AMOUNT +
                          QMAJIK_CURSE_BASE_TURNS,
                      QMAJIK_HANDLER_TOUCH_EXPIRY, 0);

    secondary_penalty = create_curseapp_record(
        QMAJIK_EFFECT_ACTOR_CURSE, 0, source->magnitude * -1,
        QMAJIK_TAG_TOUCH_SECONDARY, QMAJIK_HANDLER_NONE);
    secondary_penalty->flags = QMAJIK_RECORD_RUN_CONTINUES;
    link_curseapp_records(primary_penalty, secondary_penalty);
    timed_marker = create_curseapp_record(
        QMAJIK_EFFECT_TIMED_HERO_MARKER, 0,
        QMAJIK_CURSE_MARKER_MAGNITUDE,
        QMAJIK_TAG_NONE, QMAJIK_HANDLER_NONE);
    link_curseapp_records(secondary_penalty, timed_marker);
    mark_curseapp_position(QMAJIK_CURSE_GLYPH,
                           actor->row, actor->column);

    if (shared_game_state.hero == actor) {
        write_message_line(curseapp_player_message);
    } else {
        strcpy(curseapp_message_buffer, curseapp_prefix);
        strcat(curseapp_message_buffer,
                                describe_related_owner(actor));
        strcat(curseapp_message_buffer, curseapp_suffix);
        write_message_line(curseapp_message_buffer);
    }
    return 1;
}
/* ===== End inlined source: curseapp.c ===== */
#undef mark_curseapp_position
#undef link_curseapp_records
#undef create_curseapp_record
/* ===== Begin inlined source: paralyze.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Continuing paralyzation update recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3). */
typedef qmajik_actor paralyzed_actor;

/* Contextual name for the canonical paralyzation effect. */
typedef qmajik_effect_record paralyzation_source;



/* One held turn: report the paralysis (or, for a visible monster, six
   times in twenty), let an actor carrying the recovery effect shake it off
   six times in ten, charge the held actor a move's worth of turn credit,
   and keep a paralyzed hero's view scrolled and refreshed. */
int update_paralyzed_actor(paralyzed_actor far *actor,
                           paralyzation_source far *source)
{
    set_record_state(actor, 1);
    if (shared_game_state.hero == actor) {
        write_message_line(paralyzation_player_message);
    } else if (find_visible_actor(
                   shared_game_state.hero->row,
                   shared_game_state.hero->column,
                   actor->row, actor->column) != 0L &&
               random_below(20) < 6) {
        write_message_line(paralyzation_actor_message);
    }

    if (find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_PARALYSIS_RECOVERY) != 0 &&
        random_below(10) < 6) {
        if (shared_game_state.hero == actor) {
            write_message_line(paralyzation_resist_player);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       actor->row, actor->column) != 0L) {
            write_message_line(paralyzation_resist_actor);
        }
        detach_and_free_effect(actor, source);
    }

    actor->stored_moves += pace_after_effects(actor);
    if (shared_game_state.hero == actor) {
        if (record_is_in_view(shared_game_state.hero) ==
            0) {
            adjust_scrolling_view(actor->row, actor->column,
                                    source->magnitude, 4,
                                    actor->glyph);
        }
        refresh_actor_view_edges(shared_game_state.hero);
    }
    return 1;
}
/* ===== End inlined source: paralyze.c ===== */
#define actor_resists_effect effect_resistance_succeeds
/* ===== Begin inlined source: resmsg.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Actor resistance and audible-effect feedback recovered from MAJIK.EXE. */

typedef qmajik_actor resistance_actor;



/* Deliver an audible effect's message and decide whether it is shrugged
   off: a 0x41b effect total past 13 ignores it outright; creature kind 3
   shudders and continues; an actor past level 6 may pass the full resist
   roll.  Returns 1 when the effect was resisted. */
int handle_resistance_message(resistance_actor far *actor,
                              char far *effect_message)
{
    if (total_actor_effect(
            actor, QMAJIK_TAG_INTELLIGENCE,
            actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) > 13) {
        if (shared_game_state.hero == actor) {
            write_message_line(effect_message);
            write_message_line(resistance_ignore_self);
        } else {
            strcpy(resistance_message_buffer,
                                     resistance_prefix);
            strcat(resistance_message_buffer,
                                      describe_related_owner(actor));
            strcat(resistance_message_buffer,
                                      resistance_ignore_actor);
            write_message_line(resistance_message_buffer);
        }
        return 1;
    }

    write_message_line(effect_message);
    if (actor->kind_index == 3) {
        strcpy(resistance_message_buffer,
                                 resistance_prefix);
        strcat(resistance_message_buffer,
                                  describe_related_owner(actor));
        strcat(resistance_message_buffer,
                                  resistance_shudder_actor);
        write_message_line(resistance_message_buffer);
        return 1;
    }

    if (actor->level > 6) {
        if (actor_resists_effect(actor) != 0) {
            if (shared_game_state.hero == actor) {
                write_message_line(resistance_spell_self);
            } else {
                strcpy(resistance_message_buffer,
                                         resistance_prefix);
                strcat(resistance_message_buffer,
                                          describe_related_owner(actor));
                strcat(resistance_message_buffer,
                                          resistance_spell_actor);
                write_message_line(resistance_message_buffer);
            }
            return 1;
        }
    }
    return 0;
}
/* ===== End inlined source: resmsg.c ===== */
#undef actor_resists_effect

#define actor_record flinch_actor_record
#define effect_record flinch_effect_record
#define shared_actor_state_record flinch_shared_actor_state_record
/* ===== Begin inlined source: flinch.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
#include "effects.h"
#include "statdata.h"
/* Focused-actor lingering-status message recovered from MAJIK.EXE. */

enum lingering_status_rule {
    LINGERING_STATUS_ROLL_FACES = 10,
    LINGERING_STATUS_MESSAGE_THRESHOLD = 6
};
extern unsigned char master_variant_table[];


/* When the lingering effect belongs to the hero, say "you are still <x>"
   six times in ten, taking the status name from the 33-byte master
   variant table (+0x1b, the expiry text slot), then charge the rest. */
int report_lingering_status(qmajik_actor far *actor,
                            qmajik_effect_record far *effect)
{
    if (shared_game_state.hero == actor) {
        if (random_below(LINGERING_STATUS_ROLL_FACES) <
            LINGERING_STATUS_MESSAGE_THRESHOLD) {
            sprintf(
                lingering_status_message_buffer, lingering_status_format,
                *(char far * far *)(
                    master_variant_table +
                    (effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK) *
                        QMAJIK_ACTION_DEFINITION_BYTES +
                    QMAJIK_ACTION_GONE_TEXT_OFFSET));
            write_message_line(lingering_status_message_buffer);
        }
    }
    update_actor_rest(actor);
    return 1;
}
/* ===== End inlined source: flinch.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef effect_record
#undef actor_record

#define handle_spoken_command handle_resistance_message
/* ===== Begin inlined source: spellfx.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "legacyio.h"
#include "statdata.h"
/* Definition-driven spell effect and feedback recovered from MAJIK.EXE. */

enum spell_effect_rule {
    SPELL_INTERRUPTED_STATE = 1,
    SPELL_DURATION_BASE = 10,
    SPELL_EFFECT_HANDLER = 139,
    SPELL_EXPIRY_CALLBACK = 142
};

extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define spell_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define shared_spell_state shared_game_state


/* Spoken-command variants may be resisted. Any target caught casting is
   interrupted and charged a move; the ordinary effect then expires after
   its amount-scaled definition duration and reports the definition text. */
int apply_definition_spell(qmajik_actor far *actor,
                           qmajik_pool_record far *source)
{
    qmajik_pool_record far *spell;
    register unsigned int definition;

    switch (source->kind) {
    case QMAJIK_COMMAND_DIE_EFFECT:
        if (handle_spoken_command(actor, spell_command_die) == 1)
            return 1;
        break;
    case QMAJIK_COMMAND_GIVE_UP_EFFECT:
        if (handle_spoken_command(actor, spell_command_give_up) == 1)
            return 1;
        break;
    case QMAJIK_COMMAND_HALT_EFFECT:
        if (handle_spoken_command(actor, spell_command_halt) == 1)
            return 1;
        break;
    }

    if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
        write_message_line(spell_interrupted_message);
        set_record_state(actor, SPELL_INTERRUPTED_STATE);
        actor->stored_moves += pace_after_effects(actor);
    }

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    spell = prepend_effect_record(actor, definition, 0, source->magnitude,
                               QMAJIK_TAG_ACTION_PHASE,
                               SPELL_EFFECT_HANDLER);
    create_event_record(0, actor, (void far *)0, spell,
                   source->magnitude * QMAJIK_ACTION_DURATION_SCALE(
                       &spell_definitions[definition]) +
                       SPELL_DURATION_BASE,
                   SPELL_EXPIRY_CALLBACK, 0);

    if (shared_spell_state.hero == actor) {
        sprintf(spell_message_buffer, spell_player_format,
                             spell_definitions[definition].gone_text);
    } else {
        sprintf(spell_message_buffer, spell_actor_format,
                             describe_related_owner(actor),
                             spell_definitions[definition].gone_text);
    }
    write_message_line(spell_message_buffer);
    return 1;
}
/* ===== End inlined source: spellfx.c ===== */
#undef handle_spoken_command

#define actor_record fleeing_actor_record
#define action_record fleeing_action_record
#define shared_actor_state_record fleeing_shared_actor_state_record
/* ===== Begin inlined source: flee.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Actor fleeing update recovered from MAJIK.EXE. */

enum flee_update_rule {
    FLEE_RECOVERY_ROLL_FACES = 10,
    FLEE_RECOVERY_THRESHOLD = 4,
    FLEE_SCROLL_MODE = 4
};


/* Run the actor one step along its flee direction; four times in ten it
   regains control (the action is removed and reported when visible),
   otherwise a fleeing hero keeps running and the view scrolls after it. */
int update_actor_fleeing(qmajik_actor far *actor,
                         qmajik_effect_record far *action)
{
    try_actor_direction_fallbacks(actor, action->magnitude);
    if (random_below(FLEE_RECOVERY_ROLL_FACES) < FLEE_RECOVERY_THRESHOLD) {
        if (shared_game_state.hero == actor) {
            write_message_line(regained_control_message);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       actor->row, actor->column) != 0) {
            strcpy(flee_message_buffer, actor_prefix);
            strcat(flee_message_buffer, describe_related_owner(actor));
            strcat(flee_message_buffer,
                                 actor_regained_control_suffix);
            write_message_line(flee_message_buffer);
        }
        detach_and_free_effect(actor, action);
    } else if (shared_game_state.hero == actor) {
        if (record_is_in_view(shared_game_state.hero) == 0)
            adjust_scrolling_view(actor->row, actor->column,
                                  action->magnitude,
                                  FLEE_SCROLL_MODE, actor->glyph);
        refresh_actor_view_edges(actor);
        write_message_line(still_running_message);
    }
    return 1;
}
/* ===== End inlined source: flee.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef action_record
#undef actor_record

#define actor_record fear_action_actor_record
#define source_effect fear_action_source_effect
#define shared_actor_state_record fear_action_shared_actor_state_record
/* ===== Begin inlined source: scareact.c ===== */
#include "qapi.h"
#include "records.h"
#include "gstate.h"
#include "statdata.h"
/* Directional fear-action creation and messaging recovered from MAJIK.EXE. */

enum directional_fear_rule {
    QMAJIK_FLEE_ACTION_KIND = 169,
    QMAJIK_FLEE_ACTION_HANDLER = 140,
    QMAJIK_FLEEING_ACTOR_STATE = 1,
    QMAJIK_FLEE_DIRECTION_FACES = 9,
    QMAJIK_FLEE_NO_MOVEMENT_DIRECTION = 5
};


/* Start the actor fleeing: take the direction away from the scarer (or
   a random one—the no-movement direction is rerolled), attach a flee
   action carrying it, and report who runs when visible. */
int create_directional_fear_action(qmajik_actor far *actor,
                                   qmajik_effect_record far *source)
{
    register int direction;

    direction = apply_record_delta(shared_game_state.focus_actor, actor);
    if (direction == 0) {
        do {
        } while ((direction = random_below(QMAJIK_FLEE_DIRECTION_FACES)) ==
                 QMAJIK_FLEE_NO_MOVEMENT_DIRECTION);
    }

    set_record_state(actor, QMAJIK_FLEEING_ACTOR_STATE);
    source = prepend_effect_record(
        actor, QMAJIK_FLEE_ACTION_KIND, source->magnitude, direction,
        QMAJIK_TAG_ACTION_PHASE, QMAJIK_FLEE_ACTION_HANDLER);

    if (shared_game_state.hero == actor) {
        write_message_line(scare_action_self);
    } else if (find_visible_actor(shared_game_state.hero->row,
                             shared_game_state.hero->column,
                             actor->row, actor->column) != 0) {
        strcpy(scare_action_message, scare_action_prefix);
        strcat(scare_action_message, describe_related_owner(actor));
        strcat(scare_action_message, scare_action_suffix);
        write_message_line(scare_action_message);
    }
    return 1;
}
/* ===== End inlined source: scareact.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef source_effect
#undef actor_record

#define actor_record flee_gate_actor_record
#define start_actor_fleeing create_directional_fear_action
/* ===== Begin inlined source: fleechk.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Actor fleeing gate recovered from MAJIK.EXE. */

enum fleeing_vulnerability_kind {
    FLEEING_KIND_THREE = 3,
    FLEEING_KIND_FIVE = 5,
    FLEEING_KIND_SIX = 6,
    FLEEING_KIND_NINE = 9
};


/* Scare the actor into fleeing when it is one of the vulnerable creature
   kinds (3, 5, 6, 9) and its level does not exceed the acting record's;
   the message is only written while the hero is the one acting. */
int apply_fleeing_if_vulnerable(qmajik_actor far *actor,
                                void far *source)
{
    if ((actor->kind_index == FLEEING_KIND_THREE ||
         actor->kind_index == FLEEING_KIND_FIVE ||
         actor->kind_index == FLEEING_KIND_SIX ||
         actor->kind_index == FLEEING_KIND_NINE) &&
        actor->level <= shared_game_state.focus_actor->level)
        goto actor_flees;

    if (shared_game_state.focus_actor == shared_game_state.hero)
        write_message_line(no_effect_message);
    goto finished;

actor_flees:
    if (shared_game_state.focus_actor == shared_game_state.hero)
        write_message_line(fleeing_message);
    start_actor_fleeing(actor, source);

finished:
    return 0;
}
/* ===== End inlined source: fleechk.c ===== */
#undef start_actor_fleeing
#undef actor_record

/* ===== Begin inlined source: charm.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Random charm escape recovered from MAJIK.EXE. */

enum charm_escape_rule {
    CHARM_ESCAPE_ROLL_FACES = 20,
    CHARM_ESCAPE_ROLL_UNDER = 2
};


/* One-in-ten chance the charmed actor breaks free for a step: it walks
   one square in a random direction (5 is the no-move code and is
   rerolled) and pays for its move.  Returns 1 when the stumble fired. */
int possibly_escape_charm(void far *actor)
{
    int direction;

    if (random_below(CHARM_ESCAPE_ROLL_FACES) < CHARM_ESCAPE_ROLL_UNDER) {
        if (shared_game_state.hero == actor) {
            write_message_line(charmed_text);
            set_record_state(actor, QMAJIK_CREATURE_HUNTING);
        }
        while ((direction = random_below(QMAJIK_DIRECTION_ROLL_FACES)) ==
               QMAJIK_DIRECTION_CENTER)
            ;
        object_attempt_step(actor, direction);
        update_actor_rest(actor);
        return 1;
    }
    return 0;
}
/* ===== End inlined source: charm.c ===== */
/* ===== Begin inlined source: wandconf.c ===== */
#include "qapi.h"
#include "wanddef.h"

/* Confusion tick, two chances in twenty (d20 < 2): a leader the
   creature has not fixed on becomes its quarry instead; otherwise
   it blurts the message (when it is the hero), steps in a random
   non-5 direction, and rests. */
int object_confusion_effect_tick(qmajik_actor far *actor)
{
    register int direction;

    if (random_below(WANDERING_NOTICE_ROLL_FACES) <
        WANDERING_NOTICE_ROLL_SUCCESS_COUNT) {
        if (actor->leader != 0 &&
            actor->leader != actor->quarry) {
            actor->quarry = actor->leader;
            goto no_confused_action;
        }
        if (actor == confusion_shared.hero)
            write_message_line(confusion_message);
        while ((direction = random_below(WANDERING_DIRECTION_ROLL_FACES)) ==
               QMAJIK_DIRECTION_CENTER)
            ;
        object_attempt_step(actor, direction);
        update_actor_rest(actor);
        return 1;
    }

no_confused_action:
    return 0;
}
/* ===== End inlined source: wandconf.c ===== */

#define actor_record spirit_actor_record
/* ===== Begin inlined source: spirit.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Spirit-removal action recovered from MAJIK.EXE. */

struct spirit_entry;



/* Strip the actor's spirit effect when it has one - "you see
   a dark cloud dissipate" - or report that none is found. */
int remove_spirit(qmajik_actor far *actor)
{
    struct spirit_entry far *entry;

    if ((entry = find_record_by_kind(actor->effects,
                                     QMAJIK_EFFECT_SPIRIT)) != 0) {
        detach_and_free_effect(actor, entry);
        write_message_line(spirit_removed_message);
    } else {
        write_message_line(spirit_missing_message);
    }
    return 1;
}
/* ===== End inlined source: spirit.c ===== */
#undef actor_record

/* ===== Begin inlined source: regen.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
#include "statdata.h"
/* Focus-actor regeneration and feedback recovered from MAJIK.EXE. */

enum regeneration_rule {
    REGENERATION_LEVEL_DIVISOR = 10,
    REGENERATION_BASE_HIT_POINTS = 1,
    REGENERATION_REPORT_ROLL_FACES = 10,
    REGENERATION_REPORT_ROLL_UNDER = 6
};



/* Regenerate the focus actor by level/10 + 1 hit points, capped at its
   maximum; a wounded regenerator is reported six times in ten - "the <x>
   regenerates!" when visible, "you regenerate" for the hero. */
int regenerate_focus_actor(void)
{
    if (shared_game_state.focus_actor !=
            shared_game_state.hero &&
        find_visible_actor(
            shared_game_state.hero->row,
            shared_game_state.hero->column,
            shared_game_state.focus_actor->row,
            shared_game_state.focus_actor->column) != 0L &&
        shared_game_state.focus_actor->stats->hit_points <
            shared_game_state.focus_actor->stats->maximum_hit_points &&
        random_below(REGENERATION_REPORT_ROLL_FACES) <
            REGENERATION_REPORT_ROLL_UNDER) {
        sprintf(
            regeneration_message_buffer, regeneration_actor_format,
            describe_related_owner(shared_game_state.focus_actor));
        strcat(regeneration_message_buffer,
                                    regeneration_actor_suffix);
        write_message_line(regeneration_message_buffer);
    }

    if (shared_game_state.focus_actor ==
            shared_game_state.hero &&
        shared_game_state.focus_actor->stats->hit_points <
            shared_game_state.focus_actor->stats->maximum_hit_points &&
        random_below(REGENERATION_REPORT_ROLL_FACES) <
            REGENERATION_REPORT_ROLL_UNDER)
        write_message_line(regeneration_player_message);

    shared_game_state.focus_actor->stats->hit_points +=
        shared_game_state.focus_actor->level / REGENERATION_LEVEL_DIVISOR +
        REGENERATION_BASE_HIT_POINTS;
    shared_game_state.focus_actor->stats->hit_points =
        shared_game_state.focus_actor->stats->hit_points <
                shared_game_state.focus_actor->stats->maximum_hit_points
            ? shared_game_state.focus_actor->stats->hit_points
            : shared_game_state.focus_actor->stats->maximum_hit_points;
    return 0;
}
/* ===== End inlined source: regen.c ===== */

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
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
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

#define actor_record displaced_actor_record
#define shared_actor_state_record displaced_shared_actor_state_record
/* ===== Begin inlined source: flnchawy.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Actor splash reaction recovered from MAJIK.EXE. */



/* Report the splash, then wound the actor with the source unless a
   water-breathing effect protects it. */
int process_flinch(qmajik_actor far *actor, void far *source)
{
    if (shared_game_state.hero == actor) {
        play_sound_effect(QMAJIK_SOUND_HISS_TIMED);
        write_message_line(flinch_message_self);
    } else {
        strcpy(flinch_message_buffer, flinch_message_prefix);
        strcat(flinch_message_buffer, describe_related_owner(actor));
        strcat(flinch_message_buffer, flinch_message_suffix);
        write_message_line(flinch_message_buffer);
    }

    if (find_record_by_kind(actor->effects,
                            QMAJIK_EFFECT_WATER_BREATHING) != 0) {
        if (shared_game_state.hero == actor)
            write_message_line(flinch_message_blocked);
    } else {
        apply_pool_immersion(actor, source);
    }
    return 0;
}
/* ===== End inlined source: flnchawy.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_record

#define allocate_generated_field make_record
#define link_generated_fields insert_node_after
/* ===== Begin inlined source: fieldnew.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Map-field creation and fire replacement recovered from MAJIK.EXE. */

enum generated_field_rule {
    GENERATED_FIELD_EXTINGUISH_SCALE = 3
};

/* Preserve unsigned list-table indexes while sharing the canonical grid. */
#define field_cells ((qmajik_index_row far *)shared_game_state.grid)
extern unsigned char floor_list_table;
/* The owner/floor list table at 0x40aca and the creature list table at
   0x40ace (the anchor public sits at 0x40aca). */
#define field_floor_lists \
    (*(qmajik_pool_record far * far * far *)&floor_list_table)
#define field_creature_lists \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))


/* On an open-floor square, douse burning records according to the source
   magnitude, then attach a map-field, packed-position and upkeep chain.
   Any creature occupying the square is immersed in the new field. */
int create_map_field(qmajik_pool_record far *source,
                     register int row, register int column)
{
    qmajik_pool_record far *primary_or_matched_record;
    qmajik_pool_record far *position_record;
    qmajik_pool_record far *upkeep_record;
    qmajik_actor far *creature;
    qmajik_pool_record far *cursor;

    if (field_cells[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED) {
        if ((cursor = field_floor_lists[
                 field_cells[row][column].floor_list]) != 0) {
            while (cursor != 0) {
                if ((primary_or_matched_record = find_record_by_kind(
                         cursor->contents, QMAJIK_BURNING_EFFECT)) != 0 &&
                    random_below(QMAJIK_PERCENT_ROLL_FACES) <
                        source->magnitude * GENERATED_FIELD_EXTINGUISH_SCALE) {
                    detach_and_free_object_run(
                        cursor, primary_or_matched_record);
                    if (can_see_coordinate(
                            shared_game_state.hero, row, column) != 0)
                        write_message_line(fire_extinguished_message);
                }
                cursor = cursor->next;
            }
        }

        primary_or_matched_record = allocate_generated_field(
            QMAJIK_EFFECT_MAP_FIELD, 0, source->magnitude,
            QMAJIK_TAG_ARRIVAL, QMAJIK_HANDLER_MAP_FIELD);
        primary_or_matched_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        position_record = allocate_generated_field(
            QMAJIK_EFFECT_FIELD_POSITION, 0,
            (row << QMAJIK_FIELD_POSITION_ROW_SHIFT) | column, 0, 0);
        link_generated_fields(primary_or_matched_record, position_record);
        position_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        upkeep_record = allocate_generated_field(
            QMAJIK_EFFECT_FIELD_UPKEEP, 0, QMAJIK_FIELD_UPKEEP_MAGNITUDE,
            QMAJIK_TAG_FIELD_UPKEEP, QMAJIK_HANDLER_NONE);
        link_generated_fields(position_record, upkeep_record);
        add_node_chain_to_cell(row, column, primary_or_matched_record);

        if ((creature = field_creature_lists[
                 field_cells[row][column].creature]) != 0)
            apply_pool_immersion(creature, primary_or_matched_record);
    }
    return 0;
}

#undef field_cells
/* ===== End inlined source: fieldnew.c ===== */
#undef link_generated_fields
#undef allocate_generated_field
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
/* ===== Begin inlined source: gridcalc.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Grid-neighbourhood counts and the noticing roll recovered from MAJIK.EXE. */

enum grid_topology_rule {
    QMAJIK_FIRST_RING_DIRECTION = 1,
    QMAJIK_DIRECTION_RING_END = 9,
    QMAJIK_REQUIRED_KIND_TRANSITIONS = 4,
    QMAJIK_NOTICE_FIRST_DEPTH_BAND = 7,
    QMAJIK_NOTICE_SECOND_DEPTH_BAND = 12,
    QMAJIK_NOTICE_THIRD_DEPTH_BAND = 17,
    QMAJIK_NOTICE_FIRST_DEPTH_SCORE = 100,
    QMAJIK_NOTICE_SECOND_DEPTH_SCORE = 75,
    QMAJIK_NOTICE_THIRD_DEPTH_SCORE = 50,
    QMAJIK_NOTICE_DEEPEST_SCORE = 25
};

extern unsigned char floor_list_table;
/* The topology code treats the canonical grid's list indexes as unsigned. */
#define grid_cells ((qmajik_index_row far *)shared_game_state.grid)

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Count the neighbours of a kind-2 square whose own kind word is 2,
   walking the eight directions in ring order. */
int count_adjacent_kind_two(int row, int column)
{
    register int direction;
    register int count;
    int index;

    if (grid_cells[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED)
        return 0;
    direction = QMAJIK_FIRST_RING_DIRECTION;
    count = 0;
    for (index = QMAJIK_FIRST_RING_DIRECTION;
         index < QMAJIK_DIRECTION_RING_END; ++index) {
        if (grid_cells[shared_game_state.row_steps[direction] + row]
                [shared_game_state.column_steps[direction] + column].terrain ==
            QMAJIK_TERRAIN_OCCUPIED)
            ++count;
        direction = shared_game_state.direction_turns[direction].left_turn;
    }
    return count;
}

/* True when walking the ring around a kind-2 square crosses between
   kind 2 and kind 3-or-8 exactly four times. */
int has_four_kind_transitions(int row, int column)
{
    register int direction;
    register int count;
    int index;
    int second_kind;
    int first_kind;

    if (grid_cells[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED) {
        direction = QMAJIK_FIRST_RING_DIRECTION;
        count = 0;
        for (index = QMAJIK_FIRST_RING_DIRECTION;
             index < QMAJIK_DIRECTION_RING_END; ++index) {
            first_kind = grid_cells[
                             shared_game_state.row_steps[direction] + row]
                             [shared_game_state.column_steps[direction] +
                              column].terrain;
            second_kind =
                grid_cells[shared_game_state.row_steps[
                               shared_game_state.direction_turns[direction]
                                   .left_turn] + row]
                    [shared_game_state.column_steps[
                         shared_game_state.direction_turns[direction]
                             .left_turn] + column].terrain;
            if (first_kind == QMAJIK_TERRAIN_OCCUPIED &&
                (second_kind == QMAJIK_TERRAIN_WALLED ||
                 second_kind == QMAJIK_TERRAIN_WALL))
                ++count;
            if (second_kind == QMAJIK_TERRAIN_OCCUPIED &&
                (first_kind == QMAJIK_TERRAIN_WALLED ||
                 first_kind == QMAJIK_TERRAIN_WALL))
                ++count;
            direction = shared_game_state.direction_turns[direction].left_turn;
        }
        if (count == QMAJIK_REQUIRED_KIND_TRANSITIONS)
            return 1;
    }
    return 0;
}
#endif

/* The record-list table pointer at 0x40AD2 (floor_list_table + 8). */
#define item_groups \
    (*(qmajik_effect_record far * far * near *)(&floor_list_table + 8U))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
/* The noticing roll (image 0x23760, catalog 17 NOTICING_ROLL): the
   magnitude of a kind-0x25 (light) record on the square's record list,
   plus a base that falls with depth (100/75/50/25 at levels
   <7/<12/<17/deeper). */
int noticing_roll(int row, int column)
{
    qmajik_effect_record far *node;
    register int notice_score;

    node = item_groups[grid_cells[row][column].record_list];
    notice_score = 0;
    while (node != 0) {
        if (node->kind == QMAJIK_EFFECT_CELL_LIGHT) {
            notice_score += node->magnitude;
            break;
        }
        node = node->next;
    }
    if (shared_game_state.dungeon_level < QMAJIK_NOTICE_FIRST_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_FIRST_DEPTH_SCORE;
    else if (shared_game_state.dungeon_level <
             QMAJIK_NOTICE_SECOND_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_SECOND_DEPTH_SCORE;
    else if (shared_game_state.dungeon_level <
             QMAJIK_NOTICE_THIRD_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_THIRD_DEPTH_SCORE;
    else
        notice_score += QMAJIK_NOTICE_DEEPEST_SCORE;
    return notice_score;
}
#endif
/* ===== End inlined source: gridcalc.c ===== */
#undef QMAJIK_SEGMENT

#define actor_record rank_actor_record
#define source_effect rank_source_effect
#define shared_actor_state_record rank_shared_actor_state_record
#define place_map_glyph blink_map_position
/* ===== Begin inlined source: ranklink.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "legacyio.h"
#include "statdata.h"
/* Temperament-gated creature detection and quarry linking recovered from MAJIK.EXE. */

#define shared_actor_state shared_game_state
extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define effect_variants \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))


/* Detection sweep visitor: the wary and timid master effects accept
   creatures on opposite sides of their temperament thresholds. A detecting
   hero gets "You detect the <variant> <creature>" and a '+' blink on the
   square; a detecting monster fixes the creature as its quarry instead. */
int apply_rank_gated_focus_link(qmajik_actor far *actor,
                                qmajik_pool_record far *effect)
{
    register int variant;

    variant = effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (actor == 0)
        return 0;
    if (shared_actor_state.focus_actor == actor)
        return 0;

    if ((effect->kind == QMAJIK_WARY_DETECTION_EFFECT &&
         actor->temperament >= QMAJIK_WARY_TEMPERAMENT_MINIMUM) ||
        (effect->kind == QMAJIK_TIMID_DETECTION_EFFECT &&
         actor->temperament <= QMAJIK_TIMID_TEMPERAMENT_MAXIMUM)) {
        if (shared_actor_state.focus_actor ==
            shared_actor_state.hero) {
            sprintf(rank_link_message, rank_link_format,
                                 effect_variants[variant].gone_text,
                                 describe_related_owner(actor));
            write_message_line(rank_link_message);
            if (position_is_in_view(actor->row, actor->column) != 0)
                place_map_glyph('+', actor->row, actor->column);
        } else if (shared_actor_state.focus_actor->quarry == 0) {
            shared_actor_state.focus_actor->quarry = actor;
        }
    }
    return 0;
}
/* ===== End inlined source: ranklink.c ===== */
#undef place_map_glyph
#undef shared_actor_state
#undef shared_actor_state_record
#undef source_effect
#undef actor_record

/* ===== Begin inlined source: sensitiv.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
#include "statdata.h"
/* Sensitivity-effect creation recovered from MAJIK.EXE. */

/* Contextual name for the canonical effect supplying sensitivity. */
typedef qmajik_effect_record sensitivity_source;

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
#define current_actor_record \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table[];


enum sensitivity_definition_layout {
    SENSITIVITY_EFFECT_KIND_OFFSET = 21,
    SENSITIVITY_MESSAGE_OFFSET = 27,
    SENSITIVITY_DURATION = 30
};

/* Attach the master variant's effect kind to the actor on the arrival
   tag, expiring after thirty turns, and tell the hero using the variant's
   message pointer. */
int create_sensitivity(void far *actor, sensitivity_source far *item)
{
    void far *effect;
    unsigned int type = item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;

    effect = prepend_effect_record(
        actor,
        *(int far *)(master_variant_table +
                     type * QMAJIK_ITEM_VARIANT_BYTES +
                     SENSITIVITY_EFFECT_KIND_OFFSET),
        0, item->magnitude, QMAJIK_TAG_ENTITY_ARRIVAL,
        QMAJIK_HANDLER_SENSITIVITY);
    create_event_record(0, actor, (void far *)0, effect, SENSITIVITY_DURATION,
                        QMAJIK_EFFECT_EXPIRY_CALLBACK, 0);
    if (current_actor_record.hero == actor) {
        sprintf(
            sensitivity_message_buffer, sensitive_format,
            *(char far * far *)(master_variant_table +
                                type * QMAJIK_ITEM_VARIANT_BYTES +
                                SENSITIVITY_MESSAGE_OFFSET));
        write_message_line(sensitivity_message_buffer);
    }
    return 1;
}
/* ===== End inlined source: sensitiv.c ===== */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
/* ===== Begin inlined source: gamewrap.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Small far-call wrappers and their messages recovered from MAJIK.EXE. */
#include <stdio.h>

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#define out_of_memory_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(355))
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
char still_in_pit_message[] = "you are still stuck in the pit";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
char trap_door_escape_message[] = "you almost fall through a trap door!";
#else
extern char trap_door_escape_message[];
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
/* The out-of-memory bailout (MAJIK+0x04716, catalog 17 OUT_OF_MEMORY):
   shut the graphics driver down, print "no memory", and exit. */
void out_of_memory_exit(void)
{
    cleardevice();
    closegraph();
    restorecrtmode();
    printf(out_of_memory_message);
    exit(1);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Trap-door near miss: play sound 6 and announce the escape. */
int select_mode_six_and_show_text(void)
{
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    write_message_line(trap_door_escape_message);
    return 1;
}
#endif
#endif

#if (!defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS) && \
    (!defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY)
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define current_action \
    (*(qmajik_actor far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Definition-handler wrapper: replace the unused target with the acting
   creature and forward the item to the summoning trap. */
int apply_current_action_pair(void far *unused_target,
                              qmajik_item far *item)
{
    spawn_timed_context_effect(current_action, item);
    return 1;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
/* Expiry pair for a light record: apply the light change, then detach
   and free the record's run (unlink.c signature: owner, run head). */
int apply_two_operations(void far *owner, void far *run)
{
    apply_light(owner, run);
    detach_and_free_object_run(owner, run);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Pit handler: announce the creature is still stuck and charge it a
   full move's worth of banked turn credit (it loses the turn). */
int accumulate_record_value(qmajik_actor far *record,
                            void far *unused_context)
{
    write_message_line(still_in_pit_message);
    record->stored_moves += pace_after_effects(record);
    return 1;
}
#endif
/* ===== End inlined source: gamewrap.c ===== */
#undef QMAJIK_SEGMENT
#define create_light_record make_record
#define link_light_records insert_node_after
/* ===== Begin inlined source: lightfx.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "legacyio.h"
#include "statdata.h"
/* Definition-driven light effect recovered from MAJIK.EXE. */

enum light_effect_rule {
    LIGHT_AMOUNT_DIVISOR = 10,
    LIGHT_AMOUNT_BASE = 1,
    LIGHT_MAGNITUDE_MULTIPLIER = 25,
    LIGHT_DURATION_PER_AMOUNT = 200,
    LIGHT_ARRIVAL_HANDLER = 108,
    LIGHT_DEPARTURE_HANDLER = 109,
    LIGHT_EXPIRY_CALLBACK = 146
};

extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define light_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define shared_light_state shared_game_state


/* Attach paired arrival/departure light effects to the placed item,
   report visible light, spread it at the square, and schedule expiry
   using the definition's duration plus an amount-scaled lifetime. */
int apply_light(qmajik_item far *position,
                qmajik_pool_record far *source)
{
    qmajik_pool_record far *leaving_effect;
    qmajik_pool_record far *arrival_effect;
    register unsigned int definition;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    arrival_effect = attach_item_effect(
        position, light_definitions[definition].effect_kind, 0,
        (source->magnitude / LIGHT_AMOUNT_DIVISOR + LIGHT_AMOUNT_BASE) *
            LIGHT_MAGNITUDE_MULTIPLIER,
        QMAJIK_TAG_ENTITY_ARRIVAL, LIGHT_ARRIVAL_HANDLER);
    arrival_effect->flags = QMAJIK_RECORD_RUN_CONTINUES;
    leaving_effect = create_light_record(
        light_definitions[definition].effect_kind, 0,
        (source->magnitude / LIGHT_AMOUNT_DIVISOR + LIGHT_AMOUNT_BASE) *
            LIGHT_MAGNITUDE_MULTIPLIER,
        QMAJIK_TAG_DEPARTURE, LIGHT_DEPARTURE_HANDLER);
    link_light_records(arrival_effect, leaving_effect);

    if (position_is_in_view(position->row, position->column) != 0 &&
        can_see_coordinate(shared_light_state.hero,
                            position->row, position->column) != 0) {
        sprintf(light_message_buffer, light_message_format,
                             light_definitions[definition].gone_text);
        write_message_line(light_message_buffer);
    }

    apply_effect_at_compact_position(position, arrival_effect);
    create_event_record(0, (void far *)0, position, arrival_effect,
                   QMAJIK_ACTION_DURATION_SCALE(
                       &light_definitions[definition]) +
                       source->magnitude * LIGHT_DURATION_PER_AMOUNT,
                   LIGHT_EXPIRY_CALLBACK, 0);
    return 0;
}
/* ===== End inlined source: lightfx.c ===== */
#undef link_light_records
#undef create_light_record

#define actor_record message_actor_record
#define effect_record message_effect_record
#define shared_actor_state_record message_shared_actor_state_record
/* ===== Begin inlined source: effmsg.c ===== */
#include "qapi.h"
#include "records.h"
#include "gstate.h"
#include "statdata.h"
/* Visible item light/darkness expiry message and dispatch recovered from MAJIK.EXE. */


/* When a placed item's light or darkness effect expires within the hero's
   sight, report "the light/
   darkness from the <item> goes out!", then dispatch the effect's action
   chain. Released records are skipped. */
int report_visible_effect(qmajik_item far *item,
                          qmajik_effect_record far *effect)
{
    if (item != 0 && item->flags != QMAJIK_RECORD_FREED &&
        effect->flags != QMAJIK_RECORD_FREED &&
        item->row != 0 && item->column != 0) {
        if (can_see_coordinate(shared_game_state.hero,
                               item->row, item->column) != 0) {
            if (effect->kind == QMAJIK_ITEM_LIGHT_EFFECT)
                strcpy(visible_effect_message,
                                visible_effect_prefix_one);
            if (effect->kind == QMAJIK_ITEM_DARKNESS_EFFECT)
                strcpy(visible_effect_message,
                                visible_effect_prefix_two);
            strcat(visible_effect_message,
                              format_item_display_name(item));
            strcat(visible_effect_message,
                              visible_effect_suffix);
            write_message_line(visible_effect_message);
        }
        run_leaving_handlers(item, effect);
    }
    return 1;
}
/* ===== End inlined source: effmsg.c ===== */
#undef shared_actor_state
#undef shared_actor_state_record
#undef effect_record
#undef actor_record

#define amount_record cell_amount_record
#define map_cell cell_amount_map_cell
#define map_row cell_amount_map_row
#define source_record cell_amount_source_record
#define shared_map_state_record cell_amount_shared_map_state_record
/* ===== Begin inlined source: cellamt.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Cell light-amount record updates recovered from MAJIK.EXE. */

extern unsigned char floor_list_table;
/* The record-list table at 0x40ad2 (the anchor public sits at 0x40aca). */
#define cell_record_lists \
    (*(void far * far * far *)(&floor_list_table + 8U))

/* Raise the square's light record (kind 0x25) by the source's amount,
   creating the record when the square has none, and mark the square
   changed so it is redrawn. */
int add_cell_light(qmajik_pool_record far *source, int row, int column)
{
    qmajik_pool_record far *record;

    shared_game_state.screen_cells[row][column].flags |=
        QMAJIK_TERRAIN_CHANGED;
    if ((record = find_record_by_kind(
             cell_record_lists[
                 shared_game_state.grid[row][column].record_list],
             QMAJIK_EFFECT_CELL_LIGHT)) != 0) {
        record->magnitude += source->magnitude;
    } else {
        record = make_record(
            QMAJIK_EFFECT_CELL_LIGHT, 0, source->magnitude, 0, 0);
        add_node_chain_to_cell(row, column, record);
    }
    return 1;
}

/* Lower the square's light record (kind 0x25) by the source's amount;
   a missing record is created holding the negated amount. */
int subtract_cell_light(qmajik_pool_record far *source,
                         int row, int column)
{
    qmajik_pool_record far *record;

    shared_game_state.screen_cells[row][column].flags |=
        QMAJIK_TERRAIN_CHANGED;
    if ((record = find_record_by_kind(
             cell_record_lists[
                 shared_game_state.grid[row][column].record_list],
             QMAJIK_EFFECT_CELL_LIGHT)) != 0) {
        record->magnitude += source->magnitude * -1;
    } else {
        record = make_record(
            QMAJIK_EFFECT_CELL_LIGHT, 0, source->magnitude * -1, 0, 0);
        add_node_chain_to_cell(row, column, record);
    }
    return 1;
}
/* ===== End inlined source: cellamt.c ===== */
#undef shared_map_state
#undef shared_map_state_record
#undef source_record
#undef map_row
#undef map_cell
#undef amount_record

#define actor_record silence_actor_record
#define effect_record silence_effect_record
#define map_cell silence_map_cell
#define map_row silence_map_row
#define source_record silence_source_record
#define shared_map_state_record silence_shared_map_state_record
/* ===== Begin inlined source: silence.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Cell-applied silence effect recovered from MAJIK.EXE. */

struct record_slot {
    void far *record;
};

/* Partial view of the list-table region at 0x40ac0 (catalog section 9). */
struct shared_record_tables {
    char table_head[10];                    /* +0x00: bytes ahead of the tables; role unrecorded */
    struct record_slot far *floor_slots;    /* +0x0a: owner/floor lists at 0x40aca */
    struct record_slot far *actor_slots;    /* +0x0e: creature lists at 0x40ace */
    struct record_slot far *effect_slots;   /* +0x12: record lists at 0x40ad2 */
};

extern unsigned char floor_list_table;
#define shared_record_tables \
    (*(struct shared_record_tables far *)(&floor_list_table - 10U))


/* Silence the square: unless it already carries a silencing-field record,
   drop one holding the strength; a hero standing there is told,
   and one caught mid-spellcast (state bit 4) has the cast muffled. */
int apply_cell_silence(qmajik_effect_record far *source,
                       int row, int column)
{
    qmajik_effect_record far *effect;
    qmajik_actor far *actor;

    if (shared_record_tables.effect_slots[
            shared_game_state.grid[row][column].record_list].record != 0 &&
        find_record_by_kind(
            (qmajik_effect_record far *)shared_record_tables.effect_slots[
                shared_game_state.grid[row][column].record_list].record,
            QMAJIK_EFFECT_SILENCING_FIELD) != 0)
        return 1;

    effect = make_record(QMAJIK_EFFECT_SILENCING_FIELD, 0,
                         source->magnitude, 0, QMAJIK_HANDLER_NONE);
    add_node_chain_to_cell(row, column, effect);

    actor = (qmajik_actor far *)
        shared_record_tables.actor_slots[
            shared_game_state.grid[row][column].creature].record;
    if (actor != 0 && actor == shared_game_state.hero) {
        write_message_line(silenced_message);
        if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
            set_record_state(actor, QMAJIK_STATE_START_HUNTING);
            write_message_line(muffled_spell_message);
        }
    }
    return 1;
}
/* ===== End inlined source: silence.c ===== */
#undef shared_map_state
#undef shared_map_state_record
#undef source_record
#undef map_row
#undef map_cell
#undef effect_record
#undef actor_record

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
/* ===== Begin inlined source: actutil.c ===== */
#include "qapi.h"
#include "gstate.h"
#if !defined(QMAJIK_SEGMENT) || \
    QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#include "statdata.h"
#endif
/* Small action and selection routines recovered from MAJIK.EXE. */


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM
/* Play sound 4, place the object on the map at the position's square,
   and run its kind-0x419 chained actions. */
int apply_mode_four_action(void far *owner,
                           qmajik_item far *position)
{
    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
    place_on_map(position->row, position->column, owner);
    run_tag_items(owner, QMAJIK_TAG_OWNER_RELEASE);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
char cursed_item_weld_message[] = "it welds itself on, you are cursed!";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
char still_webbed_message[] = "you are still stuck in the web";
#endif

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_record \
    (*(qmajik_actor far * volatile far *)(QMAJIK_GAME_DATA_BASE + \
                                         QMAJIK_ACTIVE_ACTOR_OFFSET))
/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define active_record \
    (*(qmajik_actor far * volatile far *)(QMAJIK_GAME_DATA_BASE + \
                                         QMAJIK_HERO_POINTER_OFFSET))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
/* Cursed-equipment message: play sound 0x13 and, when the acting
   creature is the hero, announce the weld. */
int show_if_selected_record(void)
{
    play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
    if (selected_record == active_record)
        write_message_line(cursed_item_weld_message);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Web handler: announce when the stuck creature is the hero, then
   charge it a full move's worth of banked turn credit. */
int update_active_record_value(qmajik_actor far *actor,
                               void far *unused_context)
{
    if (active_record == actor)
        write_message_line(still_webbed_message);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
enum scrambled_actor_rule {
    SCRAMBLED_ACTOR_DECISION_ROLL = 10,
    SCRAMBLED_ACTOR_IDLE_LIMIT = 6
};

/* Random turn for a scrambled actor: six times in ten do nothing,
   otherwise walk one step in a random non-5 direction (5 = stand still).
   The effect record selects this handler but does not affect the choice. */
int choose_random_action(qmajik_actor far *actor,
                         qmajik_pool_record far *unused_effect)
{
    register int action;

    if (random_below(SCRAMBLED_ACTOR_DECISION_ROLL) <
        SCRAMBLED_ACTOR_IDLE_LIMIT)
        return 0;
    do {
    } while ((action = random_below(QMAJIK_DIRECTION_ROLL_FACES)) ==
             QMAJIK_DIRECTION_CENTER);
    return try_actor_direction_fallbacks(actor, action);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS

enum protection_temperament_rule {
    PROTECTION_WARY_MINIMUM = 6,
    PROTECTION_LOW_MAXIMUM = 3
};

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_actor \
    (*(qmajik_actor far * far *) \
      (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))

/* Effect-total callback: when the acting creature ranks wary or above
   (temperament >= 6), add the protection record's magnitude, telling
   the hero when the protection is its own. */
int add_high_level_value(void far *candidate,
                         qmajik_pool_record far *record,
                         int running_total)
{
    if (selected_actor->temperament >= PROTECTION_WARY_MINIMUM) {
        if (active_record == candidate)
            write_message_line(feel_protected_message);
        return record->magnitude + running_total;
    }
    return running_total;
}

/* Effect-total callback: the counterpart for acting creatures ranked
   3 or below on the chase ladder (temperament <= 3). */
int add_low_level_value(void far *candidate,
                        qmajik_pool_record far *record,
                        int running_total)
{
    if (selected_actor->temperament <= PROTECTION_LOW_MAXIMUM) {
        if (active_record == candidate)
            write_message_line(feel_protected_message);
        return record->magnitude + running_total;
    }
    return running_total;
}
#endif

#undef active_record
#undef selected_record
/* ===== End inlined source: actutil.c ===== */
#undef QMAJIK_SEGMENT
#define create_protection_record make_record
#define link_protection_records insert_node_after
#define mark_protection_position blink_map_position
/* ===== Begin inlined source: protect.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "statdata.h"
/* Definition-driven protection effect recovered from MAJIK.EXE. */

enum protection_effect_rule {
    PROTECTION_PENALTY_MULTIPLIER = -2,
    PROTECTION_BONUS_SHIFT = 1,
    PROTECTION_DURATION_PER_AMOUNT = 6,
    PROTECTION_EXPIRY_CALLBACK = 142
};

extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define protection_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define shared_protection_state shared_game_state


/* Protect the actor with paired to-hit penalty and resistance-bonus
   records. The pair expires after an amount-scaled delay; the actor's
   square blinks '+' and the action reports who was protected. */
int apply_protection(qmajik_actor far *actor,
                     qmajik_pool_record far *source)
{
    qmajik_pool_record far *bonus_effect;
    qmajik_pool_record far *penalty_effect;
    register unsigned int definition;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    penalty_effect = prepend_effect_record(
        actor, protection_definitions[definition].effect_kind, 0,
        source->magnitude * PROTECTION_PENALTY_MULTIPLIER,
        QMAJIK_TAG_TARGET_TO_HIT_MODIFIER,
        QMAJIK_ACTION_CREATED_RECORD_HANDLER(
            &protection_definitions[definition]));
    penalty_effect->flags = QMAJIK_RECORD_RUN_CONTINUES;
    create_event_record(0, actor, (void far *)0, penalty_effect,
                        source->magnitude * PROTECTION_DURATION_PER_AMOUNT,
                        PROTECTION_EXPIRY_CALLBACK, 0);

    bonus_effect = create_protection_record(
        protection_definitions[definition].effect_kind, 0,
        source->magnitude << PROTECTION_BONUS_SHIFT,
        QMAJIK_TAG_EFFECT_PROTECTION,
        QMAJIK_ACTION_CREATED_RECORD_HANDLER(
            &protection_definitions[definition]));
    link_protection_records(penalty_effect, bonus_effect);
    mark_protection_position('+', actor->row, actor->column);

    if (shared_protection_state.hero == actor) {
        write_message_line(protection_player_message);
    } else {
        strcpy(protection_message_buffer,
                                 protection_prefix);
        strcat(protection_message_buffer,
                                  describe_related_owner(actor));
        strcat(protection_message_buffer,
                                  protection_suffix);
        write_message_line(protection_message_buffer);
    }
    return 1;
}
/* ===== End inlined source: protect.c ===== */
#undef mark_protection_position
#undef link_protection_records
#undef create_protection_record

/* ===== Begin inlined source: linkfx.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Item purification: linked poison/spoil effect removal recovered from MAJIK.EXE. */

typedef qmajik_effect_record purification_effect;



/* Purify the item: strip its poison-source and spoilage effects, then convert
   a poison-finisher effect to the poisoned-item status, run the poisoning
   finisher, and strip it with its companion effect.
   Messages appear only while the hero is the acting record. */
int apply_actor_linked_effects(qmajik_pool_record far *source)
{
    purification_effect far *record;

    record = find_record_by_kind(
        source->contents, QMAJIK_POISON_SOURCE_EFFECT);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_game_state.focus_actor == shared_game_state.hero)
            write_message_line(first_linked_effect_message);
    }

    record = find_record_by_kind(
        source->contents, QMAJIK_SPOILED_ITEM_EFFECT);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_game_state.focus_actor == shared_game_state.hero)
            write_message_line(second_linked_effect_message);
    }

    record = find_record_by_kind(
        source->contents, QMAJIK_POISON_FINISHER_EFFECT);
    if (record != 0) {
        record->kind = QMAJIK_POISONED_ITEM_EFFECT;
        finish_item_poisoning(source, record);
        detach_and_free_object_run(source, record);
        record = find_record_by_kind(
            source->contents, QMAJIK_POISON_ITEM_COMPANION_EFFECT);
        detach_and_free_object_run(source, record);
    }

    if (shared_game_state.focus_actor == shared_game_state.hero)
        write_message_line(linked_effects_complete_message);
    return 1;
}
/* ===== End inlined source: linkfx.c ===== */

#define allocated_words word_allocated_words
#define guarded_record effect_guarded_record
#define positioned_record effect_positioned_record
#define target_detail effect_target_detail
#define targeted_record effect_targeted_record
#define value_record effect_value_record
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: recops.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Effect-handler wrappers around record creation and dispatch
   recovered from MAJIK.EXE. */

typedef qmajik_actor positioned_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Compute the compass direction from one record's square to another's;
   the result is discarded here. */
QMAJIK_RECORD_DELTA_RETURN apply_record_delta(
    positioned_record far *from, positioned_record far *to)
{
    QMAJIK_RETURN_RECORD_DELTA(direction_from_delta(
        (unsigned)to->row - (unsigned)from->row,
        (unsigned)to->column - (unsigned)from->column));
}
#endif

/* A twenty-byte pool record seen as its ten words (catalog 1): word 4
   is the kind, 5 the handler, 7 the tag, 8 the strength, 9 the
   magnitude; words 0..3 are the two chain links. */
struct allocated_words {
    int words[10];
};


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Allocate a pool record and fill its header (image 0x21C29; catalog
   MAKE_RECORD), clearing both chain links. */
void far *make_record(kind, strength, magnitude, tag, handler)
int kind;
int strength;
int magnitude;
int tag;
int handler;
{
    struct allocated_words far *record;

    record = allocate_pool_record();
    record->words[4] = kind;
    record->words[8] = strength;
    record->words[9] = magnitude;
    record->words[7] = tag;
    record->words[5] = handler;
    record->words[1] = 0;
    record->words[0] = 0;
    record->words[3] = 0;
    record->words[2] = 0;
    return record;
}
#endif
#endif

typedef qmajik_actor targeted_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_PARLEY
/* A creature's stealth (image 0x34F95; catalog STEALTH): the stealth
   trait byte plus the total of its kind-0x410 effects. */
int effective_seeing(targeted_record far *record)
{
    register int effective_concealment;

    effective_concealment = record->stats->stealth;
    effective_concealment = total_actor_effect(
        record, QMAJIK_TAG_SEEING, effective_concealment);
    return effective_concealment;
}
#endif

/* Contextual name for the canonical value-carrying effect. */
typedef qmajik_effect_record value_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Attach an item-use action effect carrying the
   source record's magnitude. */
int create_record_effect(void far *owner,
                         value_record far *record)
{
    attach_item_effect(
        owner, QMAJIK_EFFECT_ITEM_USE_ACTION, 0, record->magnitude,
        QMAJIK_TAG_ITEM_USE, QMAJIK_HANDLER_ITEM_USE_ACTION);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Definition-handler wrapper: dispatch the item action for the acting
   creature (DGROUP+0x135, 0x406A5); the target words pushed by the
   dispatch are unread, the item pointer words are forwarded. */
int dispatch_acting_item_success(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS

/* Same success-reporting dispatch, emitted in the item-effect segment. */
int dispatch_acting_item_success_alt(void far *unused_target,
                                     qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define acting_creature \
    (*(void far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
/* The zero-returning sibling of the wrappers above. */
int dispatch_acting_item_failure(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(acting_creature, item);
    return 0;
}
#undef acting_creature
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
enum guarded_effect_rule {
    GUARDED_EFFECT_MASTER_INDEX = 20
};

/* Unless the creature is gone, attach master variant 20 with the
   pre-action tag and guarded-effect handler, carrying the source record's
   magnitude. */
int apply_guarded_effect(qmajik_actor far *record,
                         value_record far *source_effect)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    prepend_effect_record(
        record, QMAJIK_MASTER_VARIANT_KIND(GUARDED_EFFECT_MASTER_INDEX), 0,
        source_effect->magnitude, QMAJIK_TAG_PRE_ACTION_PHASE,
        QMAJIK_HANDLER_GUARDED_EFFECT);
    return 0;
}
#endif
/* ===== End inlined source: recops.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef value_record
#undef targeted_record
#undef target_detail
#undef positioned_record
#undef guarded_record
#undef allocated_words

#define actor_record drain_actor_record
#define map_cell drain_map_cell
#define map_row drain_map_row
#define shared_map_state_record drain_shared_map_state_record
#define source_effect drain_source_effect
/* ===== Begin inlined source: objdrain.c ===== */
#include "qapi.h"
#include "records.h"
#include "gstate.h"
#include "statdata.h"
/* Spoiled-food drain on the square's occupant recovered from MAJIK.EXE. */

enum spoiled_food_drain_rule {
    QMAJIK_SPOILED_FOOD_DICE_BASE = 1,
    QMAJIK_SPOILED_FOOD_DICE_COUNT = 1,
    QMAJIK_SPOILED_FOOD_DICE_FACES = 10
};
extern unsigned char floor_list_table;
/* The creature list table at 0x40ace (the anchor public sits at 0x40aca). */
#define creature_lists \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))


/* Make whoever stands on the square eat the spoiled food: report it,
   drain d10 hit points (dying below zero), and poison the eater when the
   drain strength beats its level.  "sd1" is the debug marker for an
   empty square. */
int drain_positioned_actor(qmajik_item far *position,
                           qmajik_pool_record far *source)
{
    qmajik_actor far *actor;

    actor = creature_lists[
        shared_game_state.grid[position->row][position->column].creature];
    if (actor == 0) {
        write_message_line(object_missing_message);
        return 0;
    }
    if (shared_game_state.hero == actor)
        write_message_line(object_self_message);
    else
        write_message_line(object_other_message);

    actor->stats->hit_points -= roll_dice_total(
        QMAJIK_SPOILED_FOOD_DICE_BASE, QMAJIK_SPOILED_FOOD_DICE_COUNT,
        QMAJIK_SPOILED_FOOD_DICE_FACES);
    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }
    if (source->magnitude > actor->level)
        apply_poison_damage(actor, source);
    return 0;
}
/* ===== End inlined source: objdrain.c ===== */
#undef shared_map_state
#undef source_effect
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef actor_record

#define create_effect_record make_record
#define link_effect_records insert_node_after
/* ===== Begin inlined source: poisonfx.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Poison application, cure, damage, and item finishing recovered from MAJIK.EXE. */

enum poison_layout {
    POISON_VARIANT_PREFIX_BYTES = 4,
    POISON_VARIANT_GLYPH_TAIL_BYTES = 3
};

enum poison_identity {
    POISON_RESISTANCE_EFFECT = 50,
    POISON_VARIANT_MARKER_EFFECT = 28,
    POISON_ITEM_PRIMARY_HANDLER = 164,
    POISON_ITEM_LINKED_HANDLER = 57,
    POISON_ACTOR_HANDLER = 38,
    POISON_EXPIRY_EVENT = 142
};

enum poison_rule {
    POISON_RECORD_ENABLED = 1,
    POISON_INITIAL_STRENGTH_DIVISOR = 3,
    POISON_INITIAL_STRENGTH_BONUS = 1,
    POISON_DURATION_PER_STRENGTH = 10,
    POISON_MONSTER_RESISTANCE_MULTIPLIER = 3,
    POISON_MAXIMUM_RESISTANCE_PERCENT = 100,
    POISON_DAMAGE_DICE = 1,
    POISON_DAMAGE_STRENGTH_DIVISOR = 5,
    POISON_DAMAGE_SIDES_BONUS = 1,
    POISON_DAMAGE_ROLL_BONUS = 3,
    POISON_REMINDER_ROLL = 20,
    POISON_REMINDER_LIMIT = 7
};

typedef int poison_resistance_percent;

/* One 33-byte master variant entry (table at 0x4ca50, catalog section 7);
   the three effect words drive the created record. */
struct item_definition {
    char variant_head[POISON_VARIANT_PREFIX_BYTES];
                                        /* +0x00: role not yet recovered */
    int glyph;                         /* +0x04: the variant's glyph word */
    char glyph_tail[POISON_VARIANT_GLYPH_TAIL_BYTES];
                                        /* +0x06: role not yet recovered */
    int expiry_flags;                  /* +0x09 */
    int strength;                      /* +0x0b */
    int variant_handler;               /* +0x0d */
    int on_lying_kind;                 /* +0x0f: effect run while lying on the ground */
    int effect_type;                   /* +0x11: trailing word of the created effect */
    int always_kind;                   /* +0x13: effect run either way */
    int effect_kind;                   /* +0x15: the effect kind this variant applies */
    int effect_class;                  /* +0x17: tag word of the created effect */
    int duration;                      /* +0x19: base duration of the effect */
    char far *gone_text;               /* +0x1b: expiry/status text */
    int variant_tail;                  /* +0x1f: role not yet recovered */
};

extern unsigned char floor_list_table;
/* The creature list table at 0x40ace (the anchor public sits at 0x40aca). */
#define cell_creature_lists \
    (*(void far * far * far *)(&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define item_definitions \
    ((struct item_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))


/* Attach the two-record item poison effect.  The first record runs during item
   use; its linked record runs during item impact.  Both carry the source's
   poison strength. */
int create_poison_effects(void far *owner, qmajik_effect_record far *source)
{
    qmajik_effect_record far *primary_effect;
    qmajik_effect_record far *linked_effect;

    primary_effect = attach_item_effect(owner, QMAJIK_EFFECT_POISON, 0,
                                source->magnitude, QMAJIK_TAG_ITEM_USE,
                                POISON_ITEM_PRIMARY_HANDLER);
    primary_effect->flags = POISON_RECORD_ENABLED;
    linked_effect = create_effect_record(QMAJIK_EFFECT_POISON, 0,
                                source->magnitude,
                                QMAJIK_TAG_ITEM_IMPACT,
                                POISON_ITEM_LINKED_HANDLER);
    link_effect_records(primary_effect, linked_effect);
    write_message_line(poison_effect_message);
    return 0;
}

/* Run the poison damage against whatever creature stands on the record's
   square; "ap1" is the debug marker for an empty square. */
int apply_action_at_position(qmajik_item far *position,
                             qmajik_effect_record far *source)
{
    void far *object;
    int damage_result;

    object = cell_creature_lists[
        shared_game_state.grid[position->row][position->column].creature];
    if (object == 0) {
        write_message_line(missing_object_message);
        return 0;
    }
    damage_result = apply_poison_damage(object, source);
    return damage_result;
}

/* Poison the owner unless poison resistance blocks it.  The stored strength is
   one plus a third of the source strength, and its expiry delay is ten turns
   per stored point. */
int apply_poison(qmajik_actor far *owner,
                 qmajik_effect_record far *source)
{
    qmajik_effect_record far *poison;

    if (shared_game_state.hero == owner) {
        write_message_line(you_are_poisoned_message);
        if (find_record_by_kind(owner->effects,
                                POISON_RESISTANCE_EFFECT) != 0) {
            write_message_line(you_resist_poison_message);
            return 1;
        }
    } else {
        write_message_line(poison_effect_message);
        if (find_record_by_kind(owner->effects,
                                POISON_RESISTANCE_EFFECT) != 0) {
            write_message_line(it_resists_poison_message);
            return 1;
        }
    }

    poison = prepend_effect_record(
        owner, QMAJIK_EFFECT_POISON, 0,
        source->magnitude / POISON_INITIAL_STRENGTH_DIVISOR +
            POISON_INITIAL_STRENGTH_BONUS,
        QMAJIK_TAG_PRE_ACTION_PHASE, POISON_ACTOR_HANDLER);
    create_event_record(0, owner, (void far *)0, poison,
                        poison->magnitude * POISON_DURATION_PER_STRENGTH,
                        POISON_EXPIRY_EVENT, 0);
    return 1;
}

/* Consume the source's amount against the owner's poison records.  Exhausted
   records are removed with a cure message (shown when
   visible), a partly-drained one is reduced instead. */
int cure_poison(qmajik_actor far *owner,
                qmajik_effect_record far *source)
{
    qmajik_effect_record far *poison;
    register int remaining;

    remaining = source->magnitude;
    goto find_next;

consume_record:
    if (poison->magnitude - remaining <= 0)
        goto remove_record;
    goto reduce_record;

remove_record:
    remaining = remaining - poison->magnitude;
    detach_and_free_effect(owner, poison);
    if (shared_game_state.hero == owner) {
        write_message_line(you_are_cured_message);
    } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       owner->row, owner->column) != 0) {
        write_message_line(it_is_cured_message);
    }

find_next:
    poison = find_record_by_kind(owner->effects, QMAJIK_EFFECT_POISON);
    goto test_record;

reduce_record:
    write_message_line(poison_reduced_message);
    poison->magnitude -= remaining;
    poison = 0;

test_record:
    if (poison != 0 && remaining > 0)
        goto consume_record;
    return 1;
}

/* Apply one poison tick.  Monster resistance is tripled and all resistance is
   capped at 100 percent.  A failed resistance roll deals damage scaled by the
   unresisted percentage; the hero periodically receives a reminder. */
int apply_poison_damage(qmajik_actor far *owner,
                        qmajik_effect_record far *source)
{
    poison_resistance_percent resistance;

    if ((owner->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    if ((resistance = count_effect_amount(
             owner, POISON_RESISTANCE_EFFECT)) == 0)
        goto apply_damage;
    if (shared_game_state.hero != owner)
        resistance = resistance * POISON_MONSTER_RESISTANCE_MULTIPLIER;
    resistance = resistance > POISON_MAXIMUM_RESISTANCE_PERCENT
                     ? POISON_MAXIMUM_RESISTANCE_PERCENT
                     : resistance;
    if (random_below(QMAJIK_PERCENT_ROLL_FACES) < resistance) {
        if (shared_game_state.hero == owner)
            write_message_line(you_resist_poison_message);
        return 0;
    }

apply_damage:
    owner->stats->hit_points -=
        roll_dice_total(POISON_DAMAGE_DICE,
                        source->magnitude / POISON_DAMAGE_STRENGTH_DIVISOR +
                            POISON_DAMAGE_SIDES_BONUS,
                        POISON_DAMAGE_ROLL_BONUS) *
        (POISON_MAXIMUM_RESISTANCE_PERCENT - resistance) /
        POISON_MAXIMUM_RESISTANCE_PERCENT;

    if (shared_game_state.hero == owner &&
        random_below(POISON_REMINDER_ROLL) < POISON_REMINDER_LIMIT) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        write_message_line(still_poisoned_message);
    }

    if (owner->stats->hit_points < 0) {
        if (shared_game_state.hero == owner) {
            write_message_line(you_die_message);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       owner->row, owner->column) != 0) {
            write_message_line(it_dies_message);
        }
        destroy_actor(owner);
        return 1;
    }
    return 0;
}

/* Finish poisoning an item: unless the item already carries the
   variant's effect kind, attach it (kind, class, and type words from the
   33-byte master variant entry) plus a linked marker naming the variant. */
int finish_item_poisoning(qmajik_pool_record far *owner,
                          qmajik_effect_record far *item)
{
    qmajik_effect_record far *poison_effect;
    qmajik_effect_record far *variant_marker;
    register unsigned int kind;

    kind = item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (find_record_by_kind(owner->contents,
                             item_definitions[kind].effect_kind) != 0)
        return 0;

    poison_effect = attach_item_effect(owner, item_definitions[kind].effect_kind,
                                0, item->magnitude,
                                item_definitions[kind].effect_class,
                                item_definitions[kind].effect_type);
    poison_effect->flags = POISON_RECORD_ENABLED;
    variant_marker = create_effect_record(
        POISON_VARIANT_MARKER_EFFECT, 0, POISON_RECORD_ENABLED, kind, 0);
    link_effect_records(poison_effect, variant_marker);
    return 1;
}
/* ===== End inlined source: poisonfx.c ===== */
#undef link_effect_records
#undef create_effect_record

/* ===== Begin inlined source: poison.c ===== */
#include "qapi.h"
#include "items.h"
#include "statdata.h"
/* Item-poisoning action recovered from MAJIK.EXE. */



/* Poison the item outright: attach the poison and record effects, turn
   the treated effect into the poisoned-item status, run the poisoning
   finisher, and strip the leftover companion effect. */
int poison_item(qmajik_item far *owner, qmajik_effect_record far *item)
{
    create_poison_effects(owner, item);
    create_record_effect(owner, item);
    item->kind = QMAJIK_POISONED_ITEM_EFFECT;
    finish_item_poisoning(owner, item);

    item = find_record_by_kind(owner->effects,
                               QMAJIK_POISON_ITEM_COMPANION_EFFECT);
    if (item != 0)
        detach_and_free_object_run(owner, item);
    write_message_line(poisoned_item_message);
    return 0;
}
/* ===== End inlined source: poison.c ===== */
#define start_actor_fleeing create_directional_fear_action
/* ===== Begin inlined source: fear.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Fear application, resistance, and reduction recovered from MAJIK.EXE. */

typedef qmajik_effect_owner fear_owner;

/* Contextual name for the canonical fear effect. */
typedef qmajik_effect_record fear_record;

typedef qmajik_actor fear_actor;

enum fear_rule {
    FEAR_ROLL_FACES = 100,
    FEAR_DURATION_PER_POINT = 3,
    FEAR_FLEE_THRESHOLD = 75
};



/* Consume the item's amount against the owner's fear records,
   removing exhausted ones, and report whether any fear remains. */
int reduce_fear(fear_owner far *owner, fear_record far *item)
{
    fear_record far *record;
    int remaining = item->magnitude;

    record = find_record_by_kind(owner->effects, QMAJIK_EFFECT_FEAR);
    while (record != 0 && remaining > 0) {
        remaining = remaining - record->magnitude;
        if (remaining >= 0) {
            detach_and_free_effect(owner, record);
            record = find_record_by_kind(owner->effects, QMAJIK_EFFECT_FEAR);
        }
        else
            record->magnitude -= item->magnitude;
    }
    if (record == 0)
        write_message_line(no_fear_message);
    else
        write_message_line(less_fear_message);
    return 0;
}

/* Roll d100 + modifier against the actor's fear resistance (its resistance
   effect total plus its level); on success report the shrug when visible
   and return 1. */
int resist_fear(fear_actor far *actor, int modifier)
{
    register int resistance;

    resistance = count_effect_amount(actor, QMAJIK_EFFECT_FEAR_RESISTANCE);
    resistance += actor->level;
    if (random_below(FEAR_ROLL_FACES) + modifier < resistance) {
        if (shared_game_state.hero != actor &&
            find_visible_actor(shared_game_state.hero->row,
                              shared_game_state.hero->column,
                              actor->row, actor->column) == 0)
            return 1;

        if (shared_game_state.hero == actor)
            strcpy(fear_message_buffer, player_subject);
        else
            strcpy(fear_message_buffer, other_subject);
        strcat(fear_message_buffer, resisted_running_message);
        write_message_line(fear_message_buffer);
        return 1;
    }
    return 0;
}

/* Unless resisted, attach a fear record that expires after
   amount*3 turns, report it when visible, and once the
   fear total passes 75 start the actor fleeing unless it already runs
   flee action). */
int apply_fear(fear_actor far *actor,
               fear_record far *source)
{
    fear_record far *fear;
    register int total;

    if (resist_fear(actor, 0) == 0) {
        fear = prepend_effect_record(
            actor, QMAJIK_EFFECT_FEAR, 0, source->magnitude, 0, 0);
        create_event_record(0, actor, (void far *)0, fear,
                            source->magnitude * FEAR_DURATION_PER_POINT,
                            QMAJIK_EFFECT_EXPIRY_CALLBACK, 0);

        if (shared_game_state.hero == actor ||
            find_visible_actor(shared_game_state.hero->row,
                              shared_game_state.hero->column,
                              actor->row, actor->column) != 0) {
            if (shared_game_state.hero == actor)
                strcpy(fear_message_buffer, player_subject);
            else
                strcpy(fear_message_buffer, other_subject);
            strcat(fear_message_buffer, more_afraid_message);
            write_message_line(fear_message_buffer);
        }

        total = count_effect_amount(actor, QMAJIK_EFFECT_FEAR);
        if (total > FEAR_FLEE_THRESHOLD) {
            if ((fear = find_record_by_kind(
                     actor->effects, QMAJIK_EFFECT_FLEE_ACTION)) == 0)
                start_actor_fleeing(actor, source);
        }
    } else if (shared_game_state.hero == actor) {
        write_message_line(courageous_message);
    }
    return 1;
}
/* ===== End inlined source: fear.c ===== */
#undef start_actor_fleeing
#undef shared_fear_state

/* ---- next historical module of the C21B30 translation unit ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

#include "gstate.h"
/* Contiguous default-frame modules at the end of C21B3. */

extern unsigned char video_class;

/* ===== Begin inlined source: relact.c ===== */
/* Actor half of relocate.c (relocate_actor), recovered from MAJIK.EXE. */
#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: relocate.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor relocation and display repair recovered from MAJIK.EXE. */

#include "relocdef.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Teleport a map feature to a random accepting square at least ten rows
   and columns away, marking its old square for redraw. */
int relocate_feature_distant(relocated_feature far *feature)
{
    int old_row;
    int old_column;
    register int row;
    register int column;

    old_row = feature->row;
    old_column = feature->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_object_chain(feature);
    relocate_feature_screen[old_row][old_column].flags |=
        QMAJIK_DISPLAY_CELL_CHANGED;

    row = column = -1;
    while (abs(row - old_row) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
           abs(column - old_column) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
           position_in_bounds(row, column) == 0 ||
           cell_accepts_object(row, column) == 0) {
        row = random_below(RELOCATION_FEATURE_ROW_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
        column = random_below(RELOCATION_FEATURE_COLUMN_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
    }
    place_on_map(row, column, feature);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
static char relocate_target_prompt[] = "teleport to where? (hit any key)";
char relocate_missing_text[] = "sorry...";
char relocate_depart_text[] = "you teleport away";

/* Teleport the actor.  A hero who both acts and carries a kind-0x8a
   effect (controlled teleport) may pick the square; otherwise - or when
   the pick is refused with "sorry..." - a random accepting square at
   least ten rows and columns away is used.  A teleporting hero's old
   square is repainted from the saved image and the view re-centered. */
int relocate_actor(qmajik_actor far *actor)
{
    int new_row;
    int new_column;
    int old_glyph;
    int far *row_pointer;
    int far *column_pointer;
    register int old_row;
    register int old_column;

    if (relocate_focus == actor && relocate_hero == actor &&
        find_record_by_kind(actor->effects, QMAJIK_EFFECT_GROUP_TELEPORT) != 0) {
        write_message_line(relocate_target_prompt);
        read_key_code();
        row_pointer = &new_row;
        column_pointer = &new_column;
        *row_pointer = actor->row;
        *column_pointer = actor->column;
        pick_map_target(actor, row_pointer, column_pointer);
        new_row = *row_pointer;
        new_column = *column_pointer;
        if (cell_accepts_object(new_row, new_column) == 0) {
            new_row = 0;
            new_column = 0;
            write_message_line(relocate_missing_text);
            goto choose_random_position;
        } else {
            play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
            detach_actor_from_cell(actor);
            goto place_actor;
        }
    }

choose_random_position:
    old_row = actor->row;
    old_column = actor->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_actor_from_cell(actor);

    if (relocate_hero == actor) {
        moveto((old_row - relocate_view_top + 1) * relocate_cell_width,
                             (old_column - relocate_view_left + 1) *
                                 relocate_cell_height);
        old_glyph = map_cell_glyph(old_row, old_column);
        if (position_is_in_view(old_row, old_column) != 0) {
            putimage(
                (old_row - relocate_view_top + 1) * relocate_cell_width,
                (old_column - relocate_view_left + 1) * relocate_cell_height,
                relocate_wipe_image, 0);
            relocate_glyph_echo = old_glyph;
            draw_game_text(0, (char far *)&relocate_glyph_echo);
        }
        write_message_line(relocate_depart_text);
        relocate_screen[old_row][old_column].glyph = old_glyph;
    }
    relocate_screen[old_row][old_column].flags |=
        QMAJIK_DISPLAY_CELL_CHANGED;

    do {
        new_row = random_below(RELOCATION_ACTOR_ROW_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
        new_column = random_below(RELOCATION_ACTOR_COLUMN_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
    } while (abs(new_row - old_row) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
             abs(new_column - old_column) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
             position_in_bounds(new_row, new_column) == 0 ||
             cell_accepts_object(new_row, new_column) == 0);

place_actor:
    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
    place_cell_payload(new_row, new_column, actor);

    if (relocate_hero == actor) {
        if (record_is_in_view(relocate_hero) == 0)
            adjust_scrolling_view(relocate_hero->row, relocate_hero->column,
                                 0, RELOCATION_VIEW_ADJUSTMENT_MODE,
                                 relocate_hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
#endif
/* ===== End inlined source: relocate.c ===== */
/* ===== End inlined source: relact.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
/* ===== Begin inlined source: itemsucc.c ===== */
/* Item-action dispatch that reports success to its definition handler. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_STATUS_EFFECTS
#define QMAJIK_PART QMAJIK_PART_TERTIARY
/* ===== Begin inlined source: recops.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Effect-handler wrappers around record creation and dispatch
   recovered from MAJIK.EXE. */

typedef qmajik_actor positioned_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Compute the compass direction from one record's square to another's;
   the result is discarded here. */
QMAJIK_RECORD_DELTA_RETURN apply_record_delta(
    positioned_record far *from, positioned_record far *to)
{
    QMAJIK_RETURN_RECORD_DELTA(direction_from_delta(
        (unsigned)to->row - (unsigned)from->row,
        (unsigned)to->column - (unsigned)from->column));
}
#endif

/* A twenty-byte pool record seen as its ten words (catalog 1): word 4
   is the kind, 5 the handler, 7 the tag, 8 the strength, 9 the
   magnitude; words 0..3 are the two chain links. */
struct allocated_words {
    int words[10];
};


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Allocate a pool record and fill its header (image 0x21C29; catalog
   MAKE_RECORD), clearing both chain links. */
void far *make_record(kind, strength, magnitude, tag, handler)
int kind;
int strength;
int magnitude;
int tag;
int handler;
{
    struct allocated_words far *record;

    record = allocate_pool_record();
    record->words[4] = kind;
    record->words[8] = strength;
    record->words[9] = magnitude;
    record->words[7] = tag;
    record->words[5] = handler;
    record->words[1] = 0;
    record->words[0] = 0;
    record->words[3] = 0;
    record->words[2] = 0;
    return record;
}
#endif
#endif

typedef qmajik_actor targeted_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_PARLEY
/* A creature's stealth (image 0x34F95; catalog STEALTH): the stealth
   trait byte plus the total of its kind-0x410 effects. */
int effective_seeing(targeted_record far *record)
{
    register int effective_concealment;

    effective_concealment = record->stats->stealth;
    effective_concealment = total_actor_effect(
        record, QMAJIK_TAG_SEEING, effective_concealment);
    return effective_concealment;
}
#endif

/* Contextual name for the canonical value-carrying effect. */
typedef qmajik_effect_record value_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Attach an item-use action effect carrying the
   source record's magnitude. */
int create_record_effect(void far *owner,
                         value_record far *record)
{
    attach_item_effect(
        owner, QMAJIK_EFFECT_ITEM_USE_ACTION, 0, record->magnitude,
        QMAJIK_TAG_ITEM_USE, QMAJIK_HANDLER_ITEM_USE_ACTION);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Definition-handler wrapper: dispatch the item action for the acting
   creature (DGROUP+0x135, 0x406A5); the target words pushed by the
   dispatch are unread, the item pointer words are forwarded. */
int dispatch_acting_item_success(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS

/* Same success-reporting dispatch, emitted in the item-effect segment. */
int dispatch_acting_item_success_alt(void far *unused_target,
                                     qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define acting_creature \
    (*(void far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
/* The zero-returning sibling of the wrappers above. */
int dispatch_acting_item_failure(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(acting_creature, item);
    return 0;
}
#undef acting_creature
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
enum guarded_effect_rule {
    GUARDED_EFFECT_MASTER_INDEX = 20
};

/* Unless the creature is gone, attach master variant 20 with the
   pre-action tag and guarded-effect handler, carrying the source record's
   magnitude. */
int apply_guarded_effect(qmajik_actor far *record,
                         value_record far *source_effect)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    prepend_effect_record(
        record, QMAJIK_MASTER_VARIANT_KIND(GUARDED_EFFECT_MASTER_INDEX), 0,
        source_effect->magnitude, QMAJIK_TAG_PRE_ACTION_PHASE,
        QMAJIK_HANDLER_GUARDED_EFFECT);
    return 0;
}
#endif
/* ===== End inlined source: recops.c ===== */
/* ===== End inlined source: itemsucc.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
/* ===== Begin inlined source: relfeat.c ===== */
/* Feature half of relocate.c (relocate_feature_distant), recovered from MAJIK.EXE. */
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: relocate.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor relocation and display repair recovered from MAJIK.EXE. */

#include "relocdef.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Teleport a map feature to a random accepting square at least ten rows
   and columns away, marking its old square for redraw. */
int relocate_feature_distant(relocated_feature far *feature)
{
    int old_row;
    int old_column;
    register int row;
    register int column;

    old_row = feature->row;
    old_column = feature->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_object_chain(feature);
    relocate_feature_screen[old_row][old_column].flags |=
        QMAJIK_DISPLAY_CELL_CHANGED;

    row = column = -1;
    while (abs(row - old_row) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
           abs(column - old_column) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
           position_in_bounds(row, column) == 0 ||
           cell_accepts_object(row, column) == 0) {
        row = random_below(RELOCATION_FEATURE_ROW_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
        column = random_below(RELOCATION_FEATURE_COLUMN_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
    }
    place_on_map(row, column, feature);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
static char relocate_target_prompt[] = "teleport to where? (hit any key)";
char relocate_missing_text[] = "sorry...";
char relocate_depart_text[] = "you teleport away";

/* Teleport the actor.  A hero who both acts and carries a kind-0x8a
   effect (controlled teleport) may pick the square; otherwise - or when
   the pick is refused with "sorry..." - a random accepting square at
   least ten rows and columns away is used.  A teleporting hero's old
   square is repainted from the saved image and the view re-centered. */
int relocate_actor(qmajik_actor far *actor)
{
    int new_row;
    int new_column;
    int old_glyph;
    int far *row_pointer;
    int far *column_pointer;
    register int old_row;
    register int old_column;

    if (relocate_focus == actor && relocate_hero == actor &&
        find_record_by_kind(actor->effects, QMAJIK_EFFECT_GROUP_TELEPORT) != 0) {
        write_message_line(relocate_target_prompt);
        read_key_code();
        row_pointer = &new_row;
        column_pointer = &new_column;
        *row_pointer = actor->row;
        *column_pointer = actor->column;
        pick_map_target(actor, row_pointer, column_pointer);
        new_row = *row_pointer;
        new_column = *column_pointer;
        if (cell_accepts_object(new_row, new_column) == 0) {
            new_row = 0;
            new_column = 0;
            write_message_line(relocate_missing_text);
            goto choose_random_position;
        } else {
            play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
            detach_actor_from_cell(actor);
            goto place_actor;
        }
    }

choose_random_position:
    old_row = actor->row;
    old_column = actor->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_actor_from_cell(actor);

    if (relocate_hero == actor) {
        moveto((old_row - relocate_view_top + 1) * relocate_cell_width,
                             (old_column - relocate_view_left + 1) *
                                 relocate_cell_height);
        old_glyph = map_cell_glyph(old_row, old_column);
        if (position_is_in_view(old_row, old_column) != 0) {
            putimage(
                (old_row - relocate_view_top + 1) * relocate_cell_width,
                (old_column - relocate_view_left + 1) * relocate_cell_height,
                relocate_wipe_image, 0);
            relocate_glyph_echo = old_glyph;
            draw_game_text(0, (char far *)&relocate_glyph_echo);
        }
        write_message_line(relocate_depart_text);
        relocate_screen[old_row][old_column].glyph = old_glyph;
    }
    relocate_screen[old_row][old_column].flags |=
        QMAJIK_DISPLAY_CELL_CHANGED;

    do {
        new_row = random_below(RELOCATION_ACTOR_ROW_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
        new_column = random_below(RELOCATION_ACTOR_COLUMN_ROLL_FACES) +
            RELOCATION_COORDINATE_BASE;
    } while (abs(new_row - old_row) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
             abs(new_column - old_column) < RELOCATION_MINIMUM_AXIS_DISTANCE ||
             position_in_bounds(new_row, new_column) == 0 ||
             cell_accepts_object(new_row, new_column) == 0);

place_actor:
    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
    place_cell_payload(new_row, new_column, actor);

    if (relocate_hero == actor) {
        if (record_is_in_view(relocate_hero) == 0)
            adjust_scrolling_view(relocate_hero->row, relocate_hero->column,
                                 0, RELOCATION_VIEW_ADJUSTMENT_MODE,
                                 relocate_hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
#endif
/* ===== End inlined source: relocate.c ===== */
/* ===== End inlined source: relfeat.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
/* ===== Begin inlined source: phase.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Random actor phase-away relocation recovered from MAJIK.EXE. */

#define phase_shared shared_game_state
#define phase_screen                                                \
    (*(qmajik_display_runtime far *)                                 \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;

static char phase_message[] = "you phase away";

/* Teleport the actor to a random accepting square within ten rows and
   columns: detach it (repainting a phasing hero's old square from the
   saved image), clear mode bit 4, place it, and re-center a phasing
   hero's view. */
int phase_actor_away(qmajik_actor far *actor)
{
    int selected_row;
    int selected_column;
    int display_code;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_actor_from_cell(actor);

    if (phase_shared.hero == actor) {
        moveto(
            (row - phase_shared.view_top + 1) * phase_screen.cell_width,
            (column - phase_shared.view_left + 1) *
                phase_screen.cell_height);
        display_code = map_cell_glyph(row, column);
        if (position_is_in_view(row, column) != 0) {
            putimage(
                (row - phase_shared.view_top + 1) * phase_screen.cell_width,
                (column - phase_shared.view_left + 1) *
                    phase_screen.cell_height,
                phase_shared.view_wipe_image, 0);
            phase_shared.glyph_echo.bytes[0] = (unsigned char)display_code;
            draw_game_text(0, &phase_shared.glyph_echo.bytes[0]);
        }
        write_message_line(phase_message);
        phase_shared.screen_cells[row][column].glyph =
            (unsigned char)display_code;
    }

    phase_shared.screen_cells[row][column].flags |= 1;
    selected_row = selected_column = -1;
    while (abs(selected_row - row) > 10 ||
           abs(selected_column - column) > 10 ||
           position_in_bounds(selected_row, selected_column) == 0 ||
           cell_accepts_object(selected_row, selected_column) == 0) {
        selected_row = random_below(100);
        selected_column = random_below(50);
    }

    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
    place_cell_payload(selected_row, selected_column, actor);
    if (phase_shared.hero == actor) {
        if (record_is_in_view(phase_shared.hero) == 0)
            adjust_scrolling_view(
                phase_shared.hero->row,
                phase_shared.hero->column,
                0, 4, phase_shared.hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
/* ===== End inlined source: phase.c ===== */
