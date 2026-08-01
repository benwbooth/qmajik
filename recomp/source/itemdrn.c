/* Item-gated actor vitality drain recovered from MAJIK.EXE. */

struct actor_status {
    char unused_00[0x10];
    int vitality;
};

struct actor_record {
    char unused_00[8];
    void far *items;
    char unused_0c[8];
    struct actor_status far *status;
};

struct effect_record {
    char unused_00[8];
    int kind;
};

struct shared_actor_state_record {
    char unused_0000[0x135];
    struct actor_record far *focus;
    char unused_0139[10];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern char far shared_message_buffer[];
extern void far *find_record(void far *records, int kind);
extern void begin_item_message(char far *destination, char far *prefix);
extern char far *far_string_append(char far *destination, char far *source);
extern void display_message(char far *message);
extern void remove_actor(struct actor_record far *actor);

char item_drain_prefix[] = "the item is ";
char item_drain_first[] = "draining you";
char item_drain_second[] = "consuming you";
char item_drain_death[] = "you collapse";

int apply_item_vitality_drain(struct actor_record far *actor,
                              struct effect_record far *effect)
{
    register int item_kind;

    if (effect->kind == 0x3e)
        item_kind = 0x7d;
    else
        item_kind = 0xa4;

    if (find_record(actor->items, item_kind) != 0) {
        if (shared_actor_state.focus == shared_actor_state.current_actor) {
            begin_item_message(shared_message_buffer, item_drain_prefix);
            if (item_kind == 0x7d)
                far_string_append(shared_message_buffer, item_drain_first);
            else
                far_string_append(shared_message_buffer, item_drain_second);
            display_message(shared_message_buffer);
        }
        actor->status->vitality -= actor->status->vitality / 6 + 1;
        if (actor->status->vitality < 0) {
            display_message(item_drain_death);
            remove_actor(actor);
            return 1;
        }
    }
    return 0;
}
