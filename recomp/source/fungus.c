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

extern struct fungus_actor far * far fungus_current_actor;
extern int fungus_random(int upper);
extern void fungus_message(char far *message);
extern void destroy_fungus_actor(struct fungus_actor far *actor);
extern void mark_fungus_cell(unsigned char glyph, int row, int column);
extern void far *find_fungus_record(void far *records, int kind);
extern void apply_fungus_record(struct fungus_actor far *actor,
                               void far *record);
extern void far *create_fungus_record(struct fungus_actor far *actor,
                                     int kind, int value, int amount,
                                     int effect, int subtype);

char fungus_dead_player[1] = {0};
char fungus_dead_owner[1] = {0};
char fungus_low_player[1] = {0};
char fungus_low_owner[1] = {0};
char fungus_growing_player[1] = {0};
char fungus_growing_owner[1] = {0};
char fungus_spreading_player[1] = {0};
char fungus_spreading_owner[1] = {0};
char fungus_high_player[1] = {0};
char fungus_high_owner[1] = {0};
char fungus_final_player[1] = {0};
char fungus_final_owner[1] = {0};

int run_yellow_fungus_turn(struct fungus_actor far *actor,
                           struct fungus_source far *source)
{
    void far *record;

    if (source != 0 && source->amount > 0) {
        if (fungus_random(20) >= 9)
            return 0;
        --source->amount;
    }

    if (source->amount < 10) {
        actor->stats->remaining = actor->stats->remaining - 1;
        if (actor->stats->remaining < 0) {
            if (fungus_current_actor == actor) {
                fungus_message(fungus_dead_player);
            } else if (actor->owner != 0 &&
                       actor->owner == fungus_current_actor) {
                fungus_message(fungus_dead_owner);
            }
            destroy_fungus_actor(actor);
            return 1;
        }

        if (fungus_current_actor == actor) {
            fungus_message(fungus_low_player);
            return 0;
        }
        if (actor->owner == 0 || actor->owner != fungus_current_actor)
            return 0;
        fungus_message(fungus_low_owner);
        mark_fungus_cell(0x2b, actor->row, actor->column);
        if (fungus_random(20) >= 2)
            return 0;
        record = find_fungus_record(actor->records, 0x58);
        apply_fungus_record(actor, record);
    } else if (source->amount < 40) {
        if (fungus_random(20) < 11)
            return 0;
        if (fungus_current_actor == actor) {
            fungus_message(fungus_growing_player);
        } else if (actor->owner != 0 &&
                   actor->owner == fungus_current_actor) {
            fungus_message(fungus_growing_owner);
            mark_fungus_cell(actor->glyph, actor->row, actor->column);
        }

        if (fungus_random(20) < 16)
            return 0;
        if (fungus_current_actor == actor) {
            fungus_message(fungus_spreading_player);
        }
        if (actor->owner != 0 &&
            actor->owner == fungus_current_actor) {
            fungus_message(fungus_spreading_owner);
            mark_fungus_cell(actor->glyph, actor->row, actor->column);
        }

        if ((record = find_fungus_record(actor->records, 0x81)) == 0)
            record = create_fungus_record(actor, 0x81, 0, 1,
                                          0x3fe, 0x86);
        record = create_fungus_record(actor, 0x81, 0, -1,
                                      0x406, 0);
    } else if (source->amount < 60) {
        if (fungus_random(20) >= 17) {
            if (fungus_current_actor == actor) {
                fungus_message(fungus_high_player);
            } else if (actor->owner != 0 &&
                       actor->owner == fungus_current_actor) {
                fungus_message(fungus_high_owner);
                mark_fungus_cell(actor->glyph, actor->row,
                                 actor->column);
            }
        }
    } else if (source->amount < 100 && fungus_random(20) >= 17) {
        if (fungus_current_actor == actor) {
            fungus_message(fungus_final_player);
        } else if (actor->owner != 0 &&
                   actor->owner == fungus_current_actor) {
            fungus_message(fungus_final_owner);
            mark_fungus_cell(actor->glyph, actor->row, actor->column);
        }
    }
    return 0;
}
