#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "legacyio.h"
/* Temperament-gated creature detection and quarry linking recovered from MAJIK.EXE. */

#define shared_actor_state shared_game_state
extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define effect_variants \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int position_is_in_view(int row, int column);
#endif
#ifndef __clang__
extern int place_map_glyph(unsigned char glyph, int row, int column);
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char rank_link_message[157];
char rank_link_format[] = "You detect the %s %s";
#endif

/* Detection sweep visitor: the wary and timid master effects accept
   creatures on opposite sides of their temperament thresholds. A detecting
   hero gets "You detect the <variant> <creature>" and a '+' blink on the
   square; a detecting monster fixes the creature as its quarry instead. */
int apply_rank_gated_focus_link(qmajik_actor far *actor,
                                qmajik_pool_record far *effect)
{
    register int variant;

    variant = effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (actor == 0)
        return 0;
    if (shared_actor_state.focus_actor == actor)
        return 0;

    if ((effect->kind == QMAJIK_WARY_DETECTION_EFFECT &&
         actor->temperament >= QMAJIK_WARY_TEMPERAMENT_MINIMUM) ||
        (effect->kind == QMAJIK_TIMID_DETECTION_EFFECT &&
         actor->temperament <= QMAJIK_TIMID_TEMPERAMENT_MAXIMUM)) {
        if (shared_actor_state.focus_actor ==
            shared_actor_state.hero) {
            sprintf(rank_link_message, rank_link_format,
                                 effect_variants[variant].gone_text,
                                 describe_related_owner(actor));
            write_message_line(rank_link_message);
            if (position_is_in_view(actor->row, actor->column) != 0)
                place_map_glyph('+', actor->row, actor->column);
        } else if (shared_actor_state.focus_actor->quarry == 0) {
            shared_actor_state.focus_actor->quarry = actor;
        }
    }
    return 0;
}
