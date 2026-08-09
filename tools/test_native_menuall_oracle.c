#include "items.h"
#include "records.h"

int items_do_not_stack(qmajik_item *candidate, qmajik_item *existing);
int unlink_fastened_item_run(qmajik_item *first_item);
int unlink_node(qmajik_link_node *record);

void *find_record_by_kind(qmajik_effect_record *record, int kind)
{
    while (record != 0) {
        if (record->kind == (unsigned int)kind)
            return record;
        record = record->next;
    }
    return 0;
}

qmajik_host_int main(void)
{
    qmajik_item candidate = {0};
    qmajik_item existing = {0};
    qmajik_pool_record candidate_quantity = {0};
    qmajik_pool_record candidate_enchantment = {0};
    qmajik_pool_record existing_quantity = {0};
    qmajik_pool_record existing_enchantment = {0};
    qmajik_item before = {0};
    qmajik_item first = {0};
    qmajik_item last = {0};
    qmajik_item after = {0};
    qmajik_link_node plain_before = {0};
    qmajik_link_node plain = {0};
    qmajik_link_node plain_after = {0};

    candidate.appearance = existing.appearance = 4;
    candidate.item_class = existing.item_class = 2;
    candidate.variant = existing.variant = 3;
    candidate.kind = existing.kind = 7;
    candidate.flags = existing.flags = QMAJIK_ITEM_IDENTIFIED;

    candidate_quantity.kind = QMAJIK_EFFECT_QUANTITY;
    candidate_quantity.magnitude = 2;
    candidate_quantity.next = &candidate_enchantment;
    candidate_enchantment.previous = &candidate_quantity;
    candidate_enchantment.kind = QMAJIK_EFFECT_ENCHANTMENT;
    candidate_enchantment.handler = 11;
    candidate_enchantment.flags = 3;
    candidate_enchantment.tag = 1234;
    candidate_enchantment.strength = 5;
    candidate_enchantment.magnitude = 9;
    candidate.effects = &candidate_quantity;

    existing_quantity.kind = QMAJIK_EFFECT_QUANTITY;
    existing_quantity.magnitude = 99;
    existing_quantity.next = &existing_enchantment;
    existing_enchantment.previous = &existing_quantity;
    existing_enchantment.kind = QMAJIK_EFFECT_ENCHANTMENT;
    existing_enchantment.handler = 11;
    existing_enchantment.flags = 3;
    existing_enchantment.tag = 1234;
    existing_enchantment.strength = 5;
    existing_enchantment.magnitude = 9;
    existing.effects = &existing_quantity;

    if (items_do_not_stack(&candidate, &existing) != 0)
        return 1;
    existing_enchantment.magnitude = 10;
    if (items_do_not_stack(&candidate, &existing) != 1)
        return 2;
    existing_enchantment.magnitude = 9;
    existing.flags = 0;
    if (items_do_not_stack(&candidate, &existing) != 1)
        return 3;

    before.next = &first;
    first.previous = &before;
    first.next = &last;
    first.flags = QMAJIK_ITEM_CHAINED;
    last.previous = &first;
    last.next = &after;
    after.previous = &last;
    unlink_fastened_item_run(&first);
    if (before.next != &after || after.previous != &before)
        return 4;
    if (first.previous != 0 || first.next != &last || last.next != 0)
        return 5;

    plain_before.next = &plain;
    plain.previous = &plain_before;
    plain.next = &plain_after;
    plain_after.previous = &plain;
    unlink_node(&plain);
    if (plain_before.next != &plain_after || plain_after.previous != &plain_before)
        return 6;
    if (plain.previous != 0 || plain.next != 0)
        return 7;
    return 0;
}
