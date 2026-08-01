/* Related-record selection and application recovered from MAJIK.EXE. */

struct related_owner {
    char unused[8];
    int first;
    int second;
    char unused_12[0x23];
    unsigned char kind;
};

extern void far *find_related_record(int first, int second, int kind);
extern void apply_related_record(struct related_owner far *owner,
                                 void far *related);

int related_kinds[11];

int apply_all_related_records(struct related_owner far *owner)
{
    register int index;
    void far *related;

    for (index = 0; index < 11; ++index) {
        if ((related = find_related_record(owner->first, owner->second,
                                           related_kinds[index])) != 0)
            apply_related_record(owner, related);
    }
    return 0;
}
