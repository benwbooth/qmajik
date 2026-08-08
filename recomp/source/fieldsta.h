#ifndef QMAJIK_MAP_FIELD_STATE_H
#define QMAJIK_MAP_FIELD_STATE_H

#include "qtypes.h"

/*
 * Runtime input used when a definition creates a persistent map field.
 *
 * This object is ordinary typed storage on modern hosts.  The DOS linker
 * binds the same public name to the original game's historical far-data
 * location, keeping that segmented-memory detail out of gameplay code.
 */
typedef struct qmajik_map_field_runtime_state {
    int16_t base_strength;
} qmajik_map_field_runtime_state;

extern qmajik_map_field_runtime_state far map_field_runtime_state;

#endif
