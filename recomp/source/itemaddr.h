#ifndef QMAJIK_ITEM_DEFINITION_ADDRESS_H
#define QMAJIK_ITEM_DEFINITION_ADDRESS_H

/* Compact address-only declaration for item-system consumers.  ITEMDEFS.C
   owns the complete relocation-aware layout; most fragments only need the
   historical factory base ten bytes before that object. */
struct item_definition_data_layout;
extern struct item_definition_data_layout item_definition_data;

#define item_factory_data_base \
    (*(struct item_definition_data_layout near *) \
         ((unsigned char near *)&item_definition_data - 10))

#endif
