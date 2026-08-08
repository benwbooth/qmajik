#ifndef QMAJIK_ITEM_FACTORY_DATA_H
#define QMAJIK_ITEM_FACTORY_DATA_H

#include "worlddef.h"
#include "itemgen.h"
#include "effects.h"
#include "itemcat.h"

#define spell_action_definitions type_catalog.action_definitions
#define item_factory_level \
    shared_game_state.dungeon_level

extern int divine_spells[];
extern int arcane_spells[];

#endif
