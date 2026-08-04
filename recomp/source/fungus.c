#include "gstate.h"
/* Yellow-fungus status progression recovered from MAJIK.EXE. */

struct fungus_stats {
    char unused_00[0x10];
    int remaining;
};

struct fungus_actor {
    char unused_00[8];
    void far *records;
    void far *owner;
    char unused_10[4];
    struct fungus_stats far *stats;
    char unused_18[0x13];
    unsigned char row;
    unsigned char column;
    unsigned char unused_2d;
    unsigned char glyph;
};

struct fungus_source {
    char unused_00[0x12];
    int amount;
};

#define fungus_current_actor \
    (*(struct fungus_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
extern int random_below(int upper);
extern int write_message_line(char far *message);
extern int destroy_actor();
extern void blink_map_position(unsigned char glyph, int row, int column);
extern void far *find_record_by_key_8();
extern void release_bound_actor(struct fungus_actor far *actor,
                                void far *record);
extern void far *create_at_head_8();

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define fungus_dead_player ((char near *)&nd007 + 445)
#define fungus_dead_owner ((char near *)&nd007 + 465)
#define fungus_low_player ((char near *)&nd007 + 500)
#define fungus_low_owner ((char near *)&nd007 + 526)
#define fungus_growing_player ((char near *)&nd007 + 565)
#define fungus_growing_owner ((char near *)&nd007 + 582)
#define fungus_spreading_player ((char near *)&nd007 + 612)
#define fungus_spreading_owner ((char near *)&nd007 + 637)
#define fungus_high_player ((char near *)&nd007 + 675)
#define fungus_high_owner ((char near *)&nd007 + 695)
#define fungus_final_player ((char near *)&nd007 + 728)
#define fungus_final_owner ((char near *)&nd007 + 743)
#else
char fungus_dead_player[] = "you starve to death";
char fungus_dead_owner[] = "your tame monster starves to death";
char fungus_low_player[] = "you are starving to death";
char fungus_low_owner[] = "your tame monster is starving to death";
char fungus_growing_player[] = "you are famished";
char fungus_growing_owner[] = "your tame monster is famished";
char fungus_spreading_player[] = "you are weak from hunger";
char fungus_spreading_owner[] = "your tame monster is weak from hunger";
char fungus_high_player[] = "you are very hungry";
char fungus_high_owner[] = "your tame monster is very hungry";
char fungus_final_player[] = "you are hungry";
char fungus_final_owner[] = "your tame monster is hungry";
#endif

int run_yellow_fungus_turn(struct fungus_actor far *actor,
                           struct fungus_source far *source)
{
    void far *record;

    if (source != 0 && source->amount > 0) {
        if (random_below(20) >= 9)
            return 0;
        --source->amount;
    }

    if (source->amount < 10) {
        actor->stats->remaining = actor->stats->remaining - 1;
        if (actor->stats->remaining < 0) {
            if (fungus_current_actor == actor) {
                write_message_line(fungus_dead_player);
            } else if (actor->owner != 0 &&
                       actor->owner == fungus_current_actor) {
                write_message_line(fungus_dead_owner);
            }
            destroy_actor(actor);
            return 1;
        }

        if (fungus_current_actor == actor) {
            write_message_line(fungus_low_player);
            return 0;
        }
        if (actor->owner == 0 || actor->owner != fungus_current_actor)
            return 0;
        write_message_line(fungus_low_owner);
        blink_map_position(0x2b, actor->row, actor->column);
        if (random_below(20) >= 2)
            return 0;
        record = find_record_by_key_8(actor->records, 0x58);
        release_bound_actor(actor, record);
    } else if (source->amount < 40) {
        if (random_below(20) < 11)
            return 0;
        if (fungus_current_actor == actor) {
            write_message_line(fungus_growing_player);
        } else if (actor->owner != 0 &&
                   actor->owner == fungus_current_actor) {
            write_message_line(fungus_growing_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }

        if (random_below(20) < 16)
            return 0;
        if (fungus_current_actor == actor) {
            write_message_line(fungus_spreading_player);
        }
        if (actor->owner != 0 &&
            actor->owner == fungus_current_actor) {
            write_message_line(fungus_spreading_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }

        if ((record = find_record_by_key_8(actor->records, 0x81)) == 0)
            record = create_at_head_8(actor, 0x81, 0, 1,
                                      0x3fe, 0x86);
        record = create_at_head_8(actor, 0x81, 0, -1,
                                  0x406, 0);
    } else if (source->amount < 60) {
        if (random_below(20) >= 17) {
            if (fungus_current_actor == actor) {
                write_message_line(fungus_high_player);
            } else if (actor->owner != 0 &&
                       actor->owner == fungus_current_actor) {
                write_message_line(fungus_high_owner);
                blink_map_position(actor->glyph, actor->row,
                                   actor->column);
            }
        }
    } else if (source->amount < 100 && random_below(20) >= 17) {
        if (fungus_current_actor == actor) {
            write_message_line(fungus_final_player);
        } else if (actor->owner != 0 &&
                   actor->owner == fungus_current_actor) {
            write_message_line(fungus_final_owner);
            blink_map_position(actor->glyph, actor->row, actor->column);
        }
    }
    return 0;
}
