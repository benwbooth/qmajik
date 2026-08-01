/* Poison-effect construction recovered from MAJIK.EXE. */

struct source_record {
    char unused_00[0x12];
    int amount;
};

struct effect_record {
    char unused_00[0x0c];
    int enabled;
};

struct compact_position {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct map_cell {
    char unused_00[2];
    int object_index;
    char unused_04[4];
};

typedef struct map_cell map_row[50];

struct record_owner;

struct shared_map_state {
    char unused_0000[0x108];
    map_row far *cells;
    char unused_010c[0x37];
    struct record_owner far *current_actor;
};

struct record_words {
    struct record_words far *next;
    struct record_words far *previous;
    int kind;
    int class_value;
    char unused_0c[2];
    int type_value;
    int value_10;
    int amount;
};

struct actor_status {
    char unused_00[0x10];
    int hit_points;
};

struct item_definition {
    char unused_00[0x11];
    int effect_type;
    char unused_13[2];
    int effect_kind;
    int effect_class;
    char unused_19[8];
};

struct poison_item_record {
    char unused_00[8];
    unsigned int kind;
    char unused_0a[8];
    int amount;
};

struct poison_item_owner {
    char unused_00[0x14];
    struct record_words far *effects;
};

struct record_owner {
    char unused_00[8];
    struct record_words far *head_8;
    char unused_0c[8];
    struct actor_status far *status;
    char unused_18[0x13];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

extern struct effect_record far *create_owned_effect(
    void far *owner, int kind, int zero, int amount,
    int class_value, int type_value);
extern struct effect_record far *create_effect_record(
    int kind, int zero, int amount, int class_value, int type_value);
extern void link_effect_records(struct effect_record far *first,
                                struct effect_record far *second);
extern void display_action_message(char far *message);
extern struct shared_map_state shared_map_state;
extern void far * far *object_table;
extern int apply_object_action(void far *object, int first, int second);
extern struct record_words far *find_record_by_key_8(
    struct record_words far *record, int key);
extern struct record_words far *create_at_head_8(
    struct record_owner far *owner, int kind, int value_10, int amount,
    int type_value, int class_value);
extern int create_event_record(int kind, void far *first, void far *second,
                               void far *third, int delay, int value_12,
                               int value_26);
extern void remove_owned_record(struct record_owner far *owner,
                                struct record_words far *record);
extern long position_distance(int first_row, int first_column,
                              int second_row, int second_column);
extern int count_effect_amount(struct record_owner far *owner, int kind);
extern int add_random_rolls(int base, int rolls, int sides);
extern int random_below(int upper);
extern void select_runtime_mode(int mode);
extern void handle_actor_death(struct record_owner far *owner);
extern struct item_definition item_definitions[];

static char poisoned_message[] = "it is poisoned";
static char missing_object_message[] = "ap1";
static char you_are_poisoned_message[] = "you are poisoned";
static char you_resist_poison_message[] = "you resist the poison";
static char it_resists_poison_message[] = "it resists the poison";
static char you_are_cured_message[] = "you are cured!";
static char it_is_cured_message[] = "it is cured";
static char poison_reduced_message[] = "the poison is reduced";
static char still_poisoned_message[] = "you are still poisoned!";
static char you_die_message[] = "you die due to poison";
static char it_dies_message[] = "it dies due to poison";

int create_poison_effects(void far *owner, struct source_record far *source)
{
    struct effect_record far *first;
    struct effect_record far *second;

    first = create_owned_effect(owner, 0x4c, 0, source->amount,
                                0x3ff, 0xa4);
    first->enabled = 1;
    second = create_effect_record(0x4c, 0, source->amount, 0x402, 0x39);
    link_effect_records(first, second);
    display_action_message(poisoned_message);
    return 0;
}

int apply_action_at_position(struct compact_position far *position,
                             int first, int second)
{
    void far *object;
    int result;

    object = object_table[
        shared_map_state.cells[position->row][position->column].object_index];
    if (object == 0) {
        display_action_message(missing_object_message);
        return 0;
    }
    result = apply_object_action(object, first, second);
    return result;
}

int apply_poison(struct record_owner far *owner,
                 struct source_record far *source)
{
    struct record_words far *poison;

    if (shared_map_state.current_actor == owner) {
        display_action_message(you_are_poisoned_message);
        if (find_record_by_key_8(owner->head_8, 0x32) != 0) {
            display_action_message(you_resist_poison_message);
            return 1;
        }
    } else {
        display_action_message(poisoned_message);
        if (find_record_by_key_8(owner->head_8, 0x32) != 0) {
            display_action_message(it_resists_poison_message);
            return 1;
        }
    }

    poison = create_at_head_8(owner, 0x4c, 0, source->amount / 3 + 1,
                              0x3fe, 0x26);
    create_event_record(0, owner, 0, poison, poison->amount * 10, 0x8e, 0);
    return 1;
}

int cure_poison(struct record_owner far *owner,
                struct source_record far *source)
{
    struct record_words far *poison;
    register int remaining;

    remaining = source->amount;
    goto find_next;

consume_record:
    if (poison->amount - remaining <= 0)
        goto remove_record;
    goto reduce_record;

remove_record:
    remaining = remaining - poison->amount;
    remove_owned_record(owner, poison);
    if (shared_map_state.current_actor == owner) {
        display_action_message(you_are_cured_message);
    } else if (position_distance(
                       shared_map_state.current_actor->row,
                       shared_map_state.current_actor->column,
                       owner->row, owner->column) != 0) {
        display_action_message(it_is_cured_message);
    }

find_next:
    poison = find_record_by_key_8(owner->head_8, 0x4c);
    goto test_record;

reduce_record:
    display_action_message(poison_reduced_message);
    poison->amount -= remaining;
    poison = 0;

test_record:
    if (poison != 0 && remaining > 0)
        goto consume_record;
    return 1;
}

int apply_poison_damage(struct record_owner far *owner,
                        struct source_record far *source)
{
    int resistance;

    if ((owner->flags & 0x80) != 0)
        return 1;

    if ((resistance = count_effect_amount(owner, 0x32)) == 0)
        goto apply_damage;
    if (shared_map_state.current_actor != owner)
        resistance = resistance * 3;
    resistance = resistance > 100 ? 100 : resistance;
    if (random_below(100) < resistance) {
        if (shared_map_state.current_actor == owner)
            display_action_message(you_resist_poison_message);
        return 0;
    }

apply_damage:
    owner->status->hit_points -=
        add_random_rolls(1, source->amount / 5 + 1, 3) *
        (100 - resistance) / 100;

    if (shared_map_state.current_actor == owner && random_below(20) < 7) {
        select_runtime_mode(0x13);
        display_action_message(still_poisoned_message);
    }

    if (owner->status->hit_points < 0) {
        if (shared_map_state.current_actor == owner) {
            display_action_message(you_die_message);
        } else if (position_distance(
                       shared_map_state.current_actor->row,
                       shared_map_state.current_actor->column,
                       owner->row, owner->column) != 0) {
            display_action_message(it_dies_message);
        }
        handle_actor_death(owner);
        return 1;
    }
    return 0;
}

int finish_item_poisoning(struct poison_item_owner far *owner,
                          struct poison_item_record far *item)
{
    struct effect_record far *first;
    struct effect_record far *second;
    register unsigned int kind;

    kind = item->kind & 0x7fff;
    if (find_record_by_key_8(owner->effects,
                             item_definitions[kind].effect_kind) != 0)
        return 0;

    first = create_owned_effect(owner, item_definitions[kind].effect_kind,
                                0, item->amount,
                                item_definitions[kind].effect_class,
                                item_definitions[kind].effect_type);
    first->enabled = 1;
    second = create_effect_record(0x1c, 0, 1, kind, 0);
    link_effect_records(first, second);
    return 1;
}
