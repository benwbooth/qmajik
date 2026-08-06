#ifndef QMAJIK_ITEM_DEFINITION_FAR_ADDRESS_H
#define QMAJIK_ITEM_DEFINITION_FAR_ADDRESS_H

/* Compact byte-addressed declaration for the actor subsystem.  Keeping this
   raw anchor preserves Turbo C's recovered far-data relocation encoding. */
extern unsigned char item_definition_data;
extern unsigned char master_variant_table_end;

#endif
