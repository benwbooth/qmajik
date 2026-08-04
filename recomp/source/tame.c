#include "gstate.h"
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

#define tame_shared (*(struct tame_shared_state *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define tame_message_buffer shared_message_buffer
extern void read_text_input(char far *buffer);
extern int atol(char far *buffer);
extern void far *create_at_head_8();
extern void far *create_word_record();
extern int insert_node_after();
extern int create_event_record();

static char no_monster_message[] = "no monster";
static char tame_self_message[] = "you can't tame yourself";
static char already_tamed_message[] = "monster already tamed";
static char tame_no_effect_message[] = "it seems to have no effect!";
static char tamed_message[] = "it is tamed";
static char standoff_prompt[] =
    "enter standoff distance  <= 10 steps ";

int tame_monster(monster)
struct tame_actor far *monster;
{
    struct tame_record far *first;
    struct tame_record far *second;
    register int distance;

    if (monster == 0) {
        write_message_line(no_monster_message);
        return 0;
    }
    if (tame_shared.tamer == monster) {
        write_message_line(tame_self_message);
        return 1;
    }
    if (monster->owner != 0) {
        write_message_line(already_tamed_message);
        return 1;
    }
    if ((monster->status_flags & 2) != 0) {
        write_message_line(tame_no_effect_message);
        return 1;
    }

    monster->owner = tame_shared.tamer;
    monster->target = 0;
    if (tame_shared.tamer == tame_shared.focus_actor)
        write_message_line(tamed_message);
    write_message_line(standoff_prompt);
    read_text_input(tame_message_buffer);
    distance = atol(tame_message_buffer);
    distance = distance <= 0 ? 1 : distance;
    distance = distance > 10 ? 10 : distance;

    first = create_at_head_8(
        monster, 0x58, 0, distance, 0x414, 0x94);
    second = (struct tame_record far *)create_word_record(0x59, 0, 400, 0x3fe, 0x76);
    insert_node_after(first, second);

    distance = tame_shared.tamer->rank - monster->rank;
    distance = distance >= 0 ? distance * 1000 + 30 : distance * -30;
    create_event_record(0, monster, 0, 0, first,
                        distance + 1, 0x93, 0);
    monster->target = 0;
    select_record_mode(monster, 1);
    tame_shared.display[monster->row][monster->column].flags |= 1;
    return 1;
}
