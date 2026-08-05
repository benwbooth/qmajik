#include "qapi.h"
#include "gstate.h"
/* Continuing paralyzation update recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3). */
typedef qmajik_actor paralyzed_actor;

/* Contextual name for the canonical paralyzation effect. */
typedef qmajik_effect_record paralyzation_source;

#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern int record_is_in_view();
#endif
#ifndef __clang__
extern int adjust_scrolling_view(int row, int column, int direction,
                                 int mode, unsigned char glyph);
#endif
#ifndef __clang__
extern int refresh_actor_view_edges();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char paralyzation_player_message[] = "you are still paralyzed";
char paralyzation_actor_message[] = "it is still paralyzed";
char paralyzation_resist_player[] = "you resist paralyzation!";
char paralyzation_resist_actor[] = "it resists paralyzation!";
#endif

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
