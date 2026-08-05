#include "qapi.h"
#include "gstate.h"
/* Map entity-chain creation recovered from MAJIK.EXE. */

enum chained_cell_entity_rule {
    CHAINED_CELL_ENTITY_KIND = 22,
    LEVEL_CELL_ENTITY_KIND = 0,
    LEVEL_CELL_ENTITY_VARIANT = 17,
    LEVEL_CELL_ENTITY_FORM = 0,
    ENTITY_TURN_DELAY = 10,
    FIRST_DUNGEON_LEVEL = 1,
    FIRST_DUNGEON_ENTITY_LEVEL = 10,
    DUNGEON_ENTITY_LEVEL_BONUS = 10
};

extern unsigned char floor_list_table;
/* The creature-list table at 0x40ACE (catalog section 9). */
#define middle_slots \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern qmajik_actor far *allocate_entity(int kind_index, int variant,
                                        int form, int level);
#endif
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int place_cell_payload();
#endif

/* If the square holds no creature, makes the chained-cell creature kind
   (the umbrella unit binds allocate_entity to create_creature), starts it
   hunting, banks it until ten turns from now, and prepends its whole band to
   the creatures-alive chain before placing it on the square. */
int create_chained_cell_entity(int row, int column)
{
    qmajik_actor far *entity;
    qmajik_actor far *cursor;

    if (middle_slots[
            shared_game_state.grid[row][column].creature] == 0) {
        entity = allocate_entity(CHAINED_CELL_ENTITY_KIND,
                                 QMAJIK_RANDOM_CREATURE_CHOICE,
                                 QMAJIK_RANDOM_CHOICE,
                                 QMAJIK_RANDOM_CHOICE);
        if (entity != 0) {
            set_record_state(entity, QMAJIK_STATE_START_HUNTING);
            entity->stored_moves = shared_game_state.game_clock +
                                   ENTITY_TURN_DELAY;
            cursor = entity;
            while (cursor->next != 0)
                cursor = cursor->next;
            cursor->next = shared_game_state.creature_list;
            if (shared_game_state.creature_list != 0)
                cursor->next->previous = cursor;
            shared_game_state.creature_list = entity;
            place_cell_payload(row, column, entity);
        }
    }
    return 0;
}

/* Makes the special kind-zero, variant-seventeen creature (the one whose
   death clears the hero's corresponding mode bit in actdeath.c) at the
   dungeon level plus ten, capped at the factory maximum. It banks ten turns,
   places the creature on the
   square, and prepends it to the creatures-alive chain. */
int create_level_cell_entity(int row, int column)
{
    qmajik_actor far *entity;
    register int limit;

    limit = 0;
    if (shared_game_state.dungeon_level > FIRST_DUNGEON_LEVEL) {
        limit = shared_game_state.dungeon_level + DUNGEON_ENTITY_LEVEL_BONUS;
        limit = limit > QMAJIK_FACTORY_MAXIMUM_LEVEL
            ? QMAJIK_FACTORY_MAXIMUM_LEVEL : limit;
    } else {
        limit = FIRST_DUNGEON_ENTITY_LEVEL;
    }
    entity = allocate_entity(LEVEL_CELL_ENTITY_KIND,
                             LEVEL_CELL_ENTITY_VARIANT,
                             LEVEL_CELL_ENTITY_FORM, limit);
    if (entity != 0) {
        set_record_state(entity, QMAJIK_STATE_START_HUNTING);
        entity->stored_moves = shared_game_state.game_clock + ENTITY_TURN_DELAY;
        place_cell_payload(row, column, entity);
        entity->next = shared_game_state.creature_list;
        if (shared_game_state.creature_list != 0)
            entity->next->previous = entity;
        shared_game_state.creature_list = entity;
    }
    return 0;
}
