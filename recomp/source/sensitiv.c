/* Sensitivity-effect creation recovered from MAJIK.EXE. */

struct source_item {
    char unused_00[8];
    unsigned int type;
    char unused_0a[8];
    int amount;
};

struct current_actor_record {
    char unused_0000[0x143];
    void far *current_actor;
};

extern struct current_actor_record current_actor_record;
extern unsigned char type_table[];
extern void far *create_actor_effect(void far *actor, int effect_type,
                                     int zero, int amount, int kind,
                                     int class_value);
extern void link_actor_effect(int zero, void far *actor, int zero2, int zero3,
                              void far *effect, int first_value,
                              int second_value, int zero4);
extern void format_message(char far *destination, char far *format, ...);
extern void display_message(char far *message);

static char message_buffer[1092] = {0};
static char sensitive_format[] = "you are sensitive to %s";

int create_sensitivity(void far *actor, struct source_item far *item)
{
    void far *effect;
    unsigned int type = item->type & 0x7fff;

    effect = create_actor_effect(
        actor,
        *(int far *)(type_table + type * 33 + 0x15),
        0, item->amount, 0x3f0, 0x73);
    link_actor_effect(0, actor, 0, 0, effect, 0x1e, 0x8e, 0);
    if (current_actor_record.current_actor == actor) {
        format_message(
            message_buffer, sensitive_format,
            *(char far * far *)(type_table + type * 33 + 0x1b));
        display_message(message_buffer);
    }
    return 1;
}
