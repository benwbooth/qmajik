#include "qapi.h"
#include "gstate.h"
#include "display.h"
/* Group-teleport map targeting recovered from MAJIK.EXE. */

#define target_shared shared_game_state
#define display_setup                                             \
    (*(qmajik_display_runtime far *)                               \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;
#ifndef __clang__
extern void detach_party_for_transit(void);
#endif

static char choose_target_message[] = "teleport group to where?";
static char invalid_target_message[] = "sorry...";

enum group_teleport_rule {
    QMAJIK_GROUP_TELEPORT_SCROLL_MODE = 4
};

/* The group-teleport action: when the hero carries its enabling effect,
   he picks a destination (rejected squares fall back to row/column zero),
   his related records are collected, his old square is erased and
   repainted, and the collected records are merged back in at the
   target; the view rescrolls if he left it. */
int teleport_group_action(qmajik_actor far *actor)
{
    int row;
    int column;
    int glyph;
    int far *row_address;
    int far *column_address;
    register int hero_row;
    register int hero_column;

    column = row = 0;
    if (find_record_by_kind(target_shared.hero->effects,
                            QMAJIK_EFFECT_GROUP_TELEPORT) != 0) {
        write_message_line(choose_target_message);
        row_address = &row;
        column_address = &column;
        *row_address = target_shared.hero->row;
        *column_address = target_shared.hero->column;
        pick_map_target(target_shared.hero,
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

    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    collect_party(target_shared.hero);
    hero_row = target_shared.hero->row;
    hero_column = target_shared.hero->column;
    detach_party_for_transit();
    glyph = map_cell_glyph(hero_row, hero_column);
    target_shared.screen_cells[hero_row][hero_column].glyph = glyph;
    target_shared.screen_cells[hero_row][hero_column].flags |=
        QMAJIK_TERRAIN_CHANGED;
    if (position_is_in_view(hero_row, hero_column) != 0) {
        moveto(
            (hero_row - target_shared.view_top + 1) *
                display_setup.cell_width,
            (hero_column - target_shared.view_left + 1) *
                display_setup.cell_height);
        putimage(
            (hero_row - target_shared.view_top + 1) *
                display_setup.cell_width,
            (hero_column - target_shared.view_left + 1) *
                display_setup.cell_height,
            target_shared.view_wipe_image, 0);
        target_shared.glyph_echo.bytes[0] = glyph;
        draw_game_text(0, target_shared.glyph_echo.bytes);
    }
    replant_party(row, column);
    if (record_is_in_view(target_shared.hero) == 0) {
        adjust_scrolling_view(target_shared.hero->row,
                              target_shared.hero->column,
                              0, QMAJIK_GROUP_TELEPORT_SCROLL_MODE,
                              target_shared.hero->glyph);
    }
    refresh_actor_view_edges(target_shared.hero);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
