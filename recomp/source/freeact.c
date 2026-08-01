/* Actor release and residual-effect cleanup recovered from MAJIK.EXE. */

struct effect_record {
    struct effect_record far *next;
    char unused_04[8];
    int kind;
};

struct actor_record {
    char unused_00[8];
    struct effect_record far *effects;
    void far *first_link;
    void far *second_link;
    char unused_14[0x17];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct display_cell {
    unsigned char symbol;
    unsigned char flags;
};

struct display_state_record {
    char unused_0000[0x13b];
    struct display_cell far (*cells)[50];
};

extern struct display_state_record display_state_record;
extern void update_actor_link(struct actor_record far *actor, int mode);
extern void display_message(char far *message);
extern struct effect_record far *find_record(
    struct effect_record far *record, int kind);
extern void remove_record(struct actor_record far *actor,
                          struct effect_record far *effect);

static char freed_message[] = "it is freed";

int release_bound_actor(struct actor_record far *actor,
                        struct effect_record far *effect)
{
    if ((actor->flags & 0x80) == 0 && actor->first_link != 0 &&
        (effect == 0 || effect->kind != 0x80)) {
        update_actor_link(actor, 1);
        actor->first_link = 0;
        actor->second_link = 0;
        display_message(freed_message);

        effect = find_record(actor->effects, 0x58);
        if (effect != 0)
            remove_record(actor, effect);

        effect = find_record(actor->effects, 0x59);
        if (effect != 0) {
remove_residual_effect:
            remove_record(actor, effect);
        }
        effect = find_record(actor->effects, 0x81);
        if (effect != 0)
            goto remove_residual_effect;
        display_state_record.cells[actor->row][actor->column].flags |= 1;
    }
    return 1;
}
