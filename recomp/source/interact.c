#include "qapi.h"
#include "gstate.h"
/* Melee swing at a creature's quarry recovered from MAJIK.EXE. */

enum interaction_rule {
    INTERACTION_CONFUSION_DIRECTION_ROLL = 9,
    INTERACTION_MOVE_COST_BONUS = 1
};

/* Bare record-header view; only the chain is walked (find-by-kind). */
struct interaction_record {
    struct interaction_record far *next;
};

/* Partial creature-record view (49 bytes; recomp/NAMING.md). */
typedef qmajik_actor interaction_actor;

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the hero pointer at +0x143
 * is read here.
 */

#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int object_attempt_step();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern char far * describe_related_owner();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int resolve_actor_attack();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int melee_apply_hit_damage();
#endif
#ifndef __clang__
extern int attack_speed_tier();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

#ifndef interaction_message_buffer
extern char far shared_message_buffer[];
#define interaction_message_buffer shared_message_buffer
#endif
#ifndef interaction_prefix
char interaction_prefix[] = "the ";
#endif
char interaction_first_suffix[] = " takes a swing at";
char interaction_current_suffix[] = " you!";
char interaction_other_prefix[] = " the ";
char interaction_second_suffix[] = " hits";

/* One melee swing at the creature's quarry.  A creature carrying a
   confusion effect staggers one random noncentral step instead.  Otherwise:
   announce the swing when the hero can see it, strip the quarry's running
   effect, resolve
   the to-hit (resolve_actor_attack), on a hit announce and apply the
   melee damage, and charge the swing's turn cost -- the attacker's pace
   over its link tier, plus one -- to its stored moves.  Answers 1 when a
   swing happened, 0 with no quarry, or the stagger step's own answer. */
int process_target_interaction(interaction_actor far *actor,
                               struct interaction_record far *record)
{
    interaction_actor far *quarry;
    register int direction_or_speed_tier;

    if (find_record_by_kind(actor->effects,
                            QMAJIK_EFFECT_CONFUSION) != 0) {
        do {
        } while ((direction_or_speed_tier =
                      random_below(INTERACTION_CONFUSION_DIRECTION_ROLL)) ==
                 QMAJIK_DIRECTION_CENTER);
        direction_or_speed_tier =
            object_attempt_step(actor, direction_or_speed_tier);
        return direction_or_speed_tier;
    }

    quarry = actor->quarry;
    if (quarry == 0)
        return 0;

    if (find_visible_actor(
            shared_game_state.hero->row,
            shared_game_state.hero->column,
            actor->row, actor->column) != 0) {
        strcpy(interaction_message_buffer,
                                  interaction_prefix);
        strcat(interaction_message_buffer,
                                   describe_related_owner(actor));
        strcat(interaction_message_buffer,
                                   interaction_first_suffix);
        if (actor->quarry == shared_game_state.hero) {
            strcat(interaction_message_buffer,
                                       interaction_current_suffix);
        } else {
            strcat(interaction_message_buffer,
                                       interaction_other_prefix);
            strcat(interaction_message_buffer,
                                       describe_related_owner(quarry));
        }
        write_message_line(interaction_message_buffer);
    }

    if ((record = find_record_by_kind(
             quarry->effects, QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(quarry, record);

    if (resolve_actor_attack(actor, quarry) != 0) {
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
        if (find_visible_actor(
                shared_game_state.hero->row,
                shared_game_state.hero->column,
                actor->row, actor->column) != 0) {
            strcpy(interaction_message_buffer,
                                      interaction_prefix);
            strcat(interaction_message_buffer,
                                       describe_related_owner(actor));
            strcat(interaction_message_buffer,
                                       interaction_second_suffix);
            if (actor->quarry == shared_game_state.hero) {
                strcat(interaction_message_buffer,
                                           interaction_current_suffix);
            } else {
                strcat(interaction_message_buffer,
                                           interaction_other_prefix);
                strcat(interaction_message_buffer,
                                           describe_related_owner(quarry));
            }
            write_message_line(interaction_message_buffer);
        }
        melee_apply_hit_damage(actor, quarry);
    }

    /* Preserve the recovered register reuse for the turn-cost divisor. */
    direction_or_speed_tier = attack_speed_tier(actor);
    actor->stored_moves +=
        pace_after_effects(actor) / direction_or_speed_tier +
        INTERACTION_MOVE_COST_BONUS;
    return 1;
}
