#define QMAJIK_TURBO_CALL_HEADER "godcall.h"
#include "qapi.h"
#include "qconst.h"
#include "deities.h"
#include "goddata.h"
/* Deity, prayer, calendar, and world-tick translation unit, recovered from
   MAJIK.EXE: the deity/prayer system, the deity-favor world tick, the
   calendar clock, and its day-night and full-moon passes. */

/* The nine deities, each starting at fifty favor. */
qmajik_deity shared_deity_events[QMAJIK_DEITY_COUNT] = {
    {prayer_odin_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_zeus_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_freya_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_crom_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_gaia_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_frigga_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_apollo_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_mars_name, QMAJIK_INITIAL_DEITY_FAVOR},
    {prayer_loki_name, QMAJIK_INITIAL_DEITY_FAVOR}
};

/* Which deity is in control of the world (Gaia to begin with). */
int shared_deity_selection = QMAJIK_INITIAL_CONTROLLING_DEITY;

/* Mood text per twenty favor points, angriest first. */
char far *shared_deity_moods[QMAJIK_DEITY_MOOD_COUNT] = {
    mood_angry, mood_irate, mood_concerned,
    mood_noncommittal, mood_pleased, mood_exalted
};

char prayer_odin_name[] = "Odin";
char prayer_zeus_name[] = "Zeus";
char prayer_freya_name[] = "Freya";
char prayer_crom_name[] = "Crom";
char prayer_gaia_name[] = "Gaia";
char prayer_frigga_name[] = "Frigga";
char prayer_apollo_name[] = "Apollo";
char prayer_mars_name[] = "Mars";
char prayer_loki_name[] = "Loki";

char mood_angry[] = " angry";
char mood_irate[] = " irate";
char mood_concerned[] = " concerned about your lack of piety";
char mood_noncommittal[] = " noncommittal";
char mood_pleased[] = " mostly pleased";
char mood_exalted[] = " exalted";

char event_first_warning[] = "your god is in effect";
char event_first_detail[] = "your god is not in effect";
char event_actor_message[] = " is";
char event_happens_message[] = "a voice booms:";
char event_second_warning[] =
    "YOU HAVE OFFENDED ME FOR THE LAST TIME!!!!";
char event_third_warning[] = "I HEAR YOU, OH PIOUS SOUL";
char event_fourth_warning[] = "you can see again!";
char event_fifth_warning[] = "YOU ARE GRANTED A BOON!!";
char event_sixth_warning[] = "TAKE THE TREASURE I GRANT THEE!";
char event_seventh_warning[] = "...and, from out of nowhere,...";
char event_spawn_warning[] = "MY MINION WILL CRUSH YOUR LIFE!!!";

char prayer_prefix[] = "you kneel and pray to ";
char control_suffix[] = " was in control over the world";
char favor_join[] = " was";
char sacrifice_prefix[] = "sacrifice an item to ";
char sacrifice_prompt_suffix[] = "? (y/n)";
char sacrifice_cursed[] = "A POX ON YOU!!!";
char sacrifice_vanished[] =
    "the item vanished with a puff of blue smoke";
char sacrifice_low_value[] = "(a very low value...)";

char deity_message_prefix[] = "the ";
char deity_message_suffix[] = " is praying to ";


/* ===== Begin inlined source: spawn.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "events.h"
/* Periodic level-event seeding recovered from MAJIK.EXE. */

/* The event-queue head at DGROUP+0x131 (flat 0x4_06A1). */
#define event_queue \
    shared_game_state.event_queue
/* The dungeon level at DGROUP+0x120 (flat 0x4_0690). */
#define spawn_dungeon_level \
    shared_game_state.dungeon_level

/* Make sure the level's periodic kind-0x9b event is on the event
   queue, creating it with a period of 700 minus three per level when
   it is missing; past level 50 a faster kind-0xad event (320 minus
   three per level) is queued alongside it. */
int ensure_level_events(void)
{
    qmajik_event_record far *node;

    node = event_queue;
    while (node != 0) {
        if (node->callback == QMAJIK_EVENT_LEVEL_PERIODIC)
            return 0;
        node = node->next;
    }
    create_event_record(700 - spawn_dungeon_level * 3,
                        (void far *)0, (void far *)0, (void far *)0,
                        700 - spawn_dungeon_level * 3,
                        QMAJIK_EVENT_LEVEL_PERIODIC, 0);
    if (spawn_dungeon_level > 50)
        create_event_record(320 - spawn_dungeon_level * 3,
                            (void far *)0, (void far *)0, (void far *)0,
                            320 - spawn_dungeon_level * 3,
                            QMAJIK_EVENT_LEVEL_DEEP, 0);
    return 0;
}
/* ===== End inlined source: spawn.c ===== */
/* ===== Begin inlined source: evtick.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "deities.h"
#include "goddata.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x3AD5A (42D8:00DA).
 *
 * The deity-favor tick: decays every deity's favor but the one in
 * control of the world, lets the controlling deity punish or reward
 * the hero by favor band, strikes or reinforces the world when the
 * hero worships someone else, then picks a new controlling deity and
 * replenishes the creature population toward thirty.  The executable
 * remains the authority for types, expression ordering, and control
 * flow.
 *
 * The hero is handled through the canonical qmajik_actor fields: statistics,
 * stored moves, class, level, position, state, deity, and movement modes.
 */

enum deity_tick_rule {
    DEITY_COUNT = 9,
    DEITY_MOOD_COUNT = 6,
    DEITY_MOOD_FAVOR_BAND = 20,
    DEITY_OMEN_ROLL_FACES = 20,
    DEITY_OMEN_ROLL_UNDER = 11,
    DEITY_DISOWN_FAVOR_BELOW = 5,
    DEITY_DISOWN_ROLL_UNDER = 6,
    DEITY_DISOWN_HIT_POINT_DIVISOR = 8,
    DEITY_REASSURANCE_FAVOR_OVER = 50,
    DEITY_CURE_FAVOR_OVER = 60,
    DEITY_BLESSING_FAVOR_OVER = 70,
    DEITY_REWARD_FAVOR_OVER = 80,
    DEITY_REWARD_STAT_GAIN = 2,
    DEITY_TREASURE_FAVOR_OVER = 95,
    DEITY_TREASURE_ROLL_FACES = 50,
    DEITY_TREASURE_ROLL_UNDER = 26,
    DEITY_TREASURE_LEVEL_DIVISOR = 4,
    DEITY_RIVAL_STRIKE_FAVOR_BELOW = 20,
    DEITY_RIVAL_STRIKE_ROLL_UNDER = 15,
    DEITY_MINION_FAVOR_BELOW = 5,
    DEITY_MINION_ROLL_UNDER = 15,
    DEITY_CREATURE_LEVEL_DIVISOR = 3,
    DEITY_CREATURE_LEVEL_BASE = 1,
    DEITY_REPOPULATION_LEVEL_OVER = 2,
    DEITY_REPOPULATION_TARGET = 30,
    DEITY_REPOPULATION_ROLL_FACES = 50,
    DEITY_REPOPULATION_ROLL_UNDER = 26,
    DEITY_FAVOR_AFTER_EVENT = 50,
    DEITY_BLINDNESS_EFFECT = 48,
    DEITY_BLESSING_VARIANT = 76,
    DEITY_STRIKE_VARIANT = 28
};

enum deity_tick_priest_class {
    DEITY_PRIEST_CLASS_6 = 6,
    DEITY_PRIEST_CLASS_12 = 12,
    DEITY_PRIEST_CLASS_14 = 14,
    DEITY_PRIEST_CLASS_15 = 15,
    DEITY_PRIEST_CLASS_20 = 20,
    DEITY_PRIEST_CLASS_22 = 22,
    DEITY_PRIEST_CLASS_23 = 23
};

#define DEITY_BLESSING_KIND \
    (QMAJIK_MASTER_VARIANT_MARK | DEITY_BLESSING_VARIANT)
#define DEITY_STRIKE_KIND \
    (QMAJIK_MASTER_VARIANT_MARK | DEITY_STRIKE_VARIANT)


/* The hero pointer at DGROUP+0x143 (flat 0x4_06B3). */
#define hero shared_game_state.hero
extern char far *map_actor_heads;
/* The screen/terrain grid at DGROUP+0x13b: two bytes a cell, the
   second carrying the seen (2) and changed (1) bits. */
#define screen_cells shared_game_state.screen_cells
/* Head of the creature list at DGROUP+0x13f (flat 0x4_06AF). */
#define creatures shared_game_state.creature_list
/* The game clock (turn counter) at DGROUP+0x11e (flat 0x4_068E). */
#define game_clock shared_game_state.game_clock
/* spawn.c supplies this alias in the historical aggregate. */

extern char far shared_message_buffer[];

#define event_damage_names shared_deity_moods
#define active_timed_event shared_deity_selection

/* One turn of the deity/world tick; see the header comment.  index
   doubles as the controlling deity's favor after the decay loop and
   as the creature count in the replenishment pass. */
int deity_favor_tick(void)
{
    int far *x_address;
    int far *y_address;
    int x;
    int y;
    qmajik_effect_record far *record;
    qmajik_actor far *new_actor;
    qmajik_actor far *cursor;
    register int index;
    register int player_event;

    player_event = 0;
    for (index = 0; index < DEITY_COUNT; ++index) {
        if (index != active_timed_event) {
            --shared_deity_events[index].favor;
            shared_deity_events[index].favor = shared_deity_events[index].favor < 0
                ? 0 : shared_deity_events[index].favor;
        }
    }

    index = shared_deity_events[active_timed_event].favor;
    if (hero->temperament == active_timed_event)
        player_event = 1;

    /* Priestly character classes hear whose god rules and its mood. */
    if (random_below(DEITY_OMEN_ROLL_FACES) < DEITY_OMEN_ROLL_UNDER &&
        (hero->variant == DEITY_PRIEST_CLASS_6 ||
         hero->variant == DEITY_PRIEST_CLASS_12 ||
         hero->variant == DEITY_PRIEST_CLASS_14 ||
         hero->variant == DEITY_PRIEST_CLASS_15 ||
         hero->variant == DEITY_PRIEST_CLASS_20 ||
         hero->variant == DEITY_PRIEST_CLASS_22 ||
         hero->variant == DEITY_PRIEST_CLASS_23)) {
        if (player_event)
            write_message_line(event_first_warning);
        else
            write_message_line(event_first_detail);
        strcpy(shared_message_buffer,
               shared_deity_events[active_timed_event].name);
        strcat(shared_message_buffer, event_actor_message);
        strcat(shared_message_buffer, event_damage_names[index / DEITY_MOOD_FAVOR_BAND]);
        write_message_line(shared_message_buffer);
    }

    if (player_event) {
        /* Favor under five: the god disowns the hero — an eighth off
           the maximum hit points and a new deity assigned at random. */
        if (index < DEITY_DISOWN_FAVOR_BELOW &&
            random_below(DEITY_OMEN_ROLL_FACES) <
                DEITY_DISOWN_ROLL_UNDER) {
            play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
            write_message_line(event_happens_message);
            write_message_line(event_second_warning);
            while ((hero->temperament =
                    (unsigned char)(random_below(DEITY_COUNT) - 1)) ==
                active_timed_event)
                ;
            hero->stats->maximum_hit_points -=
                hero->stats->maximum_hit_points /
                    DEITY_DISOWN_HIT_POINT_DIVISOR;
            if (hero->stats->hit_points > hero->stats->maximum_hit_points)
                hero->stats->hit_points = hero->stats->maximum_hit_points;
            refresh_creature_panel(hero);
            shared_deity_events[active_timed_event].favor = DEITY_FAVOR_AFTER_EVENT;
        }
        if (index > DEITY_REASSURANCE_FAVOR_OVER) {
            play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
            write_message_line(event_happens_message);
            write_message_line(event_third_warning);
        }
        /* Favor over sixty: blindness (modes bit 0x80) is lifted and
           the kind-0x30 effect stripped from the hero's chain. */
        if (index > DEITY_CURE_FAVOR_OVER &&
            random_below(DEITY_OMEN_ROLL_FACES) < DEITY_OMEN_ROLL_UNDER) {
            if (hero->modes & QMAJIK_CREATURE_CANNOT_SEE) {
                write_message_line(event_fourth_warning);
                hero->modes &= QMAJIK_CLEAR_BYTE_BIT_7_MASK;
            }
            if ((record = find_record_by_kind(
                    ((qmajik_actor far *)hero)->effects,
                    DEITY_BLINDNESS_EFFECT)) != 0)
                detach_and_free_effect(hero, record);
            shared_deity_events[active_timed_event].favor = DEITY_FAVOR_AFTER_EVENT;
        }
        /* Favor over seventy: a variant-0x4c blessing lands on the
           hero's square (0x8000 marks a master-variant reference). */
        if (index > DEITY_BLESSING_FAVOR_OVER &&
            random_below(DEITY_OMEN_ROLL_FACES) < DEITY_OMEN_ROLL_UNDER) {
            record = make_record(
                DEITY_BLESSING_KIND, 0, hero->level, 0, 0);
            screen_cells[hero->row].cells[hero->column].flags |=
                QMAJIK_TERRAIN_SEEN;
            execute_cell_position_callbacks(hero->row, hero->column,
                                            record);
            free_record_chain(record);
        }
        /* Favor over eighty: two more maximum hit points and morale. */
        if (index > DEITY_REWARD_FAVOR_OVER &&
            random_below(DEITY_OMEN_ROLL_FACES) < DEITY_OMEN_ROLL_UNDER) {
            play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
            write_message_line(event_happens_message);
            write_message_line(event_fifth_warning);
            hero->stats->maximum_hit_points += DEITY_REWARD_STAT_GAIN;
            hero->stats->maximum_mana += DEITY_REWARD_STAT_GAIN;
            hero->stats->hit_points = hero->stats->maximum_hit_points;
            refresh_creature_panel(hero);
            shared_deity_events[active_timed_event].favor = DEITY_FAVOR_AFTER_EVENT;
        }
        /* Favor over ninety-five: treasure scaled to the hero's level. */
        if (index > DEITY_TREASURE_FAVOR_OVER) {
            if (random_below(DEITY_TREASURE_ROLL_FACES) <
                    DEITY_TREASURE_ROLL_UNDER) {
                drop_hoard(hero->level,
                                      hero->level /
                                          DEITY_TREASURE_LEVEL_DIVISOR + 1,
                                      hero->row, hero->column);
                write_message_line(event_sixth_warning);
            }
            shared_deity_events[active_timed_event].favor = DEITY_FAVOR_AFTER_EVENT;
        }
    }

    if (!player_event) {
        /* A rival god below twenty favor strikes the hero (variant
           0x1c damage record scaled to the hero's level). */
        if (index < DEITY_RIVAL_STRIKE_FAVOR_BELOW &&
            random_below(DEITY_OMEN_ROLL_FACES) <
                DEITY_RIVAL_STRIKE_ROLL_UNDER) {
            write_message_line(event_seventh_warning);
            record = make_record(
                DEITY_STRIKE_KIND, 0, hero->level, 0, 0);
            resolve_strike_damage(hero, record);
            free_record_chain(record);
            shared_deity_events[active_timed_event].favor = DEITY_FAVOR_AFTER_EVENT;
        }
        /* Below five favor it sends a minion: a random creature fixed
           on the hero (quarry +0x10), hunting (state bit 1), with its
           turn credit due now. */
        if (index < DEITY_MINION_FAVOR_BELOW &&
            random_below(DEITY_OMEN_ROLL_FACES) < DEITY_MINION_ROLL_UNDER) {
            new_actor = create_creature(
                QMAJIK_RANDOM_CREATURE_CHOICE,
                QMAJIK_RANDOM_CREATURE_CHOICE,
                QMAJIK_RANDOM_CREATURE_CHOICE,
                shared_game_state.dungeon_level /
                    DEITY_CREATURE_LEVEL_DIVISOR +
                    DEITY_CREATURE_LEVEL_BASE);
            if (new_actor != 0) {
                new_actor->modes &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
                new_actor->modes |=
                    QMAJIK_CREATURE_REJECTS_RECRUITING;
                new_actor->quarry = hero;
                new_actor->state_flags |=
                    QMAJIK_CREATURE_HUNTING;
                x_address = &x;
                y_address = &y;
                *x_address = hero->row;
                *y_address = hero->column;
                find_open_position(x_address, y_address);
                place_cell_payload(*x_address, *y_address, new_actor);
                new_actor->stored_moves = game_clock + 1;
                cursor = new_actor;
                cursor->next = creatures;
                if (creatures != 0)
                    cursor->next->previous = cursor;
                creatures = new_actor;
                play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
                write_message_line(event_happens_message);
                write_message_line(event_spawn_warning);
            shared_deity_events[active_timed_event].favor = DEITY_FAVOR_AFTER_EVENT;
            }
        }
    }

    active_timed_event = random_below(DEITY_COUNT) - 1;
    /* Past level two, top the creature list back up toward thirty. */
    if (shared_game_state.dungeon_level >
            DEITY_REPOPULATION_LEVEL_OVER) {
        new_actor = creatures;
        index = 0;
        while (new_actor != 0) {
            ++index;
            new_actor = new_actor->next;
        }
        for (; index < DEITY_REPOPULATION_TARGET; ++index) {
            if (random_below(DEITY_REPOPULATION_ROLL_FACES) <
                    DEITY_REPOPULATION_ROLL_UNDER) {
                new_actor = create_creature(
                    QMAJIK_RANDOM_CREATURE_CHOICE,
                    QMAJIK_RANDOM_CREATURE_CHOICE,
                    QMAJIK_RANDOM_CREATURE_CHOICE,
                    shared_game_state.dungeon_level /
                        DEITY_CREATURE_LEVEL_DIVISOR +
                        DEITY_CREATURE_LEVEL_BASE);
                if (new_actor != 0) {
                    new_actor->state_flags |=
                        QMAJIK_CREATURE_HUNTING;
                    new_actor->stored_moves = game_clock + 1;
                    new_actor->next = creatures;
                    if (creatures != 0)
                        new_actor->next->previous = new_actor;
                    creatures = new_actor;
                    place_cell_payload(0, 0, new_actor);
                    if (find_visible_actor(hero->row, hero->column,
                                           new_actor->row,
                                           new_actor->column) != 0)
                        play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
                }
            }
        }
    }
    return 0;
}
/* ===== End inlined source: evtick.c ===== */
#undef creatures
#undef screen_cells
#undef hero
#undef event_queue
/* ===== Begin inlined source: praycmd.c ===== */
#include "qapi.h"
#include "items.h"
#include "actors.h"
#include "deities.h"
#include "goddata.h"
/* Prayer and sacrifice command. Recovered from MAJIK.EXE. */

enum prayer_rule {
    PRAYER_DEFAULT_FAVOR_INCREMENT = 1,
    PRAYER_EFFECT_VALUE = 500,
    PRAYER_LOW_VALUE_THRESHOLD = 40,
    PRAYER_LOW_VALUE_PENALTY = 10,
    PRAYER_FAVOR_ROLL = 20,
    PRAYER_FAVOR_ROLL_LIMIT = 18,
    PRAYER_REMOVE_ITEM_ANNOUNCED = 1,
    PRAYER_MOVE_COST = 3
};

/* The recovered 16-bit code used an unsigned long only because a far pointer
   was four bytes.  Keep the value as the item pointer it actually is so the
   same source also represents an eight-byte native pointer correctly. */
typedef qmajik_item far *prayer_item_address;

/* The per-class kind tables at 0x4_4C67 (catalog 7). */
#define class_tables \
    item_catalog.class_tables
extern char far shared_message_buffer[];


#define selected_deity shared_deity_selection
#define prayer_moods shared_deity_moods

/* The upper-case C prayer command.  Priestly character classes learn
   who rules the world and their god's mood, and earn level-scaled
   favor; everyone may sacrifice an item — a cursed wielded item is
   refused, a wielded one is unequipped, and the rest vanishes for favor
   worth its descriptor value plus 500 per master-variant effect, minus ten favor when the
   lot came to less than forty.  Praying costs three moves. */
int pray_or_sacrifice(qmajik_actor far *actor)
{
    int deity_favor;
    char far *deity_name;
    prayer_item_address selected_item_address;
    qmajik_pool_record far *record;
    register int input_or_item_value;
    register int favor_increment;

    strcpy(shared_message_buffer, prayer_prefix);
    deity_name = shared_deity_events[actor->temperament].name;
    strcat(shared_message_buffer, deity_name);
    write_message_line(shared_message_buffer);

    if (actor->variant == QMAJIK_CLASS_ROW_06 ||
        actor->variant == QMAJIK_CLASS_ROW_12 ||
        actor->variant == QMAJIK_CLASS_ROW_14 ||
        actor->variant == QMAJIK_CLASS_ROW_15 ||
        actor->variant == QMAJIK_CLASS_ROW_20 ||
        actor->variant == QMAJIK_CLASS_ROW_22 ||
        actor->variant == QMAJIK_CLASS_ROW_23) {
        favor_increment =
            actor->level / QMAJIK_PRIEST_FAVOR_LEVEL_DIVISOR +
            QMAJIK_PRIEST_FAVOR_BASE;
        deity_name = shared_deity_events[selected_deity].name;
        strcpy(shared_message_buffer, deity_name);
        strcat(shared_message_buffer, control_suffix);
        write_message_line(shared_message_buffer);

        deity_favor = shared_deity_events[actor->temperament].favor;
        strcpy(shared_message_buffer, shared_deity_events[actor->temperament].name);
        strcat(shared_message_buffer, favor_join);
        strcat(shared_message_buffer,
               prayer_moods[deity_favor / QMAJIK_DEITY_MOOD_FAVOR_BAND]);
        write_message_line(shared_message_buffer);
    } else {
        favor_increment = PRAYER_DEFAULT_FAVOR_INCREMENT;
    }

    strcpy(shared_message_buffer, sacrifice_prefix);
    strcat(shared_message_buffer, shared_deity_events[actor->temperament].name);
    strcat(shared_message_buffer, sacrifice_prompt_suffix);
    write_message_line(shared_message_buffer);

    input_or_item_value = 0;
    while ((input_or_item_value = read_key_code()) != 'y' &&
           input_or_item_value != 'n')
        write_message_line(shared_message_buffer);

    if (input_or_item_value == 'y') {
        selected_item_address = notify_matching_items(actor, 0, 0);
        if (selected_item_address == 0L)
            goto sacrifice_done;

        if (actor->equipment_slots->items[QMAJIK_RIGHT_HAND_SLOT] != selected_item_address &&
            actor->equipment_slots->items[QMAJIK_LEFT_HAND_SLOT] != selected_item_address) {
            unlink_actor_node(actor, selected_item_address);
            goto calculate_value;
        }

        if (find_record_by_kind(selected_item_address->effects,
                                QMAJIK_EFFECT_CURSE_INVERSION) != 0) {
            write_message_line(sacrifice_cursed);
            goto prayer_finished;
        }

        if (actor->equipment_slots->items[QMAJIK_RIGHT_HAND_SLOT] == selected_item_address) {
            run_tag_items(actor->equipment_slots->items[QMAJIK_RIGHT_HAND_SLOT], QMAJIK_TAG_FASTENED_ITEM);
            actor->equipment_slots->items[QMAJIK_RIGHT_HAND_SLOT] = 0;
            if (actor->equipment_slots->items[QMAJIK_LEFT_HAND_SLOT] == selected_item_address)
                actor->equipment_slots->items[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots->items[QMAJIK_LEFT_HAND_SLOT] == selected_item_address) {
            /* Preserve the original game's main-hand cleanup call. */
            run_tag_items(actor->equipment_slots->items[QMAJIK_RIGHT_HAND_SLOT], QMAJIK_TAG_FASTENED_ITEM);
            actor->equipment_slots->items[QMAJIK_LEFT_HAND_SLOT] = 0;
        }

calculate_value:
        input_or_item_value =
            class_tables[selected_item_address->item_class][selected_item_address->kind]
                .variants[selected_item_address->variant].base_value;
        record = selected_item_address->effects;
        while (record != 0) {
            if ((record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
                input_or_item_value += PRAYER_EFFECT_VALUE;
            record = record->next;
        }

        favor_increment += input_or_item_value / PRAYER_EFFECT_VALUE;
        place_on_map(actor->row, actor->column, selected_item_address);
        remove_actor_record(selected_item_address, PRAYER_REMOVE_ITEM_ANNOUNCED);
        write_message_line(sacrifice_vanished);
        if (input_or_item_value < PRAYER_LOW_VALUE_THRESHOLD) {
            favor_increment -= PRAYER_LOW_VALUE_PENALTY;
            write_message_line(sacrifice_low_value);
        }
    }

sacrifice_done:
    selected_deity = actor->temperament;
    if (random_below(PRAYER_FAVOR_ROLL) < PRAYER_FAVOR_ROLL_LIMIT) {
        shared_deity_events[selected_deity].favor += favor_increment;
        shared_deity_events[selected_deity].favor =
            shared_deity_events[selected_deity].favor > QMAJIK_MAXIMUM_DEITY_FAVOR
                ? QMAJIK_MAXIMUM_DEITY_FAVOR
                : shared_deity_events[selected_deity].favor;
    }

prayer_finished:
    actor->stored_moves += pace_after_effects(actor) * PRAYER_MOVE_COST;
#undef selected_item_address
    return 1;
}
/* ===== End inlined source: praycmd.c ===== */

#define odin_name prayer_odin_name
#define zeus_name prayer_zeus_name
#define freya_name prayer_freya_name
#define crom_name prayer_crom_name
#define gaia_name prayer_gaia_name
#define frigga_name prayer_frigga_name
#define apollo_name prayer_apollo_name
#define mars_name prayer_mars_name
#define loki_name prayer_loki_name
/* ===== Begin inlined source: deity.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "deities.h"
#include "goddata.h"
/* Creature prayer and deity-favor update recovered from MAJIK.EXE. */

enum deity_prayer_layout {
    DEITY_MESSAGE_BUFFER_BYTES = 157
};

enum deity_prayer_rule {
    DEITY_PRAYER_ROLL = 20,
    DEITY_PRAYER_SKIP_LIMIT = 13,
    DEITY_ANNOUNCEMENT_ROLL = 20,
    DEITY_ANNOUNCEMENT_LIMIT = 8
};


#define selected_deity shared_deity_selection
extern char far shared_message_buffer[];

/* A non-hero creature's prayer: only creatures worshipping a deity
   other than the hero's pray, seven times in twenty.  When the hero
   can see it, the prayer may be announced; priestly variants earn
   level-scaled favor for their deity (others one point), capped at
   one hundred, and the prayer costs the creature one move. */
int update_deity_prayer(qmajik_actor far *actor)
{
    register int increment;
    char far *deity_name;

    selected_deity = shared_game_state.focus_actor->temperament;
    if (shared_game_state.hero->temperament == selected_deity ||
        random_below(DEITY_PRAYER_ROLL) < DEITY_PRAYER_SKIP_LIMIT)
        return 0;

    if (find_visible_actor(shared_game_state.hero->row,
                           shared_game_state.hero->column,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column) != 0L &&
        random_below(DEITY_ANNOUNCEMENT_ROLL) <
            DEITY_ANNOUNCEMENT_LIMIT) {
        strcpy(shared_message_buffer, deity_message_prefix);
        strcat(shared_message_buffer,
               describe_related_owner(actor));
        strcat(shared_message_buffer, deity_message_suffix);
        deity_name = shared_deity_events[selected_deity].name;
        strcat(shared_message_buffer, deity_name);
        write_message_line(shared_message_buffer);
    }

    if (actor->variant == QMAJIK_CLASS_ROW_06 ||
        actor->variant == QMAJIK_CLASS_ROW_12 ||
        actor->variant == QMAJIK_CLASS_ROW_14 ||
        actor->variant == QMAJIK_CLASS_ROW_15 ||
        actor->variant == QMAJIK_CLASS_ROW_20 ||
        actor->variant == QMAJIK_CLASS_ROW_22 ||
        actor->variant == QMAJIK_CLASS_ROW_23) {
        increment = actor->level / QMAJIK_PRIEST_FAVOR_LEVEL_DIVISOR +
                    QMAJIK_PRIEST_FAVOR_BASE;
    } else {
        increment = QMAJIK_PRIEST_FAVOR_BASE;
    }

    shared_deity_events[selected_deity].favor += increment;
    shared_deity_events[selected_deity].favor =
        shared_deity_events[selected_deity].favor > QMAJIK_MAXIMUM_DEITY_FAVOR
            ? QMAJIK_MAXIMUM_DEITY_FAVOR
            : shared_deity_events[selected_deity].favor;
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
/* ===== End inlined source: deity.c ===== */
#undef loki_name
#undef mars_name
#undef apollo_name
#undef frigga_name
#undef gaia_name
#undef crom_name
#undef freya_name
#undef zeus_name
#undef odin_name


#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: clock.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Calendar-clock cascade recovered from MAJIK.EXE. */

#include "clockdef.h"

#if QMAJIK_PART == QMAJIK_PART_PRIMARY
static char night_message[] = "it is night";
static char morning_message[] = "good morning";
static char new_moon_message[] = "it is a new moon";
static char full_moon_message[] = "it is full moon";
static char winter_message[] = "it is Winter. Happy New Year!";
static char spring_message[] = "it is Spring";
static char summer_message[] = "it is Summer";
static char autumn_message[] = "it is Autumn";
#endif

#if QMAJIK_PART == QMAJIK_PART_SECONDARY
static char tell_time_intro[] = "at the tone, the time and date is:";
static char tell_time_format[] = "%d:%d %d-%d-%d";

/* The tell-time effect: when the acting creature is the hero, speak
   the time as hour:minute month-day-year with a tone (sound 6). */
int object_tell_time_effect(void)
{
    if (tell_time_state.focus_actor == tell_time_state.hero) {
        write_message_line(tell_time_intro);
        sprintf(tell_time_buffer, tell_time_format,
                tell_time_state.calendar_hour,
                tell_time_state.calendar_ticks / CALENDAR_TICKS_PER_MINUTE,
                tell_time_state.calendar_month + CALENDAR_DISPLAY_BASE,
                tell_time_state.calendar_day + CALENDAR_DISPLAY_BASE,
                tell_time_state.calendar_year);
        write_message_line(tell_time_buffer);
        play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    }
    return 0;
}
#endif

#if QMAJIK_PART == QMAJIK_PART_PRIMARY
/* One calendar tick.  Nightfall at 19:00 wakes the nocturnal kind,
   morning at 7:00 puts it to sleep; day 15 is the full moon (with its
   transformation pass), day 31 the new moon; the seasons turn with
   the months and winter starts the new year. */
int advance_calendar_clock(int unused_game_clock)
{
    ++calendar_state.calendar_ticks;
    if (calendar_state.calendar_ticks > CALENDAR_HOUR_TICK_LIMIT) {
        calendar_state.calendar_ticks = 0;
        ++calendar_state.calendar_hour;
        if (calendar_state.calendar_hour == CALENDAR_NIGHT_HOUR) {
            write_message_line(night_message);
            wake_matching_actors();
        }
        else if (calendar_state.calendar_hour == CALENDAR_MORNING_HOUR) {
            write_message_line(morning_message);
            put_matching_actors_to_sleep();
        }
        if (calendar_state.calendar_hour > CALENDAR_HOUR_LIMIT) {
            calendar_state.calendar_hour = 0;
            ++calendar_state.calendar_day;
            if (calendar_state.calendar_day == CALENDAR_NEW_MOON_DAY)
                write_message_line(new_moon_message);
            else if (calendar_state.calendar_day == CALENDAR_FULL_MOON_DAY) {
                write_message_line(full_moon_message);
                transform_random_actors();
            }
            if (calendar_state.calendar_day > CALENDAR_DAY_LIMIT) {
                calendar_state.calendar_day = 0;
                ++calendar_state.calendar_month;
                if (calendar_state.calendar_month > CALENDAR_MONTH_LIMIT) {
                    calendar_state.calendar_month = 0;
                    ++calendar_state.calendar_year;
                }
                if (calendar_state.calendar_month == CALENDAR_WINTER_MONTH)
                    write_message_line(winter_message);
                else if (calendar_state.calendar_month == CALENDAR_SPRING_MONTH)
                    write_message_line(spring_message);
                else if (calendar_state.calendar_month == CALENDAR_SUMMER_MONTH)
                    write_message_line(summer_message);
                else if (calendar_state.calendar_month == CALENDAR_AUTUMN_MONTH)
                    write_message_line(autumn_message);
            }
        }
    }
    return 0;
}
#endif
/* ===== End inlined source: clock.c ===== */
#undef QMAJIK_PART

/* ===== Begin inlined source: transfrm.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Full-moon creature transformation recovered from MAJIK.EXE. */

enum transformation_rule {
    TRANSFORMATION_MINIMUM_DUNGEON_LEVEL = 10,
    TRANSFORMATION_ROLL_FACES = 100,
    TRANSFORMATION_MARKER_EFFECT = 28,
    TRANSFORMATION_MARKER_MAGNITUDE = 27,
    TRANSFORMATION_SPEED_EFFECT = 156,
    TRANSFORMATION_SPEED_MAGNITUDE = 1,
    TRANSFORMATION_GLYPH = 97,
    TRANSFORMATION_PACE_DIVISOR = 3
};

/* Game-state block view: the level, the creature list and the hero. */

extern char far shared_message_buffer[];

char transformation_format[] =
    "the %s gets hairier, faster and stronger!";

/* The full-moon pass, run from the calendar on day 15 past level ten.
   Each creature of kinds 0, 2, 13 or 14 not already changed (kind-0x1c
   effect of magnitude 0x1b) may change, dungeon-level times in a
   hundred: glyph 0x61, marker effects 0x1c/0x1b and 0x9c/1 attached,
   pace cut to a third plus one, damage, strength and to-hit doubled,
   quarry fixed on the hero, and mode 1 (hunting) selected. */
int transform_random_actors(void)
{
    qmajik_actor far *actor;
    qmajik_effect_record far *record;

    if (shared_game_state.dungeon_level >=
        TRANSFORMATION_MINIMUM_DUNGEON_LEVEL) {
        actor = shared_game_state.creature_list;
        while (actor != 0) {
            if (((record = (qmajik_effect_record far *)
                     find_record_by_kind(actor->effects,
                                         TRANSFORMATION_MARKER_EFFECT))
                     == 0 || record->magnitude !=
                         TRANSFORMATION_MARKER_MAGNITUDE) &&
                (actor->kind_index == 0 || actor->kind_index == 2 ||
                 actor->kind_index == 13 || actor->kind_index == 14) &&
                shared_game_state.hero != actor &&
                random_below(TRANSFORMATION_ROLL_FACES) <=
                    shared_game_state.dungeon_level) {
                if (find_visible_actor(
                        shared_game_state.hero->row,
                        shared_game_state.hero->column,
                        actor->row, actor->column) != 0L) {
                    sprintf(
                        shared_message_buffer,
                        transformation_format,
                        describe_related_owner(actor));
                    write_message_line(
                        shared_message_buffer);
                }

                actor->glyph = TRANSFORMATION_GLYPH;
                prepend_effect_record(
                    actor, TRANSFORMATION_MARKER_EFFECT, 0,
                    TRANSFORMATION_MARKER_MAGNITUDE, 0, 0);
                prepend_effect_record(
                    actor, TRANSFORMATION_SPEED_EFFECT, 0,
                    TRANSFORMATION_SPEED_MAGNITUDE, 0, 0);
                actor->stats->pace =
                    actor->stats->pace / TRANSFORMATION_PACE_DIVISOR + 1;
                actor->stats->damage = actor->stats->damage << 1;
                actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX] =
                    actor->stats->base_stats[
                        QMAJIK_STRENGTH_BASE_STAT_INDEX] << 1;
                actor->stats->to_hit = actor->stats->to_hit << 1;
                actor->quarry =
                    shared_game_state.hero;
                set_record_state(actor, 1);
            }
            actor = actor->next;
        }
    }
    return 0;
}
/* ===== End inlined source: transfrm.c ===== */
/* ===== Begin inlined source: sleeps.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Nightfall/morning sleep transition pass recovered from MAJIK.EXE. */

enum sleep_transition_rule {
    SLEEP_TRANSITION_ACTOR_KIND = 5
};
extern char far shared_message_buffer[];

static char opens_eyes_format[] = "the %s opens his eyes!";
static char falls_asleep_format[] = "the %s falls asleep!";

/* Nightfall: every sleeping kind-5 creature wakes, fixes its quarry
   on the hero and goes to mode 1 (hunting); announced when the hero
   can see it. */
int wake_matching_actors(void)
{
    qmajik_actor far *actor;

    actor = shared_game_state.creature_list;
    while (actor != 0) {
        if (actor->kind_index == SLEEP_TRANSITION_ACTOR_KIND) {
            if (shared_game_state.hero != actor) {
                if ((actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
                    if (find_visible_actor(
                            shared_game_state.hero->row,
                            shared_game_state.hero->column,
                            actor->row, actor->column) != 0) {
                        sprintf(shared_message_buffer, opens_eyes_format,
                                describe_related_owner(actor));
                        write_message_line(shared_message_buffer);
                    }
                    actor->quarry = shared_game_state.hero;
                    set_record_state(actor, QMAJIK_CREATURE_HUNTING);
                }
            }
        }
        actor = actor->next;
    }
    return 0;
}

/* Morning: every kind-5 creature drops its quarry and goes to mode 2
   (asleep); announced when the hero can see it. */
int put_matching_actors_to_sleep(void)
{
    qmajik_actor far *actor;

    actor = shared_game_state.creature_list;
    while (actor != 0) {
        if (actor->kind_index == SLEEP_TRANSITION_ACTOR_KIND) {
            if (shared_game_state.hero != actor) {
                if (find_visible_actor(
                        shared_game_state.hero->row,
                        shared_game_state.hero->column,
                        actor->row, actor->column) != 0) {
                    sprintf(shared_message_buffer, falls_asleep_format,
                            describe_related_owner(actor));
                    write_message_line(shared_message_buffer);
                }
                actor->quarry = 0;
                set_record_state(actor, QMAJIK_CREATURE_ASLEEP);
            }
        }
        actor = actor->next;
    }
    return 0;
}
/* ===== End inlined source: sleeps.c ===== */

#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: clock.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Calendar-clock cascade recovered from MAJIK.EXE. */

#include "clockdef.h"

#if QMAJIK_PART == QMAJIK_PART_PRIMARY
static char night_message[] = "it is night";
static char morning_message[] = "good morning";
static char new_moon_message[] = "it is a new moon";
static char full_moon_message[] = "it is full moon";
static char winter_message[] = "it is Winter. Happy New Year!";
static char spring_message[] = "it is Spring";
static char summer_message[] = "it is Summer";
static char autumn_message[] = "it is Autumn";
#endif

#if QMAJIK_PART == QMAJIK_PART_SECONDARY
static char tell_time_intro[] = "at the tone, the time and date is:";
static char tell_time_format[] = "%d:%d %d-%d-%d";

/* The tell-time effect: when the acting creature is the hero, speak
   the time as hour:minute month-day-year with a tone (sound 6). */
int object_tell_time_effect(void)
{
    if (tell_time_state.focus_actor == tell_time_state.hero) {
        write_message_line(tell_time_intro);
        sprintf(tell_time_buffer, tell_time_format,
                tell_time_state.calendar_hour,
                tell_time_state.calendar_ticks / CALENDAR_TICKS_PER_MINUTE,
                tell_time_state.calendar_month + CALENDAR_DISPLAY_BASE,
                tell_time_state.calendar_day + CALENDAR_DISPLAY_BASE,
                tell_time_state.calendar_year);
        write_message_line(tell_time_buffer);
        play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    }
    return 0;
}
#endif

#if QMAJIK_PART == QMAJIK_PART_PRIMARY
/* One calendar tick.  Nightfall at 19:00 wakes the nocturnal kind,
   morning at 7:00 puts it to sleep; day 15 is the full moon (with its
   transformation pass), day 31 the new moon; the seasons turn with
   the months and winter starts the new year. */
int advance_calendar_clock(int unused_game_clock)
{
    ++calendar_state.calendar_ticks;
    if (calendar_state.calendar_ticks > CALENDAR_HOUR_TICK_LIMIT) {
        calendar_state.calendar_ticks = 0;
        ++calendar_state.calendar_hour;
        if (calendar_state.calendar_hour == CALENDAR_NIGHT_HOUR) {
            write_message_line(night_message);
            wake_matching_actors();
        }
        else if (calendar_state.calendar_hour == CALENDAR_MORNING_HOUR) {
            write_message_line(morning_message);
            put_matching_actors_to_sleep();
        }
        if (calendar_state.calendar_hour > CALENDAR_HOUR_LIMIT) {
            calendar_state.calendar_hour = 0;
            ++calendar_state.calendar_day;
            if (calendar_state.calendar_day == CALENDAR_NEW_MOON_DAY)
                write_message_line(new_moon_message);
            else if (calendar_state.calendar_day == CALENDAR_FULL_MOON_DAY) {
                write_message_line(full_moon_message);
                transform_random_actors();
            }
            if (calendar_state.calendar_day > CALENDAR_DAY_LIMIT) {
                calendar_state.calendar_day = 0;
                ++calendar_state.calendar_month;
                if (calendar_state.calendar_month > CALENDAR_MONTH_LIMIT) {
                    calendar_state.calendar_month = 0;
                    ++calendar_state.calendar_year;
                }
                if (calendar_state.calendar_month == CALENDAR_WINTER_MONTH)
                    write_message_line(winter_message);
                else if (calendar_state.calendar_month == CALENDAR_SPRING_MONTH)
                    write_message_line(spring_message);
                else if (calendar_state.calendar_month == CALENDAR_SUMMER_MONTH)
                    write_message_line(summer_message);
                else if (calendar_state.calendar_month == CALENDAR_AUTUMN_MONTH)
                    write_message_line(autumn_message);
            }
        }
    }
    return 0;
}
#endif
/* ===== End inlined source: clock.c ===== */
#undef QMAJIK_PART
