/* Chain lookup by item variant, recovered from MAJIK.EXE. */

/*
 * Partial view of a pool record (see recomp/NAMING.md). The item family
 * keeps its descriptor coordinates as single bytes on top of the shared
 * header: variant at +0x0f, kind at +0x12, class at +0x13. Only the
 * chain link and the variant byte matter to this walk.
 */
struct item_record {
    struct item_record far *next;
    struct item_record far *previous;
    unsigned int kind;
    unsigned int handler;
    unsigned int selector;
    unsigned char detail;
    unsigned char variant;
};

/* Return the first record in the chain whose variant byte matches, or
   null when the chain runs out. No caller survives in the recovered
   source; the walk is kept because the original binary carries it. */
void far *find_item_by_variant(struct item_record far *item, int variant)
{
    while (item != 0) {
        if (item->variant == variant)
            return item;
        item = item->next;
    }
    return 0;
}
