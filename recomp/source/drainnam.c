/* Level-drain, name-selection, and item-drain group. */

#include "levdrain.c"
#define effect_record namesel_effect_record
#include "namesel.c"
#undef effect_record
#include "itemdrn.c"
