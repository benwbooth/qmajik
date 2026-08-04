#include "gstate.h"
/* Actor interaction with a web field recovered from MAJIK.EXE. */

/* Creature stats block; the first base stat drives the escape roll. */
struct web_status {
    unsigned char stat_copy[6];           /* +0x00 working copies of the six stats */
    unsigned char web_power;              /* +0x06 first of the six base stats */
};

/* Creature record (49 bytes, see recomp/NAMING.md). */
struct web_actor {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    struct web_status far *status;        /* +0x14 the 28-byte stats block */
    void far *inventory;                  /* +0x18 carried-item list */
    void far *slots;                      /* +0x1c equipment-slot pointers */
    char before_stored_moves[4];          /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                     /* +0x24 banked turn credit */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d */
    unsigned char glyph;                  /* +0x2e display code */
    unsigned char temperament;            /* +0x2f chase-ladder rank */
    unsigned char modes;                  /* +0x30 mode byte; 0x40 = held (event 0x96 clears it) */
};

/* The triggering effect record; only its magnitude is read. */
struct web_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* The web record on the square's floor list; its level word sets how
   long the hold lasts. */
struct web_record {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int duration;                         /* +0x08 the record's level word */
};

/* Grid entry (8 bytes per map square); only the floor list is used. */
struct web_cell {
    int list_index;                       /* +0x00 floor-list table index */
    int creature;                         /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

struct web_row {
    struct web_cell cells[50];
};

/* Game-state block view (DGROUP, flat 0x40570). */
struct web_shared_state {
    char before_cells[0x108];             /* view metrics, tables, pointers — unread here */
    struct web_row far *cells;            /* +0x108 the grid pointer */
    char before_hero[0x37];               /* images, view corners, clock, queues — unread here */
    struct web_actor far *hero;           /* +0x143 the hero pointer */
};

extern unsigned char actor_detach_error;
#define shared_web_state \
    (*(struct web_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define web_cell_heads \
    (*(struct web_record far * far * far *)&actor_detach_error)
#ifndef web_message_buffer
extern char far shared_message_buffer[];
#define web_message_buffer shared_message_buffer
#endif

char web_escape_self[] = "you rip through the web!";
char web_escape_actor[] = " it rips through the web!";
char web_stuck_self[] = "you stick to the web!";
char web_stuck_format[] = "the %s is stuck to the web";

/* Entangle a creature in a web: the 0x406-boosted first base stat,
   less amount/6, over 17 rips through; otherwise the creature is held
   (mode 0x40) for the web record's level times fifty ticks (an event
   of kind 0x96 releases it).  Messages go to the hero or a watching
   hero. */
int apply_web_to_actor(struct web_actor far *actor,
                       struct web_source far *source)
{
    struct web_record far *web;

    if (total_actor_effect(actor, 0x406, actor->status->web_power) -
            source->amount / 6 > 17) {
        if (shared_web_state.hero == actor) {
            write_message_line(web_escape_self);
        } else if (find_visible_actor(
                       shared_web_state.hero->row,
                       shared_web_state.hero->column,
                       actor->row, actor->column) != 0L) {
            write_message_line(web_escape_actor);
        }
    } else {
        web = web_cell_heads[
            shared_web_state.cells[actor->row].cells[actor->column].list_index];
        if (shared_web_state.hero == actor) {
            write_message_line(web_stuck_self);
        } else if (find_visible_actor(
                       shared_web_state.hero->row,
                       shared_web_state.hero->column,
                       actor->row, actor->column) != 0L) {
            sprintf(web_message_buffer, web_stuck_format,
                    describe_related_owner(actor));
            write_message_line(web_message_buffer);
        }
        actor->modes |= 0x40;
        create_event_record(0, actor, 0, 0, 0, 0,
                            web->duration * 50, 0x96, 0x40);
    }
    return 0;
}


#undef web_cell_heads
#undef shared_web_state
