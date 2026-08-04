/* Historical C337F record-pool code and data translation unit,
   recovered from MAJIK.EXE.  This block owns the pool allocators, the
   release paths, and the reclaim sweeps (nd014 segment, catalog 2). */

struct common_node;
struct large_record;
struct record_24;
struct released_large_record;
struct pooled_node;
struct recycle_node;
struct node;

extern void far *allocate_from_pool();
extern int report_cell_group_failure();
extern int release_pointer_bundle();
extern int release_item_chain();
extern int free_record_chain();
extern int unlink_node_from_tail_order(struct node far * far *head,
                                       struct node far *record);
extern int recycle_event();
extern int collect_party();
extern int gather_square_records();
extern int reclaim_freed_records();
extern int reclaim_released_items();
extern int reclaim_released_creatures();

extern char health_tier_message_0[];
extern char health_tier_message_1[];
extern char health_tier_message_2[];
extern char health_tier_message_3[];
extern char health_tier_message_4[];
extern char health_tier_message_5[];

char far *melee_health_messages[] = {
    health_tier_message_0,
    health_tier_message_1,
    health_tier_message_2,
    health_tier_message_3,
    health_tier_message_4,
    health_tier_message_5
};

/* Shared allocator and recycler state in its original data-group order
   (flat addresses per NAMING-catalog.md section 2). */
int freed_record_count = 0;                  /* 0x5_13CE records on the free list */
int common_allocated_count = 0;         /* 0x5_13D0 plain records ever made */
void far *saved_bundles[100] = {0};     /* 0x5_13D2 parked equipment-slot bundles */
int released_item_count = 0;              /* 0x5_1562 released item/owner records */
int record_24_allocated_count = 0;      /* 0x5_1564 item/owner records ever made */
int released_creature_count = 0;           /* 0x5_1566 released creature records */
int large_record_allocated_count = 0;   /* 0x5_1568 creature records ever made */
static long allocator_state_reserved = 0L; /* 0x5_156A no reader found */
struct common_node far *spare_record_head = 0;    /* 0x5_156E spare plain records */
struct record_24 far *spare_item_head = 0;   /* 0x5_1572 spare item/owner records */
int saved_bundle_count = 0;             /* 0x5_1576 top of the saved-bundle stack */
struct recycle_node far *freed_record_head = 0;       /* 0x5_1578 the freed-record list */
struct pooled_node far *released_item_head = 0;    /* 0x5_157C released item/owner records */
struct large_record far *spare_creature_head = 0; /* 0x5_1580 spare creatures */
struct released_large_record far *released_creature_head = 0; /* 0x5_1584 released creatures */
int spare_record_count = 0;              /* 0x5_1588 spare plain records */
int spare_item_count = 0;           /* 0x5_158A spare item/owner records */
int spare_creature_count = 0;        /* 0x5_158C spare creatures */

#define QMAJIK_C337_STATE_DEFINED
#define QMAJIK_C337_HEALTH_TABLE_DEFINED

#include "nalloc.c"
#include "bigalloc.c"
#include "alloc24.c"
#include "relmod.c"
#include "linkrecy.c"

/* Wire the three reclaim sweeps to the shared state: each moves
   unreferenced records from a released list (sweep_*) onto the spare
   list its allocator refills from (recycle_*).  See sweeps.c. */
#define sweep_head_22 freed_record_head
#define sweep_count_22 freed_record_count
#define recycle_head_22 spare_record_head
#define recycle_count_22 spare_record_count
#define sweep_head_18 released_item_head
#define sweep_count_18 released_item_count
#define recycle_head_18 spare_item_head
#define recycle_count_18 spare_item_count
#define sweep_head_26 released_creature_head
#define sweep_count_26 released_creature_count
#define recycle_head_26 spare_creature_head
#define recycle_count_26 spare_creature_count
#include "sweeps.c"
#undef recycle_count_26
#undef recycle_head_26
#undef sweep_count_26
#undef sweep_head_26
#undef recycle_count_18
#undef recycle_head_18
#undef sweep_count_18
#undef sweep_head_18
#undef recycle_count_22
#undef recycle_head_22
#undef sweep_count_22
#undef sweep_head_22

#include "keylist.c"

#include "gaplink.c"

#include "linktail.c"
#include "gapwide.c"
#include "melee.c"
