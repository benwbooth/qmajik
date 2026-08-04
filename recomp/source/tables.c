#ifndef QMAJIK_OMIT_TEXT_COUNT
struct text_entry {
    char first;
    char rest[10];
};

struct text_entry far *text_groups[1];

int count_text_entries(int group)
{
    int count;
    struct text_entry far *entry;

    entry = text_groups[group];
    count = 0;
    while (entry->first != 0) {
        ++entry;
        ++count;
    }
    return count;
}
#endif

#ifndef QMAJIK_OMIT_LINK_COUNT
struct flagged_link {
    struct flagged_link far *next;
    char unused[12];
    unsigned flags;
};

int count_link_groups(struct flagged_link far *record)
{
    int count;

    count = 0;
    while (record != 0) {
        ++count;
        while (record != 0 && (record->flags & 1) != 0)
            record = record->next;
        if (record != 0)
            record = record->next;
    }
    return count;
}
#endif

#ifndef QMAJIK_OMIT_LEVEL_COUNTS
struct level_item {
    char unused[0x15];
    unsigned char level;
    char rest[0x1c];
};

struct level_group {
    struct level_item far *items;
    int count;
    char unused[6];
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define level_groups (*(struct level_group near (*)[1])((unsigned char near *)&nd004 + 12612))
#else
struct level_group level_groups[1];
#endif

int count_level_items(int group, int level)
{
    int count;
    struct level_item far *item;

    count = 0;
    item = level_groups[group].items;
    while (item->level <= level && count < level_groups[group].count) {
        ++item;
        ++count;
    }
    return count;
}

struct id_container {
    char unused[4];
    int far *ids;
};

struct id_kind {
    char unused[4];
    unsigned char level;
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define id_kinds (*(struct id_kind near (*)[1])((unsigned char near *)&nd004))
#else
struct id_kind id_kinds[1];
#endif

int count_level_ids(struct id_container far *container, int level)
{
    int count;
    int far *id;

    count = 0;
    id = container->ids;
    if (id == 0)
        return 0;
    while (*id != 0 && id_kinds[*id].level <= level) {
        ++id;
        ++count;
    }
    return count;
}
#endif
