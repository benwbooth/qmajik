/* Related-record selection and application recovered from MAJIK.EXE. */

struct related_owner {
    char unused[8];
    int first;
    int second;
    char unused_12[0x23];
    unsigned char kind;
};

extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define related_kinds (*(int near (*)[11])((unsigned char near *)&nd004 + 13742))
#else
int related_kinds[11];
#endif

int apply_all_related_records(struct related_owner far *owner)
{
    register int index;
    void far *related;

    for (index = 0; index < 11; ++index) {
        if ((related = find_record_by_key_8(owner->first, owner->second,
                                           related_kinds[index])) != 0)
            remove_actor_effect_chain(owner, related);
    }
    return 0;
}
