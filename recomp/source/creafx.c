/* Creature equipment and innate effects recovered from MAJIK.EXE. */

struct generated_item {
    char unused_00[0x0f];
    unsigned char variant;
    char unused_10[2];
    unsigned char type;
    unsigned char group;
};

struct creature_inventory {
    struct generated_item far *primary;
    struct generated_item far *secondary;
};

struct creature_record {
    char unused_00[0x1c];
    struct creature_inventory far *inventory;
    char unused_20[6];
    unsigned char definition;
    unsigned char definition_group;
    unsigned char level;
};

struct creature_definition {
    char unused_00[0x2e];
    unsigned flags;
    char unused_30[2];
};

struct creature_definition_group {
    struct creature_definition far *definitions;
    char unused_04[8];
};

struct item_property {
    char unused_00[0x1d];
    unsigned flags;
    char unused_1f[2];
};

struct item_class {
    char unused_00[5];
    struct item_property far *properties;
    char unused_09[2];
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define creature_definition_groups (*(struct creature_definition_group near (*)[1])((unsigned char near *)&nd004 + 12612))
#else
struct creature_definition_group creature_definition_groups[1];
#endif
#ifdef QMAJIK_NATIVE_DATA_C0D_EXTERNAL
#define item_class_groups ((struct item_class far * far *)((unsigned char far *)&nd003a + 16765))
#else
extern struct item_class far *item_class_groups[];
#endif
extern int random_below(int upper);
extern void far *create_generated_actor();
extern int insert_inventory_chain();
extern void far *generate_layered_party(int kind, int amount);
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void add_creature_definition_effect(
    struct creature_record far *creature, char far *definition, int level);
#endif

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define special_definition ((char near *)&nd004 + 13464)
#else
static char special_definition[] = "crow feather";
#endif

int initialize_creature_extras(struct creature_record far *creature,
                               int level)
{
    struct generated_item far *item;
    struct creature_definition far *definition;
    struct item_property far *property;

    definition = creature_definition_groups[creature->definition_group]
                     .definitions;
    definition += creature->definition;

    if ((definition->flags & 2) != 0) {
        add_creature_definition_effect(creature, special_definition, level);
        if (random_below(20) < 11) {
            if (random_below(100) < level / 5 + 1)
                item = create_generated_actor(2, 8, -1, level, -1, -1);
            else
                item = create_generated_actor(5, 8, -1, level, -1, -1);
            if (item == 0)
                return 0;
            creature->inventory->primary = item;
            return 0;
        }
    }

    if (random_below(100) < 51) {
        if (random_below(100) < level / 5 + 1)
            item = create_generated_actor(2, -1, -1, level, -1, -1);
        else
            item = create_generated_actor(5, -1, -1, level, -1, -1);
        if (item != 0) {
            property = item_class_groups[item->group][item->type].properties;
            property = property + item->variant;
            creature->inventory->primary = item;
            if ((property->flags & 0x800) != 0)
                creature->inventory->secondary = item;
        }
    }

    if ((definition->flags & 8) != 0) {
        item = generate_layered_party(1, level / 3 + 1);
        insert_inventory_chain(creature, item);
        creature->level = (unsigned char)level;
    }
    if ((definition->flags & 0x10) != 0) {
        item = generate_layered_party(2, level / 3 + 1);
        insert_inventory_chain(creature, item);
        creature->level = (unsigned char)level;
    }
    return 0;
}
