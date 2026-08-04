/* Flagged linked-node selection recovered from MAJIK.EXE. */

struct flagged_node {
    struct flagged_node far *next;
    char unused_04[0x0c];
    unsigned int flags;
    char unused_12[2];
    int first_value;
    int second_value;
};

extern void far *find_record_by_key_14();
extern int add_text_list_entry(void far *object, char far *suffix);

struct flagged_node far *select_flagged_node(struct flagged_node far *node)
{
    struct flagged_node far *result;

    result = 0;
    if (node != 0) {
        for (node = node->next; node != 0; node = node->next) {
            if (find_record_by_key_14(node->first_value,
                                  node->second_value, 0x464) != 0) {
                add_text_list_entry(node, 0);
                result = node;
            }
            if ((node->flags & 1) == 0)
                break;
        }
    }
    return result;
}
