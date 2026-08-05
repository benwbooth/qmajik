#include "gstate.h"
/* Small far-call wrappers and their messages recovered from MAJIK.EXE. */
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
extern int cleardevice();
extern void closegraph(void);
extern void restorecrtmode(void);
#endif
#include <stdio.h>
#if defined(QMAJIK_SEGMENT) && QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
extern int write_message_line();
#else
extern int write_message_line();
#endif
extern void exit(int status);
extern int play_sound_effect();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define out_of_memory_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(355))
#else
char out_of_memory_message[] = "no memory";
#endif
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
char still_in_pit_message[] = "you are still stuck in the pit";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
char trap_door_escape_message[] = "you almost fall through a trap door!";
#else
extern char trap_door_escape_message[];
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
/* The out-of-memory bailout (MAJIK+0x04716, catalog 17 OUT_OF_MEMORY):
   shut the graphics driver down, print "no memory", and exit. */
void out_of_memory_exit(void)
{
    cleardevice();
    closegraph();
    restorecrtmode();
    printf(out_of_memory_message);
    exit(1);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Trap-door near miss: play sound 6 and announce the escape. */
int select_mode_six_and_show_text(void)
{
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    write_message_line(trap_door_escape_message);
    return 1;
}
#endif
#endif

#ifndef QMAJIK_CURRENT_ACTION_RECORD_DECLARED
#define QMAJIK_CURRENT_ACTION_RECORD_DECLARED
/* The acting creature's record; passed through untouched here. */
struct current_action_record {
    char record_bytes[53];
};
#endif

#if (!defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS) && \
    (!defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY)
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define current_action \
    (*(struct current_action_record far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
extern int spawn_timed_context_effect();
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Definition-handler wrapper: the dispatch pushes the target and item
   far pointers as word pairs; hand the acting creature and the item
   words to the summoning trap (which reads none of them). */
int apply_current_action_pair(int target_offset, int target_segment,
                              int item_offset, int item_segment)
{
    spawn_timed_context_effect(current_action, item_offset, item_segment);
    return 1;
}
#endif
#endif

extern int apply_light();
extern int detach_and_free_object_run();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
/* Expiry pair for a light record: apply the light change, then detach
   and free the record's run (unlink.c signature: owner, run head). */
int apply_two_operations(void far *owner, void far *run)
{
    apply_light(owner, run);
    detach_and_free_object_run(owner, run);
    return 0;
}
#endif

#ifndef QMAJIK_ACCUMULATED_RECORD_DECLARED
#define QMAJIK_ACCUMULATED_RECORD_DECLARED
/* Creature-record view (catalog 3); only the banked turn credit at
   +0x24 is touched. */
struct accumulated_record {
    struct accumulated_record far *next;     /* +0x00 chain link */
    struct accumulated_record far *previous; /* +0x04 backward link */
    void far *effects;                       /* +0x08 the creature's effect chain */
    void far *leader;                        /* +0x0c band leader, when following one */
    void far *quarry;                        /* +0x10 what it has fixed on */
    void far *stats;                         /* +0x14 28-byte stats/kind block */
    void far *inventory;                     /* +0x18 pack chain */
    void far *slots;                         /* +0x1c sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                      /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                        /* +0x24 turn credit banked instead of acting */
};
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Pit handler: announce the creature is still stuck and charge it a
   full move's worth of banked turn credit (it loses the turn). */
int accumulate_record_value(struct accumulated_record far *record)
{
    write_message_line(still_in_pit_message);
    record->stored_moves += pace_after_effects(record);
    return 1;
}
#endif
