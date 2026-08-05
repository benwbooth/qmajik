#include "qapi.h"
#include "gstate.h"
/* Material-reaction matching and feedback recovered from MAJIK.EXE. */

enum material_reaction_rule {
    MATERIAL_REACTION_COUNT = 3,
    MATERIAL_REACTION_ROLL_FACES = 20,
    MATERIAL_REACTION_POISON_THRESHOLD = 3
};

/* One vulnerability pairing: the effect kind that marks the creature
   vulnerable, and the enchantment magnitude (material) that triggers it. */
struct reaction_requirement {
    int first_kind;
    int second_kind;
};

#ifndef __clang__
extern int random_below(int upper);
#endif
extern char far shared_message_buffer[];

#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define reaction_requirements ((struct reaction_requirement near *)((unsigned char near *)&item_factory_data_base + 17118))
#define reaction_message ((char near *)&item_factory_data_base + 21067)
#define silver_message ((char near *)&item_factory_data_base + 20929)
#define iron_message ((char near *)&item_factory_data_base + 20937)
#define wood_message ((char near *)&item_factory_data_base + 21098)
#else
struct reaction_requirement reaction_requirements[3];
char reaction_message[] = "the %s flinches away from the ";
char silver_message[] = "silver";
char iron_message[] = "iron";
char wood_message[] = "wood";
#endif
#define message_buffer shared_message_buffer

/* Double the damage when the creature is vulnerable to the weapon's
   material (silver/iron/wood, matched through the requirement table),
   print the flinch message, and one time in twenty also poison the
   creature at the weapon's level.  Returns the adjusted amount. */
int apply_material_reaction(qmajik_actor far *actor,
                            qmajik_item far *source,
                            int amount)
{
    qmajik_effect_record far *record;
    register int index;
    register int reaction_amount;

    reaction_amount = 0;
    for (index = 0; index < MATERIAL_REACTION_COUNT; ++index) {
        if ((record = find_record_by_kind(
                 actor->effects,
                 reaction_requirements[index].first_kind)) != 0 &&
            (record = find_record_by_kind(source->effects,
                                          QMAJIK_EFFECT_ENCHANTMENT)) != 0 &&
            record->magnitude == reaction_requirements[index].second_kind) {
            reaction_amount = amount << 1;
            break;
        }
    }

    if (reaction_amount != 0) {
        sprintf(message_buffer, reaction_message,
                describe_related_owner(actor));
        switch (index) {
        case 0:
            strcat(message_buffer, silver_message);
            break;
        case 1:
            strcat(message_buffer, iron_message);
            break;
        case 2:
            strcat(message_buffer, wood_message);
            break;
        }
        write_message_line(message_buffer);

        if (random_below(MATERIAL_REACTION_ROLL_FACES) <
            MATERIAL_REACTION_POISON_THRESHOLD) {
            record = make_record(0, 0, source->level, 0, 0);
            apply_poison(actor, record);
            free_record_chain(record);
        }
        return reaction_amount;
    }
    return amount;
}


#undef message_buffer
