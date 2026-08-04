#include "gstate.h"
/* Charged wand flare and explosion handling recovered from MAJIK.EXE. */

/* Item record for the wand. */
struct wand_record {
    struct wand_record far *next;         /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d the square it lies on */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f */
    unsigned int flags;                   /* +0x10 item flags; bit 1 is cleared after the glow */
    int kind;                             /* +0x12 kind byte with the class byte above it */
    void far *records;                    /* +0x14 the item's effect chain */
};

/* Effect record; the magnitude word carries the charge. */
struct wand_charge {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude — the stored charge */
};

/* The two hand slots out of the sixteen equipment-slot pointers. */
struct wand_inventory {
    struct wand_record far *primary;
    struct wand_record far *secondary;
};

/* Creature record head; slots and position are used. */
struct wand_actor {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 the 28-byte stats block */
    void far *carried;                    /* +0x18 carried-item list */
    struct wand_inventory far *inventory; /* +0x1c equipment-slot pointers */
    char before_stored_moves[4];          /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                     /* +0x24 banked turn credit */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
};

/* Grid entry (8 bytes per map square); only the floor list is used. */
struct wand_cell {
    int list_index;                       /* +0x00 floor-list table index */
    int creature;                         /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

struct wand_row {
    struct wand_cell cells[50];
};

static char wand_explosion_message[] =
    "it explodes in multi-colored fire!!";
static char wand_missing_message[] = "no wand";
static char wand_glow_message[] = "it glows for a while";

extern unsigned char actor_detach_error;
#define wand_map_cells \
    (*(struct wand_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define wand_focus_actor \
    (*(struct wand_actor far * far *)(QMAJIK_GAME_DATA_BASE + 309U))
#define wand_cell_heads \
    (*(struct wand_record far * far * far *)&actor_detach_error)

/* Charge a wand: add amount/6+1 to its kind-0xc charge record; past
   six charges (or a one-in-ten fumble) it may explode (51%) — cleared
   out of the acting creature's hand or verified on its square's floor
   list, dropped there if it was held, and destroyed.  Otherwise it
   just glows and its flag bit 1 is cleared. */
int process_charged_wand(struct wand_record far *wand,
                         struct wand_charge far *source)
{
    struct wand_charge far *charge;
    struct wand_record far *current;

    if ((charge = find_record_by_key_8(wand->records, 0xc)) != 0) {
        charge->amount += source->amount / 6 + 1;
        if (charge->amount > 6 || random_below(20) < 2) {
            if (random_below(100) < 51) {
                play_sound_effect(14);
                write_message_line(wand_explosion_message);

                current = wand_cell_heads[
                    wand_map_cells[wand->row]
                        .cells[wand->column]
                        .list_index];
                while (current != 0 && current != wand)
                    current = current->next;

                if (current == 0) {
                    current = wand_focus_actor->inventory->primary;
            if (wand == current) {
                        wand_focus_actor->inventory->primary = 0;
                    } else {
                        current = wand_focus_actor->inventory->secondary;
                if (current == wand)
                            wand_focus_actor->inventory->secondary = 0;
                        else
                            write_message_line(wand_missing_message);
                    }
                    add_object_chain_to_cell(wand_focus_actor->row,
                                             wand_focus_actor->column, wand);
                }
                remove_actor_record(wand, 1);
                return 0;
            }
        }
    }
    write_message_line(wand_glow_message);
    wand->flags &= ~2;
    return 0;
}


#undef wand_cell_heads
#undef wand_focus_actor
#undef wand_map_cells
