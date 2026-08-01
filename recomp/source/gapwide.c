/* Unnamed wide-link filtering pass recovered from MAJIK.EXE. */

struct unnamed_first_record {
    char unused_00[12];
    unsigned int kind;
};

struct unnamed_second_record {
    char unused_00[16];
    unsigned int kind;
};

struct unnamed_third_record {
    char unused_00[45];
    unsigned char flags;
};

struct unnamed_wide_link {
    struct unnamed_wide_link far *next;
    struct unnamed_wide_link far *previous;
    char unused_08[6];
    struct unnamed_first_record far *first;
    struct unnamed_second_record far *second;
    struct unnamed_third_record far *third;
};

extern int far unlink_wide_link(
    struct unnamed_wide_link far * far *head,
    struct unnamed_wide_link far *record);

int remove_special_unnamed_wide_link(
    struct unnamed_wide_link far * far *head)
{
    struct unnamed_wide_link far *current;
    struct unnamed_wide_link far *next;
    register int remove;

    current = *head;
    while (current != 0) {
        next = current->next;
        remove = 0;
        if (current->third != 0 &&
            (current->third->flags & 0x80) != 0)
            remove = 1;
        if (current->second != 0 && current->second->kind == 0x80)
            remove = 1;
        if (current->first != 0 && current->first->kind == 0x80)
            remove = 1;
        if (remove)
            unlink_wide_link(head, current);
        current = next;
    }
    return 0;
}
