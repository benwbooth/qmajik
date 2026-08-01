/* Monster taming and standoff scheduling recovered from MAJIK.EXE. */

struct tame_record {
    char unused_00[0x0c];
    unsigned int flags;
};

struct tame_actor {
    char unused_00[0x0c];
    struct tame_actor far *owner;
    struct tame_actor far *target;
    char unused_14[0x14];
    unsigned char rank;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
    char unused_2d[3];
    unsigned char status_flags;
};

struct tame_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct tame_display_cell tame_display_row[50];

struct tame_shared_state {
    char unused_0000[0x135];
    struct tame_actor far *tamer;
    char unused_0139[2];
    tame_display_row far *display;
    char unused_013f[4];
    struct tame_actor far *focus_actor;
};

extern struct tame_shared_state tame_shared;
extern char far tame_message_buffer[];
extern void display_tame_message(char far *message);
extern void prepare_tame_input(char far *buffer);
extern int read_tame_number(char far *buffer);
extern struct tame_record far *create_owned_tame_record(
    struct tame_actor far *actor, int kind, int zero, int value,
    int linked_kind, int final_value);
extern struct tame_record far *create_tame_record(
    int kind, int zero, int value, int linked_kind, int final_value);
extern void link_tame_records(struct tame_record far *first,
                              struct tame_record far *second);
extern void schedule_tame_record(int zero,
                                 struct tame_actor far *actor,
                                 int first_zero, int second_zero,
                                 struct tame_record far *record,
                                 int delay, int event_kind,
                                 int final_zero);
extern void interrupt_tamed_actor(struct tame_actor far *actor, int mode);

static char no_monster_message[] = "no monster";
static char tame_self_message[] = "you can't tame yourself";
static char already_tamed_message[] = "monster already tamed";
static char tame_no_effect_message[] = "it seems to have no effect!";
static char tamed_message[] = "it is tamed";
static char standoff_prompt[] =
    "enter standoff distance  <= 10 steps ";

int tame_monster(struct tame_actor far *monster)
{
    struct tame_record far *first;
    struct tame_record far *second;
    register int distance;

    if (monster == 0) {
        display_tame_message(no_monster_message);
        return 0;
    }
    if (tame_shared.tamer == monster) {
        display_tame_message(tame_self_message);
        return 1;
    }
    if (monster->owner != 0) {
        display_tame_message(already_tamed_message);
        return 1;
    }
    if ((monster->status_flags & 2) != 0) {
        display_tame_message(tame_no_effect_message);
        return 1;
    }

    monster->owner = tame_shared.tamer;
    monster->target = 0;
    if (tame_shared.tamer == tame_shared.focus_actor)
        display_tame_message(tamed_message);
    display_tame_message(standoff_prompt);
    prepare_tame_input(tame_message_buffer);
    distance = read_tame_number(tame_message_buffer);
    distance = distance <= 0 ? 1 : distance;
    distance = distance > 10 ? 10 : distance;

    first = create_owned_tame_record(
        monster, 0x58, 0, distance, 0x414, 0x94);
    second = create_tame_record(0x59, 0, 400, 0x3fe, 0x76);
    link_tame_records(first, second);

    distance = tame_shared.tamer->rank - monster->rank;
    distance = distance >= 0 ? distance * 1000 + 30 : distance * -30;
    schedule_tame_record(0, monster, 0, 0, first,
                         distance + 1, 0x93, 0);
    monster->target = 0;
    interrupt_tamed_actor(monster, 1);
    tame_shared.display[monster->row][monster->column].flags |= 1;
    return 1;
}
