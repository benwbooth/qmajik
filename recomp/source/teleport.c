#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Actor teleport and display repair recovered from MAJIK.EXE. */

#define teleport_shared \
    (*(qmajik_game_state_record near *)QMAJIK_GAME_DATA_BASE)
extern unsigned char video_class;
#define teleport_screen \
    (*(qmajik_display_runtime near *) \
         ((unsigned char near *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int detach_actor_from_cell();
#endif
#ifndef __clang__
extern void moveto(int x, int y);
#endif
#ifndef __clang__
extern int map_cell_glyph(int row, int column);
#endif
#ifndef __clang__
extern int draw_game_text();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int find_open_position();
#endif
#ifndef __clang__
extern int place_cell_payload();
#endif
#ifndef __clang__
extern int record_is_in_view(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int adjust_scrolling_view();
#endif
#ifndef __clang__
extern int refresh_actor_view_edges();
#endif

static char teleport_message[] = "you teleport";

/* Teleport a creature to an open square beside the acting creature:
   erase and repaint its old square (with a message when the mover is
   the hero), reattach it at the found position, and rescroll the view
   when the hero moved out of it. The guard takes signed differences --
   the mover must sit at least two rows and two columns before the
   caster's square, exactly as compiled. */
int teleport_actor(qmajik_actor far *actor)
{
    int display_code;
    int far *row_address;
    int far *column_address;
    int selected_row;
    int selected_column;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    if (teleport_shared.focus_actor->row - row < 2 ||
        teleport_shared.focus_actor->column - column < 2)
        return 0;

    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    detach_actor_from_cell(actor);
    if (teleport_shared.hero == actor) {
        moveto(
            (row - teleport_shared.view_top + 1) *
                teleport_screen.cell_width,
            (column - teleport_shared.view_left + 1) *
                teleport_screen.cell_height);
        display_code = map_cell_glyph(row, column);
        teleport_shared.glyph_echo.bytes[0] =
            display_code & QMAJIK_LOW_BYTE_MASK;
        draw_game_text(0, &teleport_shared.glyph_echo.bytes[0]);
        write_message_line(teleport_message);
        teleport_shared.screen_cells[row][column].glyph =
            display_code & QMAJIK_LOW_BYTE_MASK;
    }
    teleport_shared.screen_cells[row][column].flags |= 1;

    row_address = &selected_row;
    column_address = &selected_column;
    *row_address = teleport_shared.focus_actor->row;
    *column_address = teleport_shared.focus_actor->column;
    find_open_position(row_address, column_address);
    place_cell_payload(*row_address, *column_address, actor);

    if (teleport_shared.hero == actor) {
        if (record_is_in_view(teleport_shared.hero) == 0)
            adjust_scrolling_view(
                teleport_shared.hero->row,
                teleport_shared.hero->column,
                0, 4, teleport_shared.hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
