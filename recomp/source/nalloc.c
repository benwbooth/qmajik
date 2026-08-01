/* Common 20-byte node allocator recovered from MAJIK.EXE. */

struct common_node {
    struct common_node far *next;
    struct common_node far *previous;
    int words[6];
};

struct common_node far *common_free_head;
int common_free_count;
int common_allocated_count;
char common_allocation_message[] = "common node allocation failed";

extern void replenish_common_nodes(void);
extern void far *allocate_memory(unsigned bytes);
extern void allocation_failure(char far *message);

struct common_node far *allocate_common_node(void)
{
    struct common_node far *result;
    struct common_node far *record;

    if (common_free_head == 0) {
        replenish_common_nodes();
        if (common_free_head == 0)
            goto allocate;
    }
    result = common_free_head;
    common_free_head = common_free_head->next;
    if (common_free_head != 0)
        common_free_head->previous = 0;
    --common_free_count;
    goto initialize;
allocate:
    result = (struct common_node far *)
             allocate_memory(sizeof(struct common_node));
    if (result == 0)
        allocation_failure(common_allocation_message);
    else
        ++common_allocated_count;
initialize:
    record = result;
    record->next = 0;
    record->previous = 0;
    record->words[0] = 0;
    record->words[1] = 0;
    record->words[2] = 0;
    record->words[3] = 0;
    record->words[4] = 0;
    record->words[5] = 0;
    return result;
}
