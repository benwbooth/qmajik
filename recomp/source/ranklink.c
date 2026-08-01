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

extern struct shared_actor_state_record shared_actor_state;
extern struct effect_variant effect_variants[];
extern char far *actor_name(struct actor_record far *actor);
extern void format_actor_message(char far *buffer, char far *format,
                                 char far *variant_name,
                                 char far *actor_text);
extern void display_message(char far *message);
extern int position_is_in_view(int row, int column);
extern int place_map_glyph(unsigned char glyph, int row, int column);

char rank_link_message[157];
char rank_link_format[] = "the actor responds to the effect";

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
            format_actor_message(rank_link_message, rank_link_format,
                                 effect_variants[variant].name,
                                 actor_name(actor));
            display_message(rank_link_message);
            if (position_is_in_view(actor->row, actor->column) != 0)
                place_map_glyph(0x2b, actor->row, actor->column);
        } else if (shared_actor_state.focus_actor->linked_actor == 0) {
            shared_actor_state.focus_actor->linked_actor = actor;
        }
    }
    return 0;
}
