#include "gstate.h"
/* Monster taming and standoff scheduling recovered from MAJIK.EXE. */

/* Created-record view; the flags word at +0x0c is never touched here. */
struct tame_record {
    struct tame_record far *next;
    struct tame_record far *previous;
    int kind;                   /* +0x08 record kind */
    int handler;                /* +0x0a handler number */
    unsigned int flags;         /* +0x0c flags word the event pump reads */
};

/* Creature record (49 bytes, catalog 3). */
struct tame_actor {
    struct tame_actor far *next;
    struct tame_actor far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
    struct tame_actor far *owner;   /* +0x0c the creature it is tamed to */
    struct tame_actor far *quarry;  /* +0x10 what it will attack */
    void far *stats;                /* +0x14 stats/kind block */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                /* +0x1c equipment-slot pointers */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 banked turn credit */
    unsigned char variant;          /* +0x26 */
    unsigned char kind_index;       /* +0x27 */
    unsigned char level;            /* +0x28 the taming delay scales on the level gap */
    char armour;                    /* +0x29 */
    char shield;                    /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
    char state_flags;               /* +0x2d */
    char glyph;                     /* +0x2e */
    char temperament;               /* +0x2f */
    unsigned char modes;            /* +0x30 bit 0x02 makes it shrug taming off */
};

struct tame_display_cell {
    unsigned char glyph;
    unsigned char flags;            /* bit 1 marks the square changed */
};

typedef struct tame_display_cell tame_display_row[50];

/* Game-state view (catalog 11). */
struct tame_shared_state {
    char game_state_head[0x135];
    struct tame_actor far *acting_creature;  /* +0x135 the taming creature */
    int message_line;                        /* +0x139 */
    tame_display_row far *display;           /* +0x13b glyph/attribute grid */
    void far *creature_list;                 /* +0x13f live-creature chain head */
    struct tame_actor far *hero;             /* +0x143 the hero pointer */
};

#define tame_shared (*(struct tame_shared_state *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define tame_message_buffer shared_message_buffer
extern void read_text_input(char far *buffer);
extern int atol(char far *buffer);
extern void far *create_at_head_8();
extern void far *create_word_record();
extern int insert_node_after();
extern int create_event_record();

static char no_monster_message[] = "no monster";
static char tame_self_message[] = "you can't tame yourself";
static char already_tamed_message[] = "monster already tamed";
static char tame_no_effect_message[] = "it seems to have no effect!";
static char tamed_message[] = "it is tamed";
static char standoff_prompt[] =
    "enter standoff distance  <= 10 steps ";

/* Tame a monster to the acting creature: give it the kind-0x58
   standing order (handler 0x94, tag 0x414, magnitude = the prompted
   standoff distance, clamped 1..10) and a kind-0x59 bond record (tag
   0x3fe, handler 0x76, magnitude 400), then schedule the handler-0x93
   event after a delay that grows with the tamer's level advantage.
   Creator arguments run (owner,) kind, strength, magnitude, tag,
   handler. */
int tame_monster(monster)
struct tame_actor far *monster;
{
    struct tame_record far *order;
    struct tame_record far *bond;
    register int distance;

    if (monster == 0) {
        write_message_line(no_monster_message);
        return 0;
    }
    if (tame_shared.acting_creature == monster) {
        write_message_line(tame_self_message);
        return 1;
    }
    if (monster->owner != 0) {
        write_message_line(already_tamed_message);
        return 1;
    }
    if ((monster->modes & 2) != 0) {
        write_message_line(tame_no_effect_message);
        return 1;
    }

    monster->owner = tame_shared.acting_creature;
    monster->quarry = 0;
    if (tame_shared.acting_creature == tame_shared.hero)
        write_message_line(tamed_message);
    write_message_line(standoff_prompt);
    read_text_input(tame_message_buffer);
    distance = atol(tame_message_buffer);
    distance = distance <= 0 ? 1 : distance;
    distance = distance > 10 ? 10 : distance;

    order = create_at_head_8(
        monster, 0x58, 0, distance, 0x414, 0x94);
    bond = (struct tame_record far *)create_word_record(0x59, 0, 400, 0x3fe, 0x76);
    insert_node_after(order, bond);

    /* distance is reused as the event delay from here on. */
    distance = tame_shared.acting_creature->level - monster->level;
    distance = distance >= 0 ? distance * 1000 + 30 : distance * -30;
    create_event_record(0, monster, 0, 0, order,
                        distance + 1, 0x93, 0);
    monster->quarry = 0;
    select_record_mode(monster, 1);
    tame_shared.display[monster->row][monster->column].flags |= 1;
    return 1;
}
