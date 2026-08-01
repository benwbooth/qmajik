/* Corpse-name formatting helper recovered from MAJIK.EXE. */

struct name_variant {
    char far *name;
    char unused_04[46];
};

struct name_group {
    struct name_variant far *variants;
    char unused_04[8];
};

struct corpse_record {
    char unused_00[0x10];
    int group;
    int variant;
};

struct corpse_name_tables {
    char unused_0000[0x3144];
    struct name_group groups[1];
};

struct corpse_name_tables corpse_name_tables;

extern char far *far_string_copy(char far *destination, char far *source);
extern char far *far_string_concat(char far *destination, char far *source);

struct linked_entry {
    struct linked_entry far *next;
    struct linked_entry far *previous;
    unsigned kind;
    int value_0a;
    int value_0c;
    int value_0e;
    int value_10;
    int value_12;
};

struct linked_entry_owner {
    char unused_00[8];
    struct linked_entry far *head;
    char unused_0c[0x1c];
    unsigned char level;
};

struct entry_descriptor {
    unsigned kind;
    int optional_value;
    int value_04;
};

struct kind_property {
    char unused_00[0x0b];
    int value_0b;
    int value_0d;
    char unused_0f[18];
};

extern struct kind_property kind_properties[];
extern int default_entry_value_10;
extern int default_entry_value_0a;
extern struct linked_entry far *allocate_linked_entry(void);
extern void update_owner_links(struct linked_entry_owner far *owner, int mode);

char far *format_corpse_name(int unused_1, int unused_2,
                             struct corpse_record far *record)
{
    char text[40];
    struct name_variant far *variants;
    char far *name;

    variants = corpse_name_tables.groups[record->group].variants;
    name = variants[record->variant].name;
    far_string_copy(text, name);
    far_string_concat(text, " corpse");
    return text;
}

int add_described_entry(struct linked_entry_owner far *owner,
                        struct entry_descriptor far *descriptor,
                        int value)
{
    struct linked_entry far *entry;

    entry = allocate_linked_entry();
    entry->kind = descriptor->kind;
    entry->value_12 = value;
    entry->value_0e = descriptor->value_04;
    if (descriptor->optional_value != 0)
        entry->value_0a = descriptor->optional_value;
    else if ((descriptor->kind & 0x8000) != 0)
        entry->value_0a =
            kind_properties[descriptor->kind & 0x7fff].value_0d;
    if ((descriptor->kind & 0x8000) != 0)
        entry->value_10 =
            kind_properties[descriptor->kind & 0x7fff].value_0b;
    else
        entry->value_10 = 0;
    entry->value_0c = 0;
    entry->next = owner->head;
    entry->previous = 0;
    if (owner->head != 0)
        entry->next->previous = entry;
    owner->head = entry;
    return 0;
}

int add_default_entry(struct linked_entry_owner far *owner)
{
    struct linked_entry far *entry;

    entry = allocate_linked_entry();
    entry->kind = 0x8092;
    entry->value_12 = owner->level;
    entry->value_0e = 0x3f3;
    entry->value_0a = default_entry_value_0a;
    entry->value_10 = default_entry_value_10;
    entry->value_0c = 0;
    entry->next = owner->head;
    entry->previous = 0;
    if (owner->head != 0)
        entry->next->previous = entry;
    owner->head = entry;
    update_owner_links(owner, 1);
    return 0;
}
