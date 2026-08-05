#include "qapi.h"
#include "records.h"
/* Record-chain searches by kind and by tag, recovered from MAJIK.EXE. */

/* Pool record view: the kind word at +0x08 is the primary key; the tag
   at +0x0e is the second identifier, searched by its own function. */
typedef qmajik_effect_record list_record;

/* FIND_BY_KIND (MAJIK+0x6818): first record in the chain whose kind
   word matches, or null. */
void far *find_record_by_kind(list_record far *record,
                                             int kind)
{
    list_record far *current;
    register int wanted;

    wanted = kind;
    current = record;
    while (current != 0) {
        if (current->kind == wanted)
            return current;
        current = current->next;
    }
    return 0;
}

/* Find-by-tag: first record in the chain whose tag matches, or null. */
void far *find_record_by_tag(list_record far *record,
                                              int tag)
{
    list_record far *current;
    register int wanted;

    wanted = tag;
    current = record;
    while (current != 0) {
        if (current->tag == wanted)
            return current;
        current = current->next;
    }
    return 0;
}
