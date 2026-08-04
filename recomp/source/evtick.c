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

typedef unsigned char byte;

/* One deity: its name and its favor (the timer the tick decays). */
struct timed_event {
    char far *message;
    int timer;
};

#define BYTE_AT(pointer, offset) \
    (*(byte far *)((char far *)(pointer) + (offset)))
#define WORD_AT(pointer, offset) \
    (*(int far *)((char far *)(pointer) + (offset)))
#define FAR_AT(pointer, offset) \
    (*(char far * far *)((char far *)(pointer) + (offset)))

/* The hero pointer at DGROUP+0x143 (flat 0x4_06B3). */
#define hero (*(char far **)(QMAJIK_GAME_DATA_BASE + 323U))
extern char far *map_actor_heads;
/* The screen/terrain grid at DGROUP+0x13b: two bytes a cell, the
   second carrying the seen (2) and changed (1) bits. */
#define screen_cells (*(char far **)(QMAJIK_GAME_DATA_BASE + 315U))
/* Head of the creature list at DGROUP+0x13f (flat 0x4_06AF). */
#define creatures (*(char far **)(QMAJIK_GAME_DATA_BASE + 319U))
/* The game clock (turn counter) at DGROUP+0x11e (flat 0x4_068E). */
#define game_clock (*(int far *)(QMAJIK_GAME_DATA_BASE + 286U))

extern int random_below(int limit);
extern void play_sound_effect(int amount);
extern void remove_actor_effect_chain(char far *actor, char far *record);
extern char far *create_word_record(int kind, int zero, int subtype,
                                    int zero2, int zero3);
extern void execute_cell_position_callbacks(int x, int y,
                                            char far *record);
extern void resolve_strike_damage(char far *actor, char far *record);
extern void recycle_node_chain(char far *record);
extern void create_random_records(int stat, int amount, int x, int y);
extern char far *create_class_object(int first, int second, int third,
                                     int level);
extern void find_open_position(int far *x, int far *y);
extern void place_cell_payload(int x, int y, char far *actor);
extern long find_visible_actor(int x1, int y1, int x2, int y2);
extern void process_all_stages(char far *actor);
extern char far shared_message_buffer[];
#define event_output_buffer shared_message_buffer

#ifndef QMAJIK_C3AC8_DATA_OWNER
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

struct timed_event timed_events[9];         /* the nine deities and their favor */
char far *event_damage_names[6];            /* mood text per twenty favor points */
int active_timed_event;                     /* the deity in control of the world */
#else
#define timed_events ((struct timed_event near *)shared_deity_events)
#define event_damage_names shared_deity_moods
#define active_timed_event shared_deity_selection
#endif

/* One turn of the deity/world tick; see the header comment.  index
   doubles as the controlling deity's favor after the decay loop and
   as the creature count in the replenishment pass. */
int advance_timed_world_events(void)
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
    for (index = 0; index < 9; ++index) {
        if (index != active_timed_event) {
            --timed_events[index].timer;
            timed_events[index].timer = timed_events[index].timer < 0
                ? 0 : timed_events[index].timer;
        }
    }

    index = timed_events[active_timed_event].timer;
    if (BYTE_AT(hero, 0x2f) == active_timed_event)
        player_event = 1;

    /* Priestly character classes hear whose god rules and its mood. */
    if (random_below(20) < 11 &&
        (BYTE_AT(hero, 0x26) == 6 ||
         BYTE_AT(hero, 0x26) == 12 ||
         BYTE_AT(hero, 0x26) == 14 ||
         BYTE_AT(hero, 0x26) == 15 ||
         BYTE_AT(hero, 0x26) == 20 ||
         BYTE_AT(hero, 0x26) == 22 ||
         BYTE_AT(hero, 0x26) == 23)) {
        if (player_event)
            write_message_line(event_first_warning);
        else
            write_message_line(event_first_detail);
        strcpy(event_output_buffer,
               timed_events[active_timed_event].message);
        strcat(event_output_buffer, event_actor_message);
        strcat(event_output_buffer, event_damage_names[index / 20]);
        write_message_line(event_output_buffer);
    }

    if (player_event) {
        /* Favor under five: the god disowns the hero — an eighth off
           the maximum hit points and a new deity assigned at random. */
        if (index < 5 && random_below(20) < 6) {
            play_sound_effect(16);
            write_message_line(event_happens_message);
            write_message_line(event_second_warning);
            while ((BYTE_AT(hero, 0x2f) =
                    (byte)(random_below(9) - 1)) == active_timed_event)
                ;
            WORD_AT(FAR_AT(hero, 0x14), 0x0e) -=
                WORD_AT(FAR_AT(hero, 0x14), 0x0e) / 8;
            if (WORD_AT(FAR_AT(hero, 0x14), 0x10) >
                WORD_AT(FAR_AT(hero, 0x14), 0x0e))
                WORD_AT(FAR_AT(hero, 0x14), 0x10) =
                    WORD_AT(FAR_AT(hero, 0x14), 0x0e);
            process_all_stages(hero);
            timed_events[active_timed_event].timer = 50;
        }
        if (index > 50) {
            play_sound_effect(16);
            write_message_line(event_happens_message);
            write_message_line(event_third_warning);
        }
        /* Favor over sixty: blindness (modes bit 0x80) is lifted and
           the kind-0x30 effect stripped from the hero's chain. */
        if (index > 60 && random_below(20) < 11) {
            if (BYTE_AT(hero, 0x30) & 0x80) {
                write_message_line(event_fourth_warning);
                BYTE_AT(hero, 0x30) &= 0x7f;
            }
            if ((record = find_record_by_key_8(
                    *(long far *)((char far *)hero + 8), 0x30)) != 0)
                remove_actor_effect_chain(hero, record);
            timed_events[active_timed_event].timer = 50;
        }
        /* Favor over seventy: a variant-0x4c blessing lands on the
           hero's square (0x8000 marks a master-variant reference). */
        if (index > 70 && random_below(20) < 11) {
            record = create_word_record(
                0x804c, 0, BYTE_AT(hero, 0x28), 0, 0);
            *((byte far *)screen_cells +
              (unsigned)BYTE_AT(hero, 0x2b) * 100U +
              (unsigned)BYTE_AT(hero, 0x2c) * 2U + 1) |= 2;
            execute_cell_position_callbacks(BYTE_AT(hero, 0x2b),
                                            BYTE_AT(hero, 0x2c),
                                            record);
            recycle_node_chain(record);
        }
        /* Favor over eighty: two more maximum hit points and morale. */
        if (index > 80 && random_below(20) < 11) {
            play_sound_effect(16);
            write_message_line(event_happens_message);
            write_message_line(event_fifth_warning);
            WORD_AT(FAR_AT(hero, 0x14), 0x0e) += 2;
            BYTE_AT(FAR_AT(hero, 0x14), 0x12) += 2;
            WORD_AT(FAR_AT(hero, 0x14), 0x10) =
                WORD_AT(FAR_AT(hero, 0x14), 0x0e);
            process_all_stages(hero);
            timed_events[active_timed_event].timer = 50;
        }
        /* Favor over ninety-five: treasure scaled to the hero's level. */
        if (index > 95) {
            if (random_below(50) < 26) {
                create_random_records(BYTE_AT(hero, 0x28),
                                      BYTE_AT(hero, 0x28) / 4 + 1,
                                      BYTE_AT(hero, 0x2b),
                                      BYTE_AT(hero, 0x2c));
                write_message_line(event_sixth_warning);
            }
            timed_events[active_timed_event].timer = 50;
        }
    }

    if (!player_event) {
        /* A rival god below twenty favor strikes the hero (variant
           0x1c damage record scaled to the hero's level). */
        if (index < 20 && random_below(20) < 15) {
            write_message_line(event_seventh_warning);
            record = create_word_record(
                0x801c, 0, BYTE_AT(hero, 0x28), 0, 0);
            resolve_strike_damage(hero, record);
            recycle_node_chain(record);
            timed_events[active_timed_event].timer = 50;
        }
        /* Below five favor it sends a minion: a random creature fixed
           on the hero (quarry +0x10), hunting (state bit 1), with its
           turn credit due now. */
        if (index < 5 && random_below(20) < 15) {
            new_actor = create_class_object(0xffff, 0xffff, 0xffff,
                                            dungeon_level / 3 + 1);
            if (new_actor != 0) {
                BYTE_AT(new_actor, 0x30) &= 0xfe;
                BYTE_AT(new_actor, 0x30) |= 2;
                FAR_AT(new_actor, 0x10) = hero;
                BYTE_AT(new_actor, 0x2d) |= 1;
                x_address = &x;
                y_address = &y;
                *x_address = BYTE_AT(hero, 0x2b);
                *y_address = BYTE_AT(hero, 0x2c);
                find_open_position(x_address, y_address);
                place_cell_payload(*x_address, *y_address, new_actor);
                WORD_AT(new_actor, 0x24) = game_clock + 1;
                cursor = new_actor;
                FAR_AT(cursor, 0) = creatures;
                if (creatures != 0)
                    FAR_AT(FAR_AT(cursor, 0), 4) = cursor;
                creatures = new_actor;
                play_sound_effect(16);
                write_message_line(event_happens_message);
                write_message_line(event_spawn_warning);
                timed_events[active_timed_event].timer = 50;
            }
        }
    }

    active_timed_event = random_below(9) - 1;
    /* Past level two, top the creature list back up toward thirty. */
    if (dungeon_level > 2) {
        new_actor = creatures;
        index = 0;
        while (new_actor != 0) {
            ++index;
            new_actor = FAR_AT(new_actor, 0);
        }
        for (; index < 30; ++index) {
            if (random_below(50) < 26) {
                new_actor = create_class_object(0xffff, 0xffff, 0xffff,
                                                dungeon_level / 3 + 1);
                if (new_actor != 0) {
                    BYTE_AT(new_actor, 0x2d) |= 1;
                    WORD_AT(new_actor, 0x24) = game_clock + 1;
                    FAR_AT(new_actor, 0) = creatures;
                    if (creatures != 0)
                        FAR_AT(FAR_AT(new_actor, 0), 4) = new_actor;
                    creatures = new_actor;
                    place_cell_payload(0, 0, new_actor);
                    if (find_visible_actor(BYTE_AT(hero, 0x2b),
                                           BYTE_AT(hero, 0x2c),
                                           BYTE_AT(new_actor, 0x2b),
                                           BYTE_AT(new_actor, 0x2c)) != 0)
                        play_sound_effect(13);
                }
            }
        }
    }
    return 0;
}
