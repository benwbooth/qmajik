#include "gstate.h"
/* Actor-impact damage and displacement recovered from MAJIK.EXE. */

struct impact_stats {
    char unused_00[0x10];
    int health;
};

struct impact_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[8];
    struct impact_stats far *stats;
    char unused_18[0x0c];
    int accumulated;
    char unused_26[4];
    unsigned char level;
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct impact_source {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int amount;
};

struct impact_record {
    char unused_00[0x0c];
    unsigned int flags;
};

#define current_actor \
    (*(struct impact_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int calculate_impact_mitigation(struct impact_actor far *actor,
                                       int kind);
#endif
extern int strcpy();
extern int strcat();
extern int play_sound_effect();
extern int write_message_line();
extern char far * describe_related_owner();
extern int random_below();
extern long find_visible_actor();
extern void far * destroy_actor();
extern void far * create_at_head_8();
extern int offset_position();
extern void far * create_word_record();
extern int insert_node_after();
extern int move_actor_along_line();
extern int select_record_mode();
extern char far shared_message_buffer[];
#define impact_message_buffer shared_message_buffer

extern char impact_suffix_one[];
extern char impact_suffix_two[];
extern char impact_suffix_three[];
extern char impact_suffix_four[];
extern char impact_suffix_five[];

#ifndef QMAJIK_IMPACT_TABLE_DEFINED
char far *impact_suffixes[5] = {
    impact_suffix_one,
    impact_suffix_two,
    impact_suffix_three,
    impact_suffix_four,
    impact_suffix_five
};
#endif

char impact_suffix_one[] = "ears";
char impact_suffix_two[] = "eyes";
char impact_suffix_three[] = "nose";
char impact_suffix_four[] = "mouth";
char impact_suffix_five[] = "orifices";
#ifndef impact_subject_prefix
char impact_subject_prefix[] = "the ";
#endif
char impact_initial_message[] = "blood spurts from ";
char impact_player_message[] = "KA-BLAM!!";
char impact_player_suffix[] = "your ";
char impact_subject_suffix[] = "'s ";
char impact_unseen_message[] = "you are splashed with blood and gore!";
char impact_moved_message[] = "you are thrown across the room!";
char impact_stationary_message[] = "you are slammed against the ceiling!";

int apply_actor_impact(struct impact_actor far *actor,
                       struct impact_source far *source)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    int scaled_amount;
    struct impact_record far *status_record;
    struct impact_record far *secondary_record;
    int direction;
    int mitigation;
    register int displacement;
    register int damage;

    if ((actor->flags & 0x80) != 0)
        return 1;
    if (source->kind == 0x80)
        return 1;

    damage = source->amount;
    mitigation = calculate_impact_mitigation(actor, 0x1d);
    if (actor != current_actor)
        mitigation = mitigation * 3;
    mitigation = mitigation > 90 ? 90 : mitigation;
    damage -= damage * mitigation / 100;
    damage = damage < 0 ? 0 : damage;
    actor->stats->health -= damage;

    strcpy(impact_message_buffer, impact_initial_message);
    if (actor == current_actor) {
        play_sound_effect(14);
        write_message_line(impact_player_message);
        strcat(impact_message_buffer, impact_player_suffix);
    } else {
        strcat(impact_message_buffer, impact_subject_prefix);
        strcat(impact_message_buffer,
                           describe_related_owner(actor));
        strcat(impact_message_buffer, impact_subject_suffix);
    }

    if (random_below(50) < 26 && damage >= 13) {
        strcat(impact_message_buffer,
                           impact_suffixes[random_below(5) - 1]);
        if (find_visible_actor(current_actor->row,
                                     current_actor->column,
                                     actor->row, actor->column) != 0)
            write_message_line(impact_message_buffer);
        else
            write_message_line(impact_unseen_message);
    }

    if (actor->stats->health < 0) {
        destroy_actor(actor);
        return 1;
    }

    scaled_amount = source->amount / 7;
    if (actor->level < 20)
        displacement = scaled_amount * 20 + 20;
    else if (actor->level < 50)
        displacement = scaled_amount * 20;
    else if (actor->level < 100)
        displacement = scaled_amount * 20 - 20;
    else if (actor->level < 175)
        displacement = scaled_amount * 20 - 40;
    else if (actor->level < 250)
        displacement = scaled_amount * 20 - 60;
    else
        displacement = 0;

    if (displacement <= 0)
        return 0;

    status_record = create_at_head_8(actor, 0x0b, 0,
                                         displacement, 0, 0);
    status_record->flags |= 1;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    do {
        direction = random_below(9);
    } while (direction == 5);

    offset_position(actor->row, actor->column,
                              row_pointer, column_pointer,
                              displacement / 10, direction);
    secondary_record = create_word_record(
        0x3f, 0, (destination_row << 8) | destination_column, 0, 0);
    insert_node_after(status_record, secondary_record);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, status_record);

    if (actor == current_actor) {
        if ((actor->flags & 4) != 0)
            select_record_mode(actor, 1);
        if (actor->row != destination_row &&
            actor->column != destination_column)
            write_message_line(impact_moved_message);
        else
            write_message_line(impact_stationary_message);
    }
    return 0;
}
