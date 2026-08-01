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

extern struct wand_row far *wand_map_cells;
extern struct wand_record far * far *wand_cell_heads;
extern struct wand_actor far *wand_focus_actor;
extern struct wand_charge far *find_wand_charge(void far *records, int kind);
extern int wand_random_below(int bound);
extern void show_wand_message_code(int code);
extern void show_wand_message(char far *message);
extern void place_wand_record(int row, int column,
                              struct wand_record far *wand);
extern void explode_wand_record(struct wand_record far *wand, int mode);

int process_charged_wand(struct wand_record far *wand,
                         struct wand_charge far *source)
{
    struct wand_charge far *charge;
    struct wand_record far *current;

    if ((charge = find_wand_charge(wand->records, 0xc)) != 0) {
        charge->amount += source->amount / 6 + 1;
        if (charge->amount > 6 || wand_random_below(20) < 2) {
            if (wand_random_below(100) < 51) {
                show_wand_message_code(14);
                show_wand_message(wand_explosion_message);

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
                            show_wand_message(wand_missing_message);
                    }
                    place_wand_record(wand_focus_actor->row,
                                      wand_focus_actor->column, wand);
                }
                explode_wand_record(wand, 1);
                return 0;
            }
        }
    }
    show_wand_message(wand_glow_message);
    wand->flags &= ~2;
    return 0;
}
