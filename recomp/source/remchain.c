#include "qapi.h"
#include "maptypes.h"
#include "actors.h"
#include "effects.h"
#ifndef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#include "gstate.h"
#endif
/* Creature effect-chain removal and expiry repair recovered from MAJIK.EXE (MAJIK+0x6BF2). */

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define removal_hero \
    (*(qmajik_actor far * near *) \
         QMAJIK_GAME_DATA_ADDRESS(QMAJIK_HERO_POINTER_OFFSET))
#define removal_creature_list \
    (*(qmajik_actor far * near *) \
         QMAJIK_GAME_DATA_ADDRESS(QMAJIK_CREATURE_LIST_OFFSET))
#define removal_screen_cells \
    (*(qmajik_display_row far * near *) \
         QMAJIK_GAME_DATA_ADDRESS(QMAJIK_TERRAIN_POINTER_OFFSET))
#else
#define removal_hero shared_game_state.hero
#define removal_creature_list shared_game_state.creature_list
#define removal_screen_cells shared_game_state.screen_cells
#endif
extern unsigned char master_variant_table_end;
/* The master variant table at image 0x4CA50, 33 bytes an entry. */
#define removal_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - \
          QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define REMOVAL_CLEAR_MASK(definition) \
    (*(unsigned char far *)&(definition)->clear_mask)
#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
#define rebuild_removal_display mark_terrain_grid
#else
#ifndef __clang__
extern void rebuild_removal_display(void);
#endif
#endif
#ifndef __clang__
extern void free_record_chain();
#endif
#ifndef __clang__
extern int refresh_creature_panel();
#endif

enum effect_removal_storage_rule {
    QMAJIK_REMOVAL_MESSAGE_PREFIX_ADDRESS = 1125,
    QMAJIK_REMOVAL_MESSAGE_BUFFER_BYTES = 157
};

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define removal_message_prefix \
    ((char near *)QMAJIK_GAME_DATA_ADDRESS( \
         QMAJIK_REMOVAL_MESSAGE_PREFIX_ADDRESS))
extern char far shared_message_buffer[];
#define removal_message_buffer shared_message_buffer
#else
char removal_message_prefix[] = "you are no longer as ";
char removal_message_buffer[QMAJIK_REMOVAL_MESSAGE_BUFFER_BYTES];
#endif

/* Remove a run of effect records linked by QMAJIK_RECORD_RUN_CONTINUES
   from a creature's chain and recycles it. When the creature is the
   hero and a record is a timed-hero marker, its master
   variant entry says what expires: which state or mode bits to clear,
   the "you are no longer as ..." text, whether every creature must be
   redrawn and whether the whole view is rebuilt.
   Answers 1 when the creature is gone or the chain is already freed. */
int detach_and_free_effect(qmajik_actor far *actor,
                           qmajik_pool_record far *node)
{
    qmajik_pool_record far *original;
    qmajik_actor far *actor_cursor;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0 ||
        node == 0 || node->flags == QMAJIK_RECORD_FREED)
        return 1;

    original = node;
    while (node != 0) {
        if (actor == removal_hero &&
            node->kind == QMAJIK_EFFECT_TIMED_HERO_MARKER) {
            if ((removal_definitions[node->magnitude].flags &
                 QMAJIK_DEFINITION_MODIFIES_STATE) != 0)
                actor->state_flags &=
                    ~REMOVAL_CLEAR_MASK(
                        &removal_definitions[node->magnitude]);
            if ((removal_definitions[node->magnitude].flags &
                 QMAJIK_EXPIRY_CLEARS_MODES) != 0)
                actor->modes &=
                    ~REMOVAL_CLEAR_MASK(
                        &removal_definitions[node->magnitude]);
            if (removal_definitions[node->magnitude].gone_text != 0) {
                strcpy(removal_message_buffer,
                       removal_message_prefix);
                strcat(
                    removal_message_buffer,
                    removal_definitions[node->magnitude].gone_text);
                write_message_line(removal_message_buffer);
                if ((removal_definitions[node->magnitude].flags &
                     QMAJIK_DEFINITION_INVALIDATES_ACTORS) != 0) {
                    actor_cursor = removal_creature_list;
                    while (actor_cursor != 0) {
                        removal_screen_cells[actor_cursor->row]
                                            [actor_cursor->column]
                                                .flags |=
                            QMAJIK_TERRAIN_CHANGED;
                        actor_cursor = actor_cursor->next;
                    }
                }
                if (actor == removal_hero &&
                    (removal_definitions[node->magnitude].flags &
                     QMAJIK_DEFINITION_INVALIDATES_TERRAIN) != 0)
                    rebuild_removal_display();
            }
        }
        if ((node->flags & QMAJIK_RECORD_RUN_CONTINUES) == 0)
            break;
        node = node->next;
    }

    if (original->previous != 0)
        original->previous->next = node->next;
    if (node->next != 0)
        node->next->previous = original->previous;
    if (actor->effects == original)
        actor->effects = node->next;
    node->next = 0;
    original->previous = 0;
    free_record_chain(original);
    if (actor == removal_hero)
        refresh_creature_panel(actor);
    return 0;
}

#undef REMOVAL_CLEAR_MASK
#undef removal_screen_cells
#undef removal_creature_list
#undef removal_hero
