/* Spirit-removal action recovered from MAJIK.EXE. */

/* Record head of the treated actor; only its effect chain is read. */
struct actor_record {
    struct actor_record far *next;     /* +0x00: pool-record chain */
    struct actor_record far *previous; /* +0x04 */
    void far *effects;                 /* +0x08: the creature's effect chain */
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

/* Strip the actor's spirit effect (kind 0x8b) when it has one - "you see
   a dark cloud dissipate" - or report that none is found. */
int remove_spirit(struct actor_record far *actor)
{
    struct spirit_entry far *entry;

    if ((entry = find_record_by_key_8(actor->effects, 0x8b)) != 0) {
        remove_actor_effect_chain(actor, entry);
        write_message_line(spirit_removed_message);
    } else {
        write_message_line(spirit_missing_message);
    }
    return 1;
}
