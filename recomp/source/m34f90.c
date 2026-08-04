/*
 * Recovered Turbo C translation unit for historical CODE segment C34F90.
 *
 * The original module used two routines through alternate, ABI-compatible
 * names.  Keeping those aliases inside this translation unit lets Turbo C
 * emit its native PUSH CS / near CALL form without an OMF code slicer.
 */

struct source_node;
struct related_node;

union m34_source_slots {
    struct source_node far *source_records[25];
    struct related_node far *related_results[25];
};

/* Runtime state in the original data-group order. */
void far *unnamed_buffer = 0;
unsigned int unnamed_buffer_size = 32000U;
void far *unnamed_buffer_cursor = 0;
static unsigned char m34_reserved_state[400] = {0};
int unnamed_buffer_ready = 0;
struct source_node far *first_source_head = 0;
union m34_source_slots m34_source_slots = {{0}};
struct source_node far *second_source_head = 0;

#define QMAJIK_M34_STATE_DEFINED
#define source_records m34_source_slots.source_records
#define related_results m34_source_slots.related_results

struct target_detail_34f90 {
    char unused[0x1a];
    unsigned char kind;
};

struct targeted_record_34f90 {
    char unused[0x14];
    struct target_detail_34f90 far *target;
};

extern int total_actor_effect();
extern void far *find_record_by_key_8();

int evaluate_record_target(struct targeted_record_34f90 far *record)
{
    register int answer;

    answer = record->target->kind;
    answer = total_actor_effect(record, 0x410, answer);
    return answer;
}

struct effect_record_34f90 {
    struct effect_record_34f90 far *next;
    char unused_04[6];
    int handler;
};

struct effect_owner_34f90 {
    char unused_00[0x14];
    struct effect_record_34f90 far *effects;
};

typedef int (far *effect_handler_34f90)(
    int first, int second, struct effect_record_34f90 far *effect, int value);

extern unsigned char type_data_tail;
#define effect_handlers \
    ((effect_handler_34f90 *)(&type_data_tail + 1584U))
extern void play_sound_effect(int mode);
extern int random_below(int limit);

int dispatch_linked_effects(int first, int second,
                            struct effect_owner_34f90 far *owner, int value)
{
    struct effect_record_34f90 far *effect;
    register int result;

    result = value;
    play_sound_effect(4);
    effect = owner->effects;
    while (effect != 0) {
        effect = (struct effect_record_34f90 far *)find_record_by_key_8(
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
#undef current_actor

#define actor_record actor_record_linktier_34f90
#include "linktier.c"
#undef actor_record

#define actor_record actor_record_nearpos_34f90
#include "nearpos.c"
#undef actor_record

#include "gather.c"

#include "gapvalue.c"

struct change_actor {
    char unused;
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
