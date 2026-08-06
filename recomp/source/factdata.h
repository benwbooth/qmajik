#ifndef QMAJIK_ITEM_FACTORY_DATA_H
#define QMAJIK_ITEM_FACTORY_DATA_H

#include "worlddef.h"
#include "itemgen.h"
#include "effects.h"

/* Canonical typed views of the recovered item-factory data block. */
#define item_factory_class_tables \
    ((qmajik_item_kind far * near *) \
        ((unsigned char near *)&item_factory_data_base + \
         QMAJIK_FACTORY_CLASS_TABLE_OFFSET))
#define item_property_templates \
    (*(qmajik_generation_template near (*)[1]) \
        ((unsigned char near *)&item_factory_data_base + \
         QMAJIK_FACTORY_PROPERTY_TABLE_OFFSET))
#define item_enchantment_definitions \
    (*(qmajik_enchantment_definition near (*)[1]) \
        ((unsigned char near *)&item_factory_data_base + \
         QMAJIK_FACTORY_ENCHANTMENT_TABLE_OFFSET))

#define item_generation_definitions \
    ((qmajik_generation_definition far *) \
        (&master_variant_table_end - \
         QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define spell_action_definitions \
    ((qmajik_action_definition far *) \
        (&master_variant_table_end - \
         QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))

#define item_factory_level \
    (*(int far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

#define gem_anchor_kind \
    (*(qmajik_item_kind near *) \
        ((unsigned char near *)&item_factory_data_base + \
         QMAJIK_GEM_CHAIN_ANCHOR_OFFSET))
#define gem_follower_kind \
    (*(qmajik_item_kind near *) \
        ((unsigned char near *)&item_factory_data_base + \
         QMAJIK_GEM_CHAIN_FOLLOWER_OFFSET))
#define gem_victory_message_one \
    ((char far *)((char near *)&item_factory_data_base + \
                  QMAJIK_GEM_CHAIN_MESSAGE_ONE_OFFSET))
#define gem_victory_message_two \
    ((char far *)((char near *)&item_factory_data_base + \
                  QMAJIK_GEM_CHAIN_MESSAGE_TWO_OFFSET))
#define gem_victory_message_three \
    ((char far *)((char near *)&item_factory_data_base + \
                  QMAJIK_GEM_CHAIN_MESSAGE_THREE_OFFSET))

extern int divine_spells[];
extern int arcane_spells[];

#endif
