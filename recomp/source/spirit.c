/* Spirit-removal action recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[8];
    void far *linked_entries;
};

struct spirit_entry;

extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char spirit_removed_message[] =
    "you see a dark cloud dissipate";
static char spirit_missing_message[] = "no spirit is found";
#endif

int remove_spirit(struct actor_record far *actor)
{
    struct spirit_entry far *entry;

    if ((entry = find_record_by_key_8(actor->linked_entries, 0x8b)) != 0) {
        remove_actor_effect_chain(actor, entry);
        write_message_line(spirit_removed_message);
    } else {
        write_message_line(spirit_missing_message);
    }
    return 1;
}
