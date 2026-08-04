struct band_detail {
    char unused[0x0e];
    int maximum;
    int current;
};

struct band_record {
    char unused[0x14];
    struct band_detail far *detail;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x0f48
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int value_band(struct band_record far *record)
{
    int step;
    int band;

    step = record->detail->maximum / 5;
    for (band = 0; band < 5; ++band) {
        if (record->detail->current <= record->detail->maximum - step * band &&
            record->detail->maximum - (band + 1) * step <= record->detail->current)
            return band;
    }
    return 0;
}
#endif
#endif

struct sequence_record {
    char unused[0x15];
    int far *sequence;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x0d01
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int count_sequence_values(struct sequence_record far *record)
{
    int far *value;
    int count;

    if (record->sequence == 0)
        return 0;
    value = record->sequence;
    count = 0;
    while (*value != 0) {
        ++value;
        ++count;
        if (*value == 0)
            ++value;
    }
    return count;
}
#endif

struct grouped_sequence_record {
    char unused[0x19];
    int far *groups;
};

struct sequence_kind {
    char unused[6];
    int level;
    char rest[2];
};

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
struct sequence_kind sequence_kinds[1];
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int count_sequence_groups(struct grouped_sequence_record far *record,
                          int maximum_level)
{
    int far *value;
    struct sequence_kind far *kind;
    int count;

    if (record->groups == 0)
        return 0;
    value = record->groups;
    if (*value == 0)
        return 0;
    count = 0;
    while (*value != 0) {
        kind = (struct sequence_kind far *)sequence_kinds + *value;
        if (kind->level > maximum_level)
            break;
        ++count;
        while (*value != 0)
            ++value;
        ++value;
    }
    return count;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 3
int sequence_group_offset(struct grouped_sequence_record far *record,
                          int wanted_group)
{
    int far *value;
    int offset;
    int group;

    if (record->groups != 0) {
        value = record->groups;
        if (*value != 0) {
            offset = 0;
            group = 1;
            while (*value != 0) {
                if (group == wanted_group)
                    return offset;
                while (*value != 0) {
                    ++offset;
                    ++value;
                }
                ++offset;
                ++group;
                ++value;
            }
        }
    }
    return 0;
}
#endif
#endif

struct marked_node {
    struct marked_node far *next;
    char unused[12];
    unsigned flags;
};

struct node_groups {
    char unused[0x18];
    struct marked_node far *primary;
    struct marked_node far * far *groups;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2844
int clear_node_marks(struct node_groups far *record)
{
    struct marked_node far *node;
    struct marked_node far * far *group;
    int index;

    for (node = record->primary; node != 0; node = node->next)
        node->flags &= 0xfffb;
    if (record->groups != 0) {
        group = record->groups;
        for (index = 0; index < 16; ++index) {
            for (node = *group; node != 0; node = node->next)
                node->flags &= 0xfffb;
            ++group;
        }
    }
    return 0;
}
#endif

struct filter_node {
    struct filter_node far *next;
    char unused_4[4];
    unsigned flags;
    char unused_10[6];
    unsigned mask;
};

struct filter_record {
    char unused[8];
    struct filter_node far *nodes;
};

struct filter_result {
    struct filter_node far *node;
    int value;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x0f48
#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
#ifdef QMAJIK_NATIVE_DATA_C0F48
#define filter_results (*(struct filter_result near (*)[21])((unsigned char near *)&nd004 + 13764))
#else
struct filter_result filter_results[21];
#endif

int collect_filter_nodes(struct filter_record far *record, unsigned mask)
{
    struct filter_node far *node;
    int visited;
    int count;

    node = record->nodes;
    visited = 0;
    count = visited;
    while (node != 0 && count < 20) {
        if ((node->flags & 0x8000) != 0 && (node->mask & mask) == mask) {
            filter_results[count].node = node;
            filter_results[count].value = 0;
            ++count;
        }
        node = node->next;
        ++visited;
    }
    filter_results[count].node = 0;
    filter_results[count].value = 0;
    return count;
}
#endif
#endif
