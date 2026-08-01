/* Actor removal and relationship cleanup recovered from MAJIK.EXE. */

struct removal_record {
    struct removal_record far *next;
    char unused_0004[0x10];
};

struct removal_actor {
    struct removal_actor far *next;
    struct removal_actor far *previous;
    struct removal_record far *records;
    struct removal_actor far *target;
    struct removal_actor far *owner;
    char unused_0014[0x17];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

extern struct removal_actor far *actor_list;
extern int remove_actor_from_cell(struct removal_actor far *actor);
extern struct removal_record far *find_record_by_key_8(
    struct removal_record far *records, int kind);
extern int remove_owned_record(struct removal_actor far *actor,
                               struct removal_record far *record);
extern int write_message_line(char far *message);
extern int refresh_map_cell(int row, int column);

static char missing_owner_record[] =
    "actor owner record missing during removal";

int remove_parley_actor(struct removal_actor far *actor)
{
    struct removal_actor far *scan;
    struct removal_record far *record;

    if ((actor->flags & 0x80) != 0)
        return 0;

    remove_actor_from_cell(actor);
    scan = actor_list;
    while (scan != 0) {
        if (scan->owner == actor)
            scan->owner = 0;
        if (scan->target == actor) {
            scan->target = 0;
            record = find_record_by_key_8(scan->records, 0x58);
            if (record != 0)
                remove_owned_record(scan, record);
            else
                write_message_line(missing_owner_record);
            record = find_record_by_key_8(scan->records, 0x59);
            if (record != 0)
                remove_owned_record(scan, record);
            record = find_record_by_key_8(scan->records, 0x81);
            if (record != 0)
                remove_owned_record(scan, record);
        }
        scan = scan->next;
    }

    refresh_map_cell(actor->row, actor->column);
    return 0;
}
