#include "gstate.h"
/* Rank-gated focus linking and visible notification recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x10];
    struct actor_record far *linked_actor;
    char unused_14[0x17];
    unsigned char row;
    unsigned char column;
    char unused_2d[2];
    unsigned char rank;
};

struct source_effect {
    char unused_00[8];
    unsigned int kind;
};

struct effect_variant {
    char unused_00[0x1b];
    char far *name;
    char unused_1f[2];
};

struct shared_actor_state_record {
    char unused_0000[0x135];
    struct actor_record far *focus_actor;
    char unused_0139[10];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char type_data_tail;
#define effect_variants \
    ((struct effect_variant far *)(&type_data_tail - 4257U))
extern char far *describe_related_owner();
extern int sprintf();
extern int write_message_line();
extern int position_is_in_view(int row, int column);
extern int place_map_glyph(unsigned char glyph, int row, int column);

#ifndef QMAJIK_NATIVE_DATA_STAT
char rank_link_message[157];
char rank_link_format[] = "You detect the %s %s";
#endif

int apply_rank_gated_focus_link(struct actor_record far *actor,
                                struct source_effect far *effect)
{
    register int variant;

    variant = effect->kind & 0x7fff;
    if (actor == 0)
        return 0;
    if (shared_actor_state.focus_actor == actor)
        return 0;

    if ((effect->kind == 0x803a && actor->rank >= 6) ||
        (effect->kind == 0x803b && actor->rank <= 3)) {
        if (shared_actor_state.focus_actor ==
            shared_actor_state.current_actor) {
            sprintf(rank_link_message, rank_link_format,
                                 effect_variants[variant].name,
                                 describe_related_owner(actor));
            write_message_line(rank_link_message);
            if (position_is_in_view(actor->row, actor->column) != 0)
                place_map_glyph(0x2b, actor->row, actor->column);
        } else if (shared_actor_state.focus_actor->linked_actor == 0) {
            shared_actor_state.focus_actor->linked_actor = actor;
        }
    }
    return 0;
}
