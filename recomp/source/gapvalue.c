/* Unnamed definition/effect value calculation recovered from MAJIK.EXE. */

struct unnamed_value_record {
    struct unnamed_value_record far *next;
    char unused_04[4];
    unsigned int flags;
    char unused_0a[2];
    unsigned int continuation;
    char unused_0e[4];
    int amount;
};

struct unnamed_value_entry {
    char unused_00[16];
    int base_value;
    char unused_12[15];
};

struct unnamed_value_definition {
    char unused_00[5];
    struct unnamed_value_entry far *entries;
    char unused_09[2];
};

struct unnamed_value_object {
    char unused_00[15];
    unsigned char entry_index;
    char unused_10[2];
    unsigned char definition_index;
    unsigned char group_index;
    struct unnamed_value_record far *records;
};

struct unnamed_actor_descriptor {
    char unused_00[11];
    unsigned char value;
};

struct unnamed_value_actor {
    char unused_00[20];
    struct unnamed_actor_descriptor far *descriptor;
};

extern struct unnamed_value_definition far * far value_definition_groups[];
extern struct unnamed_value_entry far special_unnamed_value_entries[];
extern struct unnamed_value_record far *find_record_by_key_8(
    struct unnamed_value_record far *records, int key);
extern int far total_actor_effect(struct unnamed_value_actor far *actor,
                                  int kind, int value);

unsigned long calculate_unnamed_effect_value(
    struct unnamed_value_actor far *actor,
    struct unnamed_value_object far *object)
{
    struct unnamed_value_entry far *entry;
    struct unnamed_value_record far *record;
    unsigned long result;
    register int adjustment;

    entry = &value_definition_groups[object->group_index]
                 [object->definition_index]
                     .entries[object->entry_index];
    result = entry->base_value;

    if (value_definition_groups[object->group_index]
            [object->definition_index].entries ==
        special_unnamed_value_entries) {
        while ((record = find_record_by_key_8(object->records, 10)) != 0) {
            result *= record->amount;
            return result;
        }
        return result;
    } else {
        record = object->records;
        while (record != 0) {
            if ((record->flags & 0x8000) != 0)
                result += record->amount * 500;
            while (record != 0 && (record->continuation & 1) != 0)
                record = record->next;
            if (record != 0)
                record = record->next;
        }
    }

    adjustment = total_actor_effect(actor, 0x462,
                                    actor->descriptor->value);
    adjustment -= 12;
    if (adjustment > 0)
        result += (result * (adjustment - 12)) % 12UL;
    return result;
}
