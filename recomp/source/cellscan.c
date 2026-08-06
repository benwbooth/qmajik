#include "qapi.h"
#include "gstate.h"
/* Actor-cell linked-object scan recovered from MAJIK.EXE. */

/* Creature record (49 bytes, see recomp/NAMING.md). */
extern unsigned char floor_list_table;
#define object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)

/* Scan the items lying on the creature's square: a kind-0x82 effect
   fires accumulate_record_value, a kind-0x93 effect fires
   update_active_record_value; with neither present the creature's 0x40
   mode bit is cleared. */
int scan_actor_cell_objects(qmajik_actor far *actor)
{
    qmajik_item far *node;

    node = object_lists[
        shared_game_state.grid[actor->row][actor->column].floor_list];
    while (node != 0) {
        if (find_record_by_kind(
                node->effects, QMAJIK_EFFECT_CELL_VALUE) != 0) {
            accumulate_record_value(actor, (void far *)0);
            return 0;
        }
        if (find_record_by_kind(
                node->effects, QMAJIK_EFFECT_ACTIVE_CELL_VALUE) != 0) {
            update_active_record_value(actor, (void far *)0);
            return 0;
        }
        node = node->next;
    }
    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_6_MASK;
    return 1;
}


#undef object_lists
