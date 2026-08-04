/* J jump keyboard action recovered from MAJIK.EXE. */

/* Stats block at creature+0x14 (catalog 4). */
struct action_j_stats {
    unsigned char stat_copy[6]; /* +0x00: working copies of the six stats */
    unsigned char strength;     /* +0x06: sets the jumping power (tag 0x406) */
    unsigned char dexterity;    /* +0x07: steadies the jump (tag 0x41e) */
};

/* Creature record (catalog 3). */
struct action_j_actor {
    struct action_j_actor far *next;        /* +0x00 */
    struct action_j_actor far *previous;    /* +0x04 */
    void far *effects;                      /* +0x08: its effect chain */
    unsigned int flags;                     /* +0x0c */
    unsigned int tag;                       /* +0x0e */
    void far *quarry;                       /* +0x10 */
    struct action_j_stats far *stats;       /* +0x14 */
    void far *pack;                         /* +0x18: pack chain */
    void far *hands;                        /* +0x1c: equipment-slot pointers */
    void far *pending_cast;                 /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                       /* +0x24: banked turn credit */
    unsigned char variant;                  /* +0x26 */
    unsigned char kind_index;               /* +0x27 */
    unsigned char level;                    /* +0x28 */
    unsigned char armour;                   /* +0x29 */
    unsigned char shield;                   /* +0x2a */
    unsigned char row;                      /* +0x2b */
    unsigned char column;                   /* +0x2c */
    unsigned char state_flags;              /* +0x2d */
    unsigned char glyph;                    /* +0x2e */
    unsigned char temperament;              /* +0x2f */
    unsigned char modes;                    /* +0x30: 0x10 flying, 0x20 levitated */
};

/* Record header view of the jump's travel records. */
struct action_j_record {
    struct action_j_record far *next;
    struct action_j_record far *previous;
    int kind;                   /* +0x08: 0x0b carries the distance, 0x3f the target */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c: bit 0 groups the pair */
};

extern int write_message_line(char far *message);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
#endif
extern int random_below(int upper);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int choose_actor_direction(struct action_j_actor far *actor);
#endif
extern int play_sound_effect(int effect);
extern struct action_j_record far *create_at_head_8(
    struct action_j_actor far *actor, int kind, int strength,
    int magnitude, int tag, int handler);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int total_actor_effect(void far *actor, int kind, int value);
#endif
extern int total_actor_inventory_value(struct action_j_actor far *actor);
extern int offset_position(int row, int column,
                           int far *destination_row,
                           int far *destination_column,
                           int distance, int direction);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *create_word_record(int kind, int strength, int magnitude, int tag, int handler);
#endif
extern int insert_node_after(void far *position, void far *record);
extern int move_actor_along_line(struct action_j_actor far *actor,
                                 struct action_j_record far *record);
extern int refresh_actor_view_edges(void far *actor);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int actor_minimum_value(void far *actor);
#endif

#ifdef QMAJIK_NATIVE_DATA_C172
#define jump_flying ((char near *)&nd006 + 2029)
#define jump_levitated ((char near *)&nd006 + 2059)
#define jump_whoosh ((char near *)&nd006 + 2087)
#define jump_tired ((char near *)&nd006 + 2097)
#define jump_heavy ((char near *)&nd006 + 2124)
#define jump_short ((char near *)&nd006 + 2143)
#define jump_far ((char near *)&nd006 + 2167)
#else
static char jump_flying[] = "you are flying and can't jump";
static char jump_levitated[] = "can't jump while levitated!";
static char jump_whoosh[] = "Whoosh!!!";
static char jump_tired[] = "you are tired, better wait";
static char jump_heavy[] = "too heavy to jump!";
static char jump_short[] = "you don't jump very far";
static char jump_far[] = "you leap some distance!";
#endif

/* The 'j' command: jump. A confused actor (kind 0x89 effect) jumps a
   random way. Power is a third of the strength total (tag 0x406),
   docked one or two when a doubled dexterity check (tag 0x41e) fails;
   carried weight then bands the distance (power*20 plus 20 down to
   minus 60, in fifths of a square) and may ground the jump entirely.
   A 3-in-20 roll first strains the jumper (a kind-0x97, tag-0x406,
   magnitude -1 drain). The flight itself is a kind-0x0b record of the
   distance grouped with a kind-0x3f record of the packed row:column
   target, walked by move_actor_along_line. */
int action_j(struct action_j_actor far *actor)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    struct action_j_record far *record;
    struct action_j_record far *secondary;
    int direction;
    int burden;
    register int displacement;
    register int power;      /* strength-derived jumping power */

    if ((actor->modes & 0x10) != 0) {
        write_message_line(jump_flying);
    } else if ((actor->modes & 0x20) != 0) {
        write_message_line(jump_levitated);
    } else {
        if (find_record_by_key_8(actor->effects, 0x89) != 0) {
            do {
                direction = random_below(9);
            } while (direction == 5);
        } else {
            direction = choose_actor_direction(actor);
        }

        if (direction != 0) {
            play_sound_effect(6);
            if (random_below(20) < 11)
                write_message_line(jump_whoosh);
            if (random_below(20) < 3) {
                create_at_head_8(actor, 0x97, 0, -1, 0x406, 0);
                write_message_line(jump_tired);
            }

            power = total_actor_effect(
                             actor, 0x406,
                             actor->stats->strength) / 3;
            if (random_below(100) >
                total_actor_effect(actor, 0x41e,
                                   actor->stats->dexterity) * 2) {
                if (random_below(100) < 51)
                    --power;
                else
                    power -= 2;
            }

            burden = total_actor_inventory_value(actor);
            if (burden < 20)
                displacement = power * 20 + 20;
            else if (burden < 50)
                displacement = power * 20;
            else if (burden < 100)
                displacement = power * 20 - 20;
            else if (burden < 175)
                displacement = power * 20 - 40;
            else if (burden < 250)
                displacement = power * 20 - 60;
            else
                displacement = 0;

            if (displacement > 0)
                goto jump_ready;
            write_message_line(jump_heavy);
        }
    }
failed:
    return 0;

jump_ready:
    record = create_at_head_8(actor, 0x0b, 0, displacement, 0, 0);
    record->flags |= 1;
    row_pointer = &destination_row;
    column_pointer = &destination_column;
    offset_position(actor->row, actor->column,
                    row_pointer, column_pointer,
                    displacement / 40, direction);
    secondary = create_word_record(
        0x3f, 0, (destination_row << 8) | destination_column, 0, 0);
    insert_node_after(record, secondary);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, record);
    refresh_actor_view_edges(actor);
    if (actor->row == destination_row &&
        actor->column == destination_column)
        write_message_line(jump_short);
    else
        write_message_line(jump_far);
    actor->stored_moves += actor_minimum_value(actor);
    return 1;
}
