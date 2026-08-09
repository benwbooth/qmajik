#include <string.h>

#include "items.h"
#include "actors.h"
#include "itemdata.h"

qmajik_item_catalog item_catalog;

qmajik_item far *list_pack_spellbooks(qmajik_actor far *holder);
qmajik_item far *list_spellbook_pages(qmajik_item far *book);

static void far *listed[8];
static int listed_count;

int add_text_list_entry(void far *object, char far *suffix)
{
    (void)suffix;
    listed[listed_count++] = object;
    return listed_count;
}

void far *find_record_by_tag(qmajik_effect_record far *record, int tag)
{
    while (record != 0) {
        if (record->tag == tag)
            return record;
        record = record->next;
    }
    return 0;
}

static void reset_catalog(void)
{
    memset(&item_catalog, 0, sizeof(item_catalog));
    item_catalog.class_tables[0] = item_catalog.general_item_kinds;
    item_catalog.general_item_kinds[0].variants = item_catalog.book_variants;
    item_catalog.general_item_kinds[1].variants = item_catalog.food_variants;
    listed_count = 0;
}

qmajik_host_int main(void)
{
    qmajik_actor holder;
    qmajik_item first_book;
    qmajik_item bound_page;
    qmajik_item second_book;
    qmajik_effect_record library_marker;
    qmajik_effect_record unrelated_marker;

    reset_catalog();
    memset(&holder, 0, sizeof(holder));
    memset(&first_book, 0, sizeof(first_book));
    memset(&bound_page, 0, sizeof(bound_page));
    memset(&second_book, 0, sizeof(second_book));
    first_book.kind = 0;
    first_book.variant = 0;
    first_book.flags = QMAJIK_ITEM_CHAINED;
    first_book.next = &bound_page;
    bound_page.previous = &first_book;
    bound_page.kind = 1;
    bound_page.next = &second_book;
    second_book.previous = &bound_page;
    second_book.kind = 0;
    second_book.variant = 0;
    holder.inventory = &first_book;

    if (list_pack_spellbooks(&holder) != &second_book)
        return 1;
    if (listed_count != 2 || listed[0] != &first_book ||
        listed[1] != &second_book)
        return 2;

    memset(&library_marker, 0, sizeof(library_marker));
    memset(&unrelated_marker, 0, sizeof(unrelated_marker));
    library_marker.tag = QMAJIK_TAG_SPELL_LIBRARY;
    unrelated_marker.tag = QMAJIK_TAG_ITEM_USE;
    first_book.next = &bound_page;
    bound_page.next = &second_book;
    bound_page.flags = QMAJIK_ITEM_CHAINED;
    bound_page.effects = (qmajik_pool_record far *)&library_marker;
    second_book.flags = 0;
    second_book.effects = (qmajik_pool_record far *)&unrelated_marker;
    listed_count = 0;
    if (list_spellbook_pages(&first_book) != &bound_page)
        return 3;
    if (listed_count != 1 || listed[0] != &bound_page)
        return 4;

    /* The declaration is an unsigned byte: Turbo-compatible subtraction
       wraps and the recovered command's subsequent `< 0` is false. */
    first_book.quality = 1;
    first_book.quality -= 4;
    if (first_book.quality != 253 || first_book.quality < 0)
        return 5;

    return 0;
}
