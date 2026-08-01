/* Sparkling-fountain interaction recovered from MAJIK.EXE. */

struct fountain_definition {
    char bytes[11];
};

struct fountain_part {
    struct fountain_part far *next;
    struct fountain_part far *alternate;
    int value;
    char unused_0a[5];
    unsigned char state;
    char unused_10[2];
    unsigned char subtype;
    unsigned char category;
};

struct fountain_stats {
    char unused_00[7];
    unsigned char resistance;
};

struct fountain_actor {
    char unused_00[0x14];
    struct fountain_stats far *stats;
    char unused_18[4];
    struct fountain_part far *body;
    char unused_20[4];
    int accumulated;
    unsigned char kind;
    char unused_27[6];
    unsigned char flags;
};

struct fountain_object {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
    char unused_0f[5];
    void far *records;
};

struct fountain_map_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct fountain_map_row {
    struct fountain_map_cell cells[50];
};

extern struct fountain_actor far * far fountain_current_actor;
extern struct fountain_map_row far * far fountain_map;
extern struct fountain_definition far * far fountain_definitions[];
extern struct fountain_definition far fountain_required_definition;
extern char far fountain_message_buffer[];

extern void set_fountain_mode(int mode);
extern void far *find_fountain_record(void far *records, int kind);
extern void fountain_message(char far *message);
extern void attach_fountain_record(void far *records, int kind,
                                   struct fountain_actor far *actor);
extern int calculate_fountain_resistance(struct fountain_actor far *actor,
                                         int kind, int resistance);
extern int fountain_random(int upper);
extern void apply_fountain_record(struct fountain_object far *object,
                                  void far *record);
extern void far *create_fountain_record(struct fountain_object far *object,
                                        int kind, int value, int amount,
                                        int effect, int subtype);
extern void copy_fountain_text(char far *destination, char far *source);
extern char far *describe_fountain_object(struct fountain_object far *object);
extern void append_fountain_text(char far *destination, char far *source);
extern int calculate_fountain_cost(struct fountain_actor far *actor);

char fountain_missing_record[1] = {0};
char fountain_duplicate_record[1] = {0};
char fountain_unexpected_record[1] = {0};
char fountain_state_zero[1] = {0};
char fountain_state_four[1] = {0};
char fountain_success[1] = {0};
char fountain_failure[1] = {0};
char fountain_wrong_actor[1] = {0};
char fountain_player_message[1] = {0};

int use_sparkling_fountain(struct fountain_actor far *actor,
                           struct fountain_object far *object)
{
    void far *record;
    void far *other;
    struct fountain_part far *part;

    set_fountain_mode(0);
    record = find_fountain_record(object->records, 0x54);
    if (record == 0) {
        fountain_message(fountain_missing_record);
        goto finish;
    }

    other = find_fountain_record(object->records, 0x55);
    if (other != 0) {
        fountain_message(fountain_duplicate_record);
        goto finish;
    }

    attach_fountain_record(object->records, 0x45f, actor);
    if ((actor->flags & 0x80) != 0)
        return 1;

    other = find_fountain_record(object->records, 0x57);
    if (other != 0) {
        fountain_message(fountain_unexpected_record);

        part = actor->body->alternate;
        if (part != 0) {
            if (fountain_definitions[part->category] + part->subtype !=
                    &fountain_required_definition ||
                part->state != 0)
                part = 0;
        }
        if (part == 0) {
            part = actor->body->next;
            if (part != 0) {
                if (fountain_definitions[part->category] + part->subtype !=
                        &fountain_required_definition ||
                    part->state != 0)
                    part = 0;
            }
        }
        if (part != 0) {
            fountain_message(fountain_state_zero);
            goto calculate;
        }

        part = actor->body->alternate;
        if (part != 0) {
            if (fountain_definitions[part->category] + part->subtype !=
                    &fountain_required_definition ||
                part->state != 4)
                part = 0;
        }
        if (part == 0) {
            part = actor->body->next;
            if (part != 0) {
                if (fountain_definitions[part->category] + part->subtype !=
                        &fountain_required_definition ||
                    part->state != 4)
                    part = 0;
            }
        }
        if (part == 0)
            goto finish;

        fountain_message(fountain_state_four);
special:
        if (actor->kind == 0x0b || actor->kind == 0x0d ||
            actor->kind == 0x13 || actor->kind == 5) {
calculate:
            if (calculate_fountain_resistance(
                    actor, 0x41e, actor->stats->resistance) +
                    part->value > fountain_random(100)) {
                set_fountain_mode(9);
                fountain_message(fountain_success);
                apply_fountain_record(object, other);
                goto apply;
            }
            set_fountain_mode(1);
            fountain_message(fountain_failure);
        } else {
            fountain_message(fountain_wrong_actor);
        }
        goto finish;
    }

apply:
    if (fountain_current_actor == actor) {
        copy_fountain_text(fountain_message_buffer,
                           fountain_player_message);
        append_fountain_text(fountain_message_buffer,
                             describe_fountain_object(object));
        fountain_message(fountain_message_buffer);
    }
    apply_fountain_record(object, record);
    record = create_fountain_record(object, 0x53, 0, 1, 0, 0);
    other = find_fountain_record(object->records, 0x91);
    if (other != 0)
        apply_fountain_record(object, other);
    fountain_map[object->row].cells[object->column].flags |= 1;

finish:
    actor->accumulated += calculate_fountain_cost(actor);
    return 1;
}
