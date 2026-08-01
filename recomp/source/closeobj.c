/* Close-object action and special effect-chain construction recovered from MAJIK.EXE. */

struct close_actor {
    char unused_00[0x24];
    int accumulated_action;
};

struct close_record {
    struct close_record far *next;
    struct close_record far *previous;
    unsigned int kind;
    char unused_0a[2];
    unsigned int enabled;
    char unused_0e[4];
    int amount;
};

struct close_object {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
    unsigned char effect_index;
    char unused_10[2];
    unsigned char variant;
    unsigned char group;
    struct close_record far *records;
};

struct close_variant {
    char bytes[11];
};

struct close_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct close_display_cell close_display_row[50];

struct close_shared_state {
    char unused_0000[0x13b];
    close_display_row far *display;
    char unused_013f[4];
    struct close_actor far *focus_actor;
};

extern struct close_shared_state close_shared;
extern struct close_variant far * far close_variant_groups[];
extern struct close_variant first_close_variant;
extern struct close_variant second_close_variant;
extern struct close_variant third_close_variant;
extern void select_close_mode(int mode);
extern struct close_record far *find_close_record(
    struct close_record far *record, int kind);
extern void show_close_message(char far *message);
extern void remove_close_record(struct close_object far *owner,
                                struct close_record far *record);
extern struct close_record far *create_close_owner_record(
    struct close_object far *owner, int kind, int first,
    int amount, int type, int class_value);
extern struct close_record far *create_close_record(
    int kind, int first, int amount, int type, int class_value);
extern void insert_close_record_after(struct close_record far *position,
                                      struct close_record far *record);
extern void copy_close_text(char far *buffer, char far *text);
extern void append_close_text(char far *buffer, char far *text);
extern char far *close_object_name(struct close_object far *object);
extern int close_actor_minimum_value(struct close_actor far *actor);
extern char far close_message_buffer[];

static char missing_close_record_message[] = "cd1";
static char close_message_prefix[] = "you close the";

int close_special_object(struct close_actor far *actor,
                         struct close_object far *object)
{
    struct close_record far *record;
    struct close_record far *created;

    select_close_mode(0);
    record = find_close_record(object->records, 0x53);
    if (record == 0) {
        show_close_message(missing_close_record_message);
        goto close_finished;
    }

    remove_close_record(object, record);
    created = create_close_owner_record(object, 0x54, 0, 1, 0, 0);

    if (close_variant_groups[object->group] + object->variant ==
            &first_close_variant ||
        close_variant_groups[object->group] + object->variant ==
            &second_close_variant ||
        close_variant_groups[object->group] + object->variant ==
            &third_close_variant) {
        created->enabled = 1;
        record = create_close_record(0x54, 0, 1, 0x3ed, 0x79);
        insert_close_record_after(created, record);
        record->enabled = 1;
        created = create_close_record(0x45c, 0, 1, 0, 0);
        insert_close_record_after(record, created);
        record = create_close_record(0x91, 0, 0xce, 0x413, 0);
        insert_close_record_after(created, record);
        close_shared.display[object->row][object->column].flags |= 1;
    }

    if (close_shared.focus_actor == actor) {
        copy_close_text(close_message_buffer, close_message_prefix);
        append_close_text(close_message_buffer, close_object_name(object));
        show_close_message(close_message_buffer);
    }

close_finished:
    actor->accumulated_action += close_actor_minimum_value(actor);
    return 0;
}
