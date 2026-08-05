#include "qapi.h"
#include "gstate.h"
/* Actor theft resolution recovered from MAJIK.EXE. */

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
/* This call ABI carries the shared DGROUP buffer as a near offset. */
extern char far shared_message_buffer[];
#define theft_message_buffer shared_message_buffer
#else
extern char far theft_message_buffer[];
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int resolve_actor_attack();
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#ifndef __clang__
extern void detach_actor_from_cell();
#endif
#ifndef __clang__
extern void place_cell_payload();
#endif

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#define theft_actor_prefix ((char near *)293)
#else
char theft_message_buffer[157];
#endif
char theft_tug_message[] = "you feel a tug on your pack!";
char theft_attempt_message[] = "you attempt to steal!";
char theft_success_prefix[] = "you steal a";
#ifndef QMAJIK_NAVIGATION_TRANSLATION_UNIT
char theft_actor_prefix[] = "the ";
#endif
char theft_disappears_suffix[] = " disappears!!!";

/* Resolve the acting thief's pickpocket attempt on the victim.  A roll
   against the victim's perception (tag 0x41e) lets the victim feel the
   tug (or announces the hero's own attempt).  A successful attack roll
   moves the head of the victim's inventory into the thief's pack; a
   monster thief then vanishes - detached from its square and replaced
   elsewhere - with a message when the robbed hero can still reach it.
   The thief pays a full action either way. */
int resolve_actor_theft(qmajik_actor far *victim)
{
    void far *item;

    if (random_below(100) <
        total_actor_effect(victim, QMAJIK_TAG_DEXTERITY,
                           victim->stats->base_stats[
                               QMAJIK_AGILITY_BASE_STAT_INDEX])) {
        if (shared_game_state.hero == victim)
            write_message_line(theft_tug_message);
        else if (shared_game_state.focus_actor == shared_game_state.hero)
            write_message_line(theft_attempt_message);
    }

    if (resolve_actor_attack(shared_game_state.focus_actor, victim) != 0) {
        if ((item = victim->inventory) != 0) {
            unlink_actor_node(victim, item);
            insert_inventory_chain(shared_game_state.focus_actor, item);

            if (shared_game_state.focus_actor == shared_game_state.hero) {
                strcpy(theft_message_buffer, theft_success_prefix);
                strcat(theft_message_buffer,
                       format_item_display_name(item));
                write_message_line(theft_message_buffer);
            }

            if (can_see_coordinate(victim,
                                        shared_game_state.focus_actor->row,
                                        shared_game_state.focus_actor->column) != 0 &&
                shared_game_state.hero == victim) {
                play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
                strcpy(theft_message_buffer,
                       (char far *)theft_actor_prefix);
                strcat(theft_message_buffer,
                       describe_related_owner(shared_game_state.focus_actor));
                strcat(theft_message_buffer,
                       theft_disappears_suffix);
                write_message_line(theft_message_buffer);
            }

            if (shared_game_state.focus_actor != shared_game_state.hero) {
                detach_actor_from_cell(shared_game_state.focus_actor);
                place_cell_payload(0, 0, shared_game_state.focus_actor);
            }
        }
    }

    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#undef theft_message_buffer
#endif
