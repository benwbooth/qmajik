/* Actor boost and linked-effect update recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x0a];
    unsigned char boost;
    char unused_0b[9];
    int key;
    int variant;
};

struct effect_record {
    char unused_00[0x12];
    int amount;
};

struct linked_record {
    char unused_00[0x12];
    int amount;
};

extern char far message_buffer[];
extern void start_actor_message(char far *buffer, char far *fragment);
extern void append_actor_message(char far *buffer, char far *fragment);
extern char far *actor_name(struct actor_record far *actor);
extern void display_message(char far *message);
extern int random_below(int limit);
extern struct linked_record far *find_linked_record(int key, int variant,
                                                    int kind);
extern void apply_linked_record(struct actor_record far *actor,
                                struct linked_record far *record);

char boost_prefix[] = "the ";
char boost_suffix[] = " surges with energy";
char boost_reduced_message[] = " but the old effect weakens";
char boost_end_message[] = " and then settles";
char boost_missing_message[] = " but nothing else happens";
char boost_reset_message[] = "the energy resets";

int apply_actor_boost(struct actor_record far *actor,
                      struct effect_record far *effect)
{
    struct linked_record far *record;

    start_actor_message(message_buffer, boost_prefix);
    append_actor_message(message_buffer, actor_name(actor));
    append_actor_message(message_buffer, boost_suffix);

    actor->boost += 50 - random_below(50 - effect->amount);
    if ((record = find_linked_record(actor->key, actor->variant, 0x8e)) != 0) {
        record->amount -= effect->amount;
        if (record->amount <= 1)
            apply_linked_record(actor, record);
        else
            append_actor_message(message_buffer, boost_reduced_message);
        append_actor_message(message_buffer, boost_end_message);
    } else {
        append_actor_message(message_buffer, boost_missing_message);
    }
    display_message(message_buffer);

    if (find_linked_record(actor->key, actor->variant, 0x80) == 0 &&
        actor->boost > 50) {
        actor->boost = 1;
        if (random_below(20) < 4)
            display_message(boost_reset_message);
    }
    return 1;
}
