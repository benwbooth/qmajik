/* Material-reaction matching and feedback recovered from MAJIK.EXE. */

/* Pool record view (recomp/NAMING.md); only the magnitude is compared -
   for an enchantment (kind 4) it names the material. */
struct reaction_record {
    struct reaction_record far *next;
    char record_middle[0x0e];   /* +0x04 previous, then kind/handler/flags/tag/strength */
    int magnitude;              /* +0x12 */
};

/* Creature view; only the effect chain at +0x08 is searched. */
struct reaction_actor {
    char links[8];              /* +0x00 next, +0x04 previous */
    void far *records;          /* +0x08: the creature's effect chain */
};

/* Item view of the striking weapon: level and effect chain. */
struct reaction_source {
    char links[8];              /* +0x00 next, +0x04 previous */
    int level;                  /* +0x08: fed to apply_poison as the magnitude */
    char descriptor_bytes[0x0a];        /* +0x0a..+0x13 quality..class */
    void far *records;          /* +0x14: the item's effect chain */
};

/* One vulnerability pairing: the effect kind that marks the creature
   vulnerable, and the enchantment magnitude (material) that triggers it. */
struct reaction_requirement {
    int first_kind;
    int second_kind;
};

extern int random_below(int upper);
extern char far shared_message_buffer[];

#ifdef QMAJIK_NATIVE_DATA_C0D
#define reaction_requirements ((struct reaction_requirement near *)((unsigned char near *)&nd003 + 17118))
#define reaction_message ((char near *)&nd003 + 21067)
#define silver_message ((char near *)&nd003 + 20929)
#define iron_message ((char near *)&nd003 + 20937)
#define wood_message ((char near *)&nd003 + 21098)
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
int apply_material_reaction(struct reaction_actor far *actor,
                            struct reaction_source far *source,
                            int amount)
{
    struct reaction_record far *record;
    register int index;
    register int result;

    result = 0;
    for (index = 0; index < 3; ++index) {
        if ((record = find_record_by_key_8(
                 actor->records,
                 reaction_requirements[index].first_kind)) != 0 &&
            (record = find_record_by_key_8(source->records, 4)) != 0 &&
            record->magnitude == reaction_requirements[index].second_kind) {
            result = amount << 1;
            break;
        }
    }

    if (result != 0) {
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

        if (random_below(20) < 3) {
            record = create_word_record(0, 0, source->level, 0, 0);
            apply_poison(actor, record);
            recycle_node_chain(record);
        }
        return result;
    }
    return amount;
}


#undef message_buffer
