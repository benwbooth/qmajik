/* Level-drain, name-selection, and item-drain group. */

#define QMAJIK_BESTIARY_DATA_EXTERNAL 1
#include "levdrain.c"
#undef QMAJIK_BESTIARY_DATA_EXTERNAL
#define effect_record namesel_effect_record
#include "namesel.c"
#undef effect_record
#include "itemdrn.c"
