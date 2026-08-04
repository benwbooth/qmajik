#include "gstate.h"
/* Player map-targeting action recovered from MAJIK.EXE. */

struct target_actor {
    char unused_00[8];
    void far *related_records;
    char unused_0c[0x18];
    int accumulated_action;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    char unused_2d;
    unsigned char state;
};

struct target_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct target_display_cell target_display_row[50];

struct target_shared_state {
    char unused_0000[0x60];
    unsigned char single_glyph[1];
    char unused_0061[0xaf];
    long draw_extent;
    int view_row;
    int view_column;
    char unused_0118[0x23];
    target_display_row far *display;
    char unused_013f[4];
    struct target_actor far *focus_actor;
};

struct target_metrics {
    char unused_0000[0x98b];
    unsigned int row_scale;
    char unused_098d[0x16];
    unsigned int column_scale;
};

#define target_shared (*(struct target_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define target_metrics                                             \
    (*(struct target_metrics far *)                                 \
         ((unsigned char far *)&display_mode - 2417U))
extern void rebuild_source_lists(void);

static char choose_target_message[] = "teleport group to where?";
static char invalid_target_message[] = "sorry...";

int execute_map_target(struct target_actor far *actor)
{
    int row;
    int column;
    int glyph;
    int far *row_address;
    int far *column_address;
    register int actor_row;
    register int actor_column;

    column = row = 0;
    if (find_record_by_key_8(target_shared.focus_actor->related_records,
                             0x8a) != 0) {
        write_message_line(choose_target_message);
        row_address = &row;
        column_address = &column;
        *row_address = target_shared.focus_actor->row;
        *column_address = target_shared.focus_actor->column;
        pick_map_target(target_shared.focus_actor,
                        row_address, column_address);
        row = *row_address;
        column = *column_address;
        if (cell_accepts_object(row, column) == 0) {
            row = 0;
            column = 0;
            write_message_line(invalid_target_message);
        }
    }
    else {
        row = 0;
        column = 0;
    }

    play_sound_effect(13);
    collect_related_nodes(target_shared.focus_actor);
    actor_row = target_shared.focus_actor->row;
    actor_column = target_shared.focus_actor->column;
    rebuild_source_lists();
    glyph = map_cell_glyph(actor_row, actor_column);
    target_shared.display[actor_row][actor_column].glyph = glyph;
    target_shared.display[actor_row][actor_column].flags |= 1;
    if (position_is_in_view(actor_row, actor_column) != 0) {
        moveto(
            (actor_row - target_shared.view_row + 1) *
                target_metrics.row_scale,
            (actor_column - target_shared.view_column + 1) *
                target_metrics.column_scale);
        putimage(
            (actor_row - target_shared.view_row + 1) *
                target_metrics.row_scale,
            (actor_column - target_shared.view_column + 1) *
                target_metrics.column_scale,
            target_shared.draw_extent, 0);
        target_shared.single_glyph[0] = glyph;
        draw_game_text(0, target_shared.single_glyph);
    }
    merge_source_lists(row, column);
    if (record_is_in_view(target_shared.focus_actor) == 0) {
        adjust_scrolling_view(target_shared.focus_actor->row,
                              target_shared.focus_actor->column,
                              0, 4, target_shared.focus_actor->state);
    }
    refresh_actor_view_edges(target_shared.focus_actor);
    actor->accumulated_action += actor_minimum_value(actor);
    return 1;
}
