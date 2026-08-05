#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Random actor phase-away relocation recovered from MAJIK.EXE. */

#define phase_shared shared_game_state
#define phase_screen                                                \
    (*(qmajik_display_runtime far *)                                 \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;
#ifndef __clang__
extern int random_below(int upper);
#endif

static char phase_message[] = "you phase away";

/* Teleport the actor to a random accepting square within ten rows and
   columns: detach it (repainting a phasing hero's old square from the
   saved image), clear mode bit 4, place it, and re-center a phasing
   hero's view. */
int phase_actor_away(qmajik_actor far *actor)
{
    int selected_row;
    int selected_column;
    int display_code;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_actor_from_cell(actor);

    if (phase_shared.hero == actor) {
        moveto(
            (row - phase_shared.view_top + 1) * phase_screen.cell_width,
            (column - phase_shared.view_left + 1) *
                phase_screen.cell_height);
        display_code = map_cell_glyph(row, column);
        if (position_is_in_view(row, column) != 0) {
            putimage(
                (row - phase_shared.view_top + 1) * phase_screen.cell_width,
                (column - phase_shared.view_left + 1) *
                    phase_screen.cell_height,
                phase_shared.view_wipe_image, 0);
            phase_shared.glyph_echo.bytes[0] = (unsigned char)display_code;
            draw_game_text(0, &phase_shared.glyph_echo.bytes[0]);
        }
        write_message_line(phase_message);
        phase_shared.screen_cells[row][column].glyph =
            (unsigned char)display_code;
    }

    phase_shared.screen_cells[row][column].flags |= 1;
    selected_row = selected_column = -1;
    while (abs(selected_row - row) > 10 ||
           abs(selected_column - column) > 10 ||
           position_in_bounds(selected_row, selected_column) == 0 ||
           cell_accepts_object(selected_row, selected_column) == 0) {
        selected_row = random_below(100);
        selected_column = random_below(50);
    }

    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
    place_cell_payload(selected_row, selected_column, actor);
    if (phase_shared.hero == actor) {
        if (record_is_in_view(phase_shared.hero) == 0)
            adjust_scrolling_view(
                phase_shared.hero->row,
                phase_shared.hero->column,
                0, 4, phase_shared.hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
