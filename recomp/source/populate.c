/* Random level population recovered from MAJIK.EXE. */

struct population_actor {
    struct population_actor far *next;
    struct population_actor far *previous;
    char unused_08[0x1c];
    int turn;
    char unused_26[2];
    unsigned char level;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
};

extern int far reduced_population;
extern int far population_clock;
extern struct population_actor far * far population_head;

extern int random_below(int upper);
extern int count_level_items(int kind, int level);
extern struct population_actor far *create_population_actor(
    int kind, int variant, int special, int level);
extern void select_population_mode(struct population_actor far *actor,
                                   int mode);
extern void add_population_default(struct population_actor far *actor);
extern int find_open_position(int far *row, int far *column);
extern int create_random_records(int class_value, int count,
                                 int row, int column);
extern int place_population_actor(int row, int column,
                                  struct population_actor far *actor);

int populate_level_actors(int level, int fixed_kind)
{
    int index;
    int kind;
    int maximum;
    int prior_level;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;
    struct population_actor far *actor;
    struct population_actor far *tail;
    struct population_actor far *anchor;
    register int variant;
    int remaining;

    remaining = 0;
    row_pointer = &row;
    column_pointer = &column;
    maximum = level * 2 + 8;
    maximum = maximum > 30 ? 30 : maximum;
    if (reduced_population != 0)
        maximum = maximum > 20 ? 20 : maximum;

    anchor = 0;

    if (fixed_kind == 1) {
        do {
            kind = random_below(22) - 1;
        } while (kind == 1 || kind == 17);
    }

    for (index = 0; index < maximum; ++index) {
        if (remaining == 0) {
            *row_pointer = *column_pointer = 0;

            if (fixed_kind == 0)
                kind = random_below(22) - 1;

            variant = count_level_items(kind, level / 3 + 1);
            if (variant != 0)
                variant = random_below(variant) - 1;
            else
                variant = -1;

            actor = create_population_actor(
                kind, variant, -1, level / 3 + 1);
            if (actor == 0) {
                --index;
                continue;
            }

            if (random_below(20) < 11)
                select_population_mode(actor, 1);
            else
                select_population_mode(actor, 2);

            if (level > 30 && remaining == 0 &&
                actor->level > (level - 30) / 2) {
                remaining = random_below(level - 30) + 1;
                remaining = remaining > 10 ? 10 : remaining;
                prior_level = actor->level;
                anchor = actor;
                select_population_mode(anchor, 1);
                add_population_default(anchor);
            }
        } else {
            if (random_below(10) < 5)
                prior_level = prior_level - prior_level / 4 + 1;

            variant = count_level_items(kind, prior_level);
            variant = variant - 1;
            actor = create_population_actor(
                kind, variant, -1, prior_level);
            if (actor == 0) {
                --index;
                remaining = 0;
                anchor = 0;
                continue;
            }

            if (random_below(20) < 7)
                select_population_mode(actor, 1);
            else
                select_population_mode(actor, 2);

            --remaining;
            if (remaining == 0) {
                create_random_records(
                    anchor->level, anchor->level / 3 + 1,
                    anchor->row, anchor->column);
            }

            *row_pointer = anchor->row;
            *column_pointer = anchor->column;
            find_open_position(row_pointer, column_pointer);
        }

        if (actor == 0) {
            --index;
            continue;
        }

        actor->turn = random_below(10) + population_clock + 1;
        place_population_actor(*row_pointer, *column_pointer, actor);

        tail = actor;
        while (tail->next != 0)
            tail = tail->next;
        tail->next = population_head;
        if (population_head != 0)
            tail->next->previous = tail;
        population_head = actor;
    }

    return 0;
}
