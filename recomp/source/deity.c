#include "qapi.h"
#include "gstate.h"
#include "deities.h"
#include "goddata.h"
/* Creature prayer and deity-favor update recovered from MAJIK.EXE. */

enum deity_prayer_layout {
    DEITY_MESSAGE_BUFFER_BYTES = 157
};

enum deity_prayer_rule {
    DEITY_PRAYER_ROLL = 20,
    DEITY_PRAYER_SKIP_LIMIT = 13,
    DEITY_ANNOUNCEMENT_ROLL = 20,
    DEITY_ANNOUNCEMENT_LIMIT = 8
};


#define deity_records ((qmajik_deity near *)shared_deity_events)
#define selected_deity shared_deity_selection
extern char far shared_message_buffer[];
#define deity_message_buffer shared_message_buffer

/* A non-hero creature's prayer: only creatures worshipping a deity
   other than the hero's pray, seven times in twenty.  When the hero
   can see it, the prayer may be announced; priestly variants earn
   level-scaled favor for their deity (others one point), capped at
   one hundred, and the prayer costs the creature one move. */
int update_deity_prayer(qmajik_actor far *actor)
{
    register int increment;
    char far *deity_name;

    selected_deity = shared_game_state.focus_actor->temperament;
    if (shared_game_state.hero->temperament == selected_deity ||
        random_below(DEITY_PRAYER_ROLL) < DEITY_PRAYER_SKIP_LIMIT)
        return 0;

    if (find_visible_actor(shared_game_state.hero->row,
                           shared_game_state.hero->column,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column) != 0L &&
        random_below(DEITY_ANNOUNCEMENT_ROLL) <
            DEITY_ANNOUNCEMENT_LIMIT) {
        strcpy(deity_message_buffer, deity_message_prefix);
        strcat(deity_message_buffer,
               describe_related_owner(actor));
        strcat(deity_message_buffer, deity_message_suffix);
        deity_name = deity_records[selected_deity].name;
        strcat(deity_message_buffer, deity_name);
        write_message_line(deity_message_buffer);
    }

    if (actor->variant == QMAJIK_CLASS_ROW_06 ||
        actor->variant == QMAJIK_CLASS_ROW_12 ||
        actor->variant == QMAJIK_CLASS_ROW_14 ||
        actor->variant == QMAJIK_CLASS_ROW_15 ||
        actor->variant == QMAJIK_CLASS_ROW_20 ||
        actor->variant == QMAJIK_CLASS_ROW_22 ||
        actor->variant == QMAJIK_CLASS_ROW_23) {
        increment = actor->level / QMAJIK_PRIEST_FAVOR_LEVEL_DIVISOR +
                    QMAJIK_PRIEST_FAVOR_BASE;
    } else {
        increment = QMAJIK_PRIEST_FAVOR_BASE;
    }

    deity_records[selected_deity].favor += increment;
    deity_records[selected_deity].favor =
        deity_records[selected_deity].favor > QMAJIK_MAXIMUM_DEITY_FAVOR
            ? QMAJIK_MAXIMUM_DEITY_FAVOR
            : deity_records[selected_deity].favor;
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
