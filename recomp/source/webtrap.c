#include "qapi.h"
#include "gstate.h"
/* Actor interaction with a web field recovered from MAJIK.EXE. */

enum web_escape_rule {
    WEB_STRENGTH_AMOUNT_DIVISOR = 6,
    WEB_ESCAPE_THRESHOLD = 17,
    WEB_HOLD_TICKS_PER_LEVEL = 50,
    WEB_RELEASE_EVENT_KIND = 150
};

extern unsigned char floor_list_table;
#define web_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)
#ifndef web_message_buffer
extern char far shared_message_buffer[];
#define web_message_buffer shared_message_buffer
#endif

char web_escape_self[] = "you rip through the web!";
char web_escape_actor[] = " it rips through the web!";
char web_stuck_self[] = "you stick to the web!";
char web_stuck_format[] = "the %s is stuck to the web";

/* Entangle a creature in a web: the 0x406-boosted first base stat,
   less amount/6, over 17 rips through; otherwise the creature is held
   (mode 0x40) for the web record's level times fifty ticks (an event
   of kind 0x96 releases it).  Messages go to the hero or a watching
   hero. */
int apply_web_to_actor(qmajik_actor far *actor,
                       qmajik_pool_record far *source)
{
    qmajik_item far *web;

    if (total_actor_effect(
            actor, QMAJIK_TAG_STRENGTH,
            actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]) -
            source->magnitude / WEB_STRENGTH_AMOUNT_DIVISOR >
        WEB_ESCAPE_THRESHOLD) {
        if (shared_game_state.hero == actor) {
            write_message_line(web_escape_self);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       actor->row, actor->column) != 0L) {
            write_message_line(web_escape_actor);
        }
    } else {
        web = web_cell_heads[
            shared_game_state.grid[actor->row][actor->column].floor_list];
        if (shared_game_state.hero == actor) {
            write_message_line(web_stuck_self);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       actor->row, actor->column) != 0L) {
            sprintf(web_message_buffer, web_stuck_format,
                    describe_related_owner(actor));
            write_message_line(web_message_buffer);
        }
        actor->modes |= QMAJIK_CREATURE_HELD;
        create_event_record(0, actor, (void far *)0, (void far *)0,
                            web->level * WEB_HOLD_TICKS_PER_LEVEL,
                            WEB_RELEASE_EVENT_KIND,
                            QMAJIK_CREATURE_HELD);
    }
    return 0;
}


#undef web_cell_heads
