#include "qapi.h"
#include "gstate.h"
/* Cell-applied silence effect recovered from MAJIK.EXE. */

struct record_slot {
    void far *record;
};

/* Partial view of the list-table region at 0x40ac0 (catalog section 9). */
struct shared_record_tables {
    char table_head[10];                    /* +0x00: bytes ahead of the tables; role unrecorded */
    struct record_slot far *floor_slots;    /* +0x0a: owner/floor lists at 0x40aca */
    struct record_slot far *actor_slots;    /* +0x0e: creature lists at 0x40ace */
    struct record_slot far *effect_slots;   /* +0x12: record lists at 0x40ad2 */
};

extern unsigned char floor_list_table;
#define shared_record_tables \
    (*(struct shared_record_tables far *)(&floor_list_table - 10U))
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern void add_node_chain_to_cell();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int set_record_state();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char silenced_message[] = "you are silenced!";
char muffled_spell_message[] = "the spellcast is muffled!";
#endif

/* Silence the square: unless it already carries a silencing-field record,
   drop one holding the strength; a hero standing there is told,
   and one caught mid-spellcast (state bit 4) has the cast muffled. */
int apply_cell_silence(qmajik_effect_record far *source,
                       int row, int column)
{
    qmajik_effect_record far *effect;
    qmajik_actor far *actor;

    if (shared_record_tables.effect_slots[
            shared_game_state.grid[row][column].record_list].record != 0 &&
        find_record_by_kind(
            (qmajik_effect_record far *)shared_record_tables.effect_slots[
                shared_game_state.grid[row][column].record_list].record,
            QMAJIK_EFFECT_SILENCING_FIELD) != 0)
        return 1;

    effect = make_record(QMAJIK_EFFECT_SILENCING_FIELD, 0,
                         source->magnitude, 0, QMAJIK_HANDLER_NONE);
    add_node_chain_to_cell(row, column, effect);

    actor = (qmajik_actor far *)
        shared_record_tables.actor_slots[
            shared_game_state.grid[row][column].creature].record;
    if (actor != 0 && actor == shared_game_state.hero) {
        write_message_line(silenced_message);
        if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
            set_record_state(actor, QMAJIK_STATE_START_HUNTING);
            write_message_line(muffled_spell_message);
        }
    }
    return 1;
}
