/* Focused-actor lingering-status message recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00;
};

struct effect_record {
    char unused_00[8];
    unsigned int kind;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern unsigned char type_table[];
extern int random_below(int limit);
extern void format_message(char far *destination, char far *format, ...);
extern void display_message(char far *message);
extern void finish_actor_action(struct actor_record far *actor);

char message_buffer[536];

int report_lingering_status(struct actor_record far *actor,
                            struct effect_record far *effect)
{
    if (shared_actor_state.current_actor == actor) {
        if (random_below(10) < 6) {
            format_message(
                message_buffer, "you are still %s",
                *(char far * far *)(
                    type_table + (effect->kind & 0x7fff) * 33 + 0x1b));
            display_message(message_buffer);
        }
    }
    finish_actor_action(actor);
    return 1;
}
