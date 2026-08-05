#include "gstate.h"
/* Actor resistance and audible-effect feedback recovered from MAJIK.EXE. */

/* Partial view of the 28-byte stats block at creature+0x14 (catalog
   section 4); the fourth base stat scales the 0x41b effect total. */
struct resistance_status {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];        /* +0x00: working copies of the six base stats */
    unsigned char stats_base_first[3]; /* +0x06: the first three base stats */
    unsigned char resistance_class;    /* +0x09: fourth base stat; scales the 0x41b total */
};

/* Partial view of a creature record (catalog section 3). */
struct resistance_actor {
    struct resistance_actor far *next;      /* +0x00: pool-record chain */
    struct resistance_actor far *previous;  /* +0x04 */
    void far *effects;                      /* +0x08: the creature's effect chain */
    void far *target;                       /* +0x0c: actor link (chase target) */
    void far *quarry;                       /* +0x10: what it has fixed on */
    struct resistance_status far *status;   /* +0x14: 28-byte stats/kind block */
    void far *inventory;                  /* +0x18 carried-item chain */
    void far *slots;                        /* +0x1c: sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                  /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                       /* +0x24: banked turn credit */
    unsigned char variant;                  /* +0x26: variant template index */
    unsigned char kind_index;               /* +0x27: creature-kind index; 3 shudders on */
    unsigned char level;                    /* +0x28: past 6 it may resist the spell */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct resistance_shared_state {
    unsigned char dgroup_head[10];      /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;   /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                     /* +0x0c: map-view squares across */
    int view_height;                    /* +0x0e: map-view squares down */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];               /* +0x10: per-direction column deltas */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];                  /* +0x24: per-direction row deltas */
    int direction_pairs[QMAJIK_DIRECTION_PAIR_WORDS];            /* +0x38: direction-walk word pairs (see gridcalc.c) */
    char glyph_echo[2];                 /* +0x60: one-character string glyphs are drawn through */
    int glyph_help_prefix_words[5];            /* +0x62: ten-byte help-table prefix after the glyph word */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    char far *help_and_message_pointers[36];          /* +0x6e: help pointers and message-string storage */
    int help_and_message_tail_word;                /* +0xfe: final word in the help/message storage region */
    void far *run_image;                /* +0x100: run image / wipe tile */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte entries */
    void far *reserved_runtime_pointer;     /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;               /* +0x110: saved square image the view is repaired with */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];   /* +0x118: view transition words through scroll margin */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    char event_allocator_state[QMAJIK_EVENT_ALLOCATOR_STATE_BYTES];   /* +0x122: event free-list head and allocator state */
    int shown_top;                      /* +0x129: last-drawn view corner */
    int shown_left;                     /* +0x12b */
    char event_queue_prefix[QMAJIK_EVENT_QUEUE_STATE_BYTES];      /* +0x12d: state immediately before the event-queue head */
    void far *event_queue;              /* +0x131: event/holder list head */
    void far *focus_actor;              /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen_cells;             /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct resistance_actor far *hero;  /* +0x143: the hero (player) pointer */
};

#define shared_resistance_state \
    (*(struct resistance_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int total_actor_effect();
extern int write_message_line();
extern int strcpy();
extern char far *describe_related_owner();
extern int strcat();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern int actor_resists_effect(struct resistance_actor far *actor);
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char resistance_message_buffer[157];
char resistance_prefix[] = "the ";
char resistance_ignore_self[] = "you ignore it";
char resistance_ignore_actor[] = " ignores the annoying sound";
char resistance_shudder_actor[] = " shudders and continues on";
char resistance_spell_self[] = "you resist the spell";
char resistance_spell_actor[] = " resists the spell";
#endif

/* Deliver an audible effect's message and decide whether it is shrugged
   off: a 0x41b effect total past 13 ignores it outright; creature kind 3
   shudders and continues; an actor past level 6 may pass the full resist
   roll.  Returns 1 when the effect was resisted. */
int handle_resistance_message(struct resistance_actor far *actor,
                              char far *effect_message)
{
    if (total_actor_effect(actor, QMAJIK_TAG_INTELLIGENCE, actor->status->resistance_class) > 13) {
        if (shared_resistance_state.hero == actor) {
            write_message_line(effect_message);
            write_message_line(resistance_ignore_self);
        } else {
            strcpy(resistance_message_buffer,
                                     resistance_prefix);
            strcat(resistance_message_buffer,
                                      describe_related_owner(actor));
            strcat(resistance_message_buffer,
                                      resistance_ignore_actor);
            write_message_line(resistance_message_buffer);
        }
        return 1;
    }

    write_message_line(effect_message);
    if (actor->kind_index == 3) {
        strcpy(resistance_message_buffer,
                                 resistance_prefix);
        strcat(resistance_message_buffer,
                                  describe_related_owner(actor));
        strcat(resistance_message_buffer,
                                  resistance_shudder_actor);
        write_message_line(resistance_message_buffer);
        return 1;
    }

    if (actor->level > 6) {
        if (actor_resists_effect(actor) != 0) {
            if (shared_resistance_state.hero == actor) {
                write_message_line(resistance_spell_self);
            } else {
                strcpy(resistance_message_buffer,
                                         resistance_prefix);
                strcat(resistance_message_buffer,
                                          describe_related_owner(actor));
                strcat(resistance_message_buffer,
                                          resistance_spell_actor);
                write_message_line(resistance_message_buffer);
            }
            return 1;
        }
    }
    return 0;
}
