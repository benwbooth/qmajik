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

#ifndef QMAJIK_MESSAGE_BUFFER_DECLARED
extern char far message_buffer[];
#endif
extern int strcpy();
extern int strcat();
extern char far *format_item_display_name();
extern int write_message_line();
extern int random_below(int limit);
extern void far *find_record_by_key_8();
extern int detach_and_free_object_run();

char boost_prefix[] = "the";
#ifndef boost_suffix
char boost_suffix[] = " is ";
#endif
char boost_reduced_message[] = "partially ";
char boost_end_message[] = "mended";
char boost_missing_message[] = "strengthened";
char boost_reset_message[] = "but it looks too fragile!";

int apply_actor_boost(struct actor_record far *actor,
                      struct effect_record far *effect)
{
    struct linked_record far *record;

    strcpy(message_buffer, boost_prefix);
    strcat(message_buffer, format_item_display_name(actor));
    strcat(message_buffer, boost_suffix);

    actor->boost += 50 - random_below(50 - effect->amount);
    if ((record = find_record_by_key_8(actor->key, actor->variant, 0x8e)) != 0) {
        record->amount -= effect->amount;
        if (record->amount <= 1)
            detach_and_free_object_run(actor, record);
        else
            strcat(message_buffer, boost_reduced_message);
        strcat(message_buffer, boost_end_message);
    } else {
        strcat(message_buffer, boost_missing_message);
    }
    write_message_line(message_buffer);

    if (find_record_by_key_8(actor->key, actor->variant, 0x80) == 0 &&
        actor->boost > 50) {
        actor->boost = 1;
        if (random_below(20) < 4)
            write_message_line(boost_reset_message);
    }
    return 1;
}
