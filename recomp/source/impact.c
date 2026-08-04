#include "gstate.h"
/* Explosive impact damage and shield-scaled throw recovered from MAJIK.EXE. */

/*
 * Partial view of the 28-byte creature stats block; only the current hit
 * points at +0x10 are touched here.
 */
struct impact_stats {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[6];         /* +0x06: the six base stats */
    unsigned char to_hit;               /* +0x0c: seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d: eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
};

/* Partial creature-record view (49 bytes; recomp/NAMING.md). */
struct impact_actor {
    struct impact_actor far *next;      /* +0x00 */
    struct impact_actor far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c: header flags word */
    unsigned int tag;                   /* +0x0e: second identifier */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct impact_stats far *stats;     /* +0x14: the stats block above */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a: the throw bands below shrink as it rises */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x80 = no longer there, bit 4 = mid-spellcast */
};

/* Partial pool-record view of the blast effect; +0x12 is its force. */
struct impact_source {
    struct impact_source far *next;     /* +0x00 */
    struct impact_source far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    int flags;                          /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: the blast's force */
};

/* Partial pool-record view of the flight effect raised below. */
struct impact_record {
    struct impact_record far *next;     /* +0x00 */
    struct impact_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c: bit 1 set as it is attached */
};

/* The hero far pointer at game-state +0x143 (flat 0x406B3). */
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

/* A blast ("KA-BLAM!!") strikes a creature: the force, less the victim's
   kind-0x1d effect total (count_effect_amount in this unit; tripled for
   anything that is not the hero, capped at 90%), comes off the hit points
   -- big hits spurt blood from a random orifice.  A survivor may then be
   thrown in a random direction (numpad die, 5 = stay): the distance falls
   off in bands of the shield byte, and travel runs as a kind-0x0b flight
   effect with a kind-0x3f destination child.  A thrown hero has any
   spellcast dropped back to mode 1 and hears how far he went.  Answers 1
   when the victim was already gone or dies. */
int apply_actor_impact(struct impact_actor far *actor,
                       struct impact_source far *source)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    int scaled_amount;
    struct impact_record far *flight_effect;
    struct impact_record far *destination;
    int direction;
    int mitigation;
    register int displacement;
    register int damage;

    if ((actor->state_flags & 0x80) != 0)
        return 1;
    if (source->flags == 0x80)
        return 1;

    damage = source->magnitude;
    /* kind 0x1d: the effect total mitigating grips and blasts */
    mitigation = calculate_impact_mitigation(actor, 0x1d);
    if (actor != current_actor)
        mitigation = mitigation * 3;
    mitigation = mitigation > 90 ? 90 : mitigation;
    damage -= damage * mitigation / 100;
    damage = damage < 0 ? 0 : damage;
    actor->stats->hit_points -= damage;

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

    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }

    scaled_amount = source->magnitude / 7;
    if (actor->shield < 20)
        displacement = scaled_amount * 20 + 20;
    else if (actor->shield < 50)
        displacement = scaled_amount * 20;
    else if (actor->shield < 100)
        displacement = scaled_amount * 20 - 20;
    else if (actor->shield < 175)
        displacement = scaled_amount * 20 - 40;
    else if (actor->shield < 250)
        displacement = scaled_amount * 20 - 60;
    else
        displacement = 0;

    if (displacement <= 0)
        return 0;

    /* kind 0x0b: the in-flight effect; its magnitude is the momentum */
    flight_effect = create_at_head_8(actor, 0x0b, 0,
                                         displacement, 0, 0);
    flight_effect->flags |= 1;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    do {
        direction = random_below(9);
    } while (direction == 5);

    offset_position(actor->row, actor->column,
                              row_pointer, column_pointer,
                              displacement / 10, direction);
    /* kind 0x3f: flight destination, row<<8|column packed in the magnitude */
    destination = create_word_record(
        0x3f, 0, (destination_row << 8) | destination_column, 0, 0);
    insert_node_after(flight_effect, destination);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, flight_effect);

    if (actor == current_actor) {
        if ((actor->state_flags & 4) != 0)
            select_record_mode(actor, 1);
        if (actor->row != destination_row &&
            actor->column != destination_column)
            write_message_line(impact_moved_message);
        else
            write_message_line(impact_stationary_message);
    }
    return 0;
}
