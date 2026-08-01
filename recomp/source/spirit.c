/* Spirit-removal action recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[8];
    void far *linked_entries;
};

struct spirit_entry;

extern struct spirit_entry far *find_linked_entry(void far *head, int kind);
extern void remove_linked_entry(struct actor_record far *actor,
                                struct spirit_entry far *entry);
extern int write_message_line(char far *text);

int remove_spirit(struct actor_record far *actor)
{
    struct spirit_entry far *entry;

    if ((entry = find_linked_entry(actor->linked_entries, 0x8b)) != 0) {
        remove_linked_entry(actor, entry);
        write_message_line("you see a dark cloud dissipate");
    } else {
        write_message_line("no spirit is found");
    }
    return 1;
}
