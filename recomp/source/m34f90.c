/*
 * Recovered Turbo C translation unit for historical CODE segment C34F90.
 *
 * The original module used two routines through alternate, ABI-compatible
 * names.  Keeping those aliases inside this translation unit lets Turbo C
 * emit its native PUSH CS / near CALL form without an OMF code slicer.
 */

struct source_node;
struct related_node;

/* The party slot array: twenty-five far pointers shared by the level
   transition (source_records, srclists.c) and the party collector
   (related_results, collect.c).  Slot 0 holds the player (newgame.c). */
union m34_source_slots {
    struct source_node far *source_records[25];
    struct related_node far *related_results[25];
};

/* Runtime state in the original data-group order. */
void far *unnamed_buffer = 0;           /* the 32000-byte far buffer (gapbuf.c) */
unsigned int unnamed_buffer_size = 32000U;
void far *unnamed_buffer_cursor = 0;
static unsigned char m34_reserved_state[400] = {0};    /* unreferenced spacer
                                           keeping the original data layout */
int unnamed_buffer_ready = 0;
struct source_node far *first_source_head = 0;
union m34_source_slots m34_source_slots = {{0}};
struct source_node far *second_source_head = 0;

#define QMAJIK_M34_STATE_DEFINED
#define source_records m34_source_slots.source_records
#define related_results m34_source_slots.related_results

/* 28-byte stats block view; +0x1a is the byte the status panel shows
   as "seeing" (the lockstep shims call it stealth). */
struct seeing_stats_34f90 {
    char stats_before_seeing[0x1a];
    unsigned char seeing;
};

/* Creature record view; only the stats pointer at +0x14 is read. */
struct targeted_record_34f90 {
    char record_head[0x14];
    struct seeing_stats_34f90 far *stats;
};

extern int total_actor_effect();
extern void far *find_record_by_kind();

/* Effective "seeing" score: effect 0x410 totalled over the stats byte
   at +0x1a; sight.c turns 100 minus this into its notice threshold. */
int effective_seeing(struct targeted_record_34f90 far *record)
{
    register int answer;

    answer = record->stats->seeing;
    answer = total_actor_effect(record, 0x410, answer);
    return answer;
}

/* Effect record view: chain link, kind, and handler number. */
struct effect_record_34f90 {
    struct effect_record_34f90 far *next;       /* +0x00 */
    char previous_link[4];              /* +0x04 */
    int kind;                           /* +0x08 */
    int handler;                        /* +0x0a: indexes the handler table */
};

/* Record view; only the contents chain at +0x14 is walked. */
struct effect_owner_34f90 {
    char record_head[0x14];
    struct effect_record_34f90 far *effects;    /* +0x14 */
};

typedef int (far *effect_handler_34f90)(
    int first, int second, struct effect_record_34f90 far *effect, int value);

extern unsigned char master_variant_table_end;
/* The handler table at 0x4_E121 (master_variant_table_end + 1584). */
#define effect_handlers \
    ((effect_handler_34f90 *)(&master_variant_table_end + 1584U))
extern void play_sound_effect(int mode);
extern int random_below(int limit);

/* Let every kind-0x408 record on the owner's effect chain run its
   handler over the running value, then add a 1..2 roll (3 minus a d2). */
int run_to_hit_handlers(int first, int second,
                            struct effect_owner_34f90 far *owner, int value)
{
    struct effect_record_34f90 far *effect;
    register int result;

    result = value;
    play_sound_effect(4);
    effect = owner->effects;
    while (effect != 0) {
        effect = (struct effect_record_34f90 far *)find_record_by_kind(
            effect, 0x408);
        if (effect == 0)
            break;
        if (effect->handler != 0)
            result = effect_handlers[effect->handler](
                first, second, effect, result);
        if (effect != 0)
            effect = effect->next;
    }
    return 3 - random_below(2) + result;
}

#include "attack.c"
#undef hero

#define actor_record actor_record_linktier_34f90
#include "linktier.c"
#undef actor_record

#define actor_record actor_record_nearpos_34f90
#include "nearpos.c"
#undef actor_record

#include "gather.c"

#include "gapvalue.c"

struct change_actor {
    char undecoded;
};
#include "givechng.c"
#include "collect.c"
#include "srclists.c"
#include "gapcmd.c"
#include "exchange.c"

struct node_34f90 {
    struct node_34f90 far *next;
    struct node_34f90 far *previous;
};

/* Push a record onto the front of a doubly-linked list. */
int prepend_node(struct node_34f90 far * far *head,
                 struct node_34f90 far *record)
{
    record->next = *head;
    record->previous = 0;
    if (*head != 0)
        record->next->previous = record;
    *head = record;
    return 0;
}

/* Unlink a record from a doubly-linked list and clear its links. */
int unlink_node_from(struct node_34f90 far * far *head,
                     struct node_34f90 far *record)
{
    if (*head == record)
        *head = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    if (record->previous != 0)
        record->previous->next = record->next;
    record->previous = 0;
    record->next = 0;
    return 0;
}

#include "gapbuf.c"
