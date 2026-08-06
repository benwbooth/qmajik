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
    (*(qmajik_actor far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
#define relocate_hero \
    (*(qmajik_actor far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define relocate_screen \
    (*(relocate_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define relocate_glyph_echo \
    (*(unsigned char far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GLYPH_ECHO_OFFSET))
#define relocate_view_top \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_VIEW_TOP_OFFSET))
#define relocate_view_left \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_VIEW_LEFT_OFFSET))
#define relocate_wipe_image \
    (*(long far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_VIEW_WIPE_IMAGE_OFFSET))
#define relocate_cell_width \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define relocate_cell_height \
    (*(int far *)((unsigned char far *)&video_class + 50U))

extern unsigned char video_class;

typedef qmajik_item relocated_feature;
typedef struct qmajik_display_cell \
    relocate_dirty_row[QMAJIK_MAP_COLUMNS];

#define relocate_feature_screen \
    (*(relocate_dirty_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))

#endif
