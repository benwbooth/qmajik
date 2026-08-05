#include "qapi.h"
#include "effects.h"
#include "items.h"
/* Starting spell-library construction recovered from MAJIK.EXE. */

/* Master-variant entry used to fill each spell effect's strength and
   handler.  Only the named fields are read by this module. */
typedef unsigned long spell_record_address;

extern qmajik_action_definition far generation_definitions[];
extern int divine_spells[];
extern int arcane_spells[];
#ifndef __clang__
extern qmajik_item far *manufacture_item(
    int item_class, int kind, int variant_index, int level,
    int enchantment_index, int property_group);
#endif
#ifndef __clang__
extern unsigned long make_record(
    int kind, int strength, int magnitude, int tag, int handler);
#endif
#ifndef __clang__
extern int attach_generation_record(qmajik_effect_record far * far *head,
                                    qmajik_effect_record far *record,
                                    unsigned int flags);
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif

/* Build nine chained spellbook items.  One title record labels the chain;
   each requested level then receives randomly selected divine and/or arcane
   spell records from the corresponding level band. */
qmajik_item far *manufacture_spell_library(unsigned int traditions,
                                           int requested_levels)
{
    qmajik_item far *item_chain;
    qmajik_item far *item;
    spell_record_address record;
    register int spell_index;
    register int level;

    item_chain = manufacture_item(
        QMAJIK_SPELLBOOK_ITEM_CLASS, QMAJIK_SPELLBOOK_ITEM_KIND,
        QMAJIK_SPELLBOOK_ANCHOR_VARIANT, QMAJIK_SPELLBOOK_ITEM_LEVEL,
        QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
    item_chain->flags |= QMAJIK_ITEM_CHAINED;
    item_chain->flags |= traditions << QMAJIK_SPELLBOOK_TRADITION_SHIFT;
    record = make_record(
        QMAJIK_EFFECT_ITEM_NAME_OVERRIDE, 0,
        (traditions & QMAJIK_SPELLBOOK_DIVINE) != 0
            ? QMAJIK_SPELLBOOK_DIVINE_TITLE
            : QMAJIK_SPELLBOOK_ARCANE_TITLE,
        0, 0);
    attach_generation_record(
        (qmajik_effect_record far * far *)&item_chain->effects,
        (qmajik_effect_record far *)record, 0);

    /* Prepend title variants 7 down to 0 behind the anchor. */
    for (level = QMAJIK_SPELLBOOK_TITLE_FOLLOWERS;
         level > 0; --level) {
        item = manufacture_item(
            QMAJIK_SPELLBOOK_ITEM_CLASS, QMAJIK_SPELLBOOK_ITEM_KIND,
            QMAJIK_SPELLBOOK_FOLLOWER_VARIANT,
            QMAJIK_SPELLBOOK_ITEM_LEVEL, QMAJIK_RANDOM_CHOICE,
            QMAJIK_RANDOM_CHOICE);
        record = make_record(QMAJIK_EFFECT_ITEM_NAME_OVERRIDE, 0,
                             level - 1, 0, 0);
        attach_generation_record(
            (qmajik_effect_record far * far *)&item->effects,
            (qmajik_effect_record far *)record, 0);

        item->next = item_chain->next;
        item_chain->next = item;
        if (item->next != 0) {
            item->flags |= QMAJIK_ITEM_CHAINED;
            item->next->previous = item;
        }
    }

    item = item_chain->next;
    if (requested_levels > QMAJIK_SPELLBOOK_MAXIMUM_LEVELS)
        requested_levels = QMAJIK_SPELLBOOK_MAXIMUM_LEVELS;

    for (level = 0; level < requested_levels; ++level) {
        if ((traditions & QMAJIK_SPELLBOOK_DIVINE) != 0) {
            spell_index = 0;
            while ((unsigned int)generation_definitions[
                       divine_spells[spell_index]].definition_parameters[
                           QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX] !=
                   (unsigned int)level + 1)
                ++spell_index;

            goto check_divine_spell;
add_divine_spell:
                if (random_below(QMAJIK_PERCENT_ROLL_FACES) >
                        QMAJIK_SPELLBOOK_SELECTION_THRESHOLD) {
                    record = make_record(
                        divine_spells[spell_index] |
                            QMAJIK_MASTER_VARIANT_MARK,
                        generation_definitions[
                            divine_spells[spell_index]].strength,
                        requested_levels, QMAJIK_TAG_SPELL_LIBRARY,
                        generation_definitions[
                            divine_spells[spell_index]].handler);
                    attach_generation_record(
                        (qmajik_effect_record far * far *)&item->effects,
                        (qmajik_effect_record far *)record, 0);
                }
                ++spell_index;
                if (divine_spells[spell_index] ==
                        QMAJIK_MASTER_VARIANT_LIST_END)
                    goto divine_done;
check_divine_spell:
            if ((unsigned int)generation_definitions[
                    divine_spells[spell_index]].definition_parameters[
                        QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX] ==
                (unsigned int)level + 1)
                goto add_divine_spell;
divine_done:
            ;
        }

        if ((traditions & QMAJIK_SPELLBOOK_ARCANE) != 0) {
            spell_index = 0;
            while ((unsigned int)generation_definitions[
                       arcane_spells[spell_index]].definition_parameters[
                           QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX] !=
                   (unsigned int)level + 1)
                ++spell_index;

            goto check_arcane_spell;
add_arcane_spell:
                if (random_below(QMAJIK_PERCENT_ROLL_FACES) >
                        QMAJIK_SPELLBOOK_SELECTION_THRESHOLD) {
                    record = make_record(
                        arcane_spells[spell_index] |
                            QMAJIK_MASTER_VARIANT_MARK,
                        generation_definitions[
                            arcane_spells[spell_index]].strength,
                        requested_levels, QMAJIK_TAG_SPELL_LIBRARY,
                        generation_definitions[
                            arcane_spells[spell_index]].handler);
                    attach_generation_record(
                        (qmajik_effect_record far * far *)&item->effects,
                        (qmajik_effect_record far *)record, 0);
                }
                ++spell_index;
                if (arcane_spells[spell_index] ==
                        QMAJIK_MASTER_VARIANT_LIST_END)
                    goto arcane_done;
check_arcane_spell:
            if ((unsigned int)generation_definitions[
                    arcane_spells[spell_index]].definition_parameters[
                        QMAJIK_ACTION_BOOK_DEPTH_PARAMETER_INDEX] ==
                (unsigned int)level + 1)
                goto add_arcane_spell;
arcane_done:
            ;
        }
        item = item->next;
    }
    return item_chain;
}
