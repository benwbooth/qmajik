/* Parley coin-change construction recovered from MAJIK.EXE. */

struct change_record {
    struct change_record far *next;
    char unused_0004[0x0e];
    int amount;
};

struct change_item {
    char unused_0000[0x14];
    struct change_record far *records;
};

struct change_actor;

extern struct change_item far *create_change_item(
    int kind, int subtype, int denomination_kind,
    int one, int row, int column);
extern struct change_record far *find_record_by_key_8(
    struct change_record far *records, int kind);
extern int insert_inventory_chain(struct change_actor far *actor,
                                  struct change_item far *item);

int give_parley_change(struct change_actor far *actor, int amount)
{
    struct change_item far *item;
    struct change_record far *record;
    int index;
    int denomination_kind;
    register int denomination;
    register int count;

    denomination = 1000;
    denomination_kind = 3;
    index = 0;
    while (index < 4) {
        count = amount / denomination;
        if (count != 0) {
            item = create_change_item(
                7, 2, denomination_kind, 1, -1, -1);
            record = find_record_by_key_8(item->records, 10);
            if (record != 0)
                record->amount = count;
            insert_inventory_chain(actor, item);
        }
        amount -= count * denomination;
        denomination /= 10;
        --denomination_kind;
        ++index;
    }
    return 0;
}
