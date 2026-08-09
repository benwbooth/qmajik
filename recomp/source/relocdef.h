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

typedef qmajik_item relocated_feature;
typedef struct qmajik_display_cell \
    relocate_dirty_row[QMAJIK_MAP_COLUMNS];

#endif
