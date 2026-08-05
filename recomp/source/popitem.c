#include "qapi.h"
#include "gstate.h"
/* Actor population, status effects, potion mixing, and map targeting. */

extern unsigned char video_class;
extern unsigned char item_definition_data;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];

#include "popactor.c"
#include "burnfx.c"
#define actor_record blind_actor_record
#define shared_actor_state_record blind_shared_actor_state_record
#include "blind.c"
#undef shared_actor_state_record
#undef actor_record
#include "mixpot.c"
#include "specialo.c"
#include "maptrgt.c"
