#include "gstate.h"
#include "poolmem.h"
#include "records.h"

int free_record_chain(qmajik_effect_record *node);
int reclaim_freed_records(void);
int release_item_chain(qmajik_item *node);
qmajik_holder_record *take_holder_of_creature(
    qmajik_holder_record **head, void *key);
qmajik_holder_record *take_holder_of_item(
    qmajik_holder_record **head, void *key);
qmajik_holder_record *take_holder_of_record(
    qmajik_holder_record **head, void *key);
int unlink_node_from_tail_order(qmajik_link_node **head,
                                qmajik_link_node *record);

qmajik_game_state_record shared_game_state;

qmajik_host_int main(void)
{
    qmajik_effect_record first = {0};
    qmajik_effect_record second = {0};
    qmajik_effect_record item_effect_one = {0};
    qmajik_effect_record item_effect_two = {0};
    qmajik_holder_record holder = {0};
    qmajik_holder_record first_link = {0};
    qmajik_holder_record second_link = {0};
    qmajik_holder_record *holder_head;
    qmajik_item first_item = {0};
    qmajik_item second_item = {0};
    qmajik_actor creature = {0};

    first.next = &second;
    second.previous = &first;
    free_record_chain(&first);
    if (freed_record_count != 2 || freed_record_head != &second ||
        second.next != &first || first.previous != &second)
        return 1;

    holder.held_record = &first;
    shared_game_state.event_queue = (qmajik_event_record *)&holder;
    reclaim_freed_records();
    if (freed_record_count != 1 || freed_record_head != &first ||
        spare_record_count != 1 || spare_record_head != &second ||
        second.next != 0 || second.previous != 0)
        return 2;

    first_link.next = &second_link;
    second_link.previous = &first_link;
    holder_head = &first_link;
    unlink_node_from_tail_order((qmajik_link_node **)&holder_head,
                                (qmajik_link_node *)&first_link);
    if (holder_head != &second_link || second_link.previous != 0 ||
        first_link.next != 0 || first_link.previous != 0)
        return 3;

    first_link.next = &second_link;
    first_link.previous = 0;
    second_link.previous = &first_link;
    second_link.next = 0;
    first_link.held_creature = &creature;
    second_link.held_item = &first_item;
    holder_head = &first_link;
    if (take_holder_of_creature(&holder_head, &creature) != &first_link ||
        holder_head != &second_link || second_link.previous != 0)
        return 4;
    if (take_holder_of_item(&holder_head, &first_item) != &second_link ||
        holder_head != 0)
        return 5;

    first_link.held_record = &item_effect_one;
    first_link.next = 0;
    first_link.previous = 0;
    holder_head = &first_link;
    if (take_holder_of_record(&holder_head, &item_effect_one) != &first_link ||
        holder_head != 0)
        return 6;

    first_item.next = &second_item;
    second_item.previous = &first_item;
    first_item.effects = &item_effect_one;
    second_item.effects = &item_effect_two;
    release_item_chain(&first_item);
    if (released_item_count != 2 || released_item_head != &second_item ||
        first_item.flags != QMAJIK_RECORD_FREED ||
        second_item.flags != QMAJIK_RECORD_FREED ||
        first_item.effects != 0 || second_item.effects != 0)
        return 7;
    return 0;
}
