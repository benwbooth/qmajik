#include "qapi.h"
#include "gstate.h"
/* Monster taming and standoff scheduling recovered from MAJIK.EXE. */

enum tame_rule {
    TAME_STANDOFF_MINIMUM = 1,
    TAME_STANDOFF_MAXIMUM = 10,
    TAME_FOLLOWER_DURATION = 400,
    TAME_POSITIVE_LEVEL_DELAY_SCALE = 1000,
    TAME_POSITIVE_LEVEL_DELAY_BASE = 30,
    TAME_NEGATIVE_LEVEL_DELAY_SCALE = 30,
    TAME_EVENT_DELAY_BASE = 1
};

extern char far shared_message_buffer[];
#define tame_message_buffer shared_message_buffer
#ifndef __clang__
extern void read_text_input(char far *buffer);
#endif
#ifndef __clang__
extern int atol(char far *buffer);
#endif
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif
#ifndef __clang__
extern int create_event_record();
#endif

static char no_monster_message[] = "no monster";
static char tame_self_message[] = "you can't tame yourself";
static char already_tamed_message[] = "monster already tamed";
static char tame_no_effect_message[] = "it seems to have no effect!";
static char tamed_message[] = "it is tamed";
static char standoff_prompt[] =
    "enter standoff distance  <= 10 steps ";

/* Tame a monster to the acting creature: give it a standing-order effect
   whose magnitude is the prompted standoff distance, plus a follower-duration
   record, then schedule the release handler
   event after a delay that grows with the tamer's level advantage.
   Creator arguments run (owner,) kind, strength, magnitude, tag,
   handler. */
int tame_monster(monster)
qmajik_actor far *monster;
{
    qmajik_effect_record far *order;
    qmajik_effect_record far *bond;
    register int distance;

    if (monster == 0) {
        write_message_line(no_monster_message);
        return 0;
    }
    if (shared_game_state.focus_actor == monster) {
        write_message_line(tame_self_message);
        return 1;
    }
    if (monster->leader != 0) {
        write_message_line(already_tamed_message);
        return 1;
    }
    if ((monster->modes & QMAJIK_CREATURE_REJECTS_RECRUITING) != 0) {
        write_message_line(tame_no_effect_message);
        return 1;
    }

    monster->leader = shared_game_state.focus_actor;
    monster->quarry = 0;
    if (shared_game_state.focus_actor == shared_game_state.hero)
        write_message_line(tamed_message);
    write_message_line(standoff_prompt);
    read_text_input(tame_message_buffer);
    distance = atol(tame_message_buffer);
    distance = distance <= 0 ? TAME_STANDOFF_MINIMUM : distance;
    distance = distance > TAME_STANDOFF_MAXIMUM
        ? TAME_STANDOFF_MAXIMUM : distance;

    order = prepend_effect_record(
        monster, QMAJIK_EFFECT_TAMED_ORDER, 0, distance,
        QMAJIK_TAG_ACTION_PHASE, QMAJIK_HANDLER_FOLLOWER_POSITION);
    bond = (qmajik_effect_record far *)make_record(
        QMAJIK_EFFECT_FOLLOWER_DURATION, 0, TAME_FOLLOWER_DURATION,
        QMAJIK_TAG_PRE_ACTION_PHASE, QMAJIK_HANDLER_FOLLOWER_DURATION);
    insert_node_after(order, bond);

    /* distance is reused as the event delay from here on. */
    distance = shared_game_state.focus_actor->level - monster->level;
    distance = distance >= 0
        ? distance * TAME_POSITIVE_LEVEL_DELAY_SCALE +
              TAME_POSITIVE_LEVEL_DELAY_BASE
        : distance * -TAME_NEGATIVE_LEVEL_DELAY_SCALE;
    create_event_record(0, monster, 0, 0, order,
                        distance + TAME_EVENT_DELAY_BASE,
                        QMAJIK_HANDLER_RELEASE_BOUND_ACTOR, 0);
    monster->quarry = 0;
    set_record_state(monster, QMAJIK_STATE_START_HUNTING);
    shared_game_state.screen_cells[monster->row][monster->column].flags |=
        QMAJIK_TERRAIN_CHANGED;
    return 1;
}
