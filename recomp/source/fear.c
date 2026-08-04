#include "gstate.h"
/* Fear-reduction item update recovered from MAJIK.EXE. */

struct fear_owner {
    char unused_00[8];
    void far *effects;
};

struct fear_record {
    char unused_00[0x12];
    int amount;
};

struct fear_actor {
    char unused_00[8];
    struct fear_record far *effects;
    char unused_0c[0x1c];
    unsigned char courage;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
};

struct fear_shared_state {
    char unused_0000[0x143];
    struct fear_actor far *current_actor;
};

extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();
extern int write_message_line();
#define shared_map_state \
    (*(struct fear_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int count_effect_amount();
extern int random_below();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern void far *create_at_head_8();
extern int create_event_record();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern void start_actor_fleeing();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char no_fear_message[] = "you are not afraid";
static char less_fear_message[] = "you are less afraid";
static char player_subject[] = "you are";
static char other_subject[] = "it is";
static char resisted_running_message[] =
    " really scared, but resist running";
static char more_afraid_message[] = " more afraid";
static char courageous_message[] = "you feel courageous";
static char message_buffer[160];
#endif

int reduce_fear(struct fear_owner far *owner, struct fear_record far *item)
{
    struct fear_record far *record;
    int remaining = item->amount;

    record = find_record_by_key_8(owner->effects, 0x38);
    while (record != 0 && remaining > 0) {
        remaining = remaining - record->amount;
        if (remaining >= 0) {
            remove_actor_effect_chain(owner, record);
            record = find_record_by_key_8(owner->effects, 0x38);
        }
        else
            record->amount -= item->amount;
    }
    if (record == 0)
        write_message_line(no_fear_message);
    else
        write_message_line(less_fear_message);
    return 0;
}

int resist_fear(struct fear_actor far *actor, int modifier)
{
    register int resistance;

    resistance = count_effect_amount(actor, 0x2a);
    resistance += actor->courage;
    if (random_below(100) + modifier < resistance) {
        if (shared_map_state.current_actor != actor &&
            find_visible_actor(shared_map_state.current_actor->row,
                              shared_map_state.current_actor->column,
                              actor->row, actor->column) == 0)
            return 1;

        if (shared_map_state.current_actor == actor)
            strcpy(message_buffer, player_subject);
        else
            strcpy(message_buffer, other_subject);
        strcat(message_buffer, resisted_running_message);
        write_message_line(message_buffer);
        return 1;
    }
    return 0;
}

int apply_fear(struct fear_actor far *actor,
               struct fear_record far *source)
{
    struct fear_record far *fear;
    register int total;

    if (resist_fear(actor, 0) == 0) {
        fear = create_at_head_8(actor, 0x38, 0, source->amount, 0, 0);
        create_event_record(0, actor, 0, 0, fear,
                            source->amount * 3, 0x8e, 0);

        if (shared_map_state.current_actor == actor ||
            find_visible_actor(shared_map_state.current_actor->row,
                              shared_map_state.current_actor->column,
                              actor->row, actor->column) != 0) {
            if (shared_map_state.current_actor == actor)
                strcpy(message_buffer, player_subject);
            else
                strcpy(message_buffer, other_subject);
            strcat(message_buffer, more_afraid_message);
            write_message_line(message_buffer);
        }

        total = count_effect_amount(actor, 0x38);
        if (total > 0x4b) {
            if ((fear = find_record_by_key_8(actor->effects, 0xa9)) == 0)
                start_actor_fleeing(actor, source);
        }
    } else if (shared_map_state.current_actor == actor) {
        write_message_line(courageous_message);
    }
    return 1;
}
