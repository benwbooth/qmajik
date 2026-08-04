#include "gstate.h"
/* Shared externs and data anchors for the C0D item-factory units,
   recovered from MAJIK.EXE.  nd003 rebases the factory data block so
   historical offsets (which start ten bytes before nd003a) still fit. */
#ifndef QMAJIK_C0D_COMMON_H
#define QMAJIK_C0D_COMMON_H

#define QMAJIK_NATIVE_DATA_C0D 1
#define QMAJIK_ND003A_EXTERN_ONLY
#include "ND003A.C"
#undef QMAJIK_ND003A_EXTERN_ONLY
#define nd003 \
    (*(struct nd003a_layout near *)((unsigned char near *)&nd003a - 10))

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
extern char far relocate_blocked_text[];
extern void far *find_record_by_kind();
extern void far *find_record_by_tag();
extern int random_below();
extern int position_in_bounds();
extern int place_on_map();
struct actor_record;
extern struct actor_record far *manufacture_item();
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

