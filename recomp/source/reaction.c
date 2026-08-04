/* Material-reaction matching and feedback recovered from MAJIK.EXE. */

struct reaction_record {
    struct reaction_record far *next;
    char unused_0004[0x0e];
    int kind;
};

struct reaction_actor {
    char unused_0000[8];
    void far *records;
};

struct reaction_source {
    char unused_0000[8];
    int source_kind;
    char unused_000a[0x0a];
    void far *records;
};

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
            record->kind == reaction_requirements[index].second_kind) {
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
            record = create_word_record(0, 0, source->source_kind, 0, 0);
            apply_poison(actor, record);
            recycle_node_chain(record);
        }
        return result;
    }
    return amount;
}


#undef message_buffer
