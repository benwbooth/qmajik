/* Spellbook-page selection recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). The effect chain at +0x14
   is read as its two half-words so it can be passed in registers. */
struct flagged_node {
    struct flagged_node far *next;
    struct flagged_node far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bit 0 chains grouped followers */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    int effects_offset;         /* +0x14: effect-chain far pointer, low word */
    int effects_segment;        /* +0x16: effect-chain far pointer, high word */
};

extern void far *find_record_by_key_14();
extern int add_text_list_entry(void far *object, char far *suffix);

/* List the pages bound behind a spellbook: walk the items grouped after
   it (flags bit 0 continues the group) and list each whose effect chain
   answers to key 0x464. Returns the last page listed, or null. */
struct flagged_node far *select_flagged_node(struct flagged_node far *node)
{
    struct flagged_node far *result;

    result = 0;
    if (node != 0) {
        for (node = node->next; node != 0; node = node->next) {
            if (find_record_by_key_14(node->effects_offset,
                                  node->effects_segment, 0x464) != 0) {
                add_text_list_entry(node, 0);
                result = node;
            }
            if ((node->flags & 1) == 0)
                break;
        }
    }
    return result;
}
