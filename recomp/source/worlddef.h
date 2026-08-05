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
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void far *find_record_by_tag();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int position_in_bounds();
#endif
#ifndef __clang__
extern int place_on_map();
#endif
/* manufacture_item returns the common item-record layout.  Individual
   fragments overlay narrower views when they only consume a few fields. */
#ifndef __clang__
extern qmajik_item far *manufacture_item();
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern char *strcpy(char *, const char *);
#endif
#ifndef __clang__
extern char *strcat(char *, const char *);
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#ifndef __clang__
extern int read_and_echo_key();
#endif
#ifndef __clang__
extern int activate_special_object();
#endif
#ifndef __clang__
extern char far *format_corpse_name();
#endif
#ifndef __clang__
extern int randomize_text();
#endif
#ifndef __clang__
extern void far *allocate_pool_record();
#endif
#ifndef __clang__
extern void far *allocate_item_record();
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif
#ifndef __clang__
extern int roll_dice_total();
#endif
#ifndef __clang__
extern int free_record_chain();
#endif
#ifndef __clang__
extern int apply_poison();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
extern char less_tired_message[];

#endif

