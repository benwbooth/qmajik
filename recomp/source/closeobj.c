#include "gstate.h"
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

extern unsigned char nd003a;
extern char far shared_message_buffer[];
#define close_display \
    (*(close_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 315U))
#define close_focus_actor \
    (*(struct close_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define close_variant_groups \
    ((struct close_variant far * far *)(&nd003a + 16765U))
#define first_close_variant \
    (*(struct close_variant far *)(&nd003a + 16633U))
#define second_close_variant \
    (*(struct close_variant far *)(&nd003a + 16644U))
#define third_close_variant \
    (*(struct close_variant far *)(&nd003a + 16622U))
#define close_message_buffer shared_message_buffer
extern int play_sound_effect(int effect);
extern void far *find_record_by_key_8(void far *records, int kind);
extern int write_message_line(char far *message);
extern int detach_and_free_object_run(void far *owner, void far *record);
extern void far *create_at_head_20(void far *owner, int value_4, int value_8, int value_9, int value_7, int value_5);
extern void far *create_word_record(int first, int second, int third, int fourth, int fifth);
extern int insert_node_after(void far *position, void far *record);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *format_item_display_name(void far *item);
extern int actor_minimum_value(void far *actor);
#ifdef QMAJIK_NATIVE_DATA_C172
#define missing_close_record_message ((char near *)&nd006 + 877)
#define close_message_prefix ((char near *)&nd006 + 881)
#else
static char missing_close_record_message[] = "cd1";
static char close_message_prefix[] = "you close the";
#endif

int close_special_object(struct close_actor far *actor,
                         struct close_object far *object)
{
    struct close_record far *record;
    struct close_record far *created;

    play_sound_effect(0);
    record = find_record_by_key_8(object->records, 0x53);
    if (record == 0) {
        write_message_line(missing_close_record_message);
        goto close_finished;
    }

    detach_and_free_object_run(object, record);
    created = create_at_head_20(object, 0x54, 0, 1, 0, 0);

    if (close_variant_groups[object->group] + object->variant ==
            &first_close_variant ||
        close_variant_groups[object->group] + object->variant ==
            &second_close_variant ||
        close_variant_groups[object->group] + object->variant ==
            &third_close_variant) {
        created->enabled = 1;
        record = create_word_record(0x54, 0, 1, 0x3ed, 0x79);
        insert_node_after(created, record);
        record->enabled = 1;
        created = create_word_record(0x45c, 0, 1, 0, 0);
        insert_node_after(record, created);
        record = create_word_record(0x91, 0, 0xce, 0x413, 0);
        insert_node_after(created, record);
        close_display[object->row][object->column].flags |= 1;
    }

    if (close_focus_actor == actor) {
        strcpy(close_message_buffer, close_message_prefix);
        strcat(close_message_buffer, format_item_display_name(object));
        write_message_line(close_message_buffer);
    }

close_finished:
    actor->accumulated_action += actor_minimum_value(actor);
    return 0;
}

#undef close_message_buffer
#undef third_close_variant
#undef second_close_variant
#undef first_close_variant
#undef close_variant_groups
#undef close_focus_actor
#undef close_display
