#include "gstate.h"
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

extern unsigned char nd003a;
extern char far shared_message_buffer[];
#define fountain_current_actor \
    (*(struct fountain_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define fountain_map \
    (*(struct fountain_map_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + 315U))
#define fountain_definitions \
    ((struct fountain_definition far * far *) \
         (&nd003a + 16765U))
#define fountain_required_definition \
    (*(struct fountain_definition far *)(&nd003a + 16226U))
#define fountain_message_buffer shared_message_buffer

extern int play_sound_effect(int effect);
extern void far *find_record_by_key_8(void far *records, int kind);
extern int write_message_line(char far *message);
extern int visit_action_nodes(void far *records, int kind, void far *owner);
extern int total_actor_effect(void far *actor, int kind, int value);
extern int random_below(int upper);
extern int detach_and_free_object_run(void far *owner, void far *record);
extern void far *create_at_head_20(void far *owner, int value_4, int value_8, int value_9, int value_7, int value_5);
extern int strcpy(char far *destination, char far *source);
extern char far *format_item_display_name(void far *item);
extern int strcat(char far *destination, char far *source);
extern int actor_minimum_value(void far *actor);

#ifdef QMAJIK_NATIVE_DATA_C172
#define fountain_missing_record ((char near *)&nd006 + 699)
#define fountain_duplicate_record ((char near *)&nd006 + 703)
#define fountain_unexpected_record ((char near *)&nd006 + 717)
#define fountain_state_zero ((char near *)&nd006 + 730)
#define fountain_state_four ((char near *)&nd006 + 794)
#define fountain_success ((char near *)&nd006 + 759)
#define fountain_failure ((char near *)&nd006 + 774)
#define fountain_wrong_actor ((char near *)&nd006 + 828)
#define fountain_player_message ((char near *)&nd006 + 864)
#else
char fountain_missing_record[] = "od1";
char fountain_duplicate_record[] = "operate what?";
char fountain_unexpected_record[] = "it is locked";
char fountain_state_zero[] = "you use the key in your hand";
char fountain_state_four[] = "you use the picklock in your hand";
char fountain_success[] = "you unlock it!";
char fountain_failure[] = "it will not unlock!";
char fountain_wrong_actor[] = "not being a Thief, you have no luck";
char fountain_player_message[1] = {0};
#endif

int use_sparkling_fountain(struct fountain_actor far *actor,
                           struct fountain_object far *object)
{
    void far *record;
    void far *other;
    struct fountain_part far *part;

    play_sound_effect(0);
    record = find_record_by_key_8(object->records, 0x54);
    if (record == 0) {
        write_message_line(fountain_missing_record);
        goto finish;
    }

    other = find_record_by_key_8(object->records, 0x55);
    if (other != 0) {
        write_message_line(fountain_duplicate_record);
        goto finish;
    }

    visit_action_nodes(object->records, 0x45f, actor);
    if ((actor->flags & 0x80) != 0)
        return 1;

    other = find_record_by_key_8(object->records, 0x57);
    if (other != 0) {
        write_message_line(fountain_unexpected_record);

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
            write_message_line(fountain_state_zero);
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

        write_message_line(fountain_state_four);
special:
        if (actor->kind == 0x0b || actor->kind == 0x0d ||
            actor->kind == 0x13 || actor->kind == 5) {
calculate:
            if (total_actor_effect(
                    actor, 0x41e, actor->stats->resistance) +
                    part->value > random_below(100)) {
                play_sound_effect(9);
                write_message_line(fountain_success);
                detach_and_free_object_run(object, other);
                goto apply;
            }
            play_sound_effect(1);
            write_message_line(fountain_failure);
        } else {
            write_message_line(fountain_wrong_actor);
        }
        goto finish;
    }

apply:
    if (fountain_current_actor == actor) {
        strcpy(fountain_message_buffer,
                           fountain_player_message);
        strcat(fountain_message_buffer,
                             format_item_display_name(object));
        write_message_line(fountain_message_buffer);
    }
    detach_and_free_object_run(object, record);
    record = create_at_head_20(object, 0x53, 0, 1, 0, 0);
    other = find_record_by_key_8(object->records, 0x91);
    if (other != 0)
        detach_and_free_object_run(object, other);
    fountain_map[object->row].cells[object->column].flags |= 1;

finish:
    actor->accumulated += actor_minimum_value(actor);
    return 1;
}

#undef fountain_message_buffer
#undef fountain_required_definition
#undef fountain_definitions
#undef fountain_map
#undef fountain_current_actor
