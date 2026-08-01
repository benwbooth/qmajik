/* Timed-effect countdown recovered from MAJIK.EXE. */

struct linked_source {
    char unused_00[8];
    int kind;
    char unused_0a[8];
    int type;
};

struct actor_record {
    char unused_00[0x2d];
    unsigned char flags;
};

struct timed_effect {
    unsigned long source;
    char unused_04[8];
    int kind;
    char unused_0e[4];
    int remaining;
};

struct actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct actor_state_record actor_state_record;
extern unsigned char type_table[];
extern char far message_buffer[];
extern char far *far_string_copy(char far *destination, char far *source);
extern char far *far_string_append(char far *destination, char far *source);
extern void display_message(char far *message);
extern void remove_record(struct actor_record far *actor,
                          struct timed_effect far *effect);

static char no_longer_message[] = "you are no longer as ";

int update_timed_effect(struct actor_record far *actor,
                        struct timed_effect far *effect, int amount)
{
    unsigned long source;

    if (effect->kind != 0x80) {
        if ((actor->flags & 0x80) == 0) {
            effect->remaining -= amount;
            if (effect->remaining != 0 &&
                actor_state_record.current_actor == actor) {
                if ((source = effect->source) != 0 &&
                    ((struct linked_source far *)source)->kind == 0x49) {
                    far_string_copy(message_buffer, no_longer_message);
                    far_string_append(
                        message_buffer,
                        *(char far * far *)(
                            type_table +
                            ((struct linked_source far *)source)->type * 33 +
                            0x1b));
                    display_message(message_buffer);
                }
            }
            if (effect->remaining == 0)
                remove_record(actor, effect);
        }
    }
    return 1;
}
