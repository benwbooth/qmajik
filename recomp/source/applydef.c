/* Definition-driven actor-effect application recovered from MAJIK.EXE. */

struct apply_record {
    struct apply_record far *next;
    struct apply_record far *previous;
    unsigned int definition;
    char unused_0a[2];
    unsigned int flags;
    char unused_0e[4];
    int amount;
};

struct apply_actor {
    struct apply_actor far *next;
    struct apply_actor far *previous;
    struct apply_record far *records;
    char unused_0c[0x1f];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char state_flags;
};

struct apply_source {
    char unused_00[8];
    unsigned int definition;
    char unused_0a[2];
    unsigned int flags;
    char unused_0e[4];
    int amount;
};

struct apply_definition {
    char unused_00[9];
    unsigned int flags;
    int secondary_kind;
    char unused_0d[2];
    int map_object_handler;
    int actor_handler;
    int direct_handler;
    int record_kind;
    int effect_value;
    int duration_scale;
    char far *message;
    int final_value;
};

struct apply_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct apply_display_cell apply_display_row[50];

extern struct apply_definition far apply_definitions[];
extern struct apply_actor far * far apply_actor_head;
extern struct apply_actor far * far current_actor;
extern apply_display_row far * far apply_display_map;
extern char far apply_message_buffer[];

extern struct apply_record far *find_apply_record(
    struct apply_record far *records, int kind);
extern struct apply_record far *create_apply_record(
    struct apply_actor far *actor, int kind, int secondary_kind,
    int amount, int effect_value, int final_value);
extern struct apply_record far *create_apply_secondary(
    int kind, int first, int definition, int third, int fourth);
extern void attach_apply_secondary(struct apply_record far *record,
                                   struct apply_record far *secondary);
extern void create_apply_status(int first, struct apply_actor far *actor,
                                int second, int third,
                                struct apply_record far *record,
                                int duration, int kind, int value);
extern long apply_visibility_distance(int first_row, int first_column,
                                      int second_row, int second_column);
extern void copy_apply_text(char far *destination, char far *source);
extern void append_apply_text(char far *destination, char far *source);
extern char far *describe_apply_actor(struct apply_actor far *actor);
extern void display_apply_message(char far *message);

char apply_observer_prefix[1] = {0};
char apply_player_prefix[1] = {0};
char apply_observer_suffix[1] = {0};

int apply_definition_effect(struct apply_actor far *actor,
                            struct apply_source far *source)
{
    struct apply_actor far *cursor;
    struct apply_record far *record;
    struct apply_record far *secondary;
    int secondary_kind;
    int effect_value;
    register unsigned int definition;
    register int amount;

    if ((actor->flags & 0x80) != 0 || source->flags == 0x80)
        return 1;

    definition = source->definition & 0x7fff;
    record = 0;

    if ((apply_definitions[definition].flags & 0x1000) != 0) {
        record = find_apply_record(
            actor->records, apply_definitions[definition].record_kind);
        if (record != 0)
            return 0;
    }

    if ((apply_definitions[definition].flags & 0x200) != 0) {
        cursor = apply_actor_head;
        while (cursor != 0) {
            apply_display_map[cursor->row][cursor->column].flags |= 1;
            cursor = cursor->next;
        }
    }

    if ((apply_definitions[definition].flags & 2) != 0)
        record = find_apply_record(
            actor->records, apply_definitions[definition].record_kind);

    amount = source->amount;
    amount = (apply_definitions[definition].flags & 0x40) != 0
                 ? amount / 10 + 1
                 : amount;
    amount = (apply_definitions[definition].flags & 0x20) != 0
                 ? amount * 4
                 : amount;
    amount = (apply_definitions[definition].flags & 0x80) != 0
                 ? amount * -1
                 : amount;

    if (record != 0) {
        record->amount += amount;
    } else {
        if ((apply_definitions[definition].flags & 0x4000) != 0) {
            actor->flags |= apply_definitions[definition].effect_value;
            effect_value = 0;
        } else if ((apply_definitions[definition].flags & 0x8000) != 0) {
            actor->state_flags |= apply_definitions[definition].effect_value;
            effect_value = 0;
        } else {
            effect_value = apply_definitions[definition].effect_value;
        }

        secondary_kind =
            (apply_definitions[definition].flags & 0x100) == 0
                ? apply_definitions[definition].secondary_kind
                : 0;

        record = create_apply_record(
            actor, apply_definitions[definition].record_kind,
            secondary_kind, amount, effect_value,
            apply_definitions[definition].final_value);
        secondary = create_apply_secondary(0x49, 0, definition, 0, 0);
        attach_apply_secondary(record, secondary);
        record->flags |= 1;
    }

    if ((source->flags & 8) == 0 &&
        (apply_definitions[definition].flags & 8) == 0) {
        if ((apply_definitions[definition].flags & 2) != 0) {
            create_apply_status(
                0, actor, 0, 0, record,
                apply_definitions[definition].duration_scale *
                    source->amount,
                0xae, amount);
        } else {
            create_apply_status(
                0, actor, 0, 0, record,
                apply_definitions[definition].duration_scale *
                    source->amount,
                0x8e, 0);
        }
    }

    if (current_actor == actor) {
        if (apply_definitions[definition].message != 0) {
            copy_apply_text(apply_message_buffer, apply_player_prefix);
            append_apply_text(apply_message_buffer,
                              apply_definitions[definition].message);
            display_apply_message(apply_message_buffer);
        }
    } else if (apply_definitions[definition].message != 0 &&
               apply_visibility_distance(
                   current_actor->row, current_actor->column,
                   actor->row, actor->column) != 0) {
        copy_apply_text(apply_message_buffer, apply_observer_prefix);
        append_apply_text(apply_message_buffer,
                          describe_apply_actor(actor));
        append_apply_text(apply_message_buffer, apply_observer_suffix);
        append_apply_text(apply_message_buffer,
                          apply_definitions[definition].message);
        display_apply_message(apply_message_buffer);
    }
    return 0;
}
