#include "qapi.h"
#include "gstate.h"
/* Noise-driven waking and retargeting recovered from MAJIK.EXE. */

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
/* +8 is the record/field list table at 0x4_0AD2 (catalog section 9). */
#define follow_field_groups \
    (*(unsigned long far * far *)(&floor_list_table + 8U))
#define follow_message_buffer ((char far *)shared_message_buffer)
#else
extern unsigned long far *follow_field_groups;
extern char far follow_message_buffer[];
#endif
#define follow_map ((qmajik_index_row far *)shared_game_state.grid)

static char active_follow_prefix[] = "you hear a ";
static char active_follow_suffix[] = " bellow!";
#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#define actor_follow_prefix ((char near *)293)
#else
static char actor_follow_prefix[] = "the ";
#endif
static char actor_follow_suffix[] = " wakes up!!";

/* The acting creature's noise reaches this actor.  Only masterless
   acting creatures carry, 9 times in 20, and a silencing-field
   field on the actor's square silences it.  The hero hears a bellow
   when he is the one it happens to; a sleeping actor (state bit 2)
   wakes, with "wakes up!!" if the hero can see it.  An awake actor
   that notices things (mode bit 1 clear) and is not already involved
   picks up the acting creature's quarry - or fixes on the hero when
   the hero made the noise.  The acting creature banks a third of its
   action cost for the disturbance. */
int wake_on_noise(qmajik_actor far *actor)
{
    if (shared_game_state.focus_actor->leader != 0 ||
        random_below(20) < 11)
        return 0;

    if (find_record_by_kind(
            follow_field_groups[follow_map[actor->row]
                [actor->column].record_list],
                QMAJIK_EFFECT_SILENCING_FIELD) != 0)
        return 0;

    if (shared_game_state.hero == actor &&
        shared_game_state.focus_actor != shared_game_state.hero) {
        play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
        strcpy(follow_message_buffer, active_follow_prefix);
        strcat(follow_message_buffer,
               describe_related_owner(shared_game_state.focus_actor));
        strcat(follow_message_buffer, active_follow_suffix);
        write_message_line(follow_message_buffer);
    }

    if ((actor->state_flags & 2) != 0) {
        set_record_state(actor, 1);
        if (find_visible_actor(shared_game_state.hero->row,
                               shared_game_state.hero->column,
                               actor->row, actor->column) != 0) {
            sprintf(follow_message_buffer,
                    (char far *)actor_follow_prefix);
            strcat(follow_message_buffer,
                   describe_related_owner(actor));
            strcat(follow_message_buffer, actor_follow_suffix);
            write_message_line(follow_message_buffer);
        }
        if (shared_game_state.focus_actor == shared_game_state.hero)
            return 1;
    }

    if ((actor->modes & 1) == 0 &&
        shared_game_state.hero != actor &&
        actor->leader != shared_game_state.hero &&
        shared_game_state.focus_actor->quarry != actor) {
        if (shared_game_state.focus_actor != shared_game_state.hero)
            actor->quarry = shared_game_state.focus_actor->quarry;
        else {
            actor->quarry = shared_game_state.hero;
            return 1;
        }
    }

    if (shared_game_state.focus_actor != shared_game_state.hero)
        shared_game_state.focus_actor->stored_moves +=
            pace_after_effects(shared_game_state.focus_actor) / 3 + 1;
    return 1;
}

#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#undef follow_message_buffer
#undef follow_field_groups
#endif
#undef follow_map
