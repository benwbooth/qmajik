/* Unnamed linked-list kind lookup recovered from MAJIK.EXE. */

struct gapfind_node {
    struct gapfind_node far *next;
    char unused_04[11];
    unsigned char kind;
};

void far *find_unnamed_kind(struct gapfind_node far *node, int kind)
{
    while (node != 0) {
        if (node->kind == kind)
            return node;
        node = node->next;
    }
    return 0;
}
