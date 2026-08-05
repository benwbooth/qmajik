#include "qapi.h"
#include "gstate.h"
/* Charged wand flare and explosion handling recovered from MAJIK.EXE. */

enum charged_wand_rule {
    WAND_CHARGE_DIVISOR = 6,
    WAND_BASE_CHARGE = 1,
    WAND_OVERLOAD_CHARGE = 6,
    WAND_FUMBLE_ROLL = 20,
    WAND_FUMBLE_LIMIT = 2,
    WAND_EXPLOSION_CHANCE = 51,
    WAND_REMOVAL_ANNOUNCED = 1
};

static char wand_explosion_message[] =
    "it explodes in multi-colored fire!!";
static char wand_missing_message[] = "no wand";
static char wand_glow_message[] = "it glows for a while";

extern unsigned char floor_list_table;
#define wand_cell_heads \
    (*(qmajik_item far * far * far *)&floor_list_table)

/* Charge a wand: add amount/6+1 to its kind-0xc charge record; past
   six charges (or a one-in-ten fumble) it may explode (51%) — cleared
   out of the acting creature's hand or verified on its square's floor
   list, dropped there if it was held, and destroyed.  Otherwise it
   just glows and its flag bit 1 is cleared. */
int process_charged_wand(qmajik_item far *wand,
                         qmajik_pool_record far *source)
{
    qmajik_pool_record far *charge;
    qmajik_item far *current;

    if ((charge = find_record_by_kind(
             wand->effects, QMAJIK_EFFECT_ITEM_CHARGES)) != 0) {
        charge->magnitude +=
            source->magnitude / WAND_CHARGE_DIVISOR + WAND_BASE_CHARGE;
        if (charge->magnitude > WAND_OVERLOAD_CHARGE ||
            random_below(WAND_FUMBLE_ROLL) < WAND_FUMBLE_LIMIT) {
            if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                WAND_EXPLOSION_CHANCE) {
                play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
                write_message_line(wand_explosion_message);

                current = wand_cell_heads[
                    shared_game_state.grid[wand->row][wand->column]
                        .floor_list];
                while (current != 0 && current != wand)
                    current = current->next;

                if (current == 0) {
                    current = shared_game_state.focus_actor
                                  ->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
                    if (wand == current) {
                        shared_game_state.focus_actor
                            ->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                    } else {
                        current = shared_game_state.focus_actor
                                      ->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
                        if (current == wand)
                            shared_game_state.focus_actor
                                ->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
                        else
                            write_message_line(wand_missing_message);
                    }
                    add_object_chain_to_cell(shared_game_state.focus_actor->row,
                                             shared_game_state.focus_actor->column,
                                             wand);
                }
                remove_actor_record(wand, WAND_REMOVAL_ANNOUNCED);
                return 0;
            }
        }
    }
    write_message_line(wand_glow_message);
    wand->flags &= ~QMAJIK_ITEM_IDENTIFIED;
    return 0;
}


#undef wand_cell_heads
