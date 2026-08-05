#include "qapi.h"
#include "qconst.h"
#include "poolmem.h"
/* Record-pool allocation, release, and reclaim translation unit (C337F),
   recovered from MAJIK.EXE.  This block owns the pool allocators, the
   release paths, and the reclaim sweeps (nd014 segment, catalog 2). */

#ifndef __clang__
extern void far *allocate_from_pool();
#endif
#ifndef __clang__
extern int report_cell_group_failure();
#endif
#ifndef __clang__
extern int release_pointer_bundle();
#endif
#ifndef __clang__
extern int release_item_chain();
#endif
#ifndef __clang__
extern int free_record_chain();
#endif
#ifndef __clang__
extern int unlink_node_from_tail_order(qmajik_link_node far * far *head,
                                       qmajik_link_node far *record);
#endif
#ifndef __clang__
extern int recycle_event();
#endif
#ifndef __clang__
extern int collect_party();
#endif
#ifndef __clang__
extern int gather_square_records();
#endif
#ifndef __clang__
extern int reclaim_freed_records();
#endif
#ifndef __clang__
extern int reclaim_released_items();
#endif
#ifndef __clang__
extern int reclaim_released_creatures();
#endif

extern char health_mortally_injured_message[];
extern char health_slightly_hurt_message[];
extern char health_badly_damaged_message[];
extern char health_wounded_message[];
extern char health_seriously_wounded_message[];
extern char health_severely_injured_message[];

char far *melee_health_messages[] = {
    health_mortally_injured_message,
    health_slightly_hurt_message,
    health_badly_damaged_message,
    health_wounded_message,
    health_seriously_wounded_message,
    health_severely_injured_message
};

/* Shared allocator and recycler state in its original data-group order
   (flat addresses per NAMING-catalog.md section 2). */
int freed_record_count = 0;                  /* 0x5_13CE records on the free list */
int common_allocated_count = 0;         /* 0x5_13D0 plain records ever made */
void far *saved_bundles[QMAJIK_SAVED_BUNDLE_CAPACITY] = {0};     /* 0x5_13D2 parked equipment-slot bundles */
int released_item_count = 0;              /* 0x5_1562 released item/owner records */
int item_record_allocated_count = 0;      /* 0x5_1564 item/owner records ever made */
int released_creature_count = 0;           /* 0x5_1566 released creature records */
int large_record_allocated_count = 0;   /* 0x5_1568 creature records ever made */
static long allocator_state_reserved = 0L; /* 0x5_156A no reader found */
qmajik_effect_record far *spare_record_head = 0;    /* 0x5_156E spare plain records */
qmajik_item far *spare_item_head = 0; /* 0x5_1572 spare item/owner records */
int saved_bundle_count = 0;             /* 0x5_1576 top of the saved-bundle stack */
qmajik_effect_record far *freed_record_head = 0;       /* 0x5_1578 the freed-record list */
qmajik_item far *released_item_head = 0; /* 0x5_157C released item/owner records */
qmajik_actor far *spare_creature_head = 0; /* 0x5_1580 spare creatures */
qmajik_actor far *released_creature_head = 0; /* 0x5_1584 released creatures */
int spare_record_count = 0;              /* 0x5_1588 spare plain records */
int spare_item_count = 0;           /* 0x5_158A spare item/owner records */
int spare_creature_count = 0;        /* 0x5_158C spare creatures */

#define QMAJIK_POOL_HEALTH_TABLE_DEFINED

#include "nalloc.c"
#include "bigalloc.c"
#include "itempool.c"
#include "relmod.c"
#include "linkrecy.c"

/* Reclaim sweeps operate directly on the semantically named shared lists. */
#include "sweeps.c"

#include "keylist.c"

#include "heldrm.c"

#include "linktail.c"
#include "stalehld.c"
#include "melee.c"
