/* Randomized actor population and leader-chain construction from MAJIK.EXE. */

struct population_record;
struct actor_record;

struct population_actor {
    struct population_actor far *next;
    struct population_actor far *previous;
    unsigned int level;
    unsigned char strength;
    unsigned char definition_type;
    unsigned char definition_class;
    unsigned char row;
    unsigned char column;
    unsigned char definition_index;
    unsigned int flags;
    unsigned char variant;
    unsigned char category;
    struct population_record far *records;
};

struct population_definition {
    char unused_00[0x1f];
    unsigned int flags;
};

struct population_group {
    unsigned char marker;
    char unused_01[4];
    struct population_definition far *definitions;
    int definition_count;
};

struct population_record {
    char bytes[1];
};

struct population_group far *population_groups[1];
extern int far current_generation_level;

extern int population_random(int limit);
extern int actor_variant_count(int category);
extern struct actor_record far *create_generated_actor(
    int category, int variant, int definition_index, int level,
    int equipment_index, int list_index);
extern unsigned long create_population_record(
    int kind, int first_value, int second_value,
    int third_value, int fourth_value);
extern void attach_population_record(struct population_record far *records,
                                     unsigned long record);
extern void place_population_actor(int row, int column,
                                   struct population_actor far *actor);

int populate_generated_actors(int level)
{
    int attempts;
    int variant;
    int followers_remaining;
    int threshold;
    struct population_actor far *current;
    struct population_actor far *leader;
    struct population_definition far *definition;
    struct population_group far *group;
    unsigned long record;
    register int category;
    register int value;

    leader = 0;
    followers_remaining = 0;

    if (current_generation_level < 5)
        threshold = 15;
    else if (current_generation_level < 15)
        threshold = 30;
    else if (current_generation_level < 30)
        threshold = 50;
    else
        threshold = 75;

    for (attempts = 0; attempts < level * 8 + 10; ++attempts) {
        if (attempts > 40)
            return 0;

        if (population_random(100) < threshold) {
            if (population_random(100) < 75)
                category = 1;
            else if (population_random(100) < 51)
                category = 2;
            else
                category = 3;
        } else {
            value = population_random(6) + 2;
            if (value == 3)
                category = 1;
            else
                category = value;
        }

        variant = population_random(actor_variant_count(category)) - 1;
        if (current_generation_level < 6 &&
            population_random(50) < 3) {
            category = 4;
            variant = 13;
        } else if (current_generation_level < 6 &&
                   population_random(50) < 3) {
            category = 1;
            variant = 18;
        }

        current = create_generated_actor(
            category, variant, -1,
            population_random(8) + (level * 3) / 5 - 4,
            -1, -1);

        if (current == 0) {
            --attempts;
            goto next_attempt;
        }

        if (leader == 0)
            goto first_actor;

        group = population_groups[current->category] + current->variant;
        definition = group->definitions + current->definition_index;
        if (current->definition_type >= leader->definition_type)
            goto place_actor;
        if ((definition->flags & 0x8000) != 0)
            goto place_actor;
        if (category == 8)
            goto place_actor;

        --followers_remaining;
        current->row = leader->row;
        current->column = leader->column;
        current->previous = leader;
        current->next = leader->next;
        current->flags |= 0x10;
        if (current->next != 0)
            current->next->previous = current;
        leader->next = current;
        if (followers_remaining != 0)
            goto check_leader;
        leader = 0;
        goto next_attempt;

first_actor:
        if (population_random(100) < current_generation_level) {
            if (population_random(20) < 11)
                value = 0xfa;
            else
                value = 0xdb;
            record = create_population_record(0x55, 0, value, 0x413, 0);
            attach_population_record(current->records, record);
        }

place_actor:
        place_population_actor(0, 0, current);

check_leader:
        if (leader == 0) {
            group = population_groups[current->category] + current->variant;
            definition = group->definitions + current->definition_index;
            if ((definition->flags & 0x8000) != 0) {
                followers_remaining = population_random(4) + level / 5 - 1;
                if (followers_remaining != 0)
                    leader = current;
            }
        }

next_attempt:
        ;
    }
    return 0;
}
