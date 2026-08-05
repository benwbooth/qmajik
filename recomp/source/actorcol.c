#include "qapi.h"
#include "gstate.h"
/* Creature-on-creature mid-flight collision recovered from MAJIK.EXE. */

#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int run_tag_holder();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern void far * destroy_actor();
#endif
#ifndef __clang__
extern int draw_hit_points();
#endif

static char monster_hits_player[] = "a monster flys into you";
static char spellcast_interrupted[] = "the spellcast is interrupted";
static char player_hits_monster[] = "you fly into a monster";

/* One creature in flight strikes another: both run their collision action
   lists (kinds 0x405 and 0x402), an interrupted spellcast drops back to
   mode 1, and -- when the link gate below allows and the flier still has
   its flight effect -- each may lose hit points rolled from the
   other's shield byte (heavier things hit harder).  The hero's hits line
   is redrawn afterwards. */
int resolve_actor_collision(qmajik_actor far *flying,
                            qmajik_actor far *struck)
{
    play_sound_effect(QMAJIK_SOUND_CRACKLE_SHORT);
    run_tag_holder(struck, QMAJIK_TAG_TOUCH_PRIMARY);
    run_tag_holder(flying, QMAJIK_TAG_ITEM_IMPACT);

    if (shared_game_state.hero == struck) {
        write_message_line(monster_hits_player);
        if ((struck->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
            /* state bit 4: mid-spellcast; back to mode 1 (see set_record_state) */
            set_record_state(struck, QMAJIK_STATE_START_HUNTING);
            write_message_line(spellcast_interrupted);
        }
    }
    if (shared_game_state.hero == flying)
        write_message_line(player_hits_monster);

    if ((flying->leader == 0 || struck->leader == 0) &&
        (flying->leader != 0 || struck->leader != 0 ||
         shared_game_state.hero == struck ||
         shared_game_state.hero == flying) &&
        (flying->leader == 0 || shared_game_state.hero != struck)) {
        if (find_record_by_kind(
                flying->effects, QMAJIK_EFFECT_ITEM_FLIGHT) != 0) {
            if (random_below(50) < 35) {
                struck->stats->hit_points -=
                    random_below((flying->shield / 50) << 3);
                if (struck->stats->hit_points < 0)
                    destroy_actor(struck);
            }
            if (random_below(50) < 19) {
                flying->stats->hit_points -=
                    random_below((struck->shield / 50) << 2);
                if (flying->stats->hit_points < 0)
                    destroy_actor(flying);
            }
        }
        if (shared_game_state.hero == struck)
            draw_hit_points(struck);
        if (shared_game_state.hero == flying)
            draw_hit_points(flying);
    }
    return 0;
}
