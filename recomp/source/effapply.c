/* Definition-driven actor effect application recovered from MAJIK.EXE. */

struct applied_effect {
    struct applied_effect far *next;
    struct applied_effect far *linked;
    char unused_08[4];
    unsigned int flags;
    char unused_0e[4];
    int amount;
};

struct effect_actor {
    struct effect_actor far *next;
    char unused_04[4];
    struct applied_effect far *effects;
    char unused_0c[0x1f];
    unsigned char row;
    unsigned char column;
    unsigned char status_flags;
    char unused_2e[2];
    unsigned char action_flags;
};

struct effect_source {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct effect_action {
    char unused_00[8];
    unsigned int definition;
    char unused_0a[2];
    int state;
    char unused_0e[4];
    int amount;
};

struct effect_definition {
    char unused_00[9];
    unsigned int flags;
    char unused_0b[10];
    int effect_kind;
    unsigned char actor_flag_mask;
    char unused_18[3];
    char far *description;
    char unused_1f[2];
};

struct effect_map_cell {
    unsigned int object_group;
    unsigned int actor_group;
    char unused_04[4];
};

typedef struct effect_map_cell effect_map_row[50];

struct effect_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct effect_display_cell effect_display_row[50];

struct effect_shared_state {
    char unused_0000[0x108];
    effect_map_row far *map;
    char unused_010c[0x2f];
    effect_display_row far *display;
    struct effect_actor far *actors;
    struct effect_actor far *focus_actor;
};

extern struct effect_shared_state far effect_shared;
extern struct effect_actor far * far *effect_actor_groups;
extern struct effect_definition far effect_definitions[];
extern int effect_random(int limit);
extern struct applied_effect far *find_applied_effect(
    struct applied_effect far *effects, int kind);
extern void rebuild_effect_display(void);
extern void remove_applied_effect(struct effect_actor far *actor,
                                  struct applied_effect far *effect);
extern void begin_effect_message(int channel, char near *buffer,
                                 char far *fragment);
extern void append_effect_message(int channel, char near *buffer,
                                  char far *fragment);
extern void show_effect_message(int channel, char near *buffer);

char effect_no_longer[] = "you are no longer as ";
char effect_message_buffer[536];

int apply_actor_effect(struct effect_source far *source,
                       struct effect_action far *action)
{
    struct applied_effect far *effect;
    struct effect_actor far *actor;
    struct effect_actor far *cursor;
    register unsigned int definition;
    register int amount;

    if (action->state == 0x80)
        return 1;

    actor = effect_actor_groups[
        effect_shared.map[source->row][source->column].actor_group];
    if (actor == 0)
        return 1;
    if ((actor->status_flags & 0x80) != 0)
        return 1;

    definition = action->definition & 0x7fff;
    amount = action->amount;
    amount = (effect_definitions[definition].flags & 0x40) != 0
                 ? amount / 10 + 1
                 : amount;
    amount = (effect_definitions[definition].flags & 0x20) != 0
                 ? amount << 2
                 : amount;
    amount = (effect_definitions[definition].flags & 0x80) != 0
                 ? amount * -1
                 : amount;

    if ((effect_definitions[definition].flags & 0x200) != 0) {
        cursor = effect_shared.actors;
        while (cursor != 0) {
            effect_shared.display[cursor->row][cursor->column].flags |= 1;
            cursor = cursor->next;
        }
    }
    if ((effect_definitions[definition].flags & 0x400) != 0)
        rebuild_effect_display();

    effect = find_applied_effect(
        actor->effects, effect_definitions[definition].effect_kind);
    while (effect != 0) {
        if ((effect_definitions[definition].flags & 2) != 0) {
            effect->amount -= amount;
            if (effect->amount == 0)
                goto remove_effect;
            if (effect_shared.focus_actor == actor) {
                begin_effect_message(6, effect_message_buffer,
                                     effect_no_longer);
                append_effect_message(
                    6, effect_message_buffer,
                    effect_definitions[definition].description);
                show_effect_message(6, effect_message_buffer);
            }
            goto repair_actor_flags;
        }

        if (effect->amount == amount) {
            while (effect->linked != 0 &&
                   (effect->linked->flags & 1) != 0)
                effect = effect->linked;
remove_effect:
            remove_applied_effect(actor, effect);
            goto repair_actor_flags;
        }
        effect = find_applied_effect(
            effect->next, effect_definitions[definition].effect_kind);
    }
    return 0;

repair_actor_flags:
    if ((effect_definitions[definition].flags & 0x4000) != 0 &&
        find_applied_effect(
            actor->effects,
            effect_definitions[definition].effect_kind) == 0)
        actor->status_flags &=
            ~effect_definitions[definition].actor_flag_mask;

    if ((effect_definitions[definition].flags & 0x8000) != 0 &&
        find_applied_effect(
            actor->effects,
            effect_definitions[definition].effect_kind) == 0)
        actor->action_flags &=
            ~effect_definitions[definition].actor_flag_mask;
    return 0;
}
