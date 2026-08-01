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

extern struct reaction_record far *find_record_by_key_8(
    void far *records, int kind);
extern char far *actor_display_name(struct reaction_actor far *actor);
extern void format_message(char far *destination, char far *format, ...);
extern void append_actor_message(char far *destination, char far *fragment);
extern void output_actor_message(char far *message);
extern int random_below(int upper);
extern struct reaction_record far *create_reaction_record(
    int first, int second, int source_kind, int fourth, int fifth);
extern void attach_reaction_record(struct reaction_actor far *actor,
                                   struct reaction_record far *record);
extern void finish_reaction_record(struct reaction_record far *record);

struct reaction_requirement reaction_requirements[3];
char reaction_message[] = "the %s flinches away from the ";
char silver_message[] = "silver";
char iron_message[] = "iron";
char wood_message[] = "wood";
extern char far message_buffer[];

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
        format_message(message_buffer, reaction_message,
                       actor_display_name(actor));
        switch (index) {
        case 0:
            append_actor_message(message_buffer, silver_message);
            break;
        case 1:
            append_actor_message(message_buffer, iron_message);
            break;
        case 2:
            append_actor_message(message_buffer, wood_message);
            break;
        }
        output_actor_message(message_buffer);

        if (random_below(20) < 3) {
            record = create_reaction_record(0, 0, source->source_kind, 0, 0);
            attach_reaction_record(actor, record);
            finish_reaction_record(record);
        }
        return result;
    }
    return amount;
}
