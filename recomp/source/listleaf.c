struct list_record {
    struct list_record far *next;
    char unused_4[4];
    int key_8;
    char unused_10[4];
    int key_14;
};

struct list_record far *find_record_by_key_8(struct list_record far *record,
                                             int key)
{
    struct list_record far *current;
    register int wanted;

    wanted = key;
    current = record;
    while (current != 0) {
        if (current->key_8 == wanted)
            return current;
        current = current->next;
    }
    return 0;
}

struct list_record far *find_record_by_key_14(struct list_record far *record,
                                              int key)
{
    struct list_record far *current;
    register int wanted;

    wanted = key;
    current = record;
    while (current != 0) {
        if (current->key_14 == wanted)
            return current;
        current = current->next;
    }
    return 0;
}
