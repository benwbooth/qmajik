#include "gstate.h"
/* Charged wand flare and explosion handling recovered from MAJIK.EXE. */

struct wand_record {
    struct wand_record far *next;
    char unused_04[0x09];
    unsigned char row;
    unsigned char column;
    char unused_0f;
    unsigned int flags;
    int kind;
    void far *records;
};

struct wand_charge {
    char unused_00[0x12];
    int amount;
};

struct wand_inventory {
    struct wand_record far *primary;
    struct wand_record far *secondary;
};

struct wand_actor {
    char unused_00[0x1c];
    struct wand_inventory far *inventory;
    char unused_20[0x0b];
    unsigned char row;
    unsigned char column;
};

struct wand_cell {
    int list_index;
    char unused_02[6];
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
