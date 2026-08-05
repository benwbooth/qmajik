#ifndef QMAJIK_INVOKE_TYPES_H
#define QMAJIK_INVOKE_TYPES_H

#include "gstate.h"
#include "effects.h"
#include "menus.h"

typedef int (far *qmajik_invoke_handler)(qmajik_actor far *actor,
                                         qmajik_pool_record far *ability);

#ifndef current_actor
extern qmajik_actor far *current_actor;
#endif
#ifndef invoke_handlers
extern qmajik_invoke_handler invoke_handlers[];
#endif

#ifndef __clang__
int invoke_equipped_abilities(qmajik_actor far *actor);
int invoke_item_or_ability(qmajik_actor far *actor);
#endif

#endif
