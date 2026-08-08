#ifndef QMAJIK_RELOCATION_INTERNALS_H
#define QMAJIK_RELOCATION_INTERNALS_H

enum relocation_rule {
    RELOCATION_MINIMUM_AXIS_DISTANCE = 10,
    RELOCATION_FEATURE_ROW_ROLL_FACES = 98,
    RELOCATION_FEATURE_COLUMN_ROLL_FACES = 48,
    RELOCATION_ACTOR_ROW_ROLL_FACES = 97,
    RELOCATION_ACTOR_COLUMN_ROLL_FACES = 47,
    RELOCATION_COORDINATE_BASE = 1,
    RELOCATION_VIEW_ADJUSTMENT_MODE = 4
};

typedef struct qmajik_display_cell relocate_row[QMAJIK_MAP_COLUMNS];

#define relocate_focus \
    shared_game_state.focus_actor
#define relocate_hero \
    shared_game_state.hero
#define relocate_screen \
    shared_game_state.screen_cells
#define relocate_glyph_echo shared_game_state.glyph_echo.bytes[0]
#define relocate_view_top \
    shared_game_state.view_top
#define relocate_view_left \
    shared_game_state.view_left
#define relocate_wipe_image shared_game_state.view_wipe_image
#define relocate_cell_width step_across
#define relocate_cell_height step_down

typedef qmajik_item relocated_feature;
typedef struct qmajik_display_cell \
    relocate_dirty_row[QMAJIK_MAP_COLUMNS];

#define relocate_feature_screen \
    shared_game_state.screen_cells

#endif
