#include "gstate.h"
/* Definition-driven spell effect and feedback recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3); a target caught
   mid-spellcast (state bit 4) is interrupted and charged a move. */
struct spell_actor {
    struct spell_actor far *next;     /* +0x00: pool-record chain */
    struct spell_actor far *previous; /* +0x04 */
    void far *effects;                /* +0x08: the creature's effect chain */
    void far *target;                 /* +0x0c: actor link (chase target) */
    void far *quarry;                 /* +0x10: what it has fixed on */
    void far *stats;                  /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;            /* +0x18: role unrecorded */
    void far *slots;                  /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;            /* +0x20: role unrecorded */
    int stored_moves;                 /* +0x24: banked turn credit; paid on interruption */
    unsigned char variant;            /* +0x26: variant template index */
    unsigned char kind_index;         /* +0x27: creature-kind index */
    unsigned char level;              /* +0x28 */
    unsigned char armour;             /* +0x29 */
    unsigned char shield;             /* +0x2a */
    unsigned char row;                /* +0x2b: the square it stands on */
    unsigned char column;             /* +0x2c */
    unsigned char state_flags;        /* +0x2d: bit 4 = mid-spellcast */
};

/* The applying effect record; its kind indexes the master variant table
   and its magnitude carries the spell strength. */
struct spell_source {
    struct spell_source far *next;     /* +0x00: pool-record chain */
    struct spell_source far *previous; /* +0x04 */
    unsigned int kind;                 /* +0x08: record kind / master-variant index */
    int handler;                       /* +0x0a: handler-table index */
    int flags;                         /* +0x0c: word the event pump dispatches on */
    int tag;                           /* +0x0e: second identifier */
    int strength;                      /* +0x10 */
    int amount;                        /* +0x12: magnitude - the spell strength */
};

/* One 33-byte master variant entry (table at 0x4ca50, catalog section 7);
   the duration word and status text are read here. */
struct spell_definition {
    char variant_head[4];              /* +0x00: role unrecorded */
    int glyph;                         /* +0x04: the variant's glyph word */
    char glyph_tail[3];                /* +0x06: role unrecorded */
    int expiry_flags;                  /* +0x09 */
    int strength;                      /* +0x0b */
    int variant_handler;               /* +0x0d */
    int on_lying_kind;                 /* +0x0f: effect run while lying on the ground */
    int on_creature_kind;              /* +0x11: effect run while on a creature */
    int always_kind;                   /* +0x13: effect run either way */
    int effect_kind;                   /* +0x15: the effect kind this variant applies */
    int expiry_clear_mask;             /* +0x17 */
    int duration;                      /* +0x19: base duration of the effect */
    char far *description;             /* +0x1b: status text ("you feel %s") */
    int variant_tail;                  /* +0x1f: role unrecorded */
};

/* Spell records are handled purely by address here. */
struct spell_record {
    char record_head[2];
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct spell_shared_state {
    unsigned char dgroup_head[10];      /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;   /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                     /* +0x0c: map-view squares across */
    int view_height;                    /* +0x0e: map-view squares down */
    int column_steps[10];               /* +0x10: per-direction column deltas */
    int row_steps[10];                  /* +0x24: per-direction row deltas */
    int direction_pairs[20];            /* +0x38: direction-walk word pairs (see gridcalc.c) */
    char glyph_echo[2];                 /* +0x60: one-character string glyphs are drawn through */
    int spare_view_words[5];            /* +0x62: role unrecorded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    char far *state_texts[36];          /* +0x6e: far pointers into the state string block */
    int spare_text_word;                /* +0xfe: role unrecorded */
    void far *run_image;                /* +0x100: run image / wipe tile */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte entries */
    void far *spare_pointer;            /* +0x10c: role unrecorded */
    void far *wipe_image;               /* +0x110: saved square image the view is repaired with */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char spare_clock_bytes[6];          /* +0x118: role unrecorded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    char spare_level_bytes[7];          /* +0x122: role unrecorded */
    int shown_top;                      /* +0x129: last-drawn view corner */
    int shown_left;                     /* +0x12b */
    char spare_shown_bytes[4];          /* +0x12d: role unrecorded */
    void far *event_queue;              /* +0x131: event/holder list head */
    void far *focus_actor;              /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen_cells;             /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct spell_actor far *hero;       /* +0x143: the hero (player) pointer */
};

extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define spell_definitions \
    ((struct spell_definition far *)(&master_variant_table_end - 4257U))
#define shared_spell_state \
    (*(struct spell_shared_state far *)QMAJIK_GAME_DATA_BASE)
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern int handle_spoken_command(struct spell_actor far *actor,
                                 char far *command);
#endif
extern int write_message_line();
extern int set_record_state();
extern int pace_after_effects();
extern void far *prepend_effect_record();
extern int create_event_record();
extern char far *describe_related_owner();
extern int sprintf();

#ifndef QMAJIK_NATIVE_DATA_STAT
char spell_message_buffer[157];
char spell_command_die[] = "a command is spoken: DIE!";
char spell_command_give_up[] = "a command is spoken: GIVE UP!";
char spell_command_halt[] = "a command is spoken: HALT!";
char spell_interrupted_message[] = "the spellcast is interrupted";
char spell_player_format[] = "you feel %s";
char spell_actor_format[] = "the %s feels %s";
#endif

/* Apply a master-variant spell effect: kinds 0x8008/0x8009/0x800a are
   the spoken commands DIE/HALT/GIVE UP and may be resisted; a target
   caught mid-spellcast (state bit 4) is interrupted and charged a move.
   The variant's kind is attached (tag 0x414, handler 0x8b) and expires
   after amount*duration + 10 turns (event kind 0x8e); the feeling is
   reported with the variant's text. */
int apply_definition_spell(struct spell_actor far *actor,
                           struct spell_source far *source)
{
    struct spell_record far *spell;
    register unsigned int definition;

    switch (source->kind) {
    case 0x8008:
        if (handle_spoken_command(actor, spell_command_die) == 1)
            return 1;
        break;
    case 0x800a:
        if (handle_spoken_command(actor, spell_command_give_up) == 1)
            return 1;
        break;
    case 0x8009:
        if (handle_spoken_command(actor, spell_command_halt) == 1)
            return 1;
        break;
    }

    if ((actor->state_flags & 4) != 0) {
        write_message_line(spell_interrupted_message);
        set_record_state(actor, 1);
        actor->stored_moves += pace_after_effects(actor);
    }

    definition = source->kind & 0x7fff;
    spell = prepend_effect_record(actor, definition, 0, source->amount,
                               0x414, 0x8b);
    create_event_record(0, actor, 0, 0, spell,
                   source->amount * spell_definitions[definition].duration +
                       10,
                   0x8e, 0);

    if (shared_spell_state.hero == actor) {
        sprintf(spell_message_buffer, spell_player_format,
                             spell_definitions[definition].description);
    } else {
        sprintf(spell_message_buffer, spell_actor_format,
                             describe_related_owner(actor),
                             spell_definitions[definition].description);
    }
    write_message_line(spell_message_buffer);
    return 1;
}
