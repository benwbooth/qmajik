#ifndef QMAJIK_ITEM_FACTORY_COMMON_H
#define QMAJIK_ITEM_FACTORY_COMMON_H

#include "gstate.h"
#include "items.h"

/* Shared externs and data anchors for the C0D item-factory units,
   recovered from MAJIK.EXE.  item_factory_data_base rebases the factory
   data block so historical offsets (which start ten bytes before
   item_definition_data) still fit. */

#define QMAJIK_ITEM_DEFINITION_DATA_OWNER 1
#define QMAJIK_ITEM_DEFINITION_DATA_EXTERN_ONLY
#include "ITEMDEFS.C"
#undef QMAJIK_ITEM_DEFINITION_DATA_EXTERN_ONLY
#define item_factory_data_base \
    (*(struct item_definition_data_layout near *)((unsigned char near *)&item_definition_data - 10))

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
extern char far relocate_blocked_text[];
extern void far *find_record_by_kind();
extern void far *find_record_by_tag();
extern int random_below();
extern int position_in_bounds();
extern int place_on_map();
/* manufacture_item returns the common item-record layout.  Individual
   fragments overlay narrower views when they only consume a few fields. */
extern qmajik_item far *manufacture_item();
extern int can_see_coordinate();
extern char *strcpy(char *, const char *);
extern char *strcat(char *, const char *);
extern int write_message_line();
extern char far *format_item_display_name();
extern int read_and_echo_key();
extern int activate_special_object();
extern char far *format_corpse_name();
extern int randomize_text();
extern void far *allocate_pool_record();
extern void far *allocate_item_record();
extern void far *make_record();
extern int insert_node_after();
extern int roll_dice_total();
extern int free_record_chain();
extern int apply_poison();
extern char far *describe_related_owner();
extern char less_tired_message[];

#endif

