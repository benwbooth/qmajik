#include "gstate.h"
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
 * The hero is handled through raw offsets here: +0x14 stats block
 * (stats +0x0e maximum hits, +0x10 current hits, +0x12 morale),
 * +0x24 stored moves, +0x26 variant/character class, +0x28 level,
 * +0x2b/+0x2c row/column, +0x2d state flags, +0x2f worshipped deity,
 * +0x30 modes (0x80 = cannot see).
 */

/* One deity: its name and its favor (the timer the tick decays). */
struct timed_event {
    char far *message;
    int timer;
};

enum deity_tick_actor_offset {
    DEITY_RECORD_PREVIOUS_OFFSET = 4,
    DEITY_ACTOR_EFFECTS_OFFSET = 8,
    DEITY_ACTOR_QUARRY_OFFSET = 16,
    DEITY_ACTOR_STATS_OFFSET = 20,
    DEITY_ACTOR_STORED_MOVES_OFFSET = 36,
    DEITY_ACTOR_VARIANT_OFFSET = 38,
    DEITY_ACTOR_LEVEL_OFFSET = 40,
    DEITY_ACTOR_ROW_OFFSET = 43,
    DEITY_ACTOR_COLUMN_OFFSET = 44,
    DEITY_ACTOR_STATE_FLAGS_OFFSET = 45,
    DEITY_ACTOR_DEITY_OFFSET = 47,
    DEITY_ACTOR_MODES_OFFSET = 48
};

enum deity_tick_stat_offset {
    DEITY_STAT_MAXIMUM_HITS_OFFSET = 14,
    DEITY_STAT_CURRENT_HITS_OFFSET = 16,
    DEITY_STAT_MORALE_OFFSET = 18
};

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

#define BYTE_AT(pointer, offset) \
    (*(unsigned char far *)((char far *)(pointer) + (offset)))
#define WORD_AT(pointer, offset) \
    (*(int far *)((char far *)(pointer) + (offset)))
#define FAR_AT(pointer, offset) \
    (*(char far * far *)((char far *)(pointer) + (offset)))

/* The hero pointer at DGROUP+0x143 (flat 0x4_06B3). */
#define hero (*(char far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
extern char far *map_actor_heads;
/* The screen/terrain grid at DGROUP+0x13b: two bytes a cell, the
   second carrying the seen (2) and changed (1) bits. */
#define screen_cells (*(char far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
/* Head of the creature list at DGROUP+0x13f (flat 0x4_06AF). */
#define creatures (*(char far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_CREATURE_LIST_OFFSET))
/* The game clock (turn counter) at DGROUP+0x11e (flat 0x4_068E). */
#define game_clock (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GAME_CLOCK_OFFSET))
/* spawn.c supplies this alias in the historical aggregate. */
#ifndef dungeon_level
#define dungeon_level shared_game_state.dungeon_level
#endif

extern int random_below(int limit);
extern void play_sound_effect(qmajik_sound_effect amount);
extern void detach_and_free_effect(char far *actor, char far *record);
extern char far *make_record(int kind, int zero, int subtype,
                                    int zero2, int zero3);
extern void execute_cell_position_callbacks(int x, int y,
                                            char far *record);
extern void resolve_strike_damage(char far *actor, char far *record);
extern void free_record_chain(char far *record);
extern void drop_hoard(int stat, int amount, int x, int y);
extern char far *create_creature(int kind_index, int variant, int form,
                                 int level);
extern void find_open_position(int far *x, int far *y);
extern void place_cell_payload(int x, int y, char far *actor);
extern long find_visible_actor(int x1, int y1, int x2, int y2);
extern void refresh_creature_panel(char far *actor);
extern char far shared_message_buffer[];
#define event_output_buffer shared_message_buffer

#ifndef QMAJIK_DEITY_DATA_OWNER
char event_actor_message[] = " is";
char event_happens_message[] = "a voice booms:";
char event_damage_message[] = "";
char event_first_warning[] = "your god is in effect";
char event_first_detail[] = "your god is not in effect";
char event_second_warning[] = "YOU HAVE OFFENDED ME FOR THE LAST TIME!!!!";
char event_third_warning[] = "I HEAR YOU, OH PIOUS SOUL";
char event_fourth_warning[] = "you can see again!";
char event_fifth_warning[] = "YOU ARE GRANTED A BOON!!";
char event_sixth_warning[] = "TAKE THE TREASURE I GRANT THEE!";
char event_seventh_warning[] = "...and, from out of nowhere,...";
char event_spawn_warning[] = "";

struct timed_event timed_events[DEITY_COUNT]; /* the nine deities and their favor */
char far *event_damage_names[DEITY_MOOD_COUNT]; /* mood text per twenty favor points */
int active_timed_event;                     /* the deity in control of the world */
#else
#define timed_events ((struct timed_event near *)shared_deity_events)
#define event_damage_names shared_deity_moods
#define active_timed_event shared_deity_selection
#endif

/* One turn of the deity/world tick; see the header comment.  index
   doubles as the controlling deity's favor after the decay loop and
   as the creature count in the replenishment pass. */
int deity_favor_tick(void)
{
    int far *x_address;
    int far *y_address;
    int x;
    int y;
    char far *record;
    char far *new_actor;
    char far *cursor;
    register int index;
    register int player_event;

    player_event = 0;
    for (index = 0; index < DEITY_COUNT; ++index) {
        if (index != active_timed_event) {
            --timed_events[index].timer;
            timed_events[index].timer = timed_events[index].timer < 0
                ? 0 : timed_events[index].timer;
        }
    }

    index = timed_events[active_timed_event].timer;
    if (BYTE_AT(hero, DEITY_ACTOR_DEITY_OFFSET) == active_timed_event)
        player_event = 1;

    /* Priestly character classes hear whose god rules and its mood. */
    if (random_below(DEITY_OMEN_ROLL_FACES) < DEITY_OMEN_ROLL_UNDER &&
        (BYTE_AT(hero, DEITY_ACTOR_VARIANT_OFFSET) == DEITY_PRIEST_CLASS_6 ||
         BYTE_AT(hero, DEITY_ACTOR_VARIANT_OFFSET) == DEITY_PRIEST_CLASS_12 ||
         BYTE_AT(hero, DEITY_ACTOR_VARIANT_OFFSET) == DEITY_PRIEST_CLASS_14 ||
         BYTE_AT(hero, DEITY_ACTOR_VARIANT_OFFSET) == DEITY_PRIEST_CLASS_15 ||
         BYTE_AT(hero, DEITY_ACTOR_VARIANT_OFFSET) == DEITY_PRIEST_CLASS_20 ||
         BYTE_AT(hero, DEITY_ACTOR_VARIANT_OFFSET) == DEITY_PRIEST_CLASS_22 ||
         BYTE_AT(hero, DEITY_ACTOR_VARIANT_OFFSET) == DEITY_PRIEST_CLASS_23)) {
        if (player_event)
            write_message_line(event_first_warning);
        else
            write_message_line(event_first_detail);
        strcpy(event_output_buffer,
               timed_events[active_timed_event].message);
        strcat(event_output_buffer, event_actor_message);
        strcat(event_output_buffer, event_damage_names[index / DEITY_MOOD_FAVOR_BAND]);
        write_message_line(event_output_buffer);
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
            while ((BYTE_AT(hero, DEITY_ACTOR_DEITY_OFFSET) =
                    (unsigned char)(random_below(DEITY_COUNT) - 1)) ==
                active_timed_event)
                ;
            WORD_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET), DEITY_STAT_MAXIMUM_HITS_OFFSET) -=
                WORD_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET),
                        DEITY_STAT_MAXIMUM_HITS_OFFSET) /
                    DEITY_DISOWN_HIT_POINT_DIVISOR;
            if (WORD_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET), DEITY_STAT_CURRENT_HITS_OFFSET) >
                WORD_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET), DEITY_STAT_MAXIMUM_HITS_OFFSET))
                WORD_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET), DEITY_STAT_CURRENT_HITS_OFFSET) =
                    WORD_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET), DEITY_STAT_MAXIMUM_HITS_OFFSET);
            refresh_creature_panel(hero);
            timed_events[active_timed_event].timer = DEITY_FAVOR_AFTER_EVENT;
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
            if (BYTE_AT(hero, DEITY_ACTOR_MODES_OFFSET) & QMAJIK_CREATURE_CANNOT_SEE) {
                write_message_line(event_fourth_warning);
                BYTE_AT(hero, DEITY_ACTOR_MODES_OFFSET) &= QMAJIK_CLEAR_BYTE_BIT_7_MASK;
            }
            if ((record = find_record_by_kind(
                    *(long far *)((char far *)hero + DEITY_ACTOR_EFFECTS_OFFSET),
                    DEITY_BLINDNESS_EFFECT)) != 0)
                detach_and_free_effect(hero, record);
            timed_events[active_timed_event].timer = DEITY_FAVOR_AFTER_EVENT;
        }
        /* Favor over seventy: a variant-0x4c blessing lands on the
           hero's square (0x8000 marks a master-variant reference). */
        if (index > DEITY_BLESSING_FAVOR_OVER &&
            random_below(DEITY_OMEN_ROLL_FACES) < DEITY_OMEN_ROLL_UNDER) {
            record = make_record(
                DEITY_BLESSING_KIND, 0, BYTE_AT(hero, DEITY_ACTOR_LEVEL_OFFSET), 0, 0);
            *((unsigned char far *)screen_cells +
              (unsigned)BYTE_AT(hero, DEITY_ACTOR_ROW_OFFSET) * QMAJIK_TERRAIN_ROW_BYTES +
              (unsigned)BYTE_AT(hero, DEITY_ACTOR_COLUMN_OFFSET) * QMAJIK_TERRAIN_CELL_BYTES + QMAJIK_TERRAIN_CHANGED) |= QMAJIK_TERRAIN_SEEN;
            execute_cell_position_callbacks(BYTE_AT(hero, DEITY_ACTOR_ROW_OFFSET),
                                            BYTE_AT(hero, DEITY_ACTOR_COLUMN_OFFSET),
                                            record);
            free_record_chain(record);
        }
        /* Favor over eighty: two more maximum hit points and morale. */
        if (index > DEITY_REWARD_FAVOR_OVER &&
            random_below(DEITY_OMEN_ROLL_FACES) < DEITY_OMEN_ROLL_UNDER) {
            play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
            write_message_line(event_happens_message);
            write_message_line(event_fifth_warning);
            WORD_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET),
                    DEITY_STAT_MAXIMUM_HITS_OFFSET) += DEITY_REWARD_STAT_GAIN;
            BYTE_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET),
                    DEITY_STAT_MORALE_OFFSET) += DEITY_REWARD_STAT_GAIN;
            WORD_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET), DEITY_STAT_CURRENT_HITS_OFFSET) =
                WORD_AT(FAR_AT(hero, DEITY_ACTOR_STATS_OFFSET), DEITY_STAT_MAXIMUM_HITS_OFFSET);
            refresh_creature_panel(hero);
            timed_events[active_timed_event].timer = DEITY_FAVOR_AFTER_EVENT;
        }
        /* Favor over ninety-five: treasure scaled to the hero's level. */
        if (index > DEITY_TREASURE_FAVOR_OVER) {
            if (random_below(DEITY_TREASURE_ROLL_FACES) <
                    DEITY_TREASURE_ROLL_UNDER) {
                drop_hoard(BYTE_AT(hero, DEITY_ACTOR_LEVEL_OFFSET),
                                      BYTE_AT(hero, DEITY_ACTOR_LEVEL_OFFSET) /
                                          DEITY_TREASURE_LEVEL_DIVISOR + 1,
                                      BYTE_AT(hero, DEITY_ACTOR_ROW_OFFSET),
                                      BYTE_AT(hero, DEITY_ACTOR_COLUMN_OFFSET));
                write_message_line(event_sixth_warning);
            }
            timed_events[active_timed_event].timer = DEITY_FAVOR_AFTER_EVENT;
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
                DEITY_STRIKE_KIND, 0, BYTE_AT(hero, DEITY_ACTOR_LEVEL_OFFSET), 0, 0);
            resolve_strike_damage(hero, record);
            free_record_chain(record);
            timed_events[active_timed_event].timer = DEITY_FAVOR_AFTER_EVENT;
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
                dungeon_level / DEITY_CREATURE_LEVEL_DIVISOR +
                    DEITY_CREATURE_LEVEL_BASE);
            if (new_actor != 0) {
                BYTE_AT(new_actor, DEITY_ACTOR_MODES_OFFSET) &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
                BYTE_AT(new_actor, DEITY_ACTOR_MODES_OFFSET) |=
                    QMAJIK_CREATURE_REJECTS_RECRUITING;
                FAR_AT(new_actor, DEITY_ACTOR_QUARRY_OFFSET) = hero;
                BYTE_AT(new_actor, DEITY_ACTOR_STATE_FLAGS_OFFSET) |=
                    QMAJIK_CREATURE_HUNTING;
                x_address = &x;
                y_address = &y;
                *x_address = BYTE_AT(hero, DEITY_ACTOR_ROW_OFFSET);
                *y_address = BYTE_AT(hero, DEITY_ACTOR_COLUMN_OFFSET);
                find_open_position(x_address, y_address);
                place_cell_payload(*x_address, *y_address, new_actor);
                WORD_AT(new_actor, DEITY_ACTOR_STORED_MOVES_OFFSET) = game_clock + 1;
                cursor = new_actor;
                FAR_AT(cursor, 0) = creatures;
                if (creatures != 0)
                    FAR_AT(FAR_AT(cursor, 0), DEITY_RECORD_PREVIOUS_OFFSET) = cursor;
                creatures = new_actor;
                play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
                write_message_line(event_happens_message);
                write_message_line(event_spawn_warning);
            timed_events[active_timed_event].timer = DEITY_FAVOR_AFTER_EVENT;
            }
        }
    }

    active_timed_event = random_below(DEITY_COUNT) - 1;
    /* Past level two, top the creature list back up toward thirty. */
    if (dungeon_level > DEITY_REPOPULATION_LEVEL_OVER) {
        new_actor = creatures;
        index = 0;
        while (new_actor != 0) {
            ++index;
            new_actor = FAR_AT(new_actor, 0);
        }
        for (; index < DEITY_REPOPULATION_TARGET; ++index) {
            if (random_below(DEITY_REPOPULATION_ROLL_FACES) <
                    DEITY_REPOPULATION_ROLL_UNDER) {
                new_actor = create_creature(
                    QMAJIK_RANDOM_CREATURE_CHOICE,
                    QMAJIK_RANDOM_CREATURE_CHOICE,
                    QMAJIK_RANDOM_CREATURE_CHOICE,
                    dungeon_level / DEITY_CREATURE_LEVEL_DIVISOR +
                        DEITY_CREATURE_LEVEL_BASE);
                if (new_actor != 0) {
                    BYTE_AT(new_actor, DEITY_ACTOR_STATE_FLAGS_OFFSET) |=
                        QMAJIK_CREATURE_HUNTING;
                    WORD_AT(new_actor, DEITY_ACTOR_STORED_MOVES_OFFSET) = game_clock + 1;
                    FAR_AT(new_actor, 0) = creatures;
                    if (creatures != 0)
                        FAR_AT(FAR_AT(new_actor, 0),
                               DEITY_RECORD_PREVIOUS_OFFSET) = new_actor;
                    creatures = new_actor;
                    place_cell_payload(0, 0, new_actor);
                    if (find_visible_actor(BYTE_AT(hero, DEITY_ACTOR_ROW_OFFSET),
                                           BYTE_AT(hero, DEITY_ACTOR_COLUMN_OFFSET),
                                           BYTE_AT(new_actor, DEITY_ACTOR_ROW_OFFSET),
                                           BYTE_AT(new_actor, DEITY_ACTOR_COLUMN_OFFSET)) != 0)
                        play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
                }
            }
        }
    }
    return 0;
}
