#include "qapi.h"
#include "gstate.h"
/* Escalating pit-trap damage and reinforcement recovered from MAJIK.EXE. */

extern unsigned char floor_list_table;
#define floor_record_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)

#ifndef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#ifndef __clang__
extern int rand(void);
#endif
#ifndef __clang__
extern int total_actor_effect(qmajik_actor far *actor,
                              qmajik_effect_tag tag, int base_value);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern void destroy_actor(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern int free_record_chain(void far *record);
#endif
#ifndef __clang__
extern int apply_poison();
#endif
#ifndef __clang__
extern qmajik_actor far *create_creature(
    int kind_index, int variant, int form, int level);
#endif
#ifndef __clang__
extern int set_record_state(qmajik_actor far *actor, int state);
#endif
#ifndef __clang__
extern int find_open_position(int far *row, int far *column);
#endif
#ifndef __clang__
extern int place_cell_payload(int row, int column, void far *payload);
#endif
#ifndef __clang__
extern void apply_combat_record(qmajik_actor far *actor,
                                void far *effect);
#endif
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif

char pit_avoided_message[] = "you avoid a pit trap";
char pit_fall_message[] = "you fall into a pit!";
char pit_spikes_message[] = "you hit spikes at the bottom!";
char pit_stun_message[] = "you are stunned";
char pit_poison_message[] = "the spikes were poisoned!";
char pit_boulder_message[] = "a boulder falls on your head!";
char pit_keeper_message[] = "the trapkeeper arrives!";

/* Resolve a pit trap: an avoidance roll (percentile plus the source's
   amount against the dexterity-adjusting effect total) may skip it all;
   otherwise the trap record's level word deals escalating harm — the
   fall, then threshold-gated spikes, stun, poison, and boulder damage;
   past the final threshold a trapkeeper spawns beside the victim,
   fixed on the hero and linked into the creature list. */
int apply_pit_trap(qmajik_actor far *victim,
                   qmajik_pool_record far *source_effect)
{
    qmajik_actor far *trapkeeper_chain_tail;
    qmajik_actor far *trapkeeper;
    qmajik_item far *pit_trap;
    qmajik_pool_record far *stun_effect;
    int far *spawn_row_pointer;
    int far *spawn_column_pointer;
    int spawn_row;
    int spawn_column;
    register int trap_level;

    if (rand() % QMAJIK_PERCENT_ROLL_FACES + source_effect->magnitude <
        total_actor_effect(victim, QMAJIK_TAG_DEXTERITY,
                           victim->stats->base_stats[
                               QMAJIK_AGILITY_BASE_STAT_INDEX])) {
        write_message_line(pit_avoided_message);
        return 0;
    }

    pit_trap = floor_record_heads[
        shared_game_state.grid[victim->row][victim->column].floor_list];
    trap_level = pit_trap->level;
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    write_message_line(pit_fall_message);
    victim->stats->hit_points -= trap_level;

    if (victim->stats->hit_points < 0) {
        destroy_actor(victim);
        return 0;
    }

    victim->modes |= QMAJIK_CREATURE_HELD;
    create_event_record(0, victim, 0, 0, 0, 0,
                        trap_level * QMAJIK_PIT_HOLD_TURNS_PER_LEVEL,
                        QMAJIK_PIT_RELEASE_HANDLER,
                        QMAJIK_CREATURE_HELD);

    if (trap_level < QMAJIK_PIT_SPIKE_THRESHOLD)
        return 1;
    if (trap_level > QMAJIK_PIT_SPIKE_THRESHOLD) {
        write_message_line(pit_spikes_message);
        victim->stats->hit_points -= trap_level;
        if (victim->stats->hit_points < 0) {
            destroy_actor(victim);
            return 1;
        }
    }

    if (trap_level > QMAJIK_PIT_STUN_THRESHOLD) {
        write_message_line(pit_stun_message);
        stun_effect = make_record(
            QMAJIK_MASTER_VARIANT_MARK | QMAJIK_PIT_STUN_DEFINITION,
            0, trap_level, 0, 0);
        apply_combat_record(victim, stun_effect);
        free_record_chain(stun_effect);
    }

    if (trap_level > QMAJIK_PIT_POISON_THRESHOLD) {
        write_message_line(pit_poison_message);
        apply_poison(victim, source_effect);
    }

    if (trap_level > QMAJIK_PIT_BOULDER_THRESHOLD) {
        write_message_line(pit_boulder_message);
        victim->stats->hit_points -= trap_level;
        if (victim->stats->hit_points < 0) {
            destroy_actor(victim);
            return 0;
        }
    }

    if (trap_level <= QMAJIK_PIT_KEEPER_THRESHOLD)
        return 0;

    write_message_line(pit_keeper_message);
    spawn_row_pointer = &spawn_row;
    spawn_column_pointer = &spawn_column;
    *spawn_row_pointer = victim->row;
    *spawn_column_pointer = victim->column;

    trapkeeper = 0;
    while (trapkeeper == 0) {
        trapkeeper = create_creature(
            random_below(QMAJIK_CREATURE_KIND_COUNT) -
                QMAJIK_RANDOM_RESULT_BASE,
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE, trap_level);
    }

    trapkeeper->quarry = shared_game_state.hero;
    set_record_state(trapkeeper, QMAJIK_STATE_START_HUNTING);
    trapkeeper->stored_moves =
        shared_game_state.game_clock + QMAJIK_SCHEDULE_NEXT_TURN;
    find_open_position(spawn_row_pointer, spawn_column_pointer);
    place_cell_payload(*spawn_row_pointer, *spawn_column_pointer,
                       trapkeeper);

    trapkeeper_chain_tail = trapkeeper;
    while (trapkeeper_chain_tail->next != 0)
        trapkeeper_chain_tail = trapkeeper_chain_tail->next;
    trapkeeper_chain_tail->next = shared_game_state.creature_list;
    if (shared_game_state.creature_list != 0)
        trapkeeper_chain_tail->next->previous = trapkeeper_chain_tail;
    shared_game_state.creature_list = trapkeeper;
    return 0;
}

#undef floor_record_heads
