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

extern unsigned char actor_detach_error;
extern unsigned char type_data_tail;
extern char far relocate_blocked_text[];
extern void far *find_record_by_key_8();
extern void far *find_record_by_key_14();
extern int random_below();
extern int position_in_bounds();
extern int place_map_object();
struct actor_record;
extern struct actor_record far *create_generated_actor();
extern int path_reaches_coordinate();
extern char *strcpy(char *, const char *);
extern char *strcat(char *, const char *);
extern int write_message_line();
extern char far *format_item_display_name();
extern int read_and_echo_key();
extern int activate_special_object();
extern char far *format_corpse_name();
extern int randomize_text();
extern void far *allocate_common_node();
extern void far *allocate_record_24();
extern void far *create_word_record();
extern int insert_node_after();
extern int add_random_rolls();
extern int recycle_node_chain();
extern int apply_poison();
extern char far *describe_related_owner();
extern char less_tired_message[];

#endif

