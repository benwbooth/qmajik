#include "qapi.h"
#include "gstate.h"
/* Three focus-actor glyph transitions recovered from MAJIK.EXE. */

enum focus_glyph_transition_rule {
    QMAJIK_FOCUS_GLYPH_ROLL_FACES = 10,
    QMAJIK_FOCUS_GLYPH_CHANGE_AT_OR_ABOVE = 6
};
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int position_is_in_view(int row, int column);
#endif
#ifndef __clang__
extern int can_see_coordinate(qmajik_actor far *actor,
                                   int row, int column);
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

char focus_glyph_prefix[] = "the ";
char focus_glyph_b_suffix[] = " turns into a bat!";
char focus_glyph_v_suffix[] = " regains his form!";
char focus_glyph_a_suffix[] = " turns into a wolf!";

/* Turn the acting creature's glyph to 'b' (a bat) -- 40% chance, never
   when it already is one -- announcing it when the hero can see the
   square; marks the square changed and charges one minimum action. */
int change_focus_glyph_b(void)
{
    if (shared_game_state.focus_actor->glyph == 'b' ||
        random_below(QMAJIK_FOCUS_GLYPH_ROLL_FACES) <
            QMAJIK_FOCUS_GLYPH_CHANGE_AT_OR_ABOVE)
        return 0;
    shared_game_state.focus_actor->glyph = 'b';
    if (position_is_in_view(shared_game_state.focus_actor->row,
                            shared_game_state.focus_actor->column) &&
        can_see_coordinate(shared_game_state.hero,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_game_state.focus_actor));
        strcat(message_buffer, focus_glyph_b_suffix);
        write_message_line(message_buffer);
    }
    shared_game_state.screen_cells[shared_game_state.focus_actor->row]
        [shared_game_state.focus_actor->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}

/* Turn the acting creature's glyph back to 'V' (the vampire regains
   his form) under the same odds, visibility message, and cost. */
int change_focus_glyph_v(void)
{
    if (shared_game_state.focus_actor->glyph == 'V' ||
        random_below(QMAJIK_FOCUS_GLYPH_ROLL_FACES) <
            QMAJIK_FOCUS_GLYPH_CHANGE_AT_OR_ABOVE)
        return 0;
    shared_game_state.focus_actor->glyph = 'V';
    if (position_is_in_view(shared_game_state.focus_actor->row,
                            shared_game_state.focus_actor->column) &&
        can_see_coordinate(shared_game_state.hero,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_game_state.focus_actor));
        strcat(message_buffer, focus_glyph_v_suffix);
        write_message_line(message_buffer);
    }
    shared_game_state.screen_cells[shared_game_state.focus_actor->row]
        [shared_game_state.focus_actor->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}

/* Turn the acting creature's glyph to 'a' (the message says wolf)
   under the same odds, visibility message, and cost. */
int change_focus_glyph_a(void)
{
    if (shared_game_state.focus_actor->glyph == 'a' ||
        random_below(QMAJIK_FOCUS_GLYPH_ROLL_FACES) <
            QMAJIK_FOCUS_GLYPH_CHANGE_AT_OR_ABOVE)
        return 0;
    shared_game_state.focus_actor->glyph = 'a';
    if (position_is_in_view(shared_game_state.focus_actor->row,
                            shared_game_state.focus_actor->column) &&
        can_see_coordinate(shared_game_state.hero,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column)) {
        strcpy(message_buffer, focus_glyph_prefix);
        strcat(message_buffer,
               describe_related_owner(shared_game_state.focus_actor));
        strcat(message_buffer, focus_glyph_a_suffix);
        write_message_line(message_buffer);
    }
    shared_game_state.screen_cells[shared_game_state.focus_actor->row]
        [shared_game_state.focus_actor->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}
