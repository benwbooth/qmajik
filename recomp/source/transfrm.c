#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Full-moon creature transformation recovered from MAJIK.EXE. */

enum transformation_rule {
    TRANSFORMATION_MINIMUM_DUNGEON_LEVEL = 10,
    TRANSFORMATION_ROLL_FACES = 100,
    TRANSFORMATION_MARKER_EFFECT = 28,
    TRANSFORMATION_MARKER_MAGNITUDE = 27,
    TRANSFORMATION_SPEED_EFFECT = 156,
    TRANSFORMATION_SPEED_MAGNITUDE = 1,
    TRANSFORMATION_GLYPH = 97,
    TRANSFORMATION_PACE_DIVISOR = 3
};

/* Game-state block view: the level, the creature list and the hero. */

extern char far shared_message_buffer[];
#define transformation_message_buffer shared_message_buffer
#ifndef __clang__
extern void far *find_record_by_kind(void far *effects, int kind);
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern void prepend_effect_record();
#endif
#ifndef __clang__
extern void set_record_state();
#endif

char transformation_format[] =
    "the %s gets hairier, faster and stronger!";

/* The full-moon pass, run from the calendar on day 15 past level ten.
   Each creature of kinds 0, 2, 13 or 14 not already changed (kind-0x1c
   effect of magnitude 0x1b) may change, dungeon-level times in a
   hundred: glyph 0x61, marker effects 0x1c/0x1b and 0x9c/1 attached,
   pace cut to a third plus one, damage, strength and to-hit doubled,
   quarry fixed on the hero, and mode 1 (hunting) selected. */
int transform_random_actors(void)
{
    qmajik_actor far *actor;
    qmajik_effect_record far *record;

    if (shared_game_state.dungeon_level >=
        TRANSFORMATION_MINIMUM_DUNGEON_LEVEL) {
        actor = shared_game_state.creature_list;
        while (actor != 0) {
            if (((record = (qmajik_effect_record far *)
                     find_record_by_kind(actor->effects,
                                         TRANSFORMATION_MARKER_EFFECT))
                     == 0 || record->magnitude !=
                         TRANSFORMATION_MARKER_MAGNITUDE) &&
                (actor->kind_index == 0 || actor->kind_index == 2 ||
                 actor->kind_index == 13 || actor->kind_index == 14) &&
                shared_game_state.hero != actor &&
                random_below(TRANSFORMATION_ROLL_FACES) <=
                    shared_game_state.dungeon_level) {
                if (find_visible_actor(
                        shared_game_state.hero->row,
                        shared_game_state.hero->column,
                        actor->row, actor->column) != 0L) {
                    sprintf(
                        transformation_message_buffer,
                        transformation_format,
                        describe_related_owner(actor));
                    write_message_line(
                        transformation_message_buffer);
                }

                actor->glyph = TRANSFORMATION_GLYPH;
                prepend_effect_record(
                    actor, TRANSFORMATION_MARKER_EFFECT, 0,
                    TRANSFORMATION_MARKER_MAGNITUDE, 0, 0);
                prepend_effect_record(
                    actor, TRANSFORMATION_SPEED_EFFECT, 0,
                    TRANSFORMATION_SPEED_MAGNITUDE, 0, 0);
                actor->stats->pace =
                    actor->stats->pace / TRANSFORMATION_PACE_DIVISOR + 1;
                actor->stats->damage = actor->stats->damage << 1;
                actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX] =
                    actor->stats->base_stats[
                        QMAJIK_STRENGTH_BASE_STAT_INDEX] << 1;
                actor->stats->to_hit = actor->stats->to_hit << 1;
                actor->quarry =
                    shared_game_state.hero;
                set_record_state(actor, 1);
            }
            actor = actor->next;
        }
    }
    return 0;
}
